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
*  File Name           :  natSIM.h                                            *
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
*  $Revision:   1.16  $$Author:   dipankard  $$Date:   Jun 04 2007 23:22:48  $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_SI_H_
#define _NAT_SI_H_

#define MAX_SIM_BUFFER      (255)

typedef struct _JNI_ENHANCED_SERVICE_FILTER_IMPL
{
    jobjectArray windowServiceFilterString;
    jintArray windowServiceFilterNetworkId;
    jobject windowServiceCategory;
    jobject serviceExclusionFilter;
    jlong windowDvbServiceTypeMask;
    jint windowStartChannelNumber;
    jint windowEndChannelNumber;
    jint windowNumberOfService;
    jint windowServiceGroupSortId;
    jint windowNetworkTypeFilterMask;
    jint windowFavouriteUserIDMask;
    jint windowOtherNetworkServiceSourceMask;
    jint windowServiceFilterMaskId;
    jint windowServiceFilterEITbit;
    jint windowSortType ;
    jint windowServiceEPGInfoBits;
    jint windowServiceFilterNetworkIdIncludeFlag;
    jint windowServiceFilterStringCriteria;
    jint windowAccessCriteriaType;
    jint windowServiceFilterUserListSource;
    jint windowServiceCATypeMask;
    jint windowDeliveryType;
    jint serviceCriteriaFlags;
}JNI_ENHANCED_SERVICE_FILTER_IMPL;

typedef struct _JNI_DVB_SERVICE_FILTER_IMPL
{
    jobjectArray windowServiceFilterString;
    jintArray windowServiceFilterNetworkId;
    jobject windowServiceCategory;
    jobject serviceExclusionFilter;
    jlong windowDvbServiceTypeMask;
    jint windowStartChannelNumber;
    jint windowEndChannelNumber;
    jint windowNumberOfService;
    jint windowServiceGroupSortId;
    jint windowNetworkTypeFilterMask;
    jint windowFavouriteUserIDMask;
    jint windowOtherNetworkServiceSourceMask;
    jint windowServiceFilterMaskId;
    jint windowServiceFilterEITbit;
    jint windowSortType ;
    jint windowServiceEPGInfoBits;
    jint windowServiceFilterNetworkIdIncludeFlag;
    jint windowServiceFilterStringCriteria;
    jint windowAccessCriteriaType;
    jint windowUserListSource;
    jint windowDvbCATypeMask;
    jint windowDeliveryType;
    jint serviceCriteriaFlags;
}JNI_DVB_SERVICE_FILTER_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DVB_SERVICE_FILTER_IMPL* JNI_DVB_SERVICE_FILTER_IMPL_REF;
#else
typedef jobject JNI_DVB_SERVICE_FILTER_IMPL_REF;
#endif
typedef struct
    _JNI_DVB_SERVICE_IMPL
{
        jobject svcLoc;
        jobject svcCategory;
        jint svcType;
        jint svcChannelNum;
        jint svcRating;
        jint svcContent;
        jint svcHiddenFlag;
        jint eitPFFlag;
        jint eitSchFlag;
        jint freeCaMode;
        jint userInfo;
        jint actualChannelNumber;
        jint isServiceAvailable;
    	jint deliveryTypeMask;
    	jint deliveryType;
        jint deliverySubType;
        jint deliverySubTypeMode;
    jboolean serviceEnabled;
} JNI_DVB_SERVICE_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DVB_SERVICE_IMPL* JNI_DVB_SERVICE_IMPL_REF;
#else
typedef jobject JNI_DVB_SERVICE_IMPL_REF;
#endif

typedef struct
    _JNI_DVB_EVENT_FILTER_IMPL
    {
        jobject windowEventCategory;
        jint windowStartTime;
        jint windowDuration;
        jint windowNumberOfEvents;
        jint windowEventFilterMaskId;
    } JNI_DVB_EVENT_FILTER_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DVB_EVENT_FILTER_IMPL* JNI_DVB_EVENT_FILTER_IMPL_REF;
#else
typedef jobject JNI_DVB_EVENT_FILTER_IMPL_REF;
#endif
/*
* GenericEventCategoryimpl and DVBEventCategoryimpl contains same member variables,
* so different structures are not required.
*/

