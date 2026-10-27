/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of SI Module                            *
*  File Name           :  natSIM.c                                            *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.36  $$Author:   dipankard  $$Date:   Jun 04 2007 23:22:48  $ *
*                                                                             *
******************************************************************************/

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

#define EPGE_DBG(params)

#define LINKAGE_BUFFER_LENGTH   (256)

typedef struct
	_SI_QUERY_REQUEST_FILTER
	{
		USHORT type;

		GRID_SI_QUERY_REQUEST_FILTER *grid_request_filter;
		OFFER_SI_QUERY_REQUEST_FILTER *offer_request_filter;

	}SI_QUERY_REQUEST_FILTER;

/* Structure to keep request specific information. */
typedef struct _SI_METADATA_REQUEST_LIST_ENTRY
{
    ULONG request_handle;
    EVENT_PROPERTY_SERVICE *si_metadata_service_payload;
    jobject jRequestObj;
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _SI_METADATA_REQUEST_LIST_ENTRY *next;
} SI_METADATA_REQUEST_LIST_ENTRY;

static SI_METADATA_REQUEST_LIST_ENTRY *f_metadata_req_list_head = NULL;

void
    com_nds_core_epg_service_shutdown(void);

#ifdef FEATURE_EIT_CACHE_IN_FLASH
static jobject   EITStorageStatusCallbackObj = 0;
static NAT_METHOD EITStorageStatusCallbackMeth = NULLVAL;
#endif

static jobject   EITscScanStatusCallbackObj = 0;
static NAT_METHOD EITscScanStatusCallbackMeth = NULLVAL;

static jobject   SITableStatusMonitorCallbackObj = 0;
static NAT_METHOD SITableStatusMonitorCallbackMeth = NULLVAL;

static jobject   UnAuthorizeSITableStatusCallbackObj = 0;
static NAT_METHOD UnAuthorizeSITableStatusCallbackMeth = NULLVAL;

static jobject   BroadcasterNetworkTuneCallbackObj  = 0     ;
static NAT_METHOD BroadcasterNetworkTuneCallbackMeth = NULLVAL  ;

static jobject   SIQueryCallbackObj  = 0     ;
static NAT_METHOD SIQueryCallbackMeth = NULLVAL  ;

#ifdef FEATURE_CHANNEL_SEGMENTATION
static jobject   ServiceTunebackStatusCallbackObj = 0;
static NAT_METHOD ServiceTunebackStatusCallbackMeth = NULLVAL;
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
static jobject ServiceListUpdateCallbackObj = 0;
static NAT_METHOD ServiceListUpdateCallbackMeth = NULL;
static NatEnv *gEnv = NULL;

#ifdef FEATURE_EIT_CACHE_IN_FLASH
static void
    NotifyJava_SIManagerEITStorageStatus(_in_ USHORT status);
#endif /* FEATURE_EIT_CACHE_IN_FLASH */

static void NotifyJava_SIManagerEITscScanStatus(_in_ ENG_EITSC_SCAN_STATUS status,
    _in_ ENG_EITSC_SCAN_ERROR_CODE error);

static void
    NotifyJava_SIManagerSITableStatusChanged(USHORT SITableId, LOCATOR *loc, USHORT numSchDays);

static void
    NotifyJava_SIManagerUnAuthorizeSITable (USHORT SITableId, LOCATOR *loc );

static void
    NotifyJava_SIManagerBroadcasterNetworkTune(void);

static void
    NotifyJava_SIManagerSIQuery(ULONG id, USHORT status);
#ifdef FEATURE_CHANNEL_SEGMENTATION
static void
    NotifyJava_SIManagerServiceTunebackStatus(LOCATOR *loc);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

static void NotifyJava_SIManagerServiceListUpdate(_in_ USHORT source,
    _in_ USHORT status , _in_ USHORT table_mask);

static STATUS
    CreateServiceListCache(NatEnv *env, jobject jObjServiceFilter, DVB_SERVICE_LIST *srv_list);

static STATUS
    PopulateJavaServiceLocatorObjArray(NatEnv *env, jobjectArray jObjArrayServiceList, jint jStartIdx,
        jint jNumService,  DVB_SERVICE_LIST *srv_list);

static STATUS
    DeSerialiseDVBEventFilterImplObj(NatEnv *env, jobject jObjDVBEventFilterImpl,
        DVB_EVENT_FILTER *dvb_event_filter);

static STATUS
    CreateEventListCache(NatEnv *env, jobject jObjLocator, jobject jObjEventFilter,
        DVB_EVENT_LIST *evt_list);

static STATUS
    PopulateJavaEventLocatorObjArray(NatEnv *env, jobject jObjServiceLocator, jobjectArray jObjArrayEventList, jint jStartIdx,
        jint jNumEvent,  DVB_EVENT_LIST *evt_list);

static STATUS
    PopulateJavaGridObjArray(NatEnv *env, jobjectArray jObjArrayGridList,jint handle, jint jStartIdx,
        jint jNumEvent,  DVB_EVENT_LIST *evt_list);

static STATUS
    PopulateJavaEventObjArray(NatEnv *env, jobjectArray jObjArrayGridList, DVB_EVENT_LIST *evt_list, int jni_grid_entry_evt_index);

static STATUS
    InitializeDVBEvent(NatEnv *env, jobjectArray jObjArrayGridList, LOCATOR *svc_loc, GRID_EVENT_INFO *grid_event_info, int evt_index, int jni_grid_entry_evt_index);

static STATUS
    DestoryEventListCache(NatEnv *env, jobject jObjLocator, jobject jObjEventFilter);


#ifdef FEATURE_MOSAIC
static STATUS
    SerializeMosaicCell(NatEnv *env, jobject mCell, MOSAIC_CELL *mos_cell);

static STATUS
    DeSerializeMosaicServiceInformation(NatEnv *env, jobject jObjMosaicServiceInfoImpl,
        LOCATOR *loc);

static STATUS
    SerializeMosaicServiceInformation(NatEnv *env,jobject jni_mos_ser_info,
        MOSAIC_SERVICE_INFO *mos_ser_info);

static STATUS
    SerializeCellLocator(NatEnv *env, jobject jObjMosaicCellLoc,  MOSAIC_CELL_LOCATOR *mcl);
#endif /*FEATURE_MOSAIC */

#ifdef FEATURE_EVENT_REPEAT_INFO
static STATUS
	SerialiseEventRepeatInfo(NatEnv *env, jobject jObjDVBEventRepeatInfoImpl, EVENT_REPEAT_INFO *evt_repeat_info);

static XSTATUS
    CreateDVBEventRepeatInfoListCache(NatEnv *env, jobject jObjEventLocator,
                               DVB_EVENT_REPEAT_INFO_LIST *dvb_event_repeat_info_list);
#endif/*FEATURE_EVENT_REPEAT_INFO*/

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS PopulateServiceListInGridFilter(USHORT start_index ,USHORT loop_size ,UBYTE list_id ,USHORT *array_index, SI_QUERY_REQUEST_FILTER *si_qury_request_filter);
#endif

static void SerialiseServiceListUpdateEventInfo(_in_ NatEnv *env,
    _out_ jobject jObjSvcListUpdateEvent, _in_ jint jSource, _in_ SERVICE_LIST_UPDATE_INFO srv_list_update);

static STATUS
    DeSerialiseSIQueryRequestFilterImplObj(NatEnv *env, jobject jObjQueryRequestFilterImpl,
        SI_QUERY_REQUEST_FILTER* request_filter);

static
void DVBEventFinalizer( NatEnv *env, jobject jObj );

static
void DVBEventLocatorFinalizer( NatEnv *env, jobject jObj );

static STATUS
    PopulateJavaLinkageServiceObjectArray(NatEnv *env, jobjectArray jObjLinkageServices,
											jint jNumService,
											LINKAGE_DESC_INFO * linkage_desc_info);
static STATUS
    DeSerialiseLinkageRequestInfo(NatEnv *env, jobject linkageRequestInfo, jint jTableID,LINKAGE_DESC_REQUEST_INFO *request_info);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS
    PopulateJavaServiceObj(NatEnv *env,SI_QUERY_EPG_SERVICE_LIST_DATA *svc_list_data,USHORT srvc_index,
                                jobject jObjDvbSrc);
#endif

static void NotifyJava_RequestStatus(
    _in_ UBYTE req_status,_in_ ULONG request_handle, _in_ void *payload);

static void RemoveSiMetaDataRequestHandlerList(void);

static STATUS DeSerialiseSiMetadtaReqObj(_in_ NatEnv *env, _in_ jobject jSIMetadataObj,
    _out_ EVENT_METADATA_REQUEST_INFO *metadata_event_req_info);

static STATUS DeSerializeFilterData(_in_ NatEnv *env, _in_ jobject jFilter,
    _out_ EVENT_METADATA_REQUEST_INFO *metadata_event_req_info);

static STATUS AddToSiMetadataRequestList(_in_ NatEnv * env, _in_ jobject jSiMetadataReqObj);

static void RemoveSiMetaDataRequestFromList(_in_ ULONG request_handle);

static SI_METADATA_REQUEST_LIST_ENTRY* GetMetadataRequestHandlerEntry(
    _in_ ULONG request_handle,
    _in_ SI_METADATA_REQUEST_LIST_ENTRY **handlers_head);

static STATUS DeserializeMetadataRequestHash(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject, _in_ jint jFilterType,
    _in_out_ EVENT_METADATA_REQUEST_INFO * metadata_event_req_info );

#ifdef FEATURE_CHANNEL_SEGMENTATION
static STATUS SerializeSwitchedServiceInfo(_in_ NatEnv *env,
                      _in_ const SWITCHED_SERVICE_INFO* switched_service_info,
                      _out_ jobject jobjSwitchedServiceInfoObject);
static STATUS DeSerialiseSwitchedServiceInfoObj(_in_ NatEnv *env, _in_ jobject jSwitchedSrvObj,
                                 _out_ SWITCHED_SERVICE_INFO *switched_serv_info);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/
#ifdef FEATURE_CHANNEL_LOGO
static STATUS
    GetServiceLogoURL(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_logo_url, _in_out_ USHORT size, _in_ USHORT image_mask);
#endif

/* SI module shutdown function, it will be called from platform shutdown */
void com_nds_core_epg_service_shutdown(void)
{
#ifdef FEATURE_EIT_CACHE_IN_FLASH
		EITStorageStatusCallbackMeth = NULLVAL;
    EITStorageStatusCallbackObj = 0;
    ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler(NULL);
#endif
        SITableStatusMonitorCallbackMeth    = NULLVAL  ;
    SITableStatusMonitorCallbackObj = 0;
    ENGAPIDvbSimRegisterSIChangeHandler(NULL);

    BroadcasterNetworkTuneCallbackObj = 0;
        BroadcasterNetworkTuneCallbackMeth  = NULLVAL  ;
    ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(NULL);

		SIQueryCallbackMeth = NULLVAL;
    SIQueryCallbackObj = 0;
    ENGAPIDvbSimRegisterSIQueryHandler(NULL);

#ifdef FEATURE_CHANNEL_SEGMENTATION
    ServiceTunebackStatusCallbackMeth = NULLVAL;
    ServiceTunebackStatusCallbackObj = 0;
    ENGAPICSRegisterTunebackStatusListener(NULL);
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

		UnAuthorizeSITableStatusCallbackMeth = NULLVAL;
    UnAuthorizeSITableStatusCallbackObj  = 0;
    ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(NULL);

        EITscScanStatusCallbackMeth = NULLVAL;
    EITscScanStatusCallbackObj  = 0;
    ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(NULL);

    ServiceListUpdateCallbackMeth = NULLVAL;
    ServiceListUpdateCallbackObj  = 0;
    ENGAPIDvbSimRegisterServiceListUpdateHandler(NULL);

    RemoveSiMetaDataRequestHandlerList();
    ENGAPIDvbEimRegisterMetaDataResponseListener(NULL);
}

/*This method can be called to register caller object*/
/*First method of this object will receive event*/
NATEXPORT void NATCALL NATSI_natSetSITableStatusListenerHandlerCallBack(NatEnv *env , jclass thisClass, jobject jObjCallbackObject)
    {
        i16 firstMethodIndx = 0;
        if (jObjCallbackObject == 0)
        {
        	if(SITableStatusMonitorCallbackObj != 0)
       		{
                NAT_CLEAR_PERSIST_OBJECT(env, SITableStatusMonitorCallbackObj);
       		}
            SITableStatusMonitorCallbackMeth = NULLVAL;
            SITableStatusMonitorCallbackObj  = 0;
            ENGAPIDvbSimRegisterSIChangeHandler(NULL);
        }
        else
        {
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
			if(clsp != NULLVAL)
			{
	            SITableStatusMonitorCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            SITableStatusMonitorCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "SITableStatusEvent", "(IIIII)V");
	            SITableStatusMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, SITableStatusMonitorCallbackObj);
	            gEnv = env;
	            ENGAPIDvbSimRegisterSIChangeHandler(NotifyJava_SIManagerSITableStatusChanged);
			}
			else
			{
				EPGE_DBG(("NATSI_natSetSITableStatusListenerHandlerCallBack: Failed to set call back"));
			}
        }
    }

NATEXPORT void NATCALL NATSI_natSetUnAuthorizeSITableListenerHandlerCallBack(NatEnv *env, jclass thisClass, jobject jObjCallbackObject)
    {
        i16 firstMethodIndx = 0;
        if (jObjCallbackObject == 0)
        {
        	if(UnAuthorizeSITableStatusCallbackObj != 0)
       		{
                NAT_CLEAR_PERSIST_OBJECT(env, UnAuthorizeSITableStatusCallbackObj);
       		}
            UnAuthorizeSITableStatusCallbackMeth = NULLVAL;
            UnAuthorizeSITableStatusCallbackObj  = 0;
            ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(NULL);
        }
        else
        {
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
			if(clsp != NULLVAL)
			{
	            UnAuthorizeSITableStatusCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            UnAuthorizeSITableStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "UnAuthorizeSITableEventNotification", "(IIII)V");
	            UnAuthorizeSITableStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, UnAuthorizeSITableStatusCallbackObj);
	            gEnv = env;
	            ENGAPIDvbSimRegisterUnAuthorizeSITableHandler(NotifyJava_SIManagerUnAuthorizeSITable);
			}
			else
			{
				EPGE_DBG(("NATSI_natSetUnAuthorizeSITableListenerHandlerCallBack: Failed to set the call back"));
			}
        }
    }

NATEXPORT void NATCALL NATSI_natSetBroadcasterNetworkTuneListenerHandlerCallback(NatEnv *env, jclass thisClass, jobject jObjCallbackObject)
    {
        i16 firstMethodIndx = 0;
        if (jObjCallbackObject == 0)
        {
        	if(BroadcasterNetworkTuneCallbackObj != 0)
       		{
                NAT_CLEAR_PERSIST_OBJECT(env, BroadcasterNetworkTuneCallbackObj);
       		}
            BroadcasterNetworkTuneCallbackMeth = NULLVAL;
            BroadcasterNetworkTuneCallbackObj  = 0;
            ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(NULL);
        }
        else
        {
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
			if(clsp != NULLVAL)
			{
	            BroadcasterNetworkTuneCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            BroadcasterNetworkTuneCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyTuneToBroadcasterNetwork", "()V");
	            BroadcasterNetworkTuneCallbackObj = NAT_SET_PERSIST_OBJECT(env, BroadcasterNetworkTuneCallbackObj);
	            gEnv  = env;
	            ENGAPIDvbSimRegisterBroadcasterNetworkTuneHandler(NotifyJava_SIManagerBroadcasterNetworkTune);
			}
			else
			{
				EPGE_DBG(("NATSI_natSetBroadcasterNetworkTuneListenerHandlerCallback: Failed to set Call back"));
			}
        }
    }


NATEXPORT void NATCALL NATSI_natSetSIQueryListenerHandlerCallback(NatEnv *env, jclass thisClass, jobject jObjCallbackObject)
    {
        i16 firstMethodIndx = 0;
        if (jObjCallbackObject == 0)
        {
        	if(SIQueryCallbackObj != 0)
       		{
                NAT_CLEAR_PERSIST_OBJECT(env, SIQueryCallbackObj);
       		}
            SIQueryCallbackMeth = NULLVAL;
            SIQueryCallbackObj = 0;
            ENGAPIDvbSimRegisterSIQueryHandler(NULL);
        }
        else
        {
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
			if(clsp != NULLVAL)
			{
	            SIQueryCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            SIQueryCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "queryResponseAvailable", "(II)V");
	            SIQueryCallbackObj = NAT_SET_PERSIST_OBJECT(env, SIQueryCallbackObj);
	            gEnv = env;
	            ENGAPIDvbSimRegisterSIQueryHandler(NotifyJava_SIManagerSIQuery);
			}
			else
			{
				EPGE_DBG(("NATSI_natSetSIQueryListenerHandlerCallback: Failed to set call back"));
			}
        }
    }

NATEXPORT void NATCALL NATSI_natSetServiceListUpdateCallback(
    NatEnv *env, jclass thisClass, jobject jCalbkObjt)
{

    int meth_index = 0;
    if (jCalbkObjt == 0)
    {
        if(ServiceListUpdateCallbackObj != 0)
        {
             NAT_CLEAR_PERSIST_OBJECT(env, ServiceListUpdateCallbackObj);
        }
        ServiceListUpdateCallbackMeth = NULL;
        ServiceListUpdateCallbackObj = 0;
        ENGAPIDvbSimRegisterServiceListUpdateHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jCalbkObjt);
		if(clsp != NULL)
	{
        ServiceListUpdateCallbackObj = jCalbkObjt;
#ifndef FEATURE_STANDARD_JNI
	 meth_index = clsp->first_method_index;
#endif
        ServiceListUpdateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifyServiceListUpdate", "(II)V");
        ServiceListUpdateCallbackObj = NAT_SET_PERSIST_OBJECT(env, ServiceListUpdateCallbackObj);
		gEnv = env;
        ENGAPIDvbSimRegisterServiceListUpdateHandler(NotifyJava_SIManagerServiceListUpdate);
	}
       else
	{
		EPGE_DBG(("NATSI_natSetServiceListUpdateCallback:Failed to set call back"));
	}

    }
}

NATEXPORT jint NATCALL NATSI_natGetSITableLoadStatus(NatEnv *env, jclass thisClass, jint jSiTableId)
    {
        jint                jRet        = JNI_ERROR     ;
        STATUS              status      = ERROR         ;
        BOOLEAN             loaded      = FALSE         ;

        status = ENGAPIDvbSimGetSITableLoadStatus((SITableID) jSiTableId, &loaded);
        if (status == OK)
        {
            if(loaded == TRUE)
            {
                jRet = JNI_TRUE;
            }
            else
            {
                jRet = JNI_FALSE;
            }
        }

        return jRet;
    }

NATEXPORT jbyteArray NATCALL NATSI_natGetLinkageService(NatEnv* env, jclass thisClass,
                               jint jTableType, jint jLinkageType,
                               jobject jServiceLocator)
{
    STATUS      status          =   ERROR;
    LOCATOR     service_loc     =   {0};
    UBYTE       nat_buffer[LINKAGE_BUFFER_LENGTH] =   {0};
    USHORT      length          =   LINKAGE_BUFFER_LENGTH;
    jbyteArray  jBuffer         =   0;

    if (jServiceLocator != 0)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jServiceLocator, &service_loc);
        if(status == OK)
        {
            status = ENGAPIDvbSimGetLinkageService((UBYTE)jTableType,
                        (UBYTE)jLinkageType, nat_buffer, &length,&service_loc);
        }
    }
    if (status == OK)
    {
        jBuffer = JavaByteArrayFromCDataArray(env, nat_buffer, length);

        status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jServiceLocator, &service_loc);
        if (status != OK)
        {
            jBuffer = 0;
        }
    }
    return jBuffer;
}


NATEXPORT jint NATCALL NATSI_natGetServiceLocatorFromChannelNumber(NatEnv *env,
        jclass thisClass, jint jChannelNumber, jint jSourceType, jboolean jFindNearestService, jobject jObjDVBSvcLocator)
    {
        jint                jRet        = JNI_ERROR     ;
        LOCATOR             loc         = {0}           ;
        STATUS              status      = ERROR         ;

        status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber((SERVICE_CHANNEL_NUM)jChannelNumber,
                    (SOURCE_TYPE)jSourceType, (BOOLEAN)jFindNearestService, &loc);

        if(status == OK)
        {
            status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjDVBSvcLocator, &loc);
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }
        return jRet;
    }


NATEXPORT jint NATCALL NATSI_natCreateDVBServiceListCache(NatEnv *env, jclass thisClass, jobject jObjServiceFilter)
    {
        jint                ret                 = JNI_ERROR     ;
        STATUS              status              = ERROR         ;
        DVB_SERVICE_LIST    srv_list            = {0}           ;

        status = CreateServiceListCache(env, jObjServiceFilter, &srv_list);
        if(status == OK)
        {
            ret = srv_list.serv_ref_list_size;
        }

        return ret;
    }

NATEXPORT jint NATCALL NATSI_natGetDVBServiceList(NatEnv *env, jclass thisClass, jobject jObjServiceFilter,
        jobjectArray jObjArrayServiceList, jint jStartIdx, jint jNumService)
    {
        jint                ret                 = JNI_ERROR     ;
        STATUS              status              = ERROR         ;
        DVB_SERVICE_LIST    srv_list            = {0}           ;

        status = CreateServiceListCache(env, jObjServiceFilter, &srv_list);
        if(status == OK)
        {
            status = PopulateJavaServiceLocatorObjArray(env, jObjArrayServiceList,
                                                        jStartIdx, jNumService, &srv_list);
        }

        if(status == OK)
        {
            ret = JNI_OK;
        }

        return ret;
    }

NATEXPORT jint NATCALL NATSI_natDestoryDVBServiceListCache(NatEnv *env, jclass thisClass, jobject jObjServiceFilter)
    {
        jint                    ret             = JNI_ERROR     ;
        STATUS                  status          = ERROR         ;
        DVB_SERVICE_FILTER      srv_filter      = {0}           ;

        status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);
        if(status == OK)
        {
            status = ENGAPIDvbSimDestroyServiceListCache(&srv_filter);
        }

        if(status == OK)
        {
            ret = JNI_OK;
        }

        return ret;
    }