typedef struct
    _JNI_GENERIC_EVENT_CATEGORY
    {
        jint eventCategory;
        jint eventCategoryMask;
    } JNI_GENERIC_EVENT_CATEGORY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_GENERIC_EVENT_CATEGORY* JNI_GENERIC_EVENT_CATEGORY_REF;
#else
typedef jobject JNI_GENERIC_EVENT_CATEGORY_REF;
#endif
typedef struct
_GENERIC_EVENT_CATEGORY
    {
        USHORT EventCategory;
        USHORT EventCategoryMask;
    } GENERIC_EVENT_CATEGORY;

typedef struct
    _JNI_DVB_SERVICE_CATEGORY_IMPL
    {
        jintArray serviceGenreList;
        jint      exclude;
        jint      matchAll;             
    }JNI_DVB_SERVICE_CATEGORY_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_DVB_SERVICE_CATEGORY_IMPL* JNI_DVB_SERVICE_CATEGORY_IMPL_REF;
#else
typedef jobject JNI_DVB_SERVICE_CATEGORY_IMPL_REF;
#endif
typedef struct
	_JNI_GRID_ENTRY
	{
        jobjectArray evtObject;
        jobject      evtList;
        jobject      svc;
	}JNI_GRID_ENTRY;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_GRID_ENTRY* JNI_GRID_ENTRY_REF;
#else
typedef jobject JNI_GRID_ENTRY_REF;
#endif
typedef struct
    _JNI_DVB_EVENT_IMPL
    {
        jobject dvbSvc;
        jobject evtLoc;
        jobject evtCategory;
        jobject evtName;
        jobject evtDesc;
        jstring thumbnailURL;
        jbyteArray epgInfoBits;
        jlong exhibitionTime;
        jint evtRating;
        jint evtContent;
        jint evtStratTime;
        jint evtDuration;
        jint evtType;
        jint evtHiddenFlag;
        jint evtRestartFlag;
        jint evtCatchupFlag;
        jint evtBlockedFlag;
        jint evtPPVFlag;
        jint evtFECMFlag;
        jint evtMultiLangFlag;
        jint evtAzEventType;
        jint isSeriesEvent;
        jint evtUserNibble;
/* Add new members for global search. */
        jint seriesId;
        jint price;
        jint starRating;
        jint yearOfRelease;
        jint contentSourcetype;
        jint programIdLinkedToDVBEvent;
    } JNI_DVB_EVENT_IMPL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_DVB_EVENT_IMPL* JNI_DVB_EVENT_IMPL_REF;
#else
typedef jobject JNI_DVB_EVENT_IMPL_REF;
#endif

typedef struct
	_JNI_LINKAGE_SERVICE
{
    jobject loc;
    jbyteArray descrData;
}JNI_LINKAGE_SERVICE;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_LINKAGE_SERVICE* JNI_LINKAGE_SERVICE_REF;
#else
typedef jobject JNI_LINKAGE_SERVICE_REF;
#endif
#ifdef FEATURE_NVOD
typedef struct
    _JNI_DVB_NVOD_TS_EVENT_IMPL
    {
        jobject evtLoc;
        jobject refEvent;
        jint evtContent;
        jint evtStratTime;
        jint evtDuration;
        jint evtHiddenFlag;
        jint evtCatchupFlag;
        jint evtBlockedFlag;
        jint evtPPVFlag;
        jint evtFECMFlag;
        jint evtMultiLangFlag;
        jint evtUserNibble;
    } JNI_DVB_NVOD_TS_EVENT_IMPL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_DVB_NVOD_TS_EVENT_IMPL* JNI_DVB_NVOD_TS_EVENT_IMPL_REF;
#else
typedef jobject JNI_DVB_NVOD_TS_EVENT_IMPL_REF;
#endif
#endif /* FEATURE_NVOD */

typedef struct
    _JNI_MOSAIC_SERVICE_INFO
    {
        jobject locator;
        jint numberOfHorizontalCells;
        jint numberOfVerticalCells;
        jboolean isEntryPt;
    }JNI_MOSAIC_SERVICE_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_MOSAIC_SERVICE_INFO* JNI_MOSAIC_SERVICE_INFO_REF;