NATEXPORT jint NATCALL NATSI_natIntializeDVBService(NatEnv *env, jclass thisClass, jobject jObjDvbServiceImpl)
    {
        jint                jRet                = JNI_ERROR     ;
        STATUS              status              = ERROR         ;
        LOCATOR             loc                 = {0}           ;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
	EPG_SERVICE_INFO        epg_serv_info       = {{0}}           ;
#else
	DVB_SERVICE_INFO        service_info        = {0}           ;
#endif
	DVB_SERVICE_INFO_EXTN   service_info_extn   = {0}           ;
    JNI_DVB_SERVICE_IMPL_REF jni_dvb_serv       = NULLVAL;

    jni_dvb_serv = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbServiceImpl);

    if(jni_dvb_serv != NULLVAL)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_serv, svcLoc, "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"), &loc);
        if(status == OK)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
			status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&loc, &epg_serv_info);
            if(status == OK)
            {
                NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jObjDvbServiceImpl, &epg_serv_info, &service_info_extn);
                jRet = JNI_OK;
            }

#else
            switch(loc.extra_info.cache_info.cache_type)
            {
                case LOCATOR_CACHE_TYPE_DVB_SI:
                    status = ENGAPIDvbSimGetServiceInfo(&loc, &service_info);
                    break;

                case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                    status = ENGAPIOnSimGetServiceInfo(&loc, &service_info);
                    break;

                default:
					status = ERROR;
                    break;
            }

            if(status == OK)
            {
                NAT_SET_INT(env, jni_dvb_serv, svcChannelNum, service_info.pseudo_ch);
                NAT_SET_INT(env, jni_dvb_serv, svcType, service_info.serv_type);
                NAT_SET_INT(env, jni_dvb_serv, eitPFFlag, service_info.serv_info.eitpf_flag);
                NAT_SET_INT(env, jni_dvb_serv, eitSchFlag, service_info.serv_info.eitsc_flag);
                NAT_SET_INT(env, jni_dvb_serv, freeCaMode, service_info.serv_info.free_ca_mode);
                NAT_SET_BOOLEAN(env, jni_dvb_serv, serviceEnabled, service_info_extn.service_enabled);

                NATSI_SerialiseDVBServiceCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_serv, svcCategory, "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;"), &service_info.service_genre);
                jRet = JNI_OK;
            }
#endif /* End FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_EPG_COLOURING
            /* Acquiring the JNI object again since there is a possibility of GC being run just before this point */
            jni_dvb_serv = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbServiceImpl);
            if(status == OK)
            {
                if((status = ENGAPIDvbSimGetServiceInfoExtn(&loc, &service_info_extn)) == OK)
                {
                    NAT_SET_BOOLEAN(env, jni_dvb_serv, serviceEnabled, service_info_extn.service_enabled);
                }
            }
#endif
        }
    }

    return jRet;
}


NATEXPORT jint NATCALL NATSI_natIntializeDVBServiceEx(NatEnv *env, jclass thisClass,
                            jobject jObjDvbServiceImpl, jint jSourceType, jboolean jFindNearest)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    EPG_SERVICE_INFO epg_serv_info = {{0}};
#else
    DVB_SERVICE_INFO service_info = {0};
#endif
    LOCATOR loc = {0};
    DVB_SERVICE_INFO_EXTN service_info_extn = {0};
    JNI_DVB_SERVICE_IMPL_REF jni_dvb_serv = NULLVAL;

    jni_dvb_serv = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbServiceImpl);

    if(jni_dvb_serv != NULLVAL)
    {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        status = ENGAPIServiceQueryGetEPGServiceInfoFromChannelNumber((SERVICE_CHANNEL_NUM)NAT_GET_INT(env, jni_dvb_serv, svcChannelNum),
                        (SOURCE_TYPE)jSourceType, (BOOLEAN)jFindNearest, &epg_serv_info);

        if (status == OK)
        {
            NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jObjDvbServiceImpl, &epg_serv_info, &service_info_extn);
            jRet = JNI_OK;
        }

#else
        status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber((SERVICE_CHANNEL_NUM)NAT_GET_INT(env, jni_dvb_serv, svcChannelNum),
                    SOURCE_TYPE_BROADCASTER, FALSE, &loc);

        switch(loc.extra_info.cache_info.cache_type)
        {
            case LOCATOR_CACHE_TYPE_DVB_SI:
                status = ENGAPIDvbSimGetServiceInfo(&loc, &service_info);
                break;

            case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
            case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                status = ENGAPIOnSimGetServiceInfo(&loc, &service_info);
                break;

            default:
                status = ERROR;
                break;
        }

        if(status == OK)
        {
            NAT_SET_INT(env, jni_dvb_serv, svcChannelNum, service_info.pseudo_ch);
            NAT_SET_INT(env, jni_dvb_serv, svcType, service_info.serv_type);
            NAT_SET_INT(env, jni_dvb_serv, eitPFFlag, service_info.serv_info.eitpf_flag);
            NAT_SET_INT(env, jni_dvb_serv, eitSchFlag, service_info.serv_info.eitsc_flag);
            NAT_SET_INT(env, jni_dvb_serv, freeCaMode, service_info.serv_info.free_ca_mode);
            NAT_SET_BOOLEAN(env, jni_dvb_serv, isServiceAvailable, service_info_extn.service_enabled);

            NATSI_SerialiseDVBServiceCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_serv, svcCategory, "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;"),&service_info.service_genre);
            jRet = JNI_OK;
        }
#endif /* End FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(
                    (SERVICE_CHANNEL_NUM)NAT_GET_INT(env,jni_dvb_serv,svcChannelNum),
                    (SOURCE_TYPE)jSourceType, (BOOLEAN)jFindNearest, &loc);
#endif /*FEATURE_OPTIMIZED_SERVICE_LIST*/

#ifdef FEATURE_EPG_COLOURING
        jni_dvb_serv = (JNI_DVB_SERVICE_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbServiceImpl);
        if(status == OK)
        {
            if((status = ENGAPIDvbSimGetServiceInfoExtn(&loc, &service_info_extn)) == OK)
            {
                NAT_SET_BOOLEAN(env, jni_dvb_serv, serviceEnabled, service_info_extn.service_enabled);
            }
        }
#endif
    }

    return jRet;
}

NATEXPORT jstring NATCALL NATSI_natGetDVBServiceName(NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
{
    jstring             jRet                        = 0             ;
    STATUS              status                      = ERROR         ;
    UBYTE               serv_name[MAX_SIM_BUFFER]   = {0}           ;
#ifdef FILTER_EMPHASIS_FROM_SVC_NAME
    UBYTE long_srv_name[MAX_SIM_BUFFER] = {0};
    USHORT long_srv_size = MAX_SIM_BUFFER;
#endif
    UBYTE *srv_buffer = NULL;
    USHORT size = MAX_SIM_BUFFER;
    LOCATOR             loc                         = {0}           ;

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &loc);
    if(status == OK)
    {
        status = ERROR;
        switch(loc.extra_info.cache_info.cache_type)
        {
            case LOCATOR_CACHE_TYPE_DVB_SI:
                status = ENGAPIDvbSimGetServiceName(&loc, serv_name, &size);
                break;

            case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
            case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                status = ENGAPIOnSimGetServiceName(&loc, serv_name, &size);
                break;
        }
    }

    if(status == OK)
    {
        serv_name[size-1] = '\0';
        srv_buffer = serv_name;
#ifdef FILTER_EMPHASIS_FROM_SVC_NAME
        ENGAPIAppBaseGetLongString(serv_name,size,long_srv_name,&long_srv_size);
        srv_buffer = long_srv_name;
#endif
        jRet = JavaStringFromCByteArray(env, srv_buffer);
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSI_natPopulateDVBEServiceName(NatEnv *env,
        jclass thisClass, jobject jObjServiceLocator, jobject jObjDvbString)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    USHORT size = MAX_SIM_BUFFER;
    LOCATOR loc = {0};
    DVB_STRING serv_name = {{0}};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &loc);
    if(status == OK)
    {
        status = ERROR;
        switch(loc.extra_info.cache_info.cache_type)
        {
            case LOCATOR_CACHE_TYPE_DVB_SI:
                status = ENGAPIDvbSimGetServiceName(&loc, serv_name.dvb_string, &size);
                break;

            case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
            case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                status = ENGAPIOnSimGetServiceName(&loc, serv_name.dvb_string, &size);
                break;
        }
    }

    if (status == OK)
    {
        serv_name.dvb_string[size-1] = '\0';
        serv_name.dvb_charset        = determineUnicodePageEx(serv_name.dvb_string);
        NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString, &serv_name);
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jstring NATCALL NATSI_natGetDVBServiceProviderName(NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
    {
        jstring             jRet                            = 0             ;
        STATUS              status                          = ERROR         ;
        UBYTE               serv_provider[MAX_SIM_BUFFER]   = {0}           ;
        USHORT              size                            = MAX_SIM_BUFFER;
        LOCATOR             loc                             = {0}           ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &loc);
        if(status == OK)
        {
            status = ERROR;
            switch(loc.extra_info.cache_info.cache_type)
            {
                case LOCATOR_CACHE_TYPE_DVB_SI:
                    status = ENGAPIDvbSimGetServiceProviderName(&loc, serv_provider, &size);
                    break;

                case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                    break;
            }
        }

        if(status == OK)
        {
            serv_provider[size-1] = '\0';
            jRet = JavaStringFromCByteArray(env, serv_provider);
        }

        return jRet;
    }

#ifdef FEATURE_CHANNEL_LOGO
NATEXPORT jstring NATCALL NATSI_natGetDVBServiceLogoURL(NatEnv *env, jclass thisClass, jobject jObjServiceLocator, jint jImageMask)
{
    jstring jRet = 0;
    STATUS status = ERROR;
    UBYTE serv_logo_url[MAX_SIM_BUFFER] = {0};
    LOCATOR loc  = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &loc);
    if (status == OK)
    {
        switch (loc.extra_info.cache_info.cache_type)
        {
            case LOCATOR_CACHE_TYPE_DVB_SI:
                status = GetServiceLogoURL(&loc, serv_logo_url, MAX_SIM_BUFFER, (USHORT)jImageMask);
                break;

            case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
            case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
            default:
                EPGE_DBG(("NATSI_natGetDVBServiceLogoURL:Unknown LOCATOR type"));
                status = ERROR;
                break;
        }
    }

    if (status == OK)
    {
        jRet = JavaStringFromCByteArray(env, serv_logo_url);
    }
    else
    {
        EPGE_DBG(("NATSI_natGetDVBServiceLogoURL:Failed with status : [%x]",status));
    }

    return jRet;
}
#endif /* FEATURE_CHANNEL_LOGO */

NATEXPORT jstring NATCALL NATSI_natGetDVBServiceDescription(NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
    {
        jstring             jRet                        = 0             ;
        STATUS              status                      = ERROR         ;
        UBYTE               serv_desc[MAX_SIM_BUFFER]   = {0}           ;
        USHORT              size                        = MAX_SIM_BUFFER;
        LOCATOR             loc                         = {0}           ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &loc);
        if(status == OK)
        {
            status = ERROR;
            switch(loc.extra_info.cache_info.cache_type)
            {
                case LOCATOR_CACHE_TYPE_DVB_SI:
                    status = ENGAPIDvbSimGetServiceDescription(&loc, serv_desc, &size);
                    break;

                case LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH:
                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                    break;
            }
        }

        if(status == OK)
        {
            serv_desc[size-1] = '\0';
            jRet = JavaStringFromCByteArray(env, serv_desc);
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSI_natGetDVBServiceBlockedState(NatEnv *env, jclass thisClass, jint jChannelNumber)
    {
            jint            jRet        = JNI_ERROR     ;
            BOOLEAN         is_blocked  = FALSE         ;

            is_blocked = ENGAPIBlockedIsBlocked((USHORT)jChannelNumber);
            if(is_blocked == TRUE)
            {
                jRet = JNI_TRUE;
            }

            return jRet;
    }

NATEXPORT jint NATCALL NATSI_natIsServiceBlockedByServiceCategory(NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
    {
            jint            jRet        = JNI_ERROR     ;
            BOOLEAN         is_blocked  = FALSE         ;
			LOCATOR locator = {0};
		    STATUS status = ERROR;
				
			status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
											jObjServiceLocator, &locator);
			if (status == OK)
			{
	            is_blocked = ENGAPIBlockedIsServiceBlockedByServiceCategory(&locator);
	            if(is_blocked == TRUE)
	            {
	                jRet = JNI_TRUE;
	            }
			}

            return jRet;
    }

NATEXPORT jint NATCALL NATSI_natCreateDVBEventListCache(NatEnv *env, jclass thisClass, jobject jObjServiceLocator, jobject jObjEventFilter)
    {
        jint            jRet                = JNI_ERROR     ;
        STATUS          status              = ERROR         ;
        DVB_EVENT_LIST  evt_list            = {{{{0}}}}     ;

        status = CreateEventListCache(env, jObjServiceLocator, jObjEventFilter, &evt_list);
        if(status == OK)
        {
            jRet = evt_list.evt_ref_list_size;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSI_natGetDVBEventList(NatEnv *env, jclass thisClass, jobject jObjServiceLocator, jobject jObjEventFilter,
        jobjectArray jObjArrayEventList, jint jStartIdx, jint jNumEvent)
    {
        jint            jRet                = JNI_ERROR     ;
        STATUS          status              = ERROR         ;
        DVB_EVENT_LIST  evt_list            = {{{{0}}}}     ;

        status = CreateEventListCache(env, jObjServiceLocator, jObjEventFilter, &evt_list);
        if(status == OK)
        {
            status = PopulateJavaEventLocatorObjArray(env, jObjServiceLocator,jObjArrayEventList, jStartIdx, jNumEvent, &evt_list);
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSI_natDestoryDVBEventListCache(NatEnv *env, jclass thisClass, jobject jObjServiceLocator, jobject jObjEventFilter)
    {
        jint                    jRet            = JNI_ERROR     ;
        STATUS                  status          = ERROR         ;

        status = DestoryEventListCache(env, jObjServiceLocator, jObjEventFilter);
        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
NATEXPORT jstring NATCALL NATSI_natGetLinkedContentIdentifier(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jEvtLocator)
{
    jstring                     jTempContentIdentifier      = 0;
    LOCATOR                     event_loc                   = {0};
    LOCATOR                     linked_event_loc = {0};

    if ((env != NULLVAL) && (jEvtLocator != 0))
    {
        if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEvtLocator, &event_loc))
        {
            /* Get the UPID from Core and fill it in the content idntifire. This will be used by EPG to fire the MDM query
                              to get the PDL event information details directly by using the linear event UPID*/
            if (OK == ENGAPIDvbEimGetLinkedEventLocator(&event_loc, &linked_event_loc))
            {
                jTempContentIdentifier = JavaStringFromCByteArray(env, linked_event_loc.content_identifier);
            }
        }
    }
    return jTempContentIdentifier;
}
#endif

NATEXPORT jint NATCALL NATSI_natIntializeDVBEvent(NatEnv *env, jclass thisClass, jobject jObjThisEvent)
    {
        jint                    jRet            = JNI_ERROR;
        STATUS                  status          = ERROR;
        JNI_DVB_EVENT_IMPL_REF      jni_dvb_event  = NULLVAL;
        LOCATOR                 loc             = {0};
        SCHEDULE_EVENT          sch_evt         = {{0}};
        GENRE_SCH_GRID_EVENT    *general_grid   = NULL;
#ifdef FEATURE_NVOD
        NVOD_GENRE_REF_EVENT    *nvod_ref_grid  = NULL;
#endif /* FEATURE_NVOD */
        NDS_TIME                nds_time        = {0};
        BOOLEAN                 is_series       = 0;
        UBYTE                   si_data         = 0;
        UBYTE                   si_content      = 0;
        UBYTE                   si_flags        = 0;
        jobject                 jtempObjEvtName	= 0;
        jint                    temp_evtStartTime = 0;



        jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjThisEvent);
        if(jni_dvb_event != NULLVAL)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_event, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &loc);
            if(status == OK)
            {
                if(loc.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB)
                {
                    status = ENGAPIExtEvtSearchGetEventInfo(&loc, &sch_evt);
                }
                else
                {
                    status = ENGAPIDvbEimGetEventInfo(&loc, &sch_evt);
                }
            }

            if(status == OK)
            {
                if(loc.loc_type == LOCATOR_TYPE_DVB_EVENT)
                {
                    general_grid = &(sch_evt.evt_grid_item);
                    NATSI_SerialiseGenericEventCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_event, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                     &(general_grid->event_genre));

                    nds_time.mjd    = general_grid->event_start_day;
                    nds_time.mutc   = general_grid->event_start_time;
                    /*In case of some of the ISDBT events, start time and duration can be undecided. In that
                    case we should not do conversion*/
                    if(nds_time.mutc != UNDECIDED_TIME)
                    {
                        APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&temp_evtStartTime);
                        NAT_SET_INT(env, jni_dvb_event, evtStratTime, temp_evtStartTime);
                    }
                    else
                    {
                        NAT_SET_INT(env, jni_dvb_event, evtStratTime, UNDECIDED_TIME);
                    }
                    if(general_grid->event_duration != UNDECIDED_TIME)
                    {
                        NAT_SET_INT(env, jni_dvb_event, evtDuration, general_grid->event_duration * 1000);
                    }
                    else
                    {
                        NAT_SET_INT(env, jni_dvb_event, evtDuration, UNDECIDED_TIME);
                    }
                    NAT_SET_INT(env, jni_dvb_event, evtRating, general_grid->event_rating);

                    si_data = general_grid->event_content;

                    if(loc.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_EVENT_SEARCHED_OOB)
                    {
                        USHORT evt_name_len = 0;

                        APIStrLen(&(general_grid->event_name[0]), &evt_name_len);
                        if(evt_name_len > 0)
                        {
                            general_grid->event_name[evt_name_len - 1] = '\0';
                            jtempObjEvtName = JavaStringFromCByteArray(env, &(general_grid->event_name[0]));
                            jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjThisEvent);
                            NAT_SET_OBJECT(env, jni_dvb_event, evtName, "Ljava/lang/String;", jtempObjEvtName);
                        }
                    }
                }
#ifdef FEATURE_NVOD
                else if(loc.loc_type == LOCATOR_TYPE_DVB_REF_EVENT)
                {
                    nvod_ref_grid = &(sch_evt.nvod_evt_grid_item);
                    NATSI_SerialiseGenericEventCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_event, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                    &(nvod_ref_grid->event_genre));

                    nds_time.mjd = nvod_ref_grid->ref_event_start_day;
                    nds_time.mutc = nvod_ref_grid->ref_event_start_time;
                    APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&temp_evtStartTime);
                    NAT_SET_INT(env, jni_dvb_event, evtStratTime, temp_evtStartTime);

                    NAT_SET_INT(env, jni_dvb_event, evtRating, nvod_ref_grid->event_rating);
                    NAT_SET_INT(env, jni_dvb_event, evtDuration, nvod_ref_grid->ref_event_duration * 1000);
                    si_data = nvod_ref_grid->event_content;
                }
#endif /* FEATURE_NVOD */
                ENGAPIDvbEimGetEventContent(&si_data, &si_content);
                ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

                NAT_SET_INT(env, jni_dvb_event, evtUserNibble, si_data); /*CQ175957*/
                NAT_SET_INT(env, jni_dvb_event, evtContent, si_content);
                NAT_SET_INT(env, jni_dvb_event, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
                NAT_SET_INT(env, jni_dvb_event, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
                NAT_SET_INT(env, jni_dvb_event, evtMultiLangFlag, (jint)si_flags & CONTENT_BIT_MULTI_LANGUAGE);

                ENGAPIDvbEimIsSeriesEvent(&loc, &is_series);
                NAT_SET_INT(env, jni_dvb_event, isSeriesEvent, is_series ? JNI_TRUE : JNI_FALSE);

                jRet = JNI_OK;
            }
        }

        return jRet;
    }


NATEXPORT jstring NATCALL NATSI_natGetDVBEventName(NatEnv *env, jclass thisClass, jobject jObjEventLocator)
    {
        jstring             jRet                                = 0             ;
        STATUS              status                          = ERROR         ;
        LOCATOR             loc                 = {0}           ;
        UBYTE               evt_name[EPGE_NV_MAX_EVENT_NAME_SIZE + 1]   = {0};
        USHORT              size                = EPGE_NV_MAX_EVENT_NAME_SIZE + 1;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &loc);
        if(status == OK)
        {
            status = ENGAPIDvbEimGetEventName(&loc, evt_name, &size);
            if(status == OK)
            {
                evt_name[size-1] = '\0';
                jRet = JavaStringFromCByteArray(env, evt_name);
            }
        }

        return jRet;
    }


NATEXPORT jstring NATCALL NATSI_natGetDVBEventDescription(NatEnv *env, jclass thisClass, jobject jObjEventLocator)
    {
        jstring                 jRet            = 0             ;
        STATUS                  status          = ERROR         ;
        LOCATOR                 loc             = {0}           ;
        UBYTE                   evt_desc[SYNOPSIS_MAX_SIZE]     = {0}                           ;
        USHORT                  size                            = SYNOPSIS_MAX_SIZE             ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &loc);
        if(status == OK)
        {
            status = ENGAPIDvbEimGetEventDescription(&loc, evt_desc, &size);
            if(status == OK)
            {
                evt_desc[size - 1] = '\0';
                jRet = JavaStringFromCByteArray(env, evt_desc);
            }
        }

        return jRet;

    }

NATEXPORT jstring NATCALL NATSI_natGetDVBEventLongDescription(NatEnv *env, jclass thisClass, jobject jObjEventLocator)
    {
        jstring                 jRet            = 0         ;
        STATUS                  status          = ERROR     ;
        LOCATOR                 loc             = {0}       ;
        UBYTE                   evt_desc[SYNOPSIS_MAX_SIZE] = {0}           ;
        USHORT                  size            = SYNOPSIS_MAX_SIZE         ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &loc);
        if(status == OK)
        {
            status = ENGAPIDvbEimGetEventDescription(&loc, evt_desc, &size);
            if(status == OK)
            {
                evt_desc[size - 1] = '\0';
                jRet = JavaStringFromCByteArray(env, evt_desc);
            }
        }

        return jRet;
    }