#else
typedef jobject JNI_MOSAIC_SERVICE_INFO_REF;
#endif
#ifdef FEATURE_MOSAIC
typedef struct
    _JNI_MOSAIC_CELL
    {
        jobject mosaicServiceLocator;
        jobject locator;
        jint x;
        jint y;
        jint height;
        jint width;
        jint linkageType;
        jint presentationType;

    }JNI_MOSAIC_CELL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_MOSAIC_CELL* JNI_MOSAIC_CELL_REF;
#else
typedef jobject JNI_MOSAIC_CELL_REF;
#endif
typedef struct
    _JNI_MOSAIC_CELL_LOCATOR
    {
            jint left;
            jint right;
            jint cellId;
            jint up;
            jint down;
    }JNI_MOSAIC_CELL_LOCATOR;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_MOSAIC_CELL_LOCATOR* JNI_MOSAIC_CELL_LOCATOR_REF;
#else
typedef jobject JNI_MOSAIC_CELL_LOCATOR_REF;
#endif
#endif /* FEATURE_MOSAIC */


typedef struct
	_JNI_SI_QUERY_REQUEST_FILTER_IMPL
	{
        jobject         svcList;
        jobject         evtFilter;
        jint            offerId;
        jint            filterType;
        jint            windowStartIndex;
        jint            windowEndIndex;
        jint            eventListFlag;
        jint            scrollDirection;
	}JNI_SI_QUERY_REQUEST_FILTER_IMPL;

typedef struct
    _JNI_SERVICE_LIST_UPDATE_EVENT_IMPL
    {
        jint    source;
        jint    status;
        jint    tableMask;
    }JNI_SERVICE_LIST_UPDATE_EVENT_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SI_QUERY_REQUEST_FILTER_IMPL* JNI_SI_QUERY_REQUEST_FILTER_IMPL_REF;
typedef JNI_SERVICE_LIST_UPDATE_EVENT_IMPL* JNI_SERVICE_LIST_UPDATE_EVENT_IMPL_REF;
#else
typedef jobject JNI_SI_QUERY_REQUEST_FILTER_IMPL_REF;
typedef jobject JNI_SERVICE_LIST_UPDATE_EVENT_IMPL_REF;
#endif
typedef struct
    _JNI_SI_QUERY_STATUS
	{
        jint queryHandle;
        jint status;
	} JNI_SI_QUERY_STATUS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SI_QUERY_STATUS* JNI_SI_QUERY_STATUS_REF;
#else
typedef jobject JNI_SI_QUERY_STATUS_REF;
#endif
#ifdef FEATURE_EVENT_REPEAT_INFO
typedef struct
	_JNI_EVENT_REPEAT_INFO
	{
            jint  evtStartTime;
            jint  evtSvcId;
            jint  evtTsId;
            jint  evtOnId;
            jint  evtGenre;
            jint  evtUserNibble;
	}JNI_EVENT_REPEAT_INFO;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_EVENT_REPEAT_INFO* JNI_EVENT_REPEAT_INFO_REF;
#else
typedef jobject JNI_EVENT_REPEAT_INFO_REF;
#endif
#endif /*FEATURE_EVENT_REPEAT_INFO*/



typedef struct
    _JNI_RESTART_SERVICE_INFO
    {
        jint  isSupported;
        jint depth;
    }JNI_RESTART_SERVICE_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_RESTART_SERVICE_INFO * JNI_RESTART_SERVICE_INFO_REF;
#else
	typedef jobject JNI_RESTART_SERVICE_INFO_REF;
#endif

typedef struct
    _JNI_RESTART_EVENT_INFO
    {
        jint  isSupported;
    }JNI_RESTART_EVENT_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_RESTART_EVENT_INFO * JNI_RESTART_EVENT_INFO_REF;
#else
	typedef jobject JNI_RESTART_EVENT_INFO_REF;
#endif

typedef struct _JNI_SI_METADATA_REQUEST
{
    jobject reqParams;
    jobject filter;
    jobject listener;
    jobject handler;
    jintArray propetyArray;
    jlong reqHandle;
    jint requestType;
    /*because of padding jint being used*/
    jint reqInProgress;

}JNI_SI_METADATA_REQUEST;