#ifdef FEATURE_EXT_EVENT_INFO
NATEXPORT jbyteArray NATCALL NATSI_natGetDVBExtendedEventDescription(NatEnv *env, jclass thisClass, jobject jObjDvbEvent)
{
    jbyteArray jRet            = 0         ;
    STATUS status          = ERROR     ;
    LOCATOR loc             = {0}       ;
    USHORT size = 0;
    UBYTE *ext_event_desc = NULL;
    JNI_DVB_EVENT_IMPL_REF jni_dvb_event_impl = {0};

    jni_dvb_event_impl = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbEvent);
    if(jni_dvb_event_impl !=NULLVAL)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,  NAT_GET_OBJECT(env, jni_dvb_event_impl, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &loc);
        if((status == OK) && (loc.loc_type==LOCATOR_TYPE_DVB_EVENT))
        {
            status = ENGAPIDvbEimGetExtendedEventDescription(&loc, &ext_event_desc, &size,NAT_GET_INT(env, jni_dvb_event_impl, evtStratTime));

            if((status == OK) && (ext_event_desc != NULL))
            {
                jRet = JavaByteArrayFromCDataArray(env,ext_event_desc,size);
            }
        }
    }
    return jRet;
}


NATEXPORT jbyteArray NATCALL NATSI_natGetDVBExtendedEventDescriptionCharset(NatEnv *env, jclass thisClass, jobject jObjDvbEvent,jobject jCharset)
{
	jbyteArray			jRet				= 0;
	STATUS				status			= ERROR;
	LOCATOR			locator			= {0};
	USHORT				size				= 0;
	UBYTE				*ext_event_desc	= NULL;
    JNI_DVB_EVENT_IMPL_REF jni_dvb_event_impl   ={0};
	UBYTE				charset			= 0;
    NAT_INT_OBJREF jni_charset        = NULLVAL;

    jni_dvb_event_impl = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjDvbEvent);
    if(jni_dvb_event_impl !=NULLVAL)
	{
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_event_impl, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &locator);
		if((status == OK) && (locator.loc_type==LOCATOR_TYPE_DVB_EVENT))
		{
            status          = ENGAPIDvbEimGetExtendedEventDescription(&locator, &ext_event_desc, &size,NAT_GET_INT(env, jni_dvb_event_impl, evtStratTime));
			if((status == OK) && (ext_event_desc != NULL))
			{
				jRet			= JavaByteArrayFromCDataArray(env,ext_event_desc,size);
				charset		= determineUnicodePageEx(ext_event_desc);
                jni_charset = (NAT_INT_OBJREF)NAT_GET_OBJREF(env,jCharset);
                NAT_SET_INT(env, jni_charset, value, charset);
			}
		}
	}
	return jRet;

}


#endif/*FEATURE_EXT_EVENT_INFO*/


#ifdef FEATURE_NVOD
NATEXPORT jint NATCALL NATSI_natCreateDVBNVODTsEventListCache(NatEnv *env, jclass thisClass, jobject jObjRefEventLocator, jobject jObjEventFilter)
    {
        jint                    jRet            = JNI_ERROR ;
        STATUS                  status          = ERROR     ;
        DVB_EVENT_LIST          evt_list        = {{{{0}}}}       ;

        status = CreateEventListCache(env, jObjRefEventLocator, jObjEventFilter, &evt_list);
        if(status == OK)
        {
            jRet = evt_list.evt_ref_list_size;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSI_natGetDVBNVODTsEventList(NatEnv *env, jclass thisClass, jobject jObjRefEventLocator, jobject jObjEventFilter,
        jobjectArray jObjArrayEventList, jint jStartIdx, jint jNumEvent)
    {
        jint                    jRet            = JNI_ERROR ;
        STATUS                  status          = ERROR     ;
        DVB_EVENT_LIST          evt_list        = {{{{0}}}}       ;

        status = CreateEventListCache(env, jObjRefEventLocator, jObjEventFilter, &evt_list);
        if(status == OK)
        {
            status = PopulateJavaEventLocatorObjArray(env, jObjRefEventLocator, jObjArrayEventList,
                                                            jStartIdx, jNumEvent, &evt_list);
        }

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSI_natDestoryDVBNVODTsEventListCache(NatEnv *env, jclass thisClass, jobject jObjRefEventLocator, jobject jObjEventFilter)
    {
        jint                    jRet            = JNI_ERROR     ;
        STATUS                  status          = ERROR         ;

        status = DestoryEventListCache(env, jObjRefEventLocator, jObjEventFilter);
        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }


NATEXPORT jint NATCALL NATSI_natIntializeDVBNvodTsEvent(NatEnv *env, jclass thisClass, jobject jObjTsEventImpl)
    {
        jint                    jRet            = JNI_ERROR     ;
        STATUS                  status          = ERROR         ;
        LOCATOR                 loc             = {0}           ;
        SCHEDULE_EVENT          sch_evt         = {{0}}           ;
        NVOD_TIME_SHIFT_EVENT   *nvod_ts_grid   = NULL          ;
        NDS_TIME                nds_time        = {0}           ;
        UBYTE                   si_data         = 0             ;
        UBYTE                   si_content      = 0             ;
        UBYTE                   si_flags        = 0             ;
        jint tempEvtStratTime = 0;

        JNI_DVB_NVOD_TS_EVENT_IMPL_REF jni_nvod_ts_event      = NULLVAL;

        jni_nvod_ts_event = (JNI_DVB_NVOD_TS_EVENT_IMPL_REF) NAT_GET_OBJREF(env, jObjTsEventImpl);
        if(jni_nvod_ts_event != NULLVAL)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_nvod_ts_event, evtLoc, "Lcom/nds/core/epg/si/event/DVBNvodTsEventLocatorImpl;"), &loc);
            if(status == OK)
            {
                status = ENGAPIDvbEimGetEventInfo(&loc, &sch_evt);
            }

            if(status == OK)
            {
                nvod_ts_grid = &(sch_evt.nvod_ts_grid_item);
                nds_time.mjd = nvod_ts_grid->ts_event_start_day;
                nds_time.mutc = nvod_ts_grid->ts_event_start_time;
                APINdsTimeToAnsiTimeType(&nds_time, (ULONG*)&tempEvtStratTime);
                NAT_SET_INT(env, jni_nvod_ts_event, evtStratTime, tempEvtStratTime);

                NAT_SET_INT(env, jni_nvod_ts_event, evtDuration, nvod_ts_grid->ts_event_duration * 1000);

                si_data = nvod_ts_grid->ts_event_content;

                ENGAPIDvbEimGetEventContent(&si_data, &si_content);
                ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

                NAT_SET_INT(env, jni_nvod_ts_event, evtUserNibble, si_data); /*CQ175957-To pass the whole Usernibble byte of an Event*/
                NAT_SET_INT(env, jni_nvod_ts_event, evtContent, si_content);
                NAT_SET_INT(env, jni_nvod_ts_event, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
                NAT_SET_INT(env, jni_nvod_ts_event, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
                NAT_SET_INT(env, jni_nvod_ts_event, evtMultiLangFlag, (jint)si_flags & CONTENT_BIT_MULTI_LANGUAGE);

                jRet = JNI_OK;
            }
        }

        return jRet;
    }
#endif /* FEATURE_NVOD */

#ifdef FEATURE_MOSAIC
/* Mosaic */

NATEXPORT jint NATCALL NATSI_natMosaicInit(NatEnv *env, jclass thisClass, jobject jObjMosaicServiceInfoImpl)
    {
        jint                        ret             =               JNI_ERROR               ;
        STATUS                      status          =               ERROR                   ;
        LOCATOR                     serv_loc        =               {0}                     ;
        MOSAIC_SERVICE_INFO         mos_serv_info   =               {{0}}                 ;

        status = DeSerializeMosaicServiceInformation(env, jObjMosaicServiceInfoImpl, &serv_loc);

        if(status == OK)
        {
            status |= ENGAPIMosaicGetMosaicServiceInformation(&serv_loc, &mos_serv_info);
            if(status == OK)
            {
                status |= SerializeMosaicServiceInformation(env, jObjMosaicServiceInfoImpl, &mos_serv_info);
                if(status == OK)
                {
                    ret = JNI_OK;
                }
            }
        }

        return ret;
    }

NATEXPORT jint NATCALL NATSI_natGetMosaicCellList(NatEnv *env, jclass thisClass, jobject jObjMosaicServiceRef, jobjectArray jObjMosaicCellLocator)
    {
        jint                    retVal              =               JNI_ERROR       ;
        STATUS                  status              =               ERROR           ;
        USHORT                  idx               =               0               ;
        USHORT                  size                =               0               ;
        LOCATOR                 loc                 =               {0}             ;
        MOSAIC_CELL_LOCATOR     *mos_cell_loc       =               NULL            ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjMosaicServiceRef, &loc);
        if(status == OK)
        {
            size = NAT_GET_ARRAY_LEN(env, jObjMosaicCellLocator);
            if(size > 0)
            {
                mos_cell_loc = (MOSAIC_CELL_LOCATOR*)APIMalloc((size)*sizeof(MOSAIC_CELL_LOCATOR));

                if(mos_cell_loc != NULL)
                {
                    status = ENGAPIMosaicGetMosaicLogicalCellLocatorList(&loc, &mos_cell_loc);

                    if(status == OK)
                    {
                        for(idx = 0; idx < size; idx++)
                        {
                            status |= SerializeCellLocator(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjMosaicCellLocator, idx), (mos_cell_loc + idx));
                        }
                        if(status == OK)
                        {
                            retVal = size;
                        }
                    }
                    APIFree(mos_cell_loc);
                }
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATSI_natCreateMosaicCellList(NatEnv *env, jclass thisClass, jobject jObjMosaicServiceRef)
    {
        jint                jSize               =               0;
        STATUS              status              =               ERROR;
        USHORT              size                =               0;
        LOCATOR             loc                 =               {0};

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjMosaicServiceRef, &loc);

        if(status == OK)
        {
            status = ENGAPIMosaicGetMosaicLogicalCellListSize(&loc, &size);
            if(status == OK)
            {
                jSize = size;
            }
        }

        return jSize;
    }

NATEXPORT jint NATCALL NATSI_natGetMosaicCell(NatEnv *env, jclass thisClass, jobject jObjMosaicServiceLoc, jint id, jobject jObjMosaicCell)
    {
        jint                retVal              =               JNI_ERROR       ;
        STATUS              status              =               ERROR           ;
        LOCATOR             loc                 =               {0}             ;
        MOSAIC_CELL         mos_cell            =               {{0}}         ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjMosaicServiceLoc, &loc);

        if(status == OK)
        {
            status = ENGAPIMosaicGetMosaicCell( &loc, &mos_cell, (USHORT)id );
            if(status == OK)
            {
                status = SerializeMosaicCell( env, jObjMosaicCell, &mos_cell );
                if(status == OK)
                {
                    retVal = JNI_OK;
                }
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATSI_natSetMosiacCellComponent(NatEnv *env, jclass thisClass, jobject jObjMosaicServiceLoc, jint jLogicalCellId)
{
    jint                retVal              = JNI_ERROR;
    STATUS              status              = ERROR;
    LOCATOR             loc                 = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjMosaicServiceLoc, &loc);
    if (OK == status)
    {
        status = ENGAPISetMosaicCellComponent(&loc, (int)jLogicalCellId);
        if(OK ==status)
        {
           retVal = JNI_OK;
        }
    }
    return retVal;
}

#endif /* FEATURE_MOSAIC */

NATEXPORT jint NATCALL NATSI_natGetNetworkConfig(NatEnv *env, jclass thisClass, jobject jObjServiceLoc, jobject jObjNetworkConfig)
    {
        return JNI_ERROR;
    }

/* Native Api's to create and get the linkage services */
/* This API returns the number of Linkages services */
NATEXPORT jint NATCALL NATSI_natCreateLinkageServicesCache(NatEnv* env, jclass thisClass, jobject linkageRequestInfo, jint jTableID, jint jLinkageType)
{
    jint    jRet          = JNI_ERROR ;
    STATUS  status        = ERROR ;
    USHORT  srv_list_size = 0 ;
    LINKAGE_DESC_INFO *  linkage_desc_info = NULL ;
    LINKAGE_DESC_REQUEST_INFO request_info = {0};

    request_info.linkage_type =(UBYTE) jLinkageType;
    /*if linkageRequestInfo is NULL then the legacy code will be used. In this case Engine gets the NW_ID\Bouquet_ID internally.
    * if linkageRequestInfo is not NULL, then it means the application is providing the required information for the given Table type,
    * and Engine just need to pass the information to core for getting the required Linkage Service information */
    if(0 == linkageRequestInfo)
    {
        status = ENGAPIDvbSimGetLinkageServices((UBYTE) jTableID, (UBYTE)jLinkageType, &linkage_desc_info,&srv_list_size);
    }
    else
    {
        status = DeSerialiseLinkageRequestInfo(env, linkageRequestInfo, jTableID, &request_info);
        if(OK == status)
        {
            status = ENGAPIDvbSimGetLinkageServicesEx(&request_info, &linkage_desc_info,&srv_list_size);
        }
    }
    if(status == OK)
    {
        jRet = (jint)srv_list_size;
    }
    return jRet;
}

/* Native Api's to create and get the linkage services */
NATEXPORT jint NATCALL NATSI_natGetLinkageServices(NatEnv *env, jclass thisClass, jobject linkageRequestInfo, jint jTableID, jint jLinkageType,jobjectArray jObjArrayLinkageService, jint jNumService)
{
    jint    jRet          = JNI_ERROR ;
    STATUS  status        = ERROR ;
    USHORT  srv_list_size = 0 ;
    LINKAGE_DESC_INFO *  linkage_desc_info = NULL;
    LINKAGE_DESC_REQUEST_INFO request_info = {0};

    request_info.linkage_type = (UBYTE) jLinkageType;
    /*if linkageRequestInfo is NULL then the legacy code will be used. In this case Engine gets the NW_ID\Bouquet_ID internally.
    * if linkageRequestInfo is not NULL, then it means the application is providing the required information for the given Table type,
    * and Engine just need to pass the information to core for getting the required Linkage Service information */
    if(0 == linkageRequestInfo)
    {
        status = ENGAPIDvbSimGetLinkageServices((UBYTE) jTableID, (UBYTE)jLinkageType, &linkage_desc_info,&srv_list_size);
    }
    else
    {
        status = DeSerialiseLinkageRequestInfo(env, linkageRequestInfo, jTableID, &request_info);
        if(OK == status)
        {
            status = ENGAPIDvbSimGetLinkageServicesEx(&request_info, &linkage_desc_info,&srv_list_size);
        }
    }
    if(status == OK && linkage_desc_info != NULL && jObjArrayLinkageService != 0)
    {
        status = PopulateJavaLinkageServiceObjectArray(env, jObjArrayLinkageService, jNumService, linkage_desc_info);

    }
    if( status == OK )
    {
        jRet = JNI_OK;
    }
    ENGAPIDvbSimDestroyLinkageServicesCache();
    return jRet;
}

NATEXPORT void NATCALL NATSI_natGetRestartServiceInfo(NatEnv *env, jclass thisClass, jobject jObjServiceLocator,jobject jRestartInfo)
{
    STATUS status = ERROR;
    LOCATOR srv_loc = {0};
    RESTART_SERVICE_PROPERTY restart_info = {0};
    JNI_RESTART_SERVICE_INFO_REF jni_restart_serv_info = 0;

    if((jObjServiceLocator != 0) && (jRestartInfo != 0))
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &srv_loc);
        if(status == OK)
        {
            status = ENGAPIDvbSimGetGetRestartInfo(&srv_loc, &restart_info);
        }
        if(status == OK)
        {
            jni_restart_serv_info = (JNI_RESTART_SERVICE_INFO_REF) NAT_GET_OBJREF(env, jRestartInfo);
            if(jni_restart_serv_info != NULL)
            {
                NAT_SET_INT(env, jni_restart_serv_info, isSupported, restart_info.supported);
                NAT_SET_INT(env, jni_restart_serv_info, depth, restart_info.window_depth);
            }
        }
    }
}

static void SerialiseServiceListUpdateEventInfo(_in_ NatEnv *env,
    _out_ jobject jObjSvcListUpdateEvent, _in_ jint jSource, _in_ SERVICE_LIST_UPDATE_INFO srv_list_update)
{
    JNI_SERVICE_LIST_UPDATE_EVENT_IMPL_REF jni_srv_list_update_evt = NULLVAL;

    jni_srv_list_update_evt = (JNI_SERVICE_LIST_UPDATE_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjSvcListUpdateEvent);
    if(jni_srv_list_update_evt != NULLVAL)
    {
        NAT_SET_INT(env, jni_srv_list_update_evt, source, srv_list_update.srv_list_source);
        NAT_SET_INT(env, jni_srv_list_update_evt, status, srv_list_update.srv_list_status);
        NAT_SET_INT(env, jni_srv_list_update_evt, tableMask, srv_list_update.table_id_mask);
    }
}

NATEXPORT jint NATCALL NATSI_natGetServiceListUpdateStatus(_in_ NatEnv *env,
    _in_ jclass thisClass, _out_ jobject jObjSvcListUpdateEvent, _in_ jint jSource)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    SERVICE_LIST_UPDATE_INFO srv_list_update = {0};

    if ((env != NULL) && (jObjSvcListUpdateEvent != 0))
    {
        status = ENGAPIDvbSimGetServiceListUpdateStatus(&srv_list_update, (ULONG)jSource);
        if (status == OK)
        {
            SerialiseServiceListUpdateEventInfo(env, jObjSvcListUpdateEvent, jSource, srv_list_update);
            jRet = JNI_OK;
        }
    }
    return jRet;
}

static STATUS
    DeSerialiseSIQueryRequestFilterImplObj(NatEnv *env, jobject jObjrequestFilterImpl,
        SI_QUERY_REQUEST_FILTER *si_qury_request_filter)
    {
        STATUS                            status                = ERROR ;
        JNI_SI_QUERY_REQUEST_FILTER_IMPL_REF jni_request_filter    = NULLVAL  ;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        USHORT                            list_size             = 0     ;
        USHORT                            svc_list_size         = 0     ;
        USHORT                            loop_one              = 0     ;
        USHORT                            loop_two              = 0     ;
        USHORT                            array_index           = 0     ;

        jint tempWindowStartIndex = 0;
        jint tempwindowEndIndex = 0;
        JNI_EPG_SERVICE_LIST_IMPL_OBJREF jni_epg_service_list_impl = NULLVAL;
#endif
        jni_request_filter = (JNI_SI_QUERY_REQUEST_FILTER_IMPL_REF)NAT_GET_OBJREF(env, jObjrequestFilterImpl);
        if( ( jni_request_filter != NULLVAL ) && ( si_qury_request_filter != NULL ))
        {
            si_qury_request_filter->type = (USHORT)NAT_GET_INT(env, jni_request_filter, filterType);

            switch(si_qury_request_filter->type)
            {
                case SI_QUERY_TYPE_OFFER:
                    {
                        si_qury_request_filter->offer_request_filter->offer_id = (USHORT)NAT_GET_INT(env, jni_request_filter, offerId);
                        si_qury_request_filter->offer_request_filter->request_filter_type = si_qury_request_filter->type;

                        status = OK;
                    }
                break;
                case SI_QUERY_TYPE_EVENT_LIST:
                case SI_QUERY_TYPE_GRID:
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                    {
                        si_qury_request_filter->grid_request_filter->request_filter_type = si_qury_request_filter->type;
                        si_qury_request_filter->grid_request_filter->event_list_flag = (UBYTE)NAT_GET_INT(env, jni_request_filter, eventListFlag);
                        si_qury_request_filter->grid_request_filter->scroll_direction = (UBYTE)NAT_GET_INT(env, jni_request_filter, scrollDirection);

                        status = DeSerialiseDVBEventFilterImplObj(env, NAT_GET_OBJECT(env, jni_request_filter, evtFilter, "Lcom/nds/epg/si/event/EventFilter;"), &(si_qury_request_filter->grid_request_filter->evt_filter));
                        if(status == OK)
                        {
                             jni_epg_service_list_impl = (JNI_EPG_SERVICE_LIST_IMPL_OBJREF)NAT_GET_OBJREF(env,NAT_GET_OBJECT(env, jni_request_filter, svcList, "Lcom/nds/epg/servicequery/EPGServiceList;"));

                             if(jni_epg_service_list_impl != NULLVAL)
                             {
                                list_size = (USHORT)NAT_GET_INT(env, jni_epg_service_list_impl, listSize);

                                tempwindowEndIndex = NAT_GET_INT(env, jni_request_filter, windowEndIndex);
                                tempWindowStartIndex = NAT_GET_INT(env, jni_request_filter, windowStartIndex);
                                if ( tempwindowEndIndex <= list_size )
                                {
                                    svc_list_size = (USHORT) (tempwindowEndIndex - tempWindowStartIndex);
                                }
                                else
                                {
                                    /* Circular Implementation*/
                                     loop_one = list_size - (USHORT) tempWindowStartIndex;
                                     loop_two = (USHORT) tempwindowEndIndex - list_size;
                                     svc_list_size = loop_one + loop_two;
                                }

                               if (svc_list_size > list_size )
                                {
                                    /* Size of Epg service list is smaller than no of service EPG service list*/
                                    NAT_SET_INT(env, jni_request_filter, windowEndIndex, list_size);
                                    tempwindowEndIndex = NAT_GET_INT(env, jni_request_filter, windowEndIndex);
                                    svc_list_size = (USHORT) (tempwindowEndIndex - tempWindowStartIndex);
                                }

                                si_qury_request_filter->grid_request_filter->service_list_data.list_id= (UBYTE)NAT_GET_INT(env, jni_epg_service_list_impl, listID);

                                if(svc_list_size > 0)
                                {
                                    si_qury_request_filter->grid_request_filter->service_loc_list.loc_list_size = svc_list_size;
                                }

                                 si_qury_request_filter->grid_request_filter->service_loc_list.loc_list = (DVB_SERVICE_LOCATOR *)APIMalloc(svc_list_size * sizeof(DVB_SERVICE_LOCATOR));
                                if(NULL != si_qury_request_filter->grid_request_filter->service_loc_list.loc_list)
                                {
                                  if( tempwindowEndIndex <= list_size)
                                  {
                                       status = PopulateServiceListInGridFilter((USHORT)tempWindowStartIndex ,svc_list_size,
                                                            (UBYTE)NAT_GET_INT(env, jni_epg_service_list_impl, listID) ,&array_index,si_qury_request_filter  );
                                  } /* end of my if */
                                   else
                                  {
                                      /*circular implementation No of element is divided in two loops first loop will the data from starting
                                       index to last of Epg service list and second loop will start from O upto no of element in loop 2*/
                                        status = PopulateServiceListInGridFilter((USHORT)tempWindowStartIndex ,loop_one ,
                                                               (UBYTE)NAT_GET_INT(env, jni_epg_service_list_impl, listID),&array_index ,si_qury_request_filter );
                                      if( status == OK )
                                      {
                                         status = PopulateServiceListInGridFilter(0 ,loop_two,(UBYTE)NAT_GET_INT(env, jni_epg_service_list_impl, listID),
                                                                               &array_index,si_qury_request_filter );
                                      }
                                   }
                                }
                             }
                            else
                            {
                                status = ERROR;
                            }
                        }
                    }
#endif
                    break;
                case SI_QUERY_TYPE_EVENT:
                    {
                        /* TODO :  */
                    }
                    break;
                default:
                    /* Not matching si request type */
                    status = ERROR;
                    break;
            }

        }

        return status;
    }

/* */
STATUS
    NATSI_DeSerialiseDVBServiceFilterImplObj(NatEnv *env, jobject jObjDVBServiceFilterImpl,
        DVB_SERVICE_FILTER *dvb_service_filter)
    {
        STATUS                          status              = ERROR ;
        jobject                         jObjServiceCategory = 0     ;
        JNI_DVB_SERVICE_CATEGORY_IMPL_REF jni_dvb_srv_cat    = NULLVAL;
        JNI_DVB_SERVICE_FILTER_IMPL_REF jni_dvb_srv_filter = NULLVAL;
        jint*  jSrvGenreList       = NULL;
        UBYTE   genre_count = 0;

        jni_dvb_srv_filter = (JNI_DVB_SERVICE_FILTER_IMPL_REF)NAT_GET_OBJREF(env, jObjDVBServiceFilterImpl);
        if (jni_dvb_srv_filter != NULLVAL)
        {
            dvb_service_filter->serv_type_mask =
               NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_dvb_srv_filter, windowDvbServiceTypeMask));

            dvb_service_filter->start_chan_num =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowStartChannelNumber);
            dvb_service_filter->end_chan_num =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowEndChannelNumber);
            dvb_service_filter->num_required_serv =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowNumberOfService);
            dvb_service_filter->group_sort_id =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowServiceGroupSortId);
            dvb_service_filter->net_type_mask =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowNetworkTypeFilterMask);
            dvb_service_filter->fav_user_id_mask =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowFavouriteUserIDMask);
            dvb_service_filter->other_nw_source_mask =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowOtherNetworkServiceSourceMask);
            dvb_service_filter->filter_mask =
                NAT_GET_INT(env, jni_dvb_srv_filter, windowServiceFilterMaskId);

            jObjServiceCategory =
                NAT_GET_OBJECT(env, jni_dvb_srv_filter, windowServiceCategory, "Lcom/nds/core/epg/si/service/DVBServiceCategoryImpl;");
            jni_dvb_srv_cat = (JNI_DVB_SERVICE_CATEGORY_IMPL_REF)NAT_GET_OBJREF(env, jObjServiceCategory);
            if (jni_dvb_srv_cat != NULLVAL)
            {
                dvb_service_filter->service_genre_info.genre_list_size  = (UBYTE)NAT_GET_ARRAY_LEN(env, NAT_GET_OBJECT(env, jni_dvb_srv_cat, serviceGenreList, "[I"));
                jSrvGenreList = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_dvb_srv_cat, serviceGenreList, "[I"));
                dvb_service_filter->service_genre_info.exclude          = (UBYTE)NAT_GET_INT(env, jni_dvb_srv_cat, exclude);
                dvb_service_filter->service_genre_info.match_all         = (UBYTE)NAT_GET_INT(env, jni_dvb_srv_cat, matchAll);

                if(jSrvGenreList != NULL)
                {
                for (genre_count=0; genre_count < dvb_service_filter->service_genre_info.genre_list_size; genre_count++)
                {
                    dvb_service_filter->service_genre_info.genre_list[genre_count] = jSrvGenreList[genre_count];
                    }
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_dvb_srv_cat, serviceGenreList, "[I"), jSrvGenreList);
                }
            }
            status = OK;
        }
        return status;
    }

NATEXPORT jbyteArray NATCALL NATSI_natGetEPGInfoBits(NatEnv *env, jclass thisClass, jobject jEventLocator, jint jNumBytes)
{
        jbyteArray  jEPGInfoBits    = 0;
        STATUS      status          = ERROR;
        LOCATOR     locator         = {0};
        UBYTE       epg_info[MAX_NUM_EPG_INFO_BYTES] = {0};

	status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);

	if (status == OK)
	{
	    /*CQ 887104: If the project does't support 2 bytes change to 1 byte.*/
	    if (jNumBytes > MAX_NUM_EPG_INFO_BYTES)
	    {
	        jNumBytes = MAX_NUM_EPG_INFO_BYTES;
	    }
	    status = ENGAPIDvbEimGetEPGInfoBits(&locator, (UBYTE)jNumBytes, epg_info);

	    if (status == OK)
	    {
	        jEPGInfoBits = JavaByteArrayFromCDataArray(env, epg_info,jNumBytes);
	    }
	}

	return jEPGInfoBits;
}

NATEXPORT jint NATCALL NATSI_natGetDVBEventRecordReplayControlInfo(NatEnv  *env, jclass thisClass, jobject jObjEventLocator, jint jControlType)
{
    jint             jControlValue = JNI_ERROR;
    STATUS      status               = ERROR;
    LOCATOR    loc                 = {0}           ;
    UBYTE         rec_replay_info[NUM_XTV_REC_REPLAY_DESC_BYTES] = {0};
    RECORD_REPLAY_CONTROL_TYPE rr_control_type = jControlType;

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &loc);
    if(status == OK)
    {
        status = ENGAPIDvbEimGetEventRecordReplayInfo(&loc, rec_replay_info, NUM_XTV_REC_REPLAY_DESC_BYTES);
        if(status == OK)
        {
            switch(rr_control_type)
            {
            case RECORD_CONTROL:
                        /* This implementation has to be modified if the Record-Replay Info Descriptor format changes.
                            Get the mask value from Client.h, if required in future. */
                        jControlValue = (jint) (rec_replay_info[0] & RECORD_CONTROL_MASK);
                        break;
            case REPLAY_CONTROL:
                        jControlValue = (jint) ((rec_replay_info[0] & REPLAY_CONTROL_MASK) >> 2);
                        break;
            case NPVR_CONTROL:
                        jControlValue = (jint) ((rec_replay_info[0] & NPVR_CONTROL_MASK) >> 5);
                       break;
            case RESTART_CONTROL:
                       jControlValue = (jint) ((rec_replay_info[0] & RESTART_CONTROL_MASK) >> 6);
                       break;
            case START_PREVIOUS_CONTROL:
                        jControlValue = (jint) ((rec_replay_info[0] & RESTART_CONTROL_MASK) >> 6);
                        /* for 2 bytes, least one of RESTART_AVAILABILITY BIT must be set */
                        if (jControlValue && (rec_replay_info[1] & RESTART_AVAILABILITY_CONTROL_MASK))
                        {
                            jControlValue = (jint) ((rec_replay_info[1] & START_PREVIOUS_MASK) >> 2);
                        }
                        break;
            case START_OVER_CONTROL:
                        jControlValue = (jint) ((rec_replay_info[0] & RESTART_CONTROL_MASK) >> 6);

                        /* for 2 bytes, least one of RESTART_AVAILABILITY BIT must be set */
                        if (jControlValue && (rec_replay_info[1] & RESTART_AVAILABILITY_CONTROL_MASK))
                        {
                            jControlValue = (jint) ((rec_replay_info[1] & START_OVER_MASK) >> 1);
                        }
                        break;
            case START_NEXT_CONTROL:
                        jControlValue = (jint) ((rec_replay_info[0] & RESTART_CONTROL_MASK) >> 6);
                        /* for 2 bytes, least one of RESTART_AVAILABILITY BIT must be set */
                        if (jControlValue && (rec_replay_info[1] & RESTART_AVAILABILITY_CONTROL_MASK))
                        {
                            jControlValue = (jint) ((rec_replay_info[1] & START_NEXT_MASK) );
                        }
                        break;
            default: break;
            }
        }
    }

    return jControlValue;
}

NATEXPORT jbyteArray NATCALL NATSI_natGetPrivateEPGInfoBits(NatEnv *env, jclass thisClass, jobject jObjServiceLocator, jint jdescriptorTag, jint jnumBytes)
    {

		jbyteArray  jEPGInfoBits    = 0;
        STATUS      status          = ERROR;
        LOCATOR     locator         = {0};
        UBYTE       epg_info[MAX_NUM_EPG_SERVICE_INFO_BYTES] = {0};
        USHORT info_byte = 0;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &locator);

        if (status == OK)
        {
        	info_byte = (USHORT)jnumBytes;
            status = ENGAPIDvbSimGetPrivateEPGInfoBits(&locator, (int)jdescriptorTag, epg_info, &info_byte);

            if (status == OK)
            {
                jEPGInfoBits = JavaByteArrayFromCDataArray(env, epg_info,info_byte);
            }
            else
            {
                /* Record replay descriptor not available */
                jEPGInfoBits = 0;
            }
        }

        return jEPGInfoBits;
    }

NATEXPORT jshortArray NATCALL NATSI_natGetEPGPrivateInfo(NatEnv *env, jclass thisClass, jobject jObjServiceLocator, jint jdescriptorTag, jint jnumBytes)
    {
        jshortArray jEPGInfoBits    = 0;
        STATUS      status          = ERROR;
        LOCATOR     service_locator = {0};
        UBYTE       epg_info[MAX_NUM_EPG_SERVICE_INFO_BYTES] = {0};
        USHORT      info_byte = 0;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);

        if (status == OK)
        {
        	info_byte = (USHORT)jnumBytes;
            status = ENGAPIDvbSimGetPrivateEPGInfoBits(&service_locator, (int)jdescriptorTag, epg_info, &info_byte);

            if (status == OK)
            {
                jEPGInfoBits = JavaShortArrayFromCUByteArray(env, epg_info,info_byte);
            }
        }

        return jEPGInfoBits;
    }

NATEXPORT jint NATCALL NATSI_natSendSIQueryRequest(NatEnv *env, jclass thisClass, jobject request_filter_impl, jobject query_resp)
	{
		jint 						 	ret 						= (jint)JNI_ERROR	;
		STATUS							status						= ERROR 	;
		OFFER_SI_QUERY_REQUEST_FILTER	offer_qury_request_filter	= {0}		;
		GRID_SI_QUERY_REQUEST_FILTER	grid_request_filter 		= {{0}} 	;
		SI_QUERY_RESPONSE				query_response				= {0}		;
		SI_QUERY_REQUEST_FILTER 		si_request_filter			= {0}		;
        JNI_SI_QUERY_STATUS_REF jni_query_status           = NULLVAL;

		si_request_filter.grid_request_filter  = &grid_request_filter;
		si_request_filter.offer_request_filter = &offer_qury_request_filter;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        memset(&(grid_request_filter.service_list_data.service_index),0xFFFF,sizeof(USHORT)*EPGE_MAX_GRID_SERVICES);
#endif
		status = DeSerialiseSIQueryRequestFilterImplObj(env, request_filter_impl, &si_request_filter);
		if(status == OK)
		{
			switch(si_request_filter.type)
			{
			case SI_QUERY_TYPE_OFFER:
				status = ENGAPIDvbSimSendSIQueryRequest(si_request_filter.offer_request_filter,
						&query_response);
				break;
			case SI_QUERY_TYPE_EVENT_LIST:
			case SI_QUERY_TYPE_GRID:
				status = ENGAPIDvbEimSendGridSIQueryRequest(si_request_filter.grid_request_filter,
						&query_response);
				APIFree((void*)(si_request_filter.grid_request_filter->service_loc_list.loc_list));
				si_request_filter.grid_request_filter->service_loc_list.loc_list = NULL;
				break;
			default:
				status = ERROR;
				break;
			}

	        if(status == OK)
	        {
                jni_query_status = (JNI_SI_QUERY_STATUS_REF)NAT_GET_OBJREF(env, query_resp);

                if(jni_query_status != NULLVAL)
	    		{
	    			switch(query_response.resp_status)
    				{
					case OK:
    				/*case STATUS_SYNC:*//*Now core is not returing sync status any more*/
                        NAT_SET_INT(env, jni_query_status, status, (jint)RESPONSE_STATUS_OK);
						break;
					case STATUS_ASYNCHRONOUS:
                        NAT_SET_INT(env, jni_query_status, status, (jint)RESPONSE_STATUS_ASYNC);
						break;
					default:
                        NAT_SET_INT(env, jni_query_status, status, (jint)RESPONSE_STATUS_ERROR);
						break;
    				}
                    NAT_SET_INT(env, jni_query_status, queryHandle, (jint)query_response.resp_tag);

					ret = (jint)JNI_OK;
	    		}
	        }
		}

		return ret;
	}

NATEXPORT jshort NATCALL NATSI_natGetStreamContent(NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
{
	jshort jStreamContent = JNI_ERROR;
	STATUS status = ERROR;
	LOCATOR service_locator = {0};
	UBYTE stream_content;
	status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);
	if (status == OK)
	{
		status = ENGAPIDvbSimGetStreamCompType(&service_locator, &stream_content, NULL);
		if (status == OK)
		{
			jStreamContent = stream_content;
		}
	}
	return jStreamContent;
}

NATEXPORT jshort NATCALL NATSI_natGetComponentType(NatEnv *env, jclass thisClass, jobject jObjServiceLocator)
{
	jshort jComponentType = JNI_ERROR;
	STATUS status = ERROR;
	LOCATOR service_locator = {0};
	UBYTE component_type;
	status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);
	if (status == OK)
	{
		status = ENGAPIDvbSimGetStreamCompType(&service_locator, NULL, &component_type);
		if (status == OK)
		{
			jComponentType = component_type;
		}
	}
	return jComponentType;
}

NATEXPORT jintArray NATCALL NATSI_natCreateGridSIDataListCache(NatEnv *env, jobject thisObj, jint jQueryHandle)
	{
		jintArray			ret 				= 0							;
		STATUS	  			status 				= ERROR						;
		USHORT				retrive_services	= EPGE_MAX_GRID_SERVICES	;

		USHORT				max_grid_row[EPGE_MAX_GRID_SERVICES]   = {0}	;
		DVB_EVENT_LIST		dvb_event_list[EPGE_MAX_GRID_SERVICES] = {{{{{0}}}}};

		status = ENGAPIDvbEimCreateGridSiDataListCache((ULONG)jQueryHandle, &(dvb_event_list[0]), &retrive_services);

		if(status == OK)
		{
			USHORT grd_idx = 0;
			for(grd_idx=0; grd_idx<retrive_services; grd_idx++)
			{
				max_grid_row[grd_idx] = dvb_event_list[grd_idx].evt_ref_list_size;
			}

			ret = JavaIntArrayFromCShortArray(env, &(max_grid_row[0]), retrive_services);
		}

		return ret;
	}

NATEXPORT jint NATCALL NATSI_natFillGridSIDataListCache(NatEnv *env, jobject thisObj, jint jQueryHandle, jobjectArray jGriddataList)
	{
		jint 				ret 				= (jint)JNI_ERROR				;
		STATUS	  			status 				= ERROR							;
		USHORT				retrive_services	= EPGE_MAX_GRID_SERVICES		;

		DVB_EVENT_LIST		dvb_event_list[EPGE_MAX_GRID_SERVICES] = {{{{{0}}}}}	; /* cache type is initialised to LOCATOR_CACHE_TYPE_DVB_SI (0) here */

		status = ENGAPIDvbEimCreateGridSiDataListCache((ULONG)jQueryHandle, &(dvb_event_list[0]), &retrive_services);

		if(status == OK)
		{
			status	= PopulateJavaGridObjArray(env, jGriddataList,jQueryHandle, 0, retrive_services, &(dvb_event_list[0]));
		}

		if(status == OK)
		{
			ret = (jint)JNI_OK;
		}

		return ret;
	}

NATEXPORT jint NATCALL NATSI_natDestroyGridSIDataListCache(NatEnv *env, jobject thisObj, jint jQueryHandle)
	{
		ENGAPIDvbEimDestroyGridSiDataListCache((ULONG)jQueryHandle);

		return (jint)JNI_OK;
	}

NATEXPORT jint NATCALL NATSI_natCancelSIQuery(NatEnv *env, jclass thisClass, jint jQueryType, jint jQueryHandle)
	{
		jint   ret 				= JNI_ERROR	;
		STATUS status 			= ERROR		;

		switch(jQueryType)
		{
			case SI_QUERY_TYPE_OFFER:
				status = ENGAPIDvbSimCancelSiQuery((SI_QUERY_TYPE)jQueryType, (ULONG)jQueryHandle);
				break;
			case SI_QUERY_TYPE_EVENT_LIST:
			case SI_QUERY_TYPE_EVENT:
			case SI_QUERY_TYPE_GRID:
				status = ENGAPIDvbEimCancelGridSiQuery((SI_QUERY_TYPE)jQueryType, (ULONG)jQueryHandle);
				break;
		}

		if(status == OK)
		{
			ret = JNI_OK;
		}

		return ret;
	}

#ifdef FEATURE_EVENT_REPEAT_INFO
/* Event repeat info List creation*/
NATEXPORT jint NATCALL NATSI_natCreateDVBEventRepeatInfoListCache(NatEnv *env, jclass thisClass, jobject jObjEventLocator)
{
        jint				    jRet							= JNI_ERROR 	;
	STATUS 							status				 = ERROR;
        DVB_EVENT_REPEAT_INFO_LIST	dvb_event_repeat_info_list	= {0}			;

        status = CreateDVBEventRepeatInfoListCache(env, jObjEventLocator,
                                             &dvb_event_repeat_info_list);
        if(status == OK)
        {
        	jRet = dvb_event_repeat_info_list.evt_repeat_info_list_size;
        }
        return jRet;
    }


NATEXPORT jint NATCALL NATSI_natGetDVBEventRepeatInfoList(NatEnv *env, jclass thisClass, jobject jObjEventLocator,
                                   jobjectArray jObjArrayDVBEventRepeatInfoList,
                                   jint jStartIdx, jint jNumEventRepeatInfo)
    {
        USHORT		          		idx				    = 0 	;
        STATUS 		      			status 			    	= ERROR ;
        EVENT_REPEAT_INFO           evt_repeat_info          = {0}   ;
		DVB_EVENT_REPEAT_INFO_LIST	dvb_event_repeat_info_list	= {0}	;

		jobject repeatinfolist_element = 0;

        status = CreateDVBEventRepeatInfoListCache(env, jObjEventLocator,
                                             &dvb_event_repeat_info_list);

        if((status == OK)&&(jObjEventLocator != 0))
        {
            for(idx = 0; idx < jNumEventRepeatInfo; idx++)
            {
                repeatinfolist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayDVBEventRepeatInfoList, idx);
                if(repeatinfolist_element != 0)
                {
                    evt_repeat_info = dvb_event_repeat_info_list.evt_repeat_info_list[idx];

                    status      = SerialiseEventRepeatInfo(env, repeatinfolist_element, &evt_repeat_info);
                    if(status != XSTATUS_OK)
                    {
                        break;
                    }
                }
                else
                {
                    break;
                }
            }
        }

        return status;
}
#endif/*FEATURE_EVENT_REPEAT_INFO*/

NATEXPORT jint NATCALL NATSI_natPopulateDVBEventName(NatEnv *env, jclass thisClass, jobject jObjEventLocator,jobject jObjDvbString)
	{
		jstring		jRet			= JNI_ERROR;
		STATUS		status		= ERROR;
		LOCATOR	locator		= {0};
		USHORT		size			= EPGE_NV_MAX_EVENT_NAME_SIZE + 1;
		DVB_STRING	evt_name	= {{0}};

		status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &locator);
		if(status == OK)
		{
			status = ENGAPIDvbEimGetEventName(&locator, evt_name.dvb_string, &size);
			if(status == OK)
			{
				evt_name.dvb_charset		= determineUnicodePageEx((evt_name.dvb_string));
				evt_name.dvb_string[size-1]	= '\0';
				NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString, &evt_name);
				jRet = JNI_OK;
			}
		}
		return jRet;
	}
NATEXPORT jboolean NATCALL NATSI_natHandleUpdateStatus(NatEnv * env,jclass thisClass,jboolean jMode,jint jType )
{
    jboolean jUpdateStatus = JNI_FALSE;
    BOOLEAN update_status = FALSE;

    if (jMode == JNI_TRUE)
    {
        ENGAPIDvbSimGetUpdateStatus( (UBYTE) jType, &update_status);
        if (TRUE == update_status)
        {
            jUpdateStatus = JNI_TRUE;
        }
    }
    else
    {
        ENGAPIDvbSimResetUpdateStatus( (UBYTE) jType);
    }

    return jUpdateStatus;
}