typedef struct _JNI_SI_FILTER_DATA
{
    jobjectArray siFilterData;
    jintArray siFilterType;
} JNI_SI_FILTER_DATA;

typedef struct _JNI_SI_METEDATA
{
    jobject siData;
    jint property;
}JNI_SI_METEDATA;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_SI_METADATA_REQUEST* JNI_SI_METADATA_REQUEST_REF;
    typedef JNI_SI_FILTER_DATA* JNI_SI_FILTER_DATA_REF;
    typedef JNI_SI_METEDATA* JNI_SI_METEDATA_REF;
#else
    typedef jobject JNI_SI_METADATA_REQUEST_REF;
    typedef jobject JNI_SI_FILTER_DATA_REF;
    typedef jobject JNI_SI_METEDATA_REF;
#endif

#ifdef FEATURE_CHANNEL_SEGMENTATION
    /* Represents switched service info Object of Java Layer */
    typedef struct _JNI_SWITCHED_SERVICE_INFO
    {
        jobject switched_serv_loc;
        jobject original_serv_loc;
        jstring audio_lang;
        jlong slot_end_time;
    }JNI_SWITCHED_SERVICE_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_SWITCHED_SERVICE_INFO* JNI_SWITCHED_SERVICE_INFO_REF;
#else
    typedef jobject JNI_SWITCHED_SERVICE_INFO_REF;
#endif

    /* Represents PromoTextInfoImpl Object of Java Layer */
    typedef struct _JNI_PROMO_TEXT_INFO
    {
        jstring promoText;
        jstring langCode;
        jint    isPaymentDueDateEnabled;
        jint    isBalanceEnabled;
    } JNI_PROMO_TEXT_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PROMO_TEXT_INFO* JNI_PROMO_TEXT_INFO_REF;
#else
    typedef jobject JNI_PROMO_TEXT_INFO_REF;
#endif
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

STATUS NATSI_SerialiseGenericEventCategoryImplObj(NatEnv *env, jobject jObjEventCategoryImpl, UBYTE *genre_data);

STATUS NATSI_DeSerialiseGenericEventCategoryImplObj (NatEnv *env, jobject jObjDVBEventCategoryImpl, GENERIC_EVENT_CATEGORY* evt_category);

STATUS
    NATSI_DeSerialiseDVBServiceFilterImplObj(NatEnv *env, jobject jObjDVBServiceFilterImpl,
        DVB_SERVICE_FILTER *dvb_service_filter);

STATUS NATSI_SerialiseDVBServiceCategoryImplObj(NatEnv *env,
    jobject jObjDVBServiceCategoryImpl, DVB_SERVICE_GENRE_INFO *service_genre);

STATUS NATSI_DeSerialiseDVBServiceCategoryImplObj(NatEnv *env,
    jobject jObjDVBServiceCategoryImpl, DVB_SERVICE_GENRE_INFO *service_genre);
STATUS NATSI_DeSerialiseDVBEventImplObj(NatEnv *env, jobject jDVBEventImpl,
    GRID_EVENT_INFO  *evt_grid, LOCATOR *event_loc);

/* SI Manager */
#define NATSI_natSetSITableStatusListenerHandlerCallBack        \
        Java_com_nds_core_epg_si_SIManagerImpl_natSetSITableStatusListenerHandlerCallBack

#define NATSI_natSetUnAuthorizeSITableListenerHandlerCallBack		\
		Java_com_nds_core_epg_si_SIManagerImpl_natSetUnAuthorizeSITableListenerHandlerCallBack

#define NATSI_natSetBroadcasterNetworkTuneListenerHandlerCallback   \
        Java_com_nds_core_epg_si_SIManagerImpl_natSetBroadcasterNetworkTuneListenerHandlerCallback

#define NATSI_natSetSIQueryListenerHandlerCallback  \
        Java_com_nds_core_epg_si_SIManagerImpl_natSetSIQueryListenerHandlerCallback

#ifdef FEATURE_CHANNEL_SEGMENTATION
#define NATSI_natSetServiceTunebackStatusListenerHandlerCallback  \
        Java_com_nds_core_epg_si_SIManagerImpl_natSetServiceTunebackStatusListenerHandlerCallback

#define NATSI_natSetSwitchedServiceData \
        Java_com_nds_core_epg_si_SIManagerImpl_natSetSwitchedServiceData

#define NATSI_natGetPromoTextInfo \
        Java_com_nds_core_epg_si_PromoTextInfoImpl_natGetPromoTextInfo
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#define NATSI_natGetServiceLocatorFromChannelNumber             \
        Java_com_nds_core_epg_si_SIManagerImpl_natGetServiceLocatorFromChannelNumber

#define NATSI_natGetSITableLoadStatus                           \
        Java_com_nds_core_epg_si_SIManagerImpl_natGetSITableLoadStatus

#define NATSI_natGetLinkageService								\
		Java_com_nds_core_epg_si_SIManagerImpl_natGetLinkageService

#define NATSI_natSendSIQueryRequest								\
		Java_com_nds_core_epg_si_SIManagerImpl_natSendSIQueryRequest

/* DVB Service Implementation */
#define NATSI_natCreateDVBServiceListCache                      \
        Java_com_nds_core_epg_si_service_DVBServiceListImpl_natCreateDVBServiceListCache

#define NATSI_natDestoryDVBServiceListCache                     \
        Java_com_nds_core_epg_si_service_DVBServiceListImpl_natDestoryDVBServiceListCache

#define NATSI_natGetDVBServiceList                              \
        Java_com_nds_core_epg_si_service_DVBServiceListImpl_natGetDVBServiceList

#define NATSI_natIntializeDVBService                            \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natIntializeDVBService

#define NATSI_natIntializeDVBServiceEx                          \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natIntializeDVBServiceEx

#define NATSI_natGetDVBServiceName                              \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetDVBServiceName

#define NATSI_natPopulateDVBEServiceName                        \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natPopulateDVBEServiceName

#define NATSI_natGetDVBServiceDescription                       \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetDVBServiceDescription

#ifdef FEATURE_CHANNEL_LOGO
#define NATSI_natGetDVBServiceLogoURL                       \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetDVBServiceLogoURL
#endif /* FEATURE_CHANNEL_LOGO */

#define NATSI_natGetDVBServiceProviderName                      \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetDVBServiceProviderName

#define NATSI_natGetDVBServiceBlockedState                      \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetDVBServiceBlockedState

#define NATSI_natGetNetworkConfig                               \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetNetworkConfig

#define NATSI_natGetPrivateEPGInfoBits                              \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetPrivateEPGInfoBits

#define NATSI_natGetEPGPrivateInfo                              \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetEPGPrivateInfo

/* DVB Event implementation */
#define NATSI_natCreateDVBEventListCache                        \
        Java_com_nds_core_epg_si_event_DVBEventListImpl_natCreateDVBEventListCache

#define NATSI_natDestoryDVBEventListCache                       \
        Java_com_nds_core_epg_si_event_DVBEventListImpl_natDestoryDVBEventListCache

#define NATSI_natGetDVBEventList                                \
        Java_com_nds_core_epg_si_event_DVBEventListImpl_natGetDVBEventList

#define NATSI_natGetDVBEventDescription                         \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natGetDVBEventDescription

#define NATSI_natPopulateDVBEventDescription	\
	Java_com_nds_core_epg_si_event_DVBEventImpl_natPopulateDVBEventDescription

#define NATSI_natGetDVBEventLongDescription                     \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natGetDVBEventLongDescription

#ifdef FEATURE_EXT_EVENT_INFO
#define NATSI_natGetDVBExtendedEventDescription	\
Java_com_nds_core_epg_si_event_DVBEventImpl_natGetDVBExtendedEventDescription

#define NATSI_natGetDVBExtendedEventDescriptionCharset	\
Java_com_nds_core_epg_si_event_DVBEventImpl_natGetDVBExtendedEventDescriptionCharset

#endif /*FEATURE_EXT_EVENT_INFO*/
#define NATSI_natGetDVBEventName                                \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natGetDVBEventName

#define NATSI_natPopulateDVBEventName	\
	Java_com_nds_core_epg_si_event_DVBEventImpl_natPopulateDVBEventName

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
#define NATSI_natGetLinkedContentIdentifier                              \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natGetLinkedContentIdentifier
#endif
#define NATSI_natIntializeDVBEvent                              \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natIntializeDVBEvent