NATEXPORT jint NATCALL NATSI_natGetFirstBroadcasterNetworkService(NatEnv * env,
							jclass thisClass, jobject jDVBServiceLocator, jint jServiceType)
	{
		jint    ret = JNI_ERROR;
		STATUS  status = ERROR;
		LOCATOR serv_loc = {0};

		status = ENGAPIDvbSimGetFirstBroadcasterNetworkService(&serv_loc, (SERVICE_TYPE) jServiceType);
		if (status == OK)
		{
			status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jDVBServiceLocator, &serv_loc);
		}
		if (status == OK)
		{
			ret = JNI_OK;
		}

		return ret;
	}

NATEXPORT jint NATCALL NATSI_natGetBroadcasterNetworkService(NatEnv * env,
							jclass thisClass, jobject jDVBServiceLocator, jint jServiceType, jint jTableId, jint jIndex)
	{
		jint    jRet        = JNI_ERROR;
		STATUS  status      = ERROR;
		LOCATOR serv_loc    = {0};

        status = ENGAPIDvbSimGetBroadcasterNetworkService(&serv_loc,(SERVICE_TYPE)jServiceType,jTableId,jIndex);
        if (status == OK)
		{
		    status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jDVBServiceLocator, &serv_loc);
		}
		if (status == OK)
		{
			jRet = JNI_OK;
		}
		return jRet;
	}

NATEXPORT jint NATCALL NATSI_natPopulateDVBEventDescription(NatEnv *env, jclass thisClass, jobject jObjEventLocator,jobject jObjDvbString)
	{
		jstring		jRet		= JNI_ERROR;
		STATUS		status	= ERROR;
		LOCATOR	locator	= {0};
		USHORT		size		= SYNOPSIS_MAX_SIZE;
		DVB_STRING	descr	= {{0}};

	        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &locator);
	        if(status == OK)
	        {
	            status = ENGAPIDvbEimGetEventDescription(&locator, descr.dvb_string, &size);
	            if(status == OK)
	            {
					descr.dvb_string[size-1]	= '\0';
					descr.dvb_charset			= determineUnicodePageEx(descr.dvb_string);
					NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString,&descr);
					jRet = JNI_OK;
	            }
	        }
		return jRet;
	}
NATEXPORT void NATCALL NATSI_natSetDVBEventNativeFinalizer(NatEnv *env, jobject jObjThisEvent, jint eventHandle)
{
#ifndef FEATURE_STANDARD_JNI
	uChaiSetFinalizeCallback (env, jObjThisEvent, DVBEventFinalizer);
#endif
	ENGAPIDvbEimUpdateDVBEventHandleCount (eventHandle);
}

NATEXPORT void NATCALL NATSI_natDVBEventFinalizer(NatEnv *env, jobject jObjThisEvent)
{
	DVBEventFinalizer(env,jObjThisEvent);
}

NATEXPORT void NATCALL NATSI_natSetDVBEventLocatorNativeFinalizer(NatEnv *env, jobject jObjThisEvent, jint eventHandle)
{
#ifndef FEATURE_STANDARD_JNI
	uChaiSetFinalizeCallback (env, jObjThisEvent, DVBEventLocatorFinalizer);
#endif
	ENGAPIDvbEimUpdateDVBEventHandleCount (eventHandle);
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
NATEXPORT jint NATCALL NATSI_natAddServiceToFavourite(NatEnv *env, jclass thisClass, jobject jLocatorImpl, jint jUserIDMask)
	{
		STATUS		status		= ERROR;
		LOCATOR		loc        	= {0};

		if(jLocatorImpl != 0)
		{
			status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jLocatorImpl, &loc);
			if(status == OK)
			{
				status = ENGAPIFavouritesAddServiceToFavourite(&loc, (ULONG)jUserIDMask);
			}
		}

		return (status == OK)? JNI_OK : JNI_ERROR;;
	}

NATEXPORT jint NATCALL NATSI_natIsStoredOtherNetworkService(NatEnv *env, jclass thisClass, jobject jLocatorImpl)
	{
		STATUS		status		= ERROR;
		LOCATOR		loc        	= {0};
		BOOLEAN		is_stored	= FALSE;
		USHORT		slot		= 0;

		if(jLocatorImpl != 0)
		{
			status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jLocatorImpl, &loc);
			if(status == OK)
			{
				is_stored = ENGAPIOnSimIsOtherNetworkServiceStored(&loc, 0, &slot);
			}
		}

		return (is_stored == TRUE)? JNI_OK : JNI_ERROR;
	}
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_EIT_CACHE_IN_FLASH
NATEXPORT void NATCALL NATSI_natSetEITStorageStatusListenerHandlerCallback(NatEnv *env, jclass thisClass, jobject jEITStorageStatusListenerHandler)
	{
        jint firstMethodIndx = 0;
		if (jEITStorageStatusListenerHandler == 0)
        {
        	if(EITStorageStatusCallbackObj != 0)
       		{
                NAT_CLEAR_PERSIST_OBJECT(env, EITStorageStatusCallbackObj);
       		}
            EITStorageStatusCallbackMeth = NULLVAL;
            EITStorageStatusCallbackObj  = 0;
            ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler(NULL);
        }
        else
        {
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jEITStorageStatusListenerHandler);
			if(clsp != NULLVAL)
			{
	            EITStorageStatusCallbackObj  = jEITStorageStatusListenerHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            EITStorageStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyEITStorageStatus", "(I)V");
	            EITStorageStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, EITStorageStatusCallbackObj);
	            gEnv = env;
	            ENGAPIEITSchScanStoreRegisterEITStorageStatusHandler(NotifyJava_SIManagerEITStorageStatus);
			}
			else
			{
				EPGE_DBG(("NATSI_natSetEITStorageStatusListenerHandlerCallback: Failed to set the call back"));
			}
        }
	}

NATEXPORT void NATCALL NATSI_natInitiateEITStorage(NatEnv *env, jclass thisClass)
	{
		STATUS status = ERROR;
		status = ENGAPIEITSchScanStoreStoreInFlash();
	}
#endif /*FEATURE_EIT_CACHE_IN_FLASH*/

NATEXPORT void NATCALL NATSI_natSetEITscScanStatusListenerHandlerCallback(NatEnv *env,
    jclass thisClass, jobject jEITscScanStatusListenerHandler)
{
    jint firstMethodIndx = 0;
    if (jEITscScanStatusListenerHandler == 0)
    {
        if (EITscScanStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, EITscScanStatusCallbackObj);
        }
        EITscScanStatusCallbackMeth = NULLVAL;
        EITscScanStatusCallbackObj  = 0;
        ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jEITscScanStatusListenerHandler);
		if(clsp != NULLVAL)
		{
	        EITscScanStatusCallbackObj  = jEITscScanStatusListenerHandler;
#ifndef FEATURE_STANDARD_JNI
	        firstMethodIndx = clsp->first_method_index;
#endif
	        EITscScanStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyEITscScanStatus", "(II)V");
	        EITscScanStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, EITscScanStatusCallbackObj);
	        gEnv = env;
	        ENGAPIEITSchScanStoreRegisterEITscScanStatusHandler( NotifyJava_SIManagerEITscScanStatus );
		}
		else
		{
			EPGE_DBG(("NATSI_natSetEITscScanStatusListenerHandlerCallback: Failed to set the call back"));
		}
    }
}

NATEXPORT jint NATCALL NATSI_natEITscScanStart(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;

    status = ENGAPIEITSchScanStoreStartScan();

    return (status == OK)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATSI_natEITscScanStop(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;

    status = ENGAPIEITSchScanStoreStopScan();

    return (status == OK)? JNI_OK : JNI_ERROR;
}

#ifdef FEATURE_CHANNEL_SEGMENTATION
/*Call back method definition for the service tune back status listener*/
NATEXPORT void NATCALL NATSI_natSetServiceTunebackStatusListenerHandlerCallback(NatEnv *env,
                                    jclass thisClass, jobject jserviceTunebackStatusListenerHandler)
{
    jint firstMethodIndx = 0;

    if (jserviceTunebackStatusListenerHandler == 0)
    {
        if (ServiceTunebackStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, ServiceTunebackStatusCallbackObj);
        }
        ServiceTunebackStatusCallbackMeth = NULLVAL;
        ServiceTunebackStatusCallbackObj  = 0;
        ENGAPICSRegisterTunebackStatusListener(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jserviceTunebackStatusListenerHandler);
        if(clsp != NULLVAL)
        {
            ServiceTunebackStatusCallbackObj  = jserviceTunebackStatusListenerHandler;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif
            ServiceTunebackStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyServiceTunebackStatus", "(IIII)V");
            ServiceTunebackStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, ServiceTunebackStatusCallbackObj);
            gEnv = env;
            ENGAPICSRegisterTunebackStatusListener(NotifyJava_SIManagerServiceTunebackStatus);
        }
        else
        {
            EPGE_DBG(("NATSI_natSetServiceTunebackStatusListenerHandlerCallback: Failed to set the call back"));
        }
    }
}

NATEXPORT void NATCALL NATSI_natSetSwitchedServiceData(NatEnv *env, jclass thisClass,
            jobject jObjSwitchedServInfoObject)
{
    SWITCHED_SERVICE_INFO switched_serv_info = {0};

    if (OK == DeSerialiseSwitchedServiceInfoObj(env, jObjSwitchedServInfoObject, &switched_serv_info))
    {
        ENGAPICSSetSwitchedServiceData(&switched_serv_info);
    }
}

NATEXPORT jint NATCALL NATSI_natGetPromoTextInfo(NatEnv *env, jclass thisClass,
            jobject jObjPromoTextInfoImpl)
{
    STATUS status = ERROR;
    CAMPAIGN_PROMOTEXT_INFO promotext_info = {0};
    UBYTE lang[LANG_CODE_STR_LEN + 1] = {0};
    UBYTE *promo_text_buf = NULL;
    jstring jPromoText = 0;
    jstring jLangCode = 0;
    JNI_PROMO_TEXT_INFO_REF jni_promo_text_info = NULLVAL;

    if ((NULL == env) || (jObjPromoTextInfoImpl == NULLVAL))
    {
        return JNI_ERROR;
    }

    status = ENGAPICSGetCampaignPromoTextInfo(&promotext_info);
    if ((OK != status) || (NULL == promotext_info.text) ||
        (0 == promotext_info.length) ||
        (promotext_info.length >= MAX_MALLOC_SIZE))
    {
        return JNI_ERROR;
    }

    jni_promo_text_info = (JNI_PROMO_TEXT_INFO_REF) NAT_GET_OBJREF(
            env, jObjPromoTextInfoImpl);
    if (jni_promo_text_info == NULLVAL)
    {
        return JNI_ERROR;
    }

    /* The cache-backed UTF-8 text is length-delimited, so copy it into a
     * NUL-terminated buffer for the UTF-8 conversion helper. */
    promo_text_buf = (UBYTE*)APIMalloc((size_t)promotext_info.length + 1U);
    if (NULL == promo_text_buf)
    {
        return JNI_ERROR;
    }

    memcpy(promo_text_buf, promotext_info.text, (size_t)promotext_info.length);
    promo_text_buf[promotext_info.length] = '\0';
    jPromoText = allocateJavaStringFromUTF8ByteArray(env, promo_text_buf);
    APIFree((void*)promo_text_buf);

    if (0 == jPromoText)
    {
        return JNI_ERROR;
    }

    /* String allocation can move the object in MChai. */
    jni_promo_text_info = (JNI_PROMO_TEXT_INFO_REF) NAT_GET_OBJREF(
            env, jObjPromoTextInfoImpl);
    if (jni_promo_text_info == NULLVAL)
    {
        return JNI_ERROR;
    }

    NAT_SET_OBJECT(env, jni_promo_text_info, promoText, NAT_SIG_JSTRING, jPromoText);

    if (0 != promotext_info.lang_code.lang[0])
    {
        memcpy(lang, promotext_info.lang_code.lang, LANG_CODE_STR_LEN);
        jLangCode = allocateJavaStringFromUTF8ByteArray(env, lang);
        if (0 == jLangCode)
        {
            return JNI_ERROR;
        }

        jni_promo_text_info = (JNI_PROMO_TEXT_INFO_REF) NAT_GET_OBJREF(
                env, jObjPromoTextInfoImpl);
        if (jni_promo_text_info == NULLVAL)
        {
            return JNI_ERROR;
        }

        NAT_SET_OBJECT(env, jni_promo_text_info, langCode, NAT_SIG_JSTRING, jLangCode);
    }

    NAT_SET_BOOLEAN(env, jni_promo_text_info, isPaymentDueDateEnabled,
            promotext_info.showDueDate);
    NAT_SET_BOOLEAN(env, jni_promo_text_info, isBalanceEnabled,
            promotext_info.showBalance);

    return JNI_OK;
}

#endif /*FEATURE_CHANNEL_SEGMENTATION*/

NATEXPORT jint NATCALL NATSI_natGetMaxServiceGenreListSize(NatEnv *env, jclass thisClass)
{
    return ENGAPIDvbSimGetMaxServiceGenreListSize();
}

NATEXPORT jint NATCALL NATSI_natIsBroadcasterNetworkService(NatEnv *env,
    jclass thisClass, jint jNetworkId)
{
    BOOLEAN is_brodcaster_nw_srv	= FALSE;

    is_brodcaster_nw_srv = ENGAPIDvbSimIsBroadcasterNetworkService((USHORT)jNetworkId);

    return (is_brodcaster_nw_srv == TRUE)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATSI_natSend(_in_ NatEnv *env, _in_ jobject jSIMetadataObj)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    ULONG req_handle = 0;

    JNI_SI_METADATA_REQUEST_REF jni_si_metadata_req = NULLVAL;
    EVENT_METADATA_REQUEST_INFO metadata_event_req_info = {{0}};

    if ((env != NULL) && (jSIMetadataObj != 0))
    {
        status = DeSerialiseSiMetadtaReqObj(env,jSIMetadataObj,&metadata_event_req_info);
        if (status == OK)
        {
            status = ENAPIDvbEimSendMetaDataRequest(&metadata_event_req_info,&req_handle);
            if (status == OK)
            {
               jni_si_metadata_req = (JNI_SI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env,
                jSIMetadataObj);
               if (jni_si_metadata_req != NULLVAL)
                {
                    NAT_SET_LONG_FROM_CINT(env, jni_si_metadata_req, reqHandle, req_handle);
                    status = AddToSiMetadataRequestList(env,jSIMetadataObj);
                }
            }
        }
    }
     jRet = (status == ERROR)? JNI_ERROR :(jint)status;
    return jRet;
}

NATEXPORT jint NATCALL NATSI_natCancel(_in_ NatEnv *env ,
    _in_ jobject jSIMetadataObj)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    JNI_SI_METADATA_REQUEST_REF jni_si_metadata_req = NULLVAL;

    if ((env != NULL) && (jSIMetadataObj != 0))
    {
        jni_si_metadata_req = (JNI_SI_METADATA_REQUEST_REF) NAT_GET_OBJREF(env,
            jSIMetadataObj);
        if (jni_si_metadata_req != NULLVAL)
        {
            status = ENGAPIDvbEimCancelMetaDataRequest((ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env,
                                                    jni_si_metadata_req, reqHandle)));
            RemoveSiMetaDataRequestFromList(
                (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_si_metadata_req, reqHandle)));
        }
    }
    jRet = (status == OK)? JNI_OK : JNI_ERROR;
    return jRet;
}

NATEXPORT jbyteArray NATCALL NATSI_natGetExtendedSynopsis(_in_ NatEnv *env,
    _in_ jclass thisClass,_in_out_ jobject jSIMetadataObj, _in_ jlong jHandle ,
    _in_ jobject jCharset)
{
    UBYTE charset = 0;
    NAT_INT_OBJREF jni_charset = NULLVAL;
    jbyteArray jExtendedSynopsis = 0;
    EVENT_STRING_PROPERTY *str_property = NULL;
    EVENT_PROPERTY_SERVICE *si_metadata_service = NULL;
    JNI_SI_METEDATA_REF jni_si_metadata = NULLVAL;
    SI_METADATA_REQUEST_LIST_ENTRY *request_entry = NULL;

    if ((env != NULL) && (jSIMetadataObj != 0) && (jCharset != 0))
    {
        request_entry = GetMetadataRequestHandlerEntry(
        NAT_GET_LONG_LO(jHandle), &f_metadata_req_list_head);
        if (request_entry != NULL)
        {
            si_metadata_service = request_entry->si_metadata_service_payload;
            if (si_metadata_service->event_list->event_property_list->type == EVENT_PROPERTY_LONG_SYNOPSIS)
            {
                str_property = \
                (EVENT_STRING_PROPERTY *)(si_metadata_service->event_list->event_property_list->property_val.void_ptr);

                if (str_property != NULL)
                {
                    jExtendedSynopsis = JavaByteArrayFromCDataArray(env,
                                            str_property->data,str_property->length);
                    jni_charset = (NAT_INT_OBJREF)NAT_GET_OBJREF(env,jCharset);
                    if (jni_charset != NULLVAL)
                    {
                        charset = determineUnicodePageEx(str_property->data);
                        NAT_SET_INT(env, jni_charset, value, charset);
                    }
                }
                jni_si_metadata = (JNI_SI_METEDATA_REF)NAT_GET_OBJREF(env, jSIMetadataObj);
                if (jni_si_metadata != NULLVAL)
                {
                    NAT_SET_INT(env, jni_si_metadata, property,
                        (jint)si_metadata_service->event_list->event_property_list->type);
                }
            }
        }
    }
    return jExtendedSynopsis;
}

NATEXPORT jint NATCALL NATSI_natGetEventCatchUpProperty(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jobject jEvtLocator)
{
    LOCATOR loc = {0};
    EVENT_PROPERTY event_property = {CATCH_UP_AVAILABILITY,{0}};
    UBYTE num_property = 1; /* Catch up property*/
    BOOLEAN is_catchup = FALSE;
#ifdef ENABLE_EMD_SUPPORT
    STATUS status = ERROR;
    UBYTE epg_info = 0;
#endif

    if ((env != NULLVAL) && (jEvtLocator != 0))
    {
        if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEvtLocator, &loc))
        {
/* Temporarily getting catch up support from Record Replay descriptor (DB) */
#ifndef ENABLE_EMD_SUPPORT
            if(OK == ENGAPIDvbEimGetEventProperties(&loc, &event_property, &num_property))
            {
                if (CATCH_UP_AVAILABILITY == event_property.type)
                {
                    is_catchup = event_property.property_val.bool_val;
                }
            }
#else
            status = ENGAPIDvbEimGetRecordReplayInfo(&loc, &epg_info);
            EPGE_DBG(("NATSI_natGetRestartServiceInfo: ENGAPIDvbSimGetPrivateEPGInfoBits"
                ": status[%d] epg_info[%d]", status, epg_info));
            if (status == OK)
            {
                is_catchup = ((epg_info & CATCHUP_AVAILABLE_MASK)
                    == CATCHUP_AVAILABLE_MASK) ? TRUE: FALSE;
                EPGE_DBG(("NATSI_natGetRestartServiceInfo: is_catchup[%d]\n", is_catchup));
            }
#endif /*ENABLE_EMD_SUPPORT*/
        }
    }
    return (is_catchup == TRUE) ? JNI_TRUE : JNI_FALSE;
}

NATEXPORT jboolean NATCALL NATSI_natIsCatchupAvailable(_in_ NatEnv* env,
    _in_ jclass thisClass, jobject jObjServiceLocator)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
	jboolean isCatcupAvailable = NAT_FALSE;
    UBYTE epg_info = 0;

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
        jObjServiceLocator, &locator);
	if (status == OK)
    {
        status = ENGAPIDvbSimGetRecordReplayInfo(&locator, &epg_info);
        EPGE_DBG(("natIsCatchupAvailable: ENGAPIDvbSimGetRecordReplayInfo: "
                    "status[%d] epg_info[%d]", status, epg_info));
        if ((status == OK) &&
            ((epg_info & CATCHUP_AVAILABLE_MASK) == CATCHUP_AVAILABLE_MASK))
        {
            isCatcupAvailable = NAT_TRUE;
        }
    }
    return isCatcupAvailable;
}

NATEXPORT jint NATCALL NATSI_natGetServiceCAStatus(_in_ NatEnv* env,
    _in_ jclass thisClass, jobject jObjServiceLocator)
{

    SERVICE_SUBSCRIPTION_STATUS srv_status = SERVICE_SUBSCRIPTION_STATUS_UNKNOWN;

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
    STATUS status = ERROR;
    LOCATOR srv_locator = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
        jObjServiceLocator, &srv_locator);
    if (status == OK)
    {
        status=ENGAPICaServiceMappingGetServiceCAStatus(&srv_locator,&srv_status);
        EPGE_DBG(("NATSI_GetServiceCAStatus:ENGAPICaServiceMappingGetServiceCAStatus"
                    "status[%d]\n", status));
     }
#endif
    return srv_status;
}

#ifdef FEATURE_CHANNEL_SEGMENTATION
NATEXPORT jint NATCALL NATSI_natGetSwitchedServiceInfo(_in_ NatEnv *env,
                               _in_ jclass thisClass, _in_ jobject jObjServiceLocator,
                               _out_ jobject jSwitchedServiceInfoObject)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    SWITCHED_SERVICE_INFO switchedServiceInfo;
    LOCATOR locator = {0};

    if (jSwitchedServiceInfoObject)
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                    jObjServiceLocator, &locator);
        if (status == OK)
        {
            /* Get Switched service info */
            status = ENGAPICSGetSwitchedServiceInfo(&locator, &switchedServiceInfo);
            EPGE_DBG(("NATSI_natGetSwitchedServiceInfo:ENGAPICSGetSwitchedServiceInfo"
            "status[%d]\n", status));
            if (status == OK)
            {
                status = SerializeSwitchedServiceInfo( env, (const SWITCHED_SERVICE_INFO *) &switchedServiceInfo, jSwitchedServiceInfoObject);
            }
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;
    return jRet;
}
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

NATEXPORT jboolean NATCALL NATSI_natIsTimeshiftAvailable(_in_ NatEnv* env,
    _in_ jclass thisClass, jobject jObjServiceLocator)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
    jboolean isTimeshiftAvailable = NAT_FALSE;
    BOOLEAN timeshift_info = FALSE;

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                    jObjServiceLocator, &locator);
    if (status == OK)
    {
        status = ENGAPIDvbSimGetTimeshiftAvailableInfo(&locator, &timeshift_info);
        if ((status == OK) && (timeshift_info == TRUE))
        {
            isTimeshiftAvailable = NAT_TRUE;
        }
    }
    return isTimeshiftAvailable;
}