#define NATSI_natGetEPGInfoBits                                 \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natGetEPGInfoBits

#define NATSI_natGetDVBEventRecordReplayControlInfo                      \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natGetDVBEventRecordReplayControlInfo

#ifdef FEATURE_EVENT_REPEAT_INFO
/*DVB  Event re-telecast Info implementation */
#define NATSI_natCreateDVBEventRepeatInfoListCache				\
		Java_com_nds_core_epg_si_event_DVBEventRepeatInfoListImpl_natCreateDVBEventRepeatInfoListCache

#define NATSI_natGetDVBEventRepeatInfoList						\
		 Java_com_nds_core_epg_si_event_DVBEventRepeatInfoListImpl_natGetDVBEventRepeatInfoList
#endif/*FEATURE_EVENT_REPEAT_INFO*/

#ifdef FEATURE_NVOD
/* DVB NVOD Event implementation */
#define NATSI_natCreateDVBNVODTsEventListCache                  \
        Java_com_nds_core_epg_si_event_DVBNvodTsEventListImpl_natCreateDVBNVODTsEventListCache

#define NATSI_natGetDVBNVODTsEventList                          \
        Java_com_nds_core_epg_si_event_DVBNvodTsEventListImpl_natGetDVBNVODTsEventList

#define NATSI_natDestoryDVBNVODTsEventListCache                 \
        Java_com_nds_core_epg_si_event_DVBNvodTsEventListImpl_natDestoryDVBNVODTsEventListCache

#define NATSI_natIntializeDVBNvodTsEvent                        \
        Java_com_nds_core_epg_si_event_DVBNvodTsEventImpl_natIntializeDVBNvodTsEvent
#endif /* FEATURE_NVOD */

#ifdef FEATURE_MOSAIC
/* Mosaic */

#define NATSI_natGetMosaicCell                                  \
        Java_com_nds_core_epg_si_service_MosaicCellImpl_natGetMosaicCell

#define NATSI_natCreateMosaicCellList                           \
        Java_com_nds_core_epg_si_service_MosaicCellListImpl_natCreateMosaicCellList

#define NATSI_natGetMosaicCellList                              \
        Java_com_nds_core_epg_si_service_MosaicCellListImpl_natGetMosaicCellList

#define NATSI_natMosaicInit                                     \
        Java_com_nds_core_epg_si_service_MosaicServiceInfoImpl_natMosaicInit

#define NATSI_natSetMosiacCellComponent                         \
        Java_com_nds_core_epg_si_service_MosaicCellImpl_natSetMosiacCellComponent

#endif /* FEATURE_MOSAIC */

#define NATSI_natCreateGridSIDataListCache						\
		Java_com_nds_core_epg_si_event_GridSIDataListImpl_natCreateGridSIDataListCache

#define NATSI_natDestroyGridSIDataListCache						\
		Java_com_nds_core_epg_si_event_GridSIDataListImpl_natDestroyGridSIDataListCache

#define NATSI_natFillGridSIDataListCache							\
		Java_com_nds_core_epg_si_event_GridSIDataListImpl_natFillGridSIDataListCache

#define NATSI_natCancelSIQuery								\
			Java_com_nds_core_epg_si_SIManagerImpl_natCancelSIQuery


#define NATSI_natSetDVBEventNativeFinalizer                              \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natSetDVBEventNativeFinalizer

#define NATSI_natDVBEventFinalizer               \
        Java_com_nds_core_epg_si_event_DVBEventImpl_natDVBEventFinalizer
#define NATSI_natSetDVBEventLocatorNativeFinalizer                              \
        Java_com_nds_core_epg_si_event_DVBEventLocatorImpl_natSetDVBEventLocatorNativeFinalizer

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
#define NATSI_natAddServiceToFavourite								\
		Java_com_nds_core_epg_si_service_DVBServiceImpl_natAddServiceToFavourite

#define NATSI_natIsStoredOtherNetworkService								\
		Java_com_nds_core_epg_si_service_DVBServiceImpl_natIsStoredOtherNetworkService
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_EIT_CACHE_IN_FLASH
#define NATSI_natSetEITStorageStatusListenerHandlerCallback			\
		Java_com_nds_core_epg_si_SIManagerImpl_natSetEITStorageStatusListenerHandlerCallback