NATEXPORT jboolean NATCALL NATSI_natIsServiceListAvailable(_in_ NatEnv *env,
    _in_ jclass thisClass, _in_ jint jFrontEndType)
{
    return (ENGAPIDvbSimGetNumberOfServices(jFrontEndType) ? JNI_TRUE : JNI_FALSE);
}

NATEXPORT jint NATCALL NATSI_natGetAlternateServiceRef(_in_ NatEnv* env,
    _in_ jclass thisClass, jobject jObjServiceLocator, jint jDeliveryType, jobject jObjAlternateServLoc)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
    LOCATOR alternate_serv_loc = {0};

    if ((env != NULL) && (jObjServiceLocator != 0))
    {
        if (OK == NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                jObjServiceLocator, &locator))
        {
            status = ENGAPIDvbSimGetAlternateServRef(&locator, jDeliveryType, &alternate_serv_loc);
            if (status == OK)
            {
                status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjAlternateServLoc, &alternate_serv_loc);
            }
        }
    }
    return (status == OK)? JNI_OK : JNI_ERROR;
}

/********************************************************************/
/******         static functions                               ******/
/********************************************************************/

#ifdef FEATURE_EIT_CACHE_IN_FLASH
/* Java callback function for the EIT storage status */
static void
    NotifyJava_SIManagerEITStorageStatus(_in_ USHORT status)
    {

		jint    jSatus  =   JNI_ERROR;

		if (status == OK)
		{
			jSatus  =   JNI_OK;
		}

        if ( EITStorageStatusCallbackMeth != NULLVAL )
        {

            CALL_VOID_METHOD_NPARAMS(gEnv, EITStorageStatusCallbackMeth,
                                                             EITStorageStatusCallbackObj, 0, 1, jSatus);
        }
    }
#endif /*FEATURE_EIT_CACHE_IN_FLASH*/

/* Java callback function for the EITsc scan status */
static void NotifyJava_SIManagerEITscScanStatus(_in_ ENG_EITSC_SCAN_STATUS status,
    _in_ ENG_EITSC_SCAN_ERROR_CODE error)
{


    if (EITscScanStatusCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, EITscScanStatusCallbackMeth,
                                                         EITscScanStatusCallbackObj, 0,2,
                                                         (jint)status, (jint)error);
    }
}

/* Java callback function for the SI table aquition */
static void
    NotifyJava_SIManagerSITableStatusChanged(USHORT SITableId, LOCATOR *loc, USHORT numSchDays)
    {


        if ( SITableStatusMonitorCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, SITableStatusMonitorCallbackMeth,
                                                             SITableStatusMonitorCallbackObj, 0, 5, (jint)SITableId,
                                                             (jint)(loc->loc.srv_ref.original_network_id),
                                                             (jint)(loc->loc.srv_ref.transport_stream_id),
                                                             (jint)(loc->loc.srv_ref.service_id),
                                                             (jint)numSchDays);
        }
    }

/* Java callback function for unauthorize SI table aquition */
static void
    NotifyJava_SIManagerUnAuthorizeSITable (USHORT SITableId, LOCATOR *loc )
    {


        if ( UnAuthorizeSITableStatusCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, UnAuthorizeSITableStatusCallbackMeth,
                                                             UnAuthorizeSITableStatusCallbackObj, 0,4,
                                                             (jint)SITableId, (jint)(loc->loc.srv_ref.original_network_id),
                                                             (jint)(loc->loc.srv_ref.transport_stream_id),
                                                             (jint)(loc->loc.srv_ref.service_id));
        }
    }


/* Java callback function for the SI table aquition */
static void
    NotifyJava_SIManagerBroadcasterNetworkTune(void)
    {

        if ( BroadcasterNetworkTuneCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_0PARAM(gEnv, BroadcasterNetworkTuneCallbackMeth,
                                                             BroadcasterNetworkTuneCallbackObj);
        }
    }


    static void
    NotifyJava_SIManagerSIQuery(ULONG id, USHORT status)
    {

		switch(status)
		{
		case OK:
		case STATUS_SYNC:
            status = (USHORT)RESPONSE_STATUS_OK;
			break;
		default:
            /* ULive01913839 */
            ENGAPIDvbEimDestroyGridSiDataListCache(id);
            status = (USHORT)RESPONSE_STATUS_ERROR;
			break;
		}

		if ( SIQueryCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, SIQueryCallbackMeth, SIQueryCallbackObj,
                                                             0, 2, (jint)id, (jint)status);
        }
    }

#ifdef FEATURE_CHANNEL_SEGMENTATION
static void NotifyJava_SIManagerServiceTunebackStatus(LOCATOR *service_locator)
{
    /* make sure there are listeners */
    jobject jServiceLocator;

    if (ServiceTunebackStatusCallbackMeth != NULLVAL)
    {
        //TODO Checke how to notify locator
        //NATLOCATOR_SerialiseLocatorFromEngineLocator(gEnv, jServiceLocator, service_locator);
        /* Call the callback method of the object registered earlier */
        CALL_VOID_METHOD_NPARAMS(gEnv, ServiceTunebackStatusCallbackMeth,
                                     ServiceTunebackStatusCallbackObj, 0, 4,
                                    (jint)(service_locator->loc_type), 
                                    (jint)(service_locator->loc.srv_ref.service_id),
                                    (jint)(service_locator->loc.srv_ref.transport_stream_id),
                                    (jint)(service_locator->loc.srv_ref.original_network_id));
    }
}
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

static void NotifyJava_SIManagerServiceListUpdate(_in_ USHORT source,
    _in_ USHORT status,_in_ USHORT table_mask)
{

    if ( ServiceListUpdateCallbackMeth != NULLVAL )
    {
    	CALL_VOID_METHOD_NPARAMS(gEnv, ServiceListUpdateCallbackMeth, ServiceListUpdateCallbackObj, 0,3,(jint)source, (jint)status, (jint)table_mask);
    }
}

/* Java callback function for the SI table aquition */
/* */
static STATUS
    CreateServiceListCache(NatEnv *env, jobject jObjServiceFilter, DVB_SERVICE_LIST *srv_list)
    {
        STATUS              status          = ERROR     ;
        DVB_SERVICE_FILTER  srv_filter      = {0}       ;

        status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, jObjServiceFilter, &srv_filter);
        if(status == OK)
        {
            status = ENGAPIDvbSimGetServiceListCache(&srv_filter, srv_list);
        }

        return status;
    }

/* */
static STATUS
    PopulateJavaServiceLocatorObjArray(NatEnv *env, jobjectArray jObjArrayServiceList, jint jStartIdx,
        jint jNumService,  DVB_SERVICE_LIST *srv_list)
    {

        STATUS              status                  = ERROR         ;
        USHORT              svc_idx                 = 0             ;
        LOCATOR             loc                     = {0}           ;

#ifdef FEATURE_NVOD
        SERVICE_TYPE        svc_type                = 0             ;
#endif /* FEATURE_NVOD */
        jobject servicelist_element = 0;

        if(jObjArrayServiceList != 0)
        {

            for(svc_idx  = 0; svc_idx < jNumService; svc_idx++)
            {

                servicelist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayServiceList, svc_idx);

                if(servicelist_element != 0)
                {
                    loc.loc.srv_ref = srv_list->serv_ref_list[svc_idx].serv_ref;
                    loc.extra_info.cache_info.cache_index  = srv_list->serv_ref_list[svc_idx].index;
                    loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;

#ifdef FEATURE_NVOD
                    ENGAPIDvbSimGetServiceType(&loc, &svc_type);

                    if (svc_type == SRVC_TYPE_NVOD_REFERENCE)
                    {
                        loc.loc_type = LOCATOR_TYPE_DVB_REF_SERVICE;
                    }
                    else if(svc_type == SRVC_TYPE_NVOD_TIME_SHIFT)
                    {
                        loc.loc_type = LOCATOR_TYPE_DVB_TS_SERVICE;
                    }
                    else
#endif /* FEATURE_NVOD */
                     {
                         loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                     }
                     status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, servicelist_element, &loc);
                }
                else
                {
                    break;
                }
             }
        }
        return status;
    }


/* */
static STATUS
    DeSerialiseDVBEventFilterImplObj(NatEnv *env, jobject jObjDVBEventFilterImpl,
        DVB_EVENT_FILTER *dvb_event_filter)
    {
        STATUS              status = ERROR;
        JNI_DVB_EVENT_FILTER_IMPL_REF jni_dvb_event_filter_impl = NULLVAL;
        GENERIC_EVENT_CATEGORY evt_category = {0};

        jni_dvb_event_filter_impl = (JNI_DVB_EVENT_FILTER_IMPL_REF)NAT_GET_OBJREF(env, jObjDVBEventFilterImpl);
        if(jni_dvb_event_filter_impl != NULLVAL)
        {
            dvb_event_filter->start_time = NAT_GET_INT(env, jni_dvb_event_filter_impl, windowStartTime);
            dvb_event_filter->duration = NAT_GET_INT(env, jni_dvb_event_filter_impl, windowDuration);
            dvb_event_filter->num_required_events = NAT_GET_INT(env, jni_dvb_event_filter_impl, windowNumberOfEvents);
            dvb_event_filter->genre_type = 0; /* define the proper macro  for cateogry none */

            status = NATSI_DeSerialiseGenericEventCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_event_filter_impl, windowEventCategory, "Lcom/nds/epg/si/event/GenericEventCategory;"), &evt_category);
            if(status == OK)
            {
                dvb_event_filter->genre_mask = evt_category.EventCategoryMask;
                dvb_event_filter->genre_type = evt_category.EventCategory;
            }

            dvb_event_filter->filter_mask = NAT_GET_INT(env, jni_dvb_event_filter_impl, windowEventFilterMaskId);

            status = OK;
        }

        return status;
    }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS PopulateServiceListInGridFilter(USHORT start_index ,USHORT loop_size ,UBYTE list_id ,USHORT *array_index, SI_QUERY_REQUEST_FILTER *si_qury_request_filter)
{

    STATUS                            status                =  ERROR  ;
    USHORT							  inc					=  0	  ;
    USHORT							  dest_inc				=  0	  ;
    EPG_SERVICE_INFO	              service_info          = {{0}}     ;

    if ( array_index != NULL )
    {
        for (inc = start_index, dest_inc = *array_index; inc < ( start_index + loop_size ); inc++, dest_inc++)
        {
            status = ENGAPIServiceQueryGetServiceInfoAtIndex (list_id, inc, &service_info);
#ifdef FEATURE_HYBRID_SERVICE_LIST
            if (status== OK)
            {
                /*NOTE : Below method returns the service information based on SI prefernce
                i.e., client configuration. */
                status = ENGAPIServiceQueryGetSIPreferredServiceInfo(&service_info);
            }
#endif /* FEATURE_HYBRID_SERVICE_LIST */
            if(status == OK)
            {
                si_qury_request_filter->grid_request_filter->service_list_data.service_index[dest_inc]  = inc;
                si_qury_request_filter->grid_request_filter->service_loc_list.loc_list[dest_inc].index = dest_inc;
                memcpy(&(si_qury_request_filter->grid_request_filter->service_loc_list.loc_list[dest_inc].service_locator),
                       &(service_info.serv_locator),
                       sizeof(LOCATOR)
                      );
            }
            else
            {
                status = ERROR;
                break;
            }
        }
    }
    if ( status == OK )
    {
        *array_index = dest_inc;
    }
    return status;
}
/* */
#endif

static STATUS
    CreateEventListCache(NatEnv *env, jobject jObjLocator, jobject jObjEventFilter, DVB_EVENT_LIST *evt_list)
    {
        STATUS                      status              = ERROR         ;
        DVB_EVENT_FILTER            evt_filter          = {0}           ;
        LOCATOR                     loc                 = {0}           ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator, &loc);
        status |= DeSerialiseDVBEventFilterImplObj(env, jObjEventFilter, &evt_filter);
        if(status == OK)
        {
            status = ENGAPIDvbEimGetEventListCache(&loc, &evt_filter, evt_list);
        }

        return status;
    }

/* */
static STATUS
    PopulateJavaEventLocatorObjArray(NatEnv *env, jobject jObjServiceLocator, jobjectArray jObjArrayEventList, jint jStartIdx,
        jint jNumEvent,  DVB_EVENT_LIST *evt_list)
    {

    STATUS                      status              = ERROR         ;
        USHORT                      evt_idx             = 0             ;
    LOCATOR                     loc                 = {0}           ;
    LOCATOR                     evt_loc             = {0}           ;
#ifdef FEATURE_NVOD
    SERVICE_TYPE                svc_type            = 0             ;
    LOCATOR                     loc_2               = {0}           ;
#endif /* FEATURE_NVOD */

    jobject eventlist_element = 0;

    if(jObjArrayEventList != 0)
    {
        /*To fill cache type and cache index of the locator*/
        if(jObjServiceLocator != 0)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &loc);
        }

        for(evt_idx  = 0; evt_idx < jNumEvent; evt_idx++)
        {

            eventlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayEventList, evt_idx);

            if(eventlist_element != 0)
            {
                /*Extract only those values that are needed for serialization instead of updating
                the whole service locator*/
                evt_loc.loc.evt_ref = evt_list->evt_ref_list.dvb_evt_ref[evt_idx];
                evt_loc.extra_info.cache_info = loc.extra_info.cache_info;
                evt_loc.origin_type = loc.origin_type;

#ifdef FEATURE_NVOD
                loc_2.loc.srv_ref.original_network_id = loc.loc.evt_ref.original_network_id;
                loc_2.loc.srv_ref.transport_stream_id = loc.loc.evt_ref.transport_stream_id;
                loc_2.loc.srv_ref.service_id = loc.loc.evt_ref.service_id;
                loc_2.extra_info.cache_info.cache_type = loc.extra_info.cache_info.cache_type;
                loc_2.extra_info.cache_info.cache_index = loc.extra_info.cache_info.cache_index;

                ENGAPIDvbSimGetServiceType(&loc_2, &svc_type);

                if (svc_type == SRVC_TYPE_NVOD_REFERENCE)
                {
                    evt_loc.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
                }
                else if (svc_type == SRVC_TYPE_NVOD_TIME_SHIFT)
                {
                    evt_loc.loc_type = LOCATOR_TYPE_DVB_REF_EVENT;
                }
                else
#endif /* FEATURE_NVOD */
                {
                    evt_loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
                }

                status |= NATLOCATOR_SerialiseLocatorFromEngineLocator(env, eventlist_element, &evt_loc);

            }
            else
            {
                break;
            }
        }
    }

    return status;
}

static STATUS
PopulateJavaGridObjArray(NatEnv *env, jobjectArray jObjArrayGridList,jint handle, jint jStartIdx,
						 jint jNumEvent,  DVB_EVENT_LIST *evt_list)
{
    STATUS                      status              = ERROR ;
    USHORT                      evt_index           = 0 ;
    JNI_GRID_ENTRY_REF jni_grid_entry     = NULLVAL;
    jobject jni_dvb_service    = 0 ;
    jobject gridlist_element = 0;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    GRID_QUERY *grid_query_data = NULL;
#endif

    if(jObjArrayGridList != 0)
    {
        status = OK;
    }
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    status |= ENGAPIDvbEimGetGridQueryDataThroughGridResponse((ULONG) handle,&grid_query_data);
#endif
    for(evt_index = (USHORT)jStartIdx; ((status == OK) && (evt_index < jNumEvent)); evt_index++)
    {
        gridlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayGridList, evt_index);
        if(gridlist_element != 0)
        {
            jni_grid_entry = (JNI_GRID_ENTRY_REF)NAT_GET_OBJREF(env, gridlist_element);

            jni_dvb_service = NAT_GET_OBJECT(env, jni_grid_entry, svc, "Lcom/nds/core/epg/si/service/DVBServiceImpl;");
            if((jni_grid_entry != NULLVAL) && (jni_dvb_service != 0))
            {
                status = PopulateJavaEventObjArray(env, jObjArrayGridList, &(evt_list[evt_index]), evt_index);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                /* Acquiring the JNI objects again since there is a possibility of GC being run just before this point */
                status = PopulateJavaServiceObj(env,&(grid_query_data->service_list_data),evt_index, jni_dvb_service);
#endif
            }
            else
            {
                status = ERROR;
            }
        }
        else
        {
            status = ERROR;
        }
    }
    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS
    PopulateJavaServiceObj(NatEnv *env,SI_QUERY_EPG_SERVICE_LIST_DATA *svc_list_data,USHORT srvc_index,
                                    jobject jObjDvbSrc)
{
    STATUS                 status       = ERROR ;
    DVB_SERVICE_INFO_EXTN       service_info_extn   = {0};
    EPG_SERVICE_INFO 			serv_info           = {{0}};

    status = ENGAPIServiceQueryGetServiceInfoAtIndex(svc_list_data->list_id,
                            svc_list_data->service_index[srvc_index],&serv_info);
#ifdef FEATURE_EPG_COLOURING
    if(status == OK)
    {
        status = ENGAPIDvbSimGetServiceInfoExtn(&serv_info.serv_locator, &service_info_extn);
    }
#endif
    if (status == OK)
    {
        status = NATSERVICEQUERY_SerialiseEPGServiceInfo(env, jObjDvbSrc, &serv_info, &service_info_extn);
    }
    return status;
}
#endif

static STATUS
    PopulateJavaEventObjArray(NatEnv *env, jobjectArray jObjArrayGridList, DVB_EVENT_LIST *evt_list, int jni_grid_entry_evt_index)
	{
		STATUS                      status              = ERROR	        ;
        USHORT                      evt_index           = 0             ;
        JNI_GRID_ENTRY_REF jni_grid_entry     = NULLVAL;

        if(jObjArrayGridList != 0 && evt_list != NULL)
        {
            jni_grid_entry = (JNI_GRID_ENTRY_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayGridList, jni_grid_entry_evt_index));
			if(jni_grid_entry != NULLVAL)
			{
				status = OK;
			}
        }

        for(evt_index = 0; ((status == OK) && (evt_index < evt_list->evt_ref_list_size)); evt_index++)
        {
            status = InitializeDVBEvent(env, jObjArrayGridList,
                &(evt_list->evt_ref_list.dvb_grid_evt.loc),
                &(evt_list->evt_ref_list.dvb_grid_evt.dvb_evt[evt_index]), evt_index, jni_grid_entry_evt_index);
        }

        return status;
	}

static STATUS
    InitializeDVBEvent(NatEnv *env, jobjectArray jObjArrayGridList, LOCATOR *svc_loc, GRID_EVENT_INFO *grid_event_info, int evt_index, int jni_grid_entry_evt_index)
    {
        STATUS                  status          = ERROR;
        JNI_DVB_EVENT_IMPL      *jni_dvb_event  = NULL;
        LOCATOR                 loc             = {0};
        UBYTE                   si_data         = 0;
        UBYTE                   si_content      = 0;
        UBYTE                   si_flags        = 0;
        UBYTE                   count           = 0;
        EVENT_PROPERTY          *event_property = NULL;
        USHORT                  str_length      = 0;
        jobjectArray            jObjDvbEventlist = 0;
        jobject                 jObjThisEvent   = 0;
        JNI_GRID_ENTRY_REF      jni_grid_entry     = NULLVAL;
        JNI_DVB_EVENT_IMPL      jni_temp_dvb_event = {0};
        jint tempEvtStratTime = 0;

        jni_grid_entry = (JNI_GRID_ENTRY_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayGridList, jni_grid_entry_evt_index));
        jObjDvbEventlist = NAT_GET_OBJECT(env, jni_grid_entry, evtObject, "[Ljava/lang/Object;");
        jObjThisEvent = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjDvbEventlist, evt_index);
        jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjThisEvent);

        if(jni_dvb_event != NULLVAL)
        {
            loc.loc_type             = LOCATOR_TYPE_DVB_EVENT;
            loc.loc.evt_ref.event_id = grid_event_info->event_id;
            loc.loc.evt_ref.service_id = svc_loc->loc.srv_ref.service_id;
            loc.loc.evt_ref.transport_stream_id = svc_loc->loc.srv_ref.transport_stream_id;
            loc.loc.evt_ref.original_network_id = svc_loc->loc.srv_ref.original_network_id;
            loc.extra_info.cache_info.cache_type = svc_loc->extra_info.cache_info.cache_type;

            status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,NAT_GET_OBJECT(env, jni_dvb_event, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &loc);
            if(status == OK)
            {
                if(loc.loc_type == LOCATOR_TYPE_DVB_EVENT)
                {
                    NATSI_SerialiseGenericEventCategoryImplObj(env, NAT_GET_OBJECT(env, jni_dvb_event, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;"),
                                                     &(grid_event_info->user_nibble));

                     /*In case of some of the ISDBT events, start time and duration can be undecided. In that
                    case we should not do conversion*/
                    if(grid_event_info->start_date_time.mutc != UNDECIDED_TIME)
                    {
                        APINdsTimeToAnsiTimeType(&(grid_event_info->start_date_time), (ULONG*)&tempEvtStratTime);
                        NAT_SET_INT(env, jni_dvb_event, evtStratTime, tempEvtStratTime);
                    }
                    else
                    {
                        NAT_SET_INT(env, jni_dvb_event, evtStratTime, UNDECIDED_TIME);
                    }
                    NAT_SET_INT(env, jni_dvb_event, evtRating, grid_event_info->event_rating);
                    if(grid_event_info->event_duration != UNDECIDED_TIME)
                    {
                        NAT_SET_INT(env, jni_dvb_event, evtDuration, grid_event_info->event_duration * 1000);
                    }
                    else
                    {
                        NAT_SET_INT(env, jni_dvb_event, evtDuration, UNDECIDED_TIME);
                    }

                    si_data = grid_event_info->event_content;
                }

                event_property = (EVENT_PROPERTY *)grid_event_info->private_data_byte;
                for (count = 0; count < grid_event_info->private_data_len; count++)
                {
                    if (CATCH_UP_AVAILABILITY == event_property[count].type)
                    {
                        jni_dvb_event->evtCatchupFlag = event_property[count].property_val.bool_val;
                    }
                }

                ENGAPIDvbEimGetEventContent(&si_data, &si_content);
                ENGAPIDvbEimGetEventSIFlags(&si_data, &si_flags);

                NAT_SET_INT(env, jni_dvb_event, evtUserNibble, si_data);
                NAT_SET_INT(env, jni_dvb_event, evtContent, si_content);
                NAT_SET_INT(env, jni_dvb_event, evtPPVFlag, (jint)si_flags & CONTENT_BIT_PPV_FLAG);
                NAT_SET_INT(env, jni_dvb_event, evtFECMFlag, (jint)si_flags & CONTENT_BIT_FECM_EXISTS_FLAG);
                NAT_SET_INT(env, jni_dvb_event, evtMultiLangFlag, (jint)si_flags & CONTENT_BIT_MULTI_LANGUAGE);

                /* Check for the CRID_INFO in the cache. If series_id is not equal to 0, then the event belongs to a
                series else not. */
                if (grid_event_info->event_crid_info->series_id != ILLEGAL_SERIES_ID)
                {
                   NAT_SET_INT(env, jni_dvb_event, isSeriesEvent, JNI_TRUE);
                }
                else
                {
                    NAT_SET_INT(env, jni_dvb_event, isSeriesEvent, JNI_FALSE);
                }
                APIStrLen((const UBYTE *)grid_event_info->event_title, &str_length);
                if(str_length > 1)
                {
                    jni_temp_dvb_event.evtName = JavaStringFromCByteArray(env, (UBYTE*)grid_event_info->event_title);
                    jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjThisEvent);
                    if (NULLVAL != jni_dvb_event)
                    {
                        NAT_SET_OBJECT(env, jni_dvb_event, evtName, "Ljava/lang/String;", jni_temp_dvb_event.evtName);
                    }
                }

                str_length = 0;
                APIStrLen((const UBYTE *)grid_event_info->synopsis, &str_length);
                if(str_length > 1)
                {
                    jni_temp_dvb_event.evtDesc = JavaStringFromCByteArray(env, (UBYTE*)grid_event_info->synopsis);
                    jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObjThisEvent);
                    if (NULLVAL != jni_dvb_event)
                    {
                        NAT_SET_OBJECT(env, jni_dvb_event, evtDesc, "Ljava/lang/String;", jni_temp_dvb_event.evtDesc);
                    }

                }
            }
        }

        return status;
    }