#define NATSI_natInitiateEITStorage									\
		Java_com_nds_core_epg_si_SIManagerImpl_natInitiateEITStorage
#endif /*FEATURE_EIT_CACHE_IN_FLASH*/

#define NATSI_natHandleUpdateStatus                        \
        Java_com_nds_core_epg_si_SIManagerImpl_natHandleUpdateStatus

#define NATSI_natGetFirstBroadcasterNetworkService         \
		Java_com_nds_core_epg_si_SIManagerImpl_natGetFirstBroadcasterNetworkService

#define NATSI_natGetBroadcasterNetworkService         \
		Java_com_nds_core_epg_si_SIManagerImpl_natGetBroadcasterNetworkService

#define NATSI_natSetEITscScanStatusListenerHandlerCallback \
        Java_com_nds_core_epg_si_SIManagerImpl_natSetEITscScanStatusListenerHandlerCallback

#define NATSI_natEITscScanStart \
        Java_com_nds_core_epg_si_SIManagerImpl_natEITscScanStart

#define NATSI_natEITscScanStop \
        Java_com_nds_core_epg_si_SIManagerImpl_natEITscScanStop

#define NATSI_natGetStreamContent \
        Java_com_nds_core_epg_si_SIManagerImpl_natGetStreamContent

#define NATSI_natGetComponentType \
        Java_com_nds_core_epg_si_SIManagerImpl_natGetComponentType

#define NATSI_natGetMaxServiceGenreListSize \
        Java_com_nds_core_epg_si_service_DVBServiceCategoryImpl_natGetMaxServiceGenreListSize

/*Create and get linkage services cache*/
#define NATSI_natCreateLinkageServicesCache								\
		Java_com_nds_core_epg_si_SIManagerImpl_natCreateLinkageServicesCache

#define NATSI_natGetLinkageServices					\
		Java_com_nds_core_epg_si_SIManagerImpl_natGetLinkageServices

#define NATSI_natSetServiceListUpdateCallback \
    Java_com_nds_core_epg_si_SIManagerImpl_natSetServiceListUpdateCallback

#define NATSI_natGetRestartServiceInfo \
    Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetRestartServiceInfo

#define NATSI_natIsBroadcasterNetworkService \
		Java_com_nds_core_epg_si_service_DVBServiceImpl_natIsBroadcasterNetworkService

#define NATSI_natSend \
    Java_com_nds_core_epg_si_metadata_SIMetadataRequestImpl_natSend

#define NATSI_natCancel \
    Java_com_nds_core_epg_si_metadata_SIMetadataRequestImpl_natCancel

#define NATSI_natGetExtendedSynopsis \
    Java_com_nds_core_epg_si_metadata_SIMetadataListImpl_natGetExtendedSynopsis

#define NATSI_natGetEventCatchUpProperty \
    Java_com_nds_core_epg_si_event_DVBEventImpl_natGetEventCatchUpProperty

#define NATSI_natGetServiceListUpdateStatus \
    Java_com_nds_core_epg_si_SIManagerImpl_natGetServiceListUpdateStatus

#define NATSI_natGetRestartEventInfo \
    Java_com_nds_core_epg_si_event_DVBEventImpl_natGetRestartEventInfo

#define NATSI_natIsCatchupAvailable \
    Java_com_nds_core_epg_si_service_DVBServiceImpl_natIsCatchupAvailable

#define NATSI_natGetServiceCAStatus \
    Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetServiceCAStatus

#ifdef FEATURE_CHANNEL_SEGMENTATION
#define NATSI_natGetSwitchedServiceInfo \
    Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetSwitchedServiceInfo
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

#define NATSI_natIsTimeshiftAvailable \
    Java_com_nds_core_epg_si_service_DVBServiceImpl_natIsTimeshiftAvailable

#define NATSI_natIsServiceListAvailable \
    Java_com_nds_core_epg_si_SIManagerImpl_natIsServiceListAvailable

#define NATSI_natGetAlternateServiceRef \
    Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetAlternateServiceRef

#define NATSI_natIsServiceBlockedByServiceCategory                      \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natIsServiceBlockedByServiceCategory

#endif /*  _NAT_SI_H_ */