static STATUS
    DestoryEventListCache(NatEnv *env, jobject jObjLocator, jobject jObjEventFilter)
    {
        STATUS                  status          = ERROR         ;
        LOCATOR                 loc             = {0}           ;
        DVB_EVENT_FILTER        evt_filter      = {0}           ;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator, &loc);
        if(status == OK)
        {
            status = DeSerialiseDVBEventFilterImplObj(env, jObjEventFilter, &evt_filter);
        }

        if(status == OK)
        {
            status = ENGAPIDvbEimDestroyEventListCache(&loc, &evt_filter);
        }

        return status;
    }

STATUS NATSI_DeSerialiseGenericEventCategoryImplObj (NatEnv *env, jobject jObjDVBEventCategoryImpl, GENERIC_EVENT_CATEGORY* evt_category)
	{
        STATUS status = ERROR;
        JNI_GENERIC_EVENT_CATEGORY_REF jni_evt_category = NULLVAL;
        CLIENT_PROFILE client_profile = {0};
        USHORT tempEventCatogoryMask = 0;

        if(evt_category != NULL)
        {
            jni_evt_category = (JNI_GENERIC_EVENT_CATEGORY_REF) NAT_GET_OBJREF(env, jObjDVBEventCategoryImpl);
            if(jni_evt_category != NULLVAL)
            {
                status = ENGAPISystemGetClientProfileData(&client_profile);
                if(status == OK)
                {
                    /* CLIENT_INCREASE_SUBGENRE_RANGE is true and sub genre mask is set to 0x0000, then Engine need to
                    consider this case as GENERAL(all) type. */
                    if((client_profile.is_increase_subgenre_range == TRUE) && ((NAT_GET_INT (env, jni_evt_category, eventCategory)& 0x0F0F) == 0x0000))
                    {
                        tempEventCatogoryMask = (USHORT)NAT_GET_INT(env, jni_evt_category, eventCategoryMask);
                        NAT_SET_INT(env, jni_evt_category, eventCategoryMask, tempEventCatogoryMask | 0x000F);
                    }
                }
                evt_category->EventCategoryMask = (USHORT)NAT_GET_INT(env, jni_evt_category, eventCategoryMask);
                evt_category->EventCategory = (USHORT)NAT_GET_INT(env, jni_evt_category, eventCategory);
                status = OK;
            }
        }

        return status;
    }

STATUS NATSI_SerialiseGenericEventCategoryImplObj(NatEnv *env, jobject jObjEventCategoryImpl, UBYTE *genre_data)
    {
        STATUS status = ERROR;
        JNI_GENERIC_EVENT_CATEGORY_REF jni_evt_category   = NULLVAL;

        jni_evt_category = (JNI_GENERIC_EVENT_CATEGORY_REF) NAT_GET_OBJREF(env, jObjEventCategoryImpl);
        if(jni_evt_category != NULLVAL)
        {
            NAT_SET_INT(env, jni_evt_category, eventCategory, (jint)(*genre_data));
            NAT_SET_INT(env, jni_evt_category, eventCategoryMask, (jint)0x0000);
            status = OK;
        }
        return status;
    }

STATUS NATSI_SerialiseDVBServiceCategoryImplObj(NatEnv *env, jobject jObjDVBServiceCategoryImpl, DVB_SERVICE_GENRE_INFO *service_genre)
{
    STATUS status = ERROR;
    JNI_DVB_SERVICE_CATEGORY_IMPL_REF jni_service_category = NULLVAL;
    jintArray jTempGenreList = 0;

    if ((jObjDVBServiceCategoryImpl != 0) && (service_genre != NULL))
    {
        jTempGenreList = JavaIntArrayFromCLongArray(env, service_genre->genre_list, service_genre->genre_list_size);

        jni_service_category = (JNI_DVB_SERVICE_CATEGORY_IMPL_REF) NAT_GET_OBJREF(env, jObjDVBServiceCategoryImpl);

        if (jni_service_category != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_service_category, serviceGenreList, "[I", jTempGenreList);
            NAT_SET_INT(env, jni_service_category, exclude, service_genre->exclude);                    
            NAT_SET_INT(env, jni_service_category, matchAll, service_genre->match_all);                                             
            status = OK;
        }
    }

    return status;
}

STATUS NATSI_DeSerialiseDVBServiceCategoryImplObj(NatEnv *env, jobject jObjDVBServiceCategoryImpl, DVB_SERVICE_GENRE_INFO *service_genre)
{
    STATUS status = ERROR;
    JNI_DVB_SERVICE_CATEGORY_IMPL_REF jni_dvb_srv_cat = NULLVAL;
    jint *jSrvGenreList = NULL;
    UBYTE genre_count = 0;
    UBYTE genre_list_size = 0;

    jni_dvb_srv_cat = (JNI_DVB_SERVICE_CATEGORY_IMPL_REF)NAT_GET_OBJREF(env, jObjDVBServiceCategoryImpl);

    if ((jni_dvb_srv_cat != NULLVAL) && (service_genre != NULL))
    {

        genre_list_size = (UBYTE)NAT_GET_ARRAY_LEN(env,NAT_GET_OBJECT(env, jni_dvb_srv_cat, serviceGenreList, "[I"));
        jSrvGenreList = (jint*) NAT_GET_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_dvb_srv_cat, serviceGenreList, "[I"));
        if(jSrvGenreList != NULL)
        {
        for (genre_count=0; genre_count < genre_list_size; genre_count++)
        {
            service_genre->genre_list[genre_count] = jSrvGenreList[genre_count];
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_dvb_srv_cat, serviceGenreList, "[I"), jSrvGenreList);
        }
        service_genre->genre_list_size = genre_list_size;
        service_genre->exclude = (UBYTE)NAT_GET_INT(env, jni_dvb_srv_cat, exclude);
        service_genre->match_all = (UBYTE)NAT_GET_INT(env, jni_dvb_srv_cat, matchAll);

        status = OK;
    }

    return status;
}

STATUS NATSI_DeSerialiseDVBEventImplObj(NatEnv *env, jobject jDVBEventImpl, GRID_EVENT_INFO  *evt_grid,LOCATOR  *event_loc)
{
	STATUS status = ERROR ;
	JNI_DVB_EVENT_IMPL_REF jni_dvb_event  = NULLVAL;
	GENERIC_EVENT_CATEGORY evt_category = {0};
	jint evt_starttime = 0;
	jobject evt_objcategory = 0;
	jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jDVBEventImpl);

	if(jni_dvb_event != NULLVAL)
	{

		status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
		                                                                                               NAT_GET_OBJECT(env,
		                                                                                                                             jni_dvb_event,
		                                                                                                                             evtLoc,
		                                                                                                                             "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"),
                                                                                                             event_loc);

		if(status == OK)
		{
		       evt_starttime = NAT_GET_INT(env, jni_dvb_event, evtStratTime);
			APIAnsiTimeTypeToNdsTime((ULONG*)&(evt_starttime),&evt_grid->start_date_time);

			evt_grid->event_duration = (NAT_GET_INT(env, jni_dvb_event, evtDuration))/1000;
			evt_grid->event_rating = NAT_GET_INT(env, jni_dvb_event, evtRating);
			evt_grid->event_content = NAT_GET_INT(env, jni_dvb_event, evtUserNibble);

                     evt_objcategory = NAT_GET_OBJECT(env, jni_dvb_event, evtCategory, "Lcom/nds/core/epg/si/event/DVBEventCategoryImpl;");
			NATSI_DeSerialiseGenericEventCategoryImplObj(env, evt_objcategory, &evt_category);
			evt_grid->user_nibble = (UBYTE)evt_category.EventCategory;

			JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env, jni_dvb_event, evtName, "Ljava/lang/String;"), evt_grid->event_title, EPGE_NV_MAX_EVENT_NAME_SIZE,ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
			JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env, jni_dvb_event, evtDesc, "Ljava/lang/String;"), evt_grid->synopsis, SYNOPSIS_MAX_SIZE,ENGAPIXTVEIMGetDefaultVODAssetEncodingType());
		}
	}
	return status;
}

NATEXPORT void NATCALL NATSI_natGetRestartEventInfo(NatEnv *env, jclass thisClass,
    jobject jObjEvtLocator,jobject jRestartInfo)
{
#ifdef ENABLE_EMD_SUPPORT
        STATUS status = ERROR;
        LOCATOR evt_loc = {0};
        UBYTE epg_info = 0;
        JNI_RESTART_EVENT_INFO_REF jni_restart_serv_info = 0;

        if ((jObjEvtLocator != 0) && (jRestartInfo != 0))
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEvtLocator, &evt_loc);
            if (status == OK)
            {
                status = ENGAPIDvbEimGetRecordReplayInfo(&evt_loc, &epg_info);
                EPGE_DBG(("NATSI_natGetRestartEventInfo: ENGAPIDvbEimGetRecordReplayInfo"
                    ": status[%d] epg_info[%d]", status, epg_info));
                if (status == OK)
                {
                    jni_restart_serv_info = (JNI_RESTART_EVENT_INFO_REF) NAT_GET_OBJREF(env, jRestartInfo);
                    if (jni_restart_serv_info != NULL)
                    {
                        NAT_SET_INT(env, jni_restart_serv_info, isSupported,
                            ((epg_info & RESTART_AVAILABLE_MASK) == RESTART_AVAILABLE_MASK) ? TRUE : FALSE);
                    }
                }
            }
        }
#else
    STATUS status = ERROR;
    LOCATOR loc = {0};
    EVENT_PROPERTY event_property = {RESTART_AVAILABILITY,{0}};
    UBYTE num_property = 1; /* Restart property*/
    BOOLEAN is_restart = FALSE;
    JNI_RESTART_EVENT_INFO_REF jni_restart_serv_info = 0;


    if ((jObjEvtLocator != 0) && (jRestartInfo != 0))
    {
        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEvtLocator, &loc);
        if (status == OK)
        {
            if(OK == ENGAPIDvbEimGetEventProperties(&loc, &event_property, &num_property))
            {
                if (RESTART_AVAILABILITY == event_property.type)
                {
                    is_restart = event_property.property_val.bool_val;
                    jni_restart_serv_info = (JNI_RESTART_EVENT_INFO_REF) NAT_GET_OBJREF(env, jRestartInfo);
                    if (jni_restart_serv_info != NULL)
                    {
                        NAT_SET_INT(env, jni_restart_serv_info, isSupported,
                            is_restart);
                    }
                }
            }
        }
    }
#endif

}

#ifdef FEATURE_MOSAIC
static STATUS
    SerializeMosaicCell(NatEnv *env, jobject mCell, MOSAIC_CELL *mos_cell)
    {
        STATUS                          status                  =               ERROR               ;
        JNI_MOSAIC_CELL_REF jni_mos_cell           =               NULLVAL;

        jni_mos_cell = (JNI_MOSAIC_CELL_REF)NAT_GET_OBJREF(env, mCell);

        if( jni_mos_cell != NULLVAL)
        {

            NAT_SET_INT(env, jni_mos_cell, x, mos_cell->x);
            NAT_SET_INT(env, jni_mos_cell, y, mos_cell->y);
            NAT_SET_INT(env, jni_mos_cell, height, mos_cell->height);
            NAT_SET_INT(env, jni_mos_cell, width, mos_cell->width);
            NAT_SET_INT(env, jni_mos_cell, linkageType, mos_cell->linkageType);
            NAT_SET_INT(env, jni_mos_cell, presentationType, mos_cell->presentationType);
            mos_cell->locator.loc_type = LOCATOR_TYPE_DVB_EVENT;

            status  = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jni_mos_cell, locator, "Lcom/nds/epg/si/event/DVBEventLocator;"), &(mos_cell->locator));
        }

        return status;
    }

static STATUS
    SerializeCellLocator(NatEnv *env, jobject jObjMosaicCellLoc,  MOSAIC_CELL_LOCATOR *mcl)
    {
        STATUS                      status                  = ERROR             ;
        JNI_MOSAIC_CELL_LOCATOR_REF jni_mos_cell_loc       = NULLVAL;

        jni_mos_cell_loc = (JNI_MOSAIC_CELL_LOCATOR_REF)NAT_GET_OBJREF(env, jObjMosaicCellLoc);

        if(( jni_mos_cell_loc != NULLVAL) && ( mcl != NULL ))
        {

            NAT_SET_INT(env, jni_mos_cell_loc, cellId, mcl->cellId);
            NAT_SET_INT(env, jni_mos_cell_loc, down, mcl->down);
            NAT_SET_INT(env, jni_mos_cell_loc, up, mcl->up);
            NAT_SET_INT(env, jni_mos_cell_loc, left, mcl->left);
            NAT_SET_INT(env, jni_mos_cell_loc, right, mcl->right);
            status = OK;
        }

        return status;
    }

static STATUS
    DeSerializeMosaicServiceInformation(NatEnv *env, jobject jObjMosaicServiceInfoImpl, LOCATOR *loc)
    {
        STATUS                      status          =               ERROR                   ;
        JNI_MOSAIC_SERVICE_INFO_REF jni_mos_inf    =               NULLVAL;

        jni_mos_inf = (JNI_MOSAIC_SERVICE_INFO_REF)NAT_GET_OBJREF(env, jObjMosaicServiceInfoImpl);

        if(jni_mos_inf != NULLVAL)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_mos_inf, locator, "Lcom/nds/epg/appbase/Locator;"), loc);
        }

        return status;
    }

static STATUS
    SerializeMosaicServiceInformation(NatEnv *env, jobject mosaicServiceInfoImpl, MOSAIC_SERVICE_INFO *mos_ser_info)
    {
        STATUS                      status              =               ERROR               ;
        JNI_MOSAIC_SERVICE_INFO_REF jni_mos_ser_info   = NULLVAL;

        jni_mos_ser_info = (JNI_MOSAIC_SERVICE_INFO_REF)NAT_GET_OBJREF(env, mosaicServiceInfoImpl);

        if( (jni_mos_ser_info != NULLVAL) && (mos_ser_info != NULL) )
        {
            NAT_SET_BOOLEAN(env, jni_mos_ser_info, isEntryPt, mos_ser_info->isEntryPt);
            NAT_SET_INT(env, jni_mos_ser_info, numberOfHorizontalCells, mos_ser_info->numberOfHorizontalCells);
            NAT_SET_INT(env, jni_mos_ser_info, numberOfVerticalCells, mos_ser_info->numberOfVerticalCells);
            status                                      =       OK;
        }

        return status;
    }
#endif /* FEATURE_MOSAIC */

#ifdef FEATURE_EVENT_REPEAT_INFO
static STATUS
	SerialiseEventRepeatInfo(NatEnv *env, jobject jObjDVBEventRepeatInfoImpl,
	EVENT_REPEAT_INFO *evt_repeat_info)
{
	STATUS					status 					= ERROR;
    JNI_EVENT_REPEAT_INFO_REF jni_evt_repeat_info    = NULLVAL;
	NDS_TIME	nds_time = {0};
    jint tempEventStartTime =0;

    jni_evt_repeat_info = (JNI_EVENT_REPEAT_INFO_REF)NAT_GET_OBJREF(env, jObjDVBEventRepeatInfoImpl);

    if((jni_evt_repeat_info != NULLVAL) && (evt_repeat_info != NULL))
	{
		nds_time.mjd = evt_repeat_info->event_start_day;
		nds_time.mutc = evt_repeat_info->event_start_time;
        APINdsTimeToAnsiTimeType(&nds_time,(ULONG*)&tempEventStartTime);
        NAT_SET_INT(env, jni_evt_repeat_info, evtStartTime, tempEventStartTime);
        NAT_SET_INT(env, jni_evt_repeat_info, evtSvcId, evt_repeat_info->service_id);
        NAT_SET_INT(env, jni_evt_repeat_info, evtTsId, evt_repeat_info->transport_stream_id);
        NAT_SET_INT(env, jni_evt_repeat_info, evtOnId, evt_repeat_info->original_network_id);
        NAT_SET_INT(env, jni_evt_repeat_info, evtGenre, evt_repeat_info->event_genre);
        NAT_SET_INT(env, jni_evt_repeat_info, evtUserNibble, evt_repeat_info->event_content);
		status										= OK;
	}

	return status;

}

static XSTATUS
    CreateDVBEventRepeatInfoListCache(NatEnv *env, jobject jObjEventLocator,
                               DVB_EVENT_REPEAT_INFO_LIST *dvb_event_repeat_info_list)
    {
        STATUS 					status 				 = ERROR ;
		LOCATOR 				evtLoc 				 = {0};

		status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjEventLocator, &evtLoc);
		if(status == OK)
		{
			status = ENGAPIDvbEimGetDVBEventRepeatInfo( &evtLoc, dvb_event_repeat_info_list );
		}

        return status;
    }
#endif/*FEATURE_EVENT_REPEAT_INFO*/

static
void DVBEventFinalizer( NatEnv *env, jobject jObj )
{
        JNI_DVB_EVENT_IMPL_REF jni_dvb_event  = NULLVAL;
        LOCATOR					loc				= {0};
        STATUS					status			= ERROR;
        jni_dvb_event = (JNI_DVB_EVENT_IMPL_REF)NAT_GET_OBJREF(env, jObj);

        if(jni_dvb_event != NULLVAL)
        {
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECT(env, jni_dvb_event, evtLoc, "Lcom/nds/core/epg/si/event/DVBEventLocatorImpl;"), &loc);
		}
		else
		{
			/*Misra*/
		}
		if (status == OK)
		{
			ENGAPIDvbEimDVBEventFinalizer (loc.loc.evt_ref.event_id);
		}
		else
		{
			/*Misra*/
		}

}

static
void DVBEventLocatorFinalizer( NatEnv *env, jobject jObj )
{
        LOCATOR					loc				= {0};
        STATUS					status			= ERROR;

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObj, &loc);

		if (status == OK)
		{
			ENGAPIDvbEimDVBEventFinalizer (loc.loc.evt_ref.event_id);
		}
		else
		{
			/*Misra*/
		}

}

static STATUS
    PopulateJavaLinkageServiceObjectArray(NatEnv *env, jobjectArray jObjLinkageServices, jint jNumService, LINKAGE_DESC_INFO * linkage_desc_info)
{

    STATUS              status			= ERROR;
    USHORT              srv_index       = 0;
    LOCATOR            loc              = {0} ;
    USHORT              private_data_size   = 0;
    JNI_LINKAGE_SERVICE_REF jLinkageServices    = NULLVAL;
    jbyteArray          jTempDescrData = 0;

    jobject linkageservices_element = 0;

    for(srv_index = 0; srv_index < jNumService; srv_index++)
    {

        linkageservices_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjLinkageServices, srv_index);

        if(linkageservices_element != 0)
        {
            jLinkageServices = (JNI_LINKAGE_SERVICE_REF)NAT_GET_OBJREF(env, linkageservices_element);
            if(jLinkageServices != NULLVAL)
            {
                loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                loc.loc.srv_ref.service_id = linkage_desc_info[srv_index].linkage_service.service_id;
                loc.loc.srv_ref.transport_stream_id = linkage_desc_info[srv_index].linkage_service.transport_stream_id;
                loc.loc.srv_ref.original_network_id = linkage_desc_info[srv_index].linkage_service.original_network_id;
                status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECT(env, jLinkageServices, loc, "Lcom/nds/epg/appbase/Locator;"), &loc);

                if(status == OK)
                {
                    if( linkage_desc_info[srv_index].private_data_len > EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH)
                    {
                        private_data_size = EPGE_MAX_LINKAGE_SERVICE_PRIVATE_DATA_LENGTH;
                    }
                    else
                    {
                        private_data_size = linkage_desc_info[srv_index].private_data_len;
                    }
                    jTempDescrData = JavaByteArrayFromCDataArray(env,linkage_desc_info[srv_index].private_data_buffer,private_data_size);
                    jLinkageServices = (JNI_LINKAGE_SERVICE_REF)NAT_GET_OBJREF(env, linkageservices_element);
                    if(jLinkageServices != NULLVAL)
                    {
                        NAT_SET_OBJECT(env, jLinkageServices, descrData, "[B", jTempDescrData);
                    }
                }
            }
        }
        else
        {
            break;
        }
    }
    return status;
}

static STATUS DeSerialiseSiMetadtaReqObj(_in_ NatEnv *env, _in_ jobject jSIMetadataObj,
    _out_ EVENT_METADATA_REQUEST_INFO *metadata_event_req_info )
{
    STATUS status = ERROR;
    JNI_SI_METADATA_REQUEST_REF jni_si_metadata_req = NULLVAL;
    USHORT array_len = 0;
    jint *jParamArray = NULL;
    jintArray jIntParams = 0;
    jobject filter;
    UBYTE count= 0;

    if ((metadata_event_req_info != NULL) && (env != NULL))
    {
        jni_si_metadata_req = (JNI_SI_METADATA_REQUEST_REF)NAT_GET_OBJREF(env, jSIMetadataObj);
        if (jni_si_metadata_req != NULLVAL)
        {
            filter = NAT_GET_OBJECT(env, jni_si_metadata_req, filter,
                "Lcom/nds/core/epg/si/metadata/SIMetadataRequestImpl$FilterData;");
            status = DeSerializeFilterData(env, filter,metadata_event_req_info);
            if (status == OK)
            {
                jIntParams = NAT_GET_OBJECT(env, jni_si_metadata_req, propetyArray, "[I");
                if (jIntParams != 0)
                {
                    array_len = NAT_GET_ARRAY_LEN(env, jIntParams);
                    metadata_event_req_info->num_of_properties = array_len;
                    jParamArray = ( jint *)NAT_GET_INTARRAY_ELEMENTS(env, jIntParams);
                    if ((jParamArray != NULL)&&(array_len > 0)&&
                            (array_len <= MAX_META_DATA_SUPPORTED_EVENT_PROPRETY) &&
                            (metadata_event_req_info->property_list != NULL))
                    {
                        for (count = 0;count < array_len;count++)
                        {
                            metadata_event_req_info->property_list[count] = (USHORT)jParamArray[count];
                        }
                    }
                    NAT_RELEASE_INTARRAY_ELEMENTS(env, jIntParams, jParamArray);
                }
            }
        }
    }
    return status;
}

static STATUS DeSerializeFilterData(_in_ NatEnv *env, _in_ jobject jFilter,
    _out_ EVENT_METADATA_REQUEST_INFO *jni_si_metadata_req)
{
    STATUS status = ERROR;
    JNI_SI_FILTER_DATA_REF jni_filter_data = NULL;
    USHORT array_len = 0;
    UBYTE count= 0;
    jint *jFilterTypeArray = NULL;
    jintArray jIntegerArray = 0;

    if ((jFilter != 0) && (env != NULL))
    {
        jni_filter_data = (JNI_SI_FILTER_DATA_REF)NAT_GET_OBJREF(env, jFilter);
        if (jni_filter_data != NULL)
        {
            jIntegerArray = NAT_GET_OBJECT(env, jni_filter_data, siFilterType, "[I");
            if (jIntegerArray != 0)
            {
                array_len = NAT_GET_ARRAY_LEN(env, jIntegerArray);
                jFilterTypeArray = (jint *)NAT_GET_INTARRAY_ELEMENTS(env,jIntegerArray);

                if ((jFilterTypeArray != NULL) && (array_len > 0))
                {
                    for (count = 0; count < array_len;count++)
                    {
                        status = DeserializeMetadataRequestHash(env,
                            NAT_GET_OBJECTARRAY_ELEMENT(env, NAT_GET_OBJECT(env,
                            jni_filter_data, siFilterData, "[Ljava/lang/Object;"), count),
                            jFilterTypeArray[count],jni_si_metadata_req);
                        if(status != OK)
                        {
                         break;
                        }
                    }
                }
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jIntegerArray, jFilterTypeArray);
            }
        }
    }
    return status;
}

static STATUS DeserializeMetadataRequestHash(_in_ NatEnv *env,
    _in_ jobject jFilterDataObject, _in_ jint jFilterType,
    _in_out_ EVENT_METADATA_REQUEST_INFO * jni_si_metadata_req )
{
    STATUS status = ERROR;
    JNI_INTEGER *jni_int_param = NULL;
    ULONG param = 0;

    if ((jFilterDataObject != 0)&&(env != NULL)&&(jni_si_metadata_req != NULL))
    {
        switch (jFilterType)
        {
            case SI_METADATA_FILTER_LOCATOR:
                status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jFilterDataObject,
                            &(jni_si_metadata_req->locator));
                break;
            case SI_METADATA_FILTER_START_TIME:
                jni_int_param = (JNI_INTEGER *)NAT_GET_OBJREF(env, jFilterDataObject);
                if (jni_int_param != NULL)
                {
                    param = NAT_GET_INT(env, jni_int_param, jValue);
                    status = APIAnsiTimeTypeToNdsTime((ULONG*)&param,
                                &(jni_si_metadata_req->start_date_time));
                    status = OK;
                }
                break;
            case SI_METADATA_FILTER_DURATION:
                jni_int_param = (JNI_INTEGER *)NAT_GET_OBJREF(env, jFilterDataObject);
                if (jni_int_param != NULL)
                {
                    param = NAT_GET_INT(env, jni_int_param, jValue);
                    jni_si_metadata_req->window_duration = (ULONG)param;
                    status = OK;
                }
                break;
             default:
                break;
        }
    }
    return status;
}

static STATUS AddToSiMetadataRequestList(_in_ NatEnv * env, _in_ jobject jSiMetadataReqObj)
{
    NAT_CLASSREF clsp = NULL;
    STATUS status = OK;
    JNI_SI_METADATA_REQUEST_REF jni_si_metadata_req = NULLVAL;
    SI_METADATA_REQUEST_LIST_ENTRY *handler_list_entry = NULL;
    jobject jHandler = 0;

    jni_si_metadata_req = (JNI_SI_METADATA_REQUEST_REF) NAT_GET_OBJREF(env, jSiMetadataReqObj);

    if (jni_si_metadata_req != NULLVAL)
    {
        /* Check whether there is an entry for this request object in
           the list or not. */
        handler_list_entry =
            GetMetadataRequestHandlerEntry((ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_si_metadata_req, reqHandle)),
                &f_metadata_req_list_head);

        if (handler_list_entry == NULL)
        {
            /* Entry not found, hence add a new entry in the list. */
            handler_list_entry = APIMalloc(sizeof(SI_METADATA_REQUEST_LIST_ENTRY));
            if (handler_list_entry != NULL)
            {
                memset(handler_list_entry, 0,
                    (sizeof(SI_METADATA_REQUEST_LIST_ENTRY)));
                handler_list_entry->request_handle =
                    (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_si_metadata_req, reqHandle));
                handler_list_entry->jRequestObj = jSiMetadataReqObj;

                jHandler = NAT_GET_OBJECT(env, jni_si_metadata_req, handler,
                    "Lcom/nds/core/epg/si/metadata/SIMetadataRequestImpl$FilterData;");
                clsp = NAT_GET_OBJCLASSREF(env, jHandler);
                handler_list_entry->notify_status_methp = NAT_GET_METHOD(env, clsp,
                    clsp->first_method_index, "handler", "(I)V");
                jHandler = NAT_SET_PERSIST_OBJECT(env, jHandler);
                handler_list_entry->cb_env = env;

                if (f_metadata_req_list_head == NULL)
                {
                    handler_list_entry->next = NULL;
                    /* Register the listener only once with appengine */
                    ENGAPIDvbEimRegisterMetaDataResponseListener(
                        NotifyJava_RequestStatus);
                }
                else
                {
                    handler_list_entry->next = f_metadata_req_list_head;
                }
                f_metadata_req_list_head = handler_list_entry;
            }
            else
            {
                status = MD_RET_STATUS_MEMORY_UNAVAILABLE;
            }
        }
    }
    else
    {
        status = ERROR;
    }
    return status;
}

static SI_METADATA_REQUEST_LIST_ENTRY* GetMetadataRequestHandlerEntry(
    _in_ ULONG request_handle,
    _in_ SI_METADATA_REQUEST_LIST_ENTRY **handlers_head)
{
    SI_METADATA_REQUEST_LIST_ENTRY *notification_handler = NULL;

    if (handlers_head == NULL)
    {
        return NULL;
    }
    notification_handler = *handlers_head;
    /* Find the linked list entry that relates to this Search Session Handle. */
    while (notification_handler != NULL)
    {
        if (notification_handler->request_handle == request_handle)
        {
            break;
        }
        notification_handler = notification_handler->next;
    }
    return notification_handler;
}

static void NotifyJava_RequestStatus(
    _in_ UBYTE req_status,_in_ ULONG request_handle, _in_ void *payload)
{
    jobject jHandler = 0;
    JNI_SI_METADATA_REQUEST_REF jni_si_metadata_req = NULLVAL;
    SI_METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    EVENT_PROPERTY_SERVICE *si_md_property_service_pl = (EVENT_PROPERTY_SERVICE*)payload;

    notification_handler_entry = GetMetadataRequestHandlerEntry(request_handle,
    &f_metadata_req_list_head);

    if (notification_handler_entry != NULL)
    {
        jni_si_metadata_req = (JNI_SI_METADATA_REQUEST_REF)NAT_GET_OBJREF(
            notification_handler_entry->cb_env, notification_handler_entry->jRequestObj);

            if ((jni_si_metadata_req != NULLVAL) && (si_md_property_service_pl != NULL))
            {
                jHandler = NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_si_metadata_req,
                    handler,"Lcom/nds/core/epg/si/metadata/SIMetadataRequestImpl$FilterData;");
                notification_handler_entry->si_metadata_service_payload = si_md_property_service_pl;

                CALL_VOID_METHOD_NPARAMS(notification_handler_entry->cb_env,
                    notification_handler_entry->notify_status_methp, jHandler,
                    0x01, 2, notification_handler_entry->jRequestObj,(jint)req_status);
            }
            RemoveSiMetaDataRequestFromList(request_handle);
    }
}

static void RemoveSiMetaDataRequestFromList(_in_ ULONG request_handle)
{
    SI_METADATA_REQUEST_LIST_ENTRY *prev_handler_entry = NULL;
    JNI_SI_METADATA_REQUEST_REF jni_request_obj = NULLVAL;
    SI_METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = f_metadata_req_list_head;

    /* Remove this listener from the linked list */
    while (notification_handler_entry != NULL)
    {
        if (notification_handler_entry->request_handle == request_handle)
        {
            if (notification_handler_entry == f_metadata_req_list_head)
            {
                /* reset the head of the linked-list */
                f_metadata_req_list_head = notification_handler_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_handler_entry != NULL)
                {
                    prev_handler_entry->next = notification_handler_entry->next;
                }
            }
            jni_request_obj = (JNI_SI_METADATA_REQUEST_REF) NAT_GET_OBJREF(notification_handler_entry->cb_env,
                notification_handler_entry->jRequestObj);

            if (jni_request_obj != NULLVAL)
            {
                NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                "Lcom/nds/core/epg/si/metadata/SIMetadataRequestImpl$FilterData;"));
            }
            APIFree(notification_handler_entry);
            notification_handler_entry = NULL;
            break;  /* from while */
        }
        prev_handler_entry = notification_handler_entry;
        notification_handler_entry = notification_handler_entry->next;
    }
    if (f_metadata_req_list_head == NULL)
    {
        /*EPGE_DBG(("RemoveSiMetaDataRequestFromList: Deregister the si metadata"
            " listener with AppEngine as handlers_head is NULL."));
         Deregister the handler from appengine */
        ENGAPIDvbEimRegisterMetaDataResponseListener(NULL);
    }
}

static void RemoveSiMetaDataRequestHandlerList(void)
{
    SI_METADATA_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_SI_METADATA_REQUEST_REF jni_request_obj = NULLVAL;

    notification_handler_entry = f_metadata_req_list_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_metadata_req_list_head = notification_handler_entry->next;

        jni_request_obj = (JNI_SI_METADATA_REQUEST_REF)NAT_GET_OBJREF(
            notification_handler_entry->cb_env, notification_handler_entry->jRequestObj);
        if (jni_request_obj != NULLVAL)
        {
            ENGAPIDvbEimCancelMetaDataRequest(
                NAT_GET_LONG_LO(NAT_GET_LONG(notification_handler_entry->cb_env,
                jni_request_obj, reqHandle)));
                NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                "Lcom/nds/core/epg/si/metadata/SIMetadataRequestImpl$FilterData;"));
        }
        APIFree(notification_handler_entry);
        notification_handler_entry = f_metadata_req_list_head;
    }
}


static STATUS
    DeSerialiseLinkageRequestInfo(NatEnv *env, jobject linkageRequestInfo,  jint jTableID, LINKAGE_DESC_REQUEST_INFO *request_info)
{
    STATUS status = ERROR;
    NAT_INT_OBJREF jni_NIT_BATid = NULL;
    LOCATOR locator = {0};

    switch(jTableID)
    {
        case NIT_TABLE_ID:
             jni_NIT_BATid = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, linkageRequestInfo);
             request_info->si_request_info.network_id = NAT_GET_INT(env, jni_NIT_BATid , value);
             request_info->table_type = NIT;
             status = OK;
             break;
        case BAT_TABLE_ID:
             jni_NIT_BATid = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, linkageRequestInfo);
             request_info->si_request_info.bouquet_id = NAT_GET_INT(env, jni_NIT_BATid , value);
             request_info->table_type = BAT;
             status = OK;
             break;
        case SDT_TABLE_ID:
             status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, linkageRequestInfo, &locator);
             if(OK == status)
             {
                 request_info->table_type = SDT;
                 request_info->si_request_info.service.service_id= locator.loc.srv_ref.service_id;
                 request_info->si_request_info.service.transport_stream_id = locator.loc.srv_ref.transport_stream_id;
                 request_info->si_request_info.service.original_network_id =  locator.loc.srv_ref.original_network_id;
             }

             break;
        case EIT_PF_TABLE_ID:
             status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, linkageRequestInfo, &locator);
             if(OK == status)
             {
                 request_info->table_type = EIT_PF;
                 request_info->si_request_info.event_ref.event_id = locator.loc.evt_ref.event_id;
                 request_info->si_request_info.event_ref.service_id= locator.loc.evt_ref.service_id;
                 request_info->si_request_info.event_ref.transport_stream_id = locator.loc.evt_ref.transport_stream_id;
                 request_info->si_request_info.event_ref.original_network_id =  locator.loc.evt_ref.original_network_id;
             }
             break;
        default:
             break;
    }

    return status;
}
#ifdef FEATURE_CHANNEL_LOGO
static STATUS
    GetServiceLogoURL(_in_ LOCATOR *serv_loc, _out_ UBYTE *serv_logo_url, _in_out_ USHORT size, _in_ USHORT image_mask)
{
    STATUS status = ERROR;
    API_MDM_METADATA_CONFIG metadata_config = {0};
    API_MDM_METADATA_INFO metadata_info = {0};
    API_MDM_DATA_INFO    data_info = {{0},};
    IMAGE_CONTENT_CONFIGURATION *content_config = NULL;
    USHORT num_of_elements = 0;
    USHORT count = 0;
    static UBYTE chl_localization_type = 0;

    metadata_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
    metadata_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;
    metadata_config.metadata_type = API_MDM_METADATA_TYPE_URL;
    metadata_config.acqusition_mask = API_MDM_ACQ_MASK_TYPE_START;

    if (0 == chl_localization_type)
    {
        IMAGECACHING_GetClientImageContentConfiguration(&content_config, &num_of_elements);
        for (count = 0; count < num_of_elements; count++)
        {
            if ((LOCALIZATION_INFO_TYPE_TWO_WAY_CHL == content_config[count].localization_info_type) ||
                (LOCALIZATION_INFO_TYPE_ONE_WAY_CHL == content_config[count].localization_info_type))
            {
                chl_localization_type = content_config[count].localization_info_type;
                break;
            }
        }
    }
    /* Explicitly setting the image mask with EPG given value for 1 way ch logo, since for 2 - waychannel logo image
       mask should be set zero. This fix will be removed once CMDC updates image type support, for 2 way Channel Logo*/
    if(chl_localization_type == (UBYTE)LOCALIZATION_INFO_TYPE_ONE_WAY_CHL)
    {
        metadata_config.image_mask = image_mask;
    }
    data_info.data =  (uint8_t *)serv_logo_url;
    data_info.size = size;
    data_info.locator_details.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;
    memcpy(data_info.locator_details.type.content.content_id, serv_loc->content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);

    metadata_info.num_locators = 1;
    metadata_info.data_info = &data_info;
    status = ENGAPIImageCachingGetMetaData(&metadata_config, &metadata_info);

    return status;
}
#endif /* FEATURE_CHANNEL_LOGO */

#ifdef FEATURE_CHANNEL_SEGMENTATION
/* Converts a SWITCHED_SERVICE_INFO structure to JNI_SWITCHED_SERVICE_INFO type */
static STATUS
    SerializeSwitchedServiceInfo(_in_ NatEnv *env,
                      _in_ const SWITCHED_SERVICE_INFO *switched_service_info,
                      _out_ jobject jobjSwitchedServiceInfoObject)
{
    STATUS status = ERROR;
    jstring jAudioLang = 0;
    UBYTE lang[LANG_CODE_STR_LEN + 1] = {0};
    JNI_SWITCHED_SERVICE_INFO_REF jni_switchedserviceinfo_object;
    LOCATOR serv_loc = {0};

    if ((NULL != env) && (jobjSwitchedServiceInfoObject != NULLVAL) &&
                                  ( switched_service_info != NULL ))
    {
        jni_switchedserviceinfo_object = (JNI_SWITCHED_SERVICE_INFO_REF) NAT_GET_OBJREF(
                                      env, jobjSwitchedServiceInfoObject);
        if (jni_switchedserviceinfo_object != NULLVAL)
        {
            /* Serialise Switched service info locator  */
            serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            serv_loc.loc.srv_ref = switched_service_info->switched_serv_loc.loc.srv_ref;
            status  = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                                   NAT_GET_OBJECT(env,
                                                                   jni_switchedserviceinfo_object,
                                                                   switched_serv_loc,
                                                                   "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                                                   &serv_loc);
            if (OK == status)
            {
                /* Serialise Switched service info locator  */
                serv_loc.loc.srv_ref = switched_service_info->original_serv_loc.loc.srv_ref;
                status  = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                                                       NAT_GET_OBJECT(env,
                                                                       jni_switchedserviceinfo_object,
                                                                       original_serv_loc,
                                                                       "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                                                       &serv_loc);
                if ((OK == status) && (0 != switched_service_info->audio_lang.lang[0]))
                {
                    memcpy(lang, switched_service_info->audio_lang.lang, LANG_CODE_STR_LEN);
                    jAudioLang = JavaStringFromCByteArray(env, lang);
                    jni_switchedserviceinfo_object = (JNI_SWITCHED_SERVICE_INFO_REF) NAT_GET_OBJREF(
                                      env, jobjSwitchedServiceInfoObject);
                    NAT_SET_OBJECT(env, jni_switchedserviceinfo_object, audio_lang, NAT_SIG_JSTRING, jAudioLang);
                    NAT_SET_LONG_FROM_CINT(env, jni_switchedserviceinfo_object, slot_end_time, switched_service_info->slot_end_time);
                }
                else if (OK == status)
                {
                    jni_switchedserviceinfo_object = (JNI_SWITCHED_SERVICE_INFO_REF) NAT_GET_OBJREF(
                                    env, jobjSwitchedServiceInfoObject);
                    NAT_SET_LONG_FROM_CINT(env, jni_switchedserviceinfo_object, slot_end_time, switched_service_info->slot_end_time);
                }
            }
        }
    }
        return status;
}

/* Converts a JNI_SWITCHED_SERVICE_INFO to SWITCHED_SERVICE_INFO structure */
static STATUS DeSerialiseSwitchedServiceInfoObj(_in_ NatEnv *env,
                                                _in_ jobject jobjSwitchedSrvObj,
                                 _out_ SWITCHED_SERVICE_INFO *switched_serv_info)
{
    STATUS status = ERROR;
    JNI_SWITCHED_SERVICE_INFO_REF jni_switched_serv_info = NULLVAL;
    jstring jTempString = 0;
    UBYTE lang[LANG_CODE_STR_LEN + 1] = {0};

    if ((switched_serv_info != NULL) && (env != NULL))
    {
         jni_switched_serv_info = (JNI_SWITCHED_SERVICE_INFO_REF)NAT_GET_OBJREF(env, jobjSwitchedSrvObj);
         if (jni_switched_serv_info != NULLVAL)
         {
             /* DeSerialise Switched service locator  */
             status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                                    NAT_GET_OBJECT(env,
                                                                    jni_switched_serv_info,
                                                                    switched_serv_loc,
                                                                    "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                                                    &(switched_serv_info->switched_serv_loc));
             if (status == OK)
             {
                 /* DeSerialise original service locator  */
                 status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                                       NAT_GET_OBJECT(env,
                                                                       jni_switched_serv_info,
                                                                       original_serv_loc,
                                                                       "Lcom/nds/core/epg/si/service/DVBServiceLocatorImpl;"),
                                                                       &(switched_serv_info->original_serv_loc));
                 switched_serv_info->slot_end_time = (ULONG)NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_switched_serv_info, slot_end_time));
                 jTempString = NAT_GET_OBJECT(env, jni_switched_serv_info, audio_lang, NAT_SIG_JSTRING);
                 if (jTempString != 0)
                 {
                     JavaStringToCDataArray(env, jTempString, switched_serv_info->audio_lang.lang, LANG_CODE_STR_LEN);
                 }
             }
         }
    }
    return status;
}
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

