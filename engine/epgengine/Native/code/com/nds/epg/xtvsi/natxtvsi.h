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
*  Task/Module Name    :  Native part of XTV SI Module                        *
*  File Name           :  natXTVSIM.h                                         *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG XTV SI                   *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.6.1.2  $$Author:   barathirajab  $$Date:   Jun 13 2007 14:58:10  $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_XTVSI_H_
#define _NAT_XTVSI_H_

typedef enum
    _RECORD_TIME_INFO
    {
        RECORD_TIME_INFO_START_TIME = 0,
        RECORD_TIME_INFO_DURATION   = 1
    } RECORD_TIME_INFO;

typedef enum
    _DISK_RECORD_INFO
    {
        DISK_RECORD_INFO_ESTIMATED_SIZE     = 0,
        DISK_RECORD_INFO_ACUTAL_SIZE        = 1,
        DISK_RECORD_INFO_PARTION_TYPE       = 2,
        DISK_RECORD_INFO_STORE_TYPE         = 3,
        DISK_RECORD_INFO_SET_PARTION_TYPE   = 4,
        DISK_RECORD_INFO_SET_STORE_TYPE     = 5,
        DISK_RECORD_INFO_ARCHIVED           = 6
    } DISK_RECORD_INFO;


typedef enum
    _EVENT_STATUS_INFO
    {
        EVENT_STATUS_INFO_GENERAL           = 0,
        EVENT_STATUS_INFO_RECORD            = 1,
        EVENT_STATUS_INFO_REMIND            = 2,
        EVENT_STATUS_INFO_RECORD_REASON     = 3,
        EVENT_STATUS_INFO_VIEWING           = 4,
        EVENT_STATUS_INFO_FULLY_VIEWED 		= 5,
        EVENT_STATUS_COPY_PROPERTY          = 6,
        EVENT_STATUS_COPIED                 = 7,
        EVENT_BOOKING_TYPE                  = 8,
        EVENT_LAST_PLAYED_POSITION          = 9
    } EVENT_STATUS_INFO;

typedef enum
    _TARGET_TYPE
    {
        TARGET_TYPE_LOCAL_PVR               = 1,
        TARGET_TYPE_HOME_NETWORK_PVR        = 2
    } TARGET_TYPE;

typedef struct
    _JNI_BOOKING_INFORMATION
    {
        jint evtRecordStatus;
        jint evtBookingType;
        jint evtReasonCode;
        jboolean evtViewedStatus;
    } JNI_BOOKING_INFORMATION;


#ifndef FEATURE_STANDARD_JNI
	typedef JNI_BOOKING_INFORMATION * JNI_BOOKING_INFORMATION_OBJREF;
#else
	typedef jobject JNI_BOOKING_INFORMATION_OBJREF;
#endif


typedef struct
    _JNI_XTV_EVENT_IMPL
    {
        jobject    evtLoc;
        jobject    evtCategory;
        jobject    evtNameDvbStr;
        jobject    parentLoc;
        jstring    thumbnailURL;
        jstring    evtName;
        jlong      evtBookingPriority;
        jlong      finalExpirationDate;
        jlong      expirationDate     ;
        jlong      exhibitionTime;
        jint       evtRating;
        jint       evtContent;
        jint       evtStratTime;
        jint       evtBookingTime;
        jint       evtDuration;
        jint       evtType ;
        jint       evtPPVFlag;
        jint       evtFECMFlag;
        jint       evtBookingType     ;
        jint       isSeriesEvent      ;
        jint       eventResolutionType;
        jint       evtStatus;
        jint       contentStatus;
        jint       recordStartTime;
        jint       recordDuration;
        jint       episodeNumber;
        jint       seasonNumber;
        jint       evtUserNibble	    ;
        jint       evtServiceType; /* TV/Radio type */
        jint       evtUTCOffset		;
        jint       price;
        jint       starRating;
        jint       yearOfRelease;
        jint       contentSourcetype;
        jint       diskStoreType;
        jint       diskEstimatedSize;
        jint       diskRecordSize;
        jint       offerType;
        jint       recordReasonCode;
        /* Because of Java padding issue, it is defined as jint
        event though in java layer these are boolean. */
        jint       isCACompatible;
        jint       isViewed;
        jobject    serviceLocator;
        jstring    evtChannelName;
        jbyteArray epgInfoBits;
        jint       evtHiddenFlag      ;
        jint       evtBlockedFlag     ;
        jint       evtMultiLangFlag   ;
        jint       evtSvcChannelNumber;
        jint       seriesId;
        jint       dvbServiceType; /* DVB service type */
        jint       evtCatchupFlag;
        jint       evtSeriesLinked; /* 'evtSeriesLinked' indicates the event is part active series or not */
    } JNI_XTV_EVENT_IMPL;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_XTV_EVENT_IMPL * JNI_XTV_EVENT_IMPL_OBJREF;
#else
    typedef jobject JNI_XTV_EVENT_IMPL_OBJREF;
#endif


/* PDL Changes */


typedef struct
    _JNI_PDL_EVENT_IMPL
    {
        jobject     evtLoc;
        jobject     evtCategory;
        jobject     evtNameDvbStr;
        jobject     parentLoc;
        jstring     thumbnailURL;
        jstring     evtName;
        jlong       evtBookingPriority;
        jlong       finalExpirationDate;
        jlong       expirationDate     ;
        jlong       exhibitionTime;
        jint        evtRating;
        jint        evtContent;
        jint        evtStratTime;
        jint        evtBookingTime	;
        jint        evtDuration	;
        jint        evtType;
        jint        evtPPVFlag;
        jint        evtFECMFlag;
        jint        evtBookingType	;
        jint        isSeriesEvent;
        jint        eventResolutionType;
        jint        evtStatus;
        jint        contentStatus;
        jint        recordStartTime;
        jint        recordDuration;
        jint        episodeNumber;
        jint        seasonNumber;
        jint        evtUserNibble;
        jint        evtServiceType;
        jint        evtUTCOffset		;
        jint        price;
        jint        starRating;
        jint        yearOfRelease;
        jint        contentSourcetype;
        jint        diskStoreType;
        jint        diskEstimatedSize;
        jint        diskRecordSize;
        jint        offerType;
        jint        recordReasonCode;

        /* Because of Java padding issue, it is defined as jint
        event though in java layer these are boolean. */
        jint        isCACompatible;
        jint        isViewed;
        jstring     contentURL;
        jlong       evtCatchupStartTime;
        jint        contentType;
        jint        progressivePlaybackOption;
        jint        recordReason;
        jint        suspendedReasonCode;
    } JNI_PDL_EVENT_IMPL;
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PDL_EVENT_IMPL * JNI_PDL_EVENT_IMPL_OBJREF;
#else
    typedef jobject JNI_PDL_EVENT_IMPL_OBJREF;
#endif

typedef struct _JNI_ASSET_INFO {

    jbyteArray epgInfoBits;
    jint    rank;
    jint    endTime;
    jint    groupType;

} JNI_ASSET_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_ASSET_INFO * JNI_ASSET_INFO_OBJREF;
#else
    typedef jobject JNI_ASSET_INFO_OBJREF;
#endif

typedef struct
    _JNI_IP_EVENT_IMPL
    {
        jobjectArray classificationKeys;
        jobject     evtLoc;
        jobject     evtCategory;
        jobject     assetInfo;
        jobject     parentLoc;
        jbyteArray  assetID;
        jbyteArray  fECM;
        jbyteArray  eventPrivateData;
        jstring     evtName;
        jstring     offerTitle;
        jstring     evtDescription;
        jstring     evtUrl;
        jstring     oecmURL;
        jstring     thumbnailURL;
        jstring     extEventInfo;
        jstring     episodeTitle;
        jstring     currencySymbol;
        jstring     priceStr; /*Dummy price string added for JNI Mapping*/
        jstring     cmdcContentLocator;
        jstring     billboardURL;
        jlong       catchupEventStartTime;
        jlong       exhibitionTime;
        jint        evtProgID;
        jint        groupProgID;
        jint        evtDuration;
        jint        seriesID;
        jint        evtEstimatedSize;
        jint        evtContentType;
        jint        evtIsSeries;
        jint        evtRating;
        jint        evtContent;
        jint        evtStartTime;
        jint        evtType;
        jint        evtCatID;
        jint        evtDiskExpectedSize;
        jint        eventResolutionType;
        jint        evtUserNibble;
        jint        price;
        jint        starRating;
        jint        yearOfRelease;
        jint        contentSourceType;
        jint        evtClassificationID;
        jint        episodeNumber;
        jint        seasonNumber;
    }JNI_IP_EVENT_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_IP_EVENT_IMPL * JNI_IP_EVENT_IMPL_OBJREF;
#else
	typedef jobject JNI_IP_EVENT_IMPL_OBJREF;
#endif




/* PDL Changes - END */

typedef enum
    _JNI_XTV_EVENT_TYPE
    {
        JNI_XTV_EVENT_TYPE_DVB_EVENT        = 1,
        JNI_XTV_EVENT_TYPE_DVB_REF_EVENT    = 2,
        JNI_XTV_EVENT_TYPE_DVB_TS_EVENT     = 3,
        JNI_XTV_EVENT_TYPE_DVB_MANUAL_EVENT = 4
    } JNI_XTV_EVENT_TYPE;


typedef struct
    _JNI_BOOKING_OPTION_IMPL
    {
        jobject     ppvData                 ;
        jobject     auxPpvData ;
        jobject     folder;
        jstring     manualRecordTitle          ;
        jlong       bookingPriority         ;
        jlong       finalExpirationDate        ;
        jint        recordStartTime      ;
        jint        recordDuration       ;
        jint        diskStoreType              ;
        jint        bookingType                ;
        jint        diskPartionType            ;
        jint        copyToDevice               ;
        jint        isPlaybackAllowed;
        jint        manualRecordFrequency      ;
        jint        manualRecordEndTime        ;
        jint        numberOfRecordingsOnDisk   ;
        jint        autoDeleteAllowed   ;
        jint        manualRecordSelectDays     ;
        jint        offerType;
        jint        targetType;
    } JNI_BOOKING_OPTION_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_BOOKING_OPTION_IMPL * JNI_BOOKING_OPTION_IMPL_OBJREF;
#else
	typedef jobject JNI_BOOKING_OPTION_IMPL_OBJREF;
#endif


typedef struct _JNI_XTV_EVENT_FILTER_IMPL
{
    jintArray epgInfoMask;
    jobject eventCategory;
    jobject siLocator;
    jobject xtvLocator;
    jobject locator;
    jobject folder;
    jobject serviceFilter;
    jobject collectionNameDvbStr;
    jlong UCRID;
    jint startTime;
    jint duration;
    jint numberOfEvents;
    jint xtvFilterType;
    jint sortType;
    jint conflictType;
    jint filterMaskId;
    jint signUpId;
    jint recordStatusMask;
/*CQ653105 byte and boolean datatype have padding Issue in JNI,
we need to read in group of 4 bytes.*/
    jint includeCurrentLocator;
    jint order;
    jint checkUCRIDExpiry;
    jint negateEventCategory;
    jint collectionTypeMask;
    jint viewedFlag;
    jint eventQueryTypeMask;
    jint negateEpgInfoMask;
} JNI_XTV_EVENT_FILTER_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_XTV_EVENT_FILTER_IMPL * JNI_XTV_EVENT_FILTER_IMPL_OBJREF;
#else
	typedef jobject JNI_XTV_EVENT_FILTER_IMPL_OBJREF;
#endif


typedef enum
    _JNI_CONFLICT_OPERATION_TYPE
    {
        JNI_CONFLICT_OPERATION_TYPE_ISRESOLVED          = 0,
        JNI_CONFLICT_OPERATION_TYPE_OPEN_SESSION        = 1,
        JNI_CONFLICT_OPERATION_TYPE_RELEASE_IDENTIFIER  = 2,
        JNI_CONFLICT_OPERATION_TYPE_CLOSE_SESSION       = 3,
        JNI_CONFLICT_OPERATION_TYPE_CHECK_RESOLUTION    = 4,
        JNI_CONFLICT_OPERATION_TYPE_RESET_RESOLUTION    = 5
    } JNI_CONFLICT_OPERATION_TYPE;


typedef struct
    _JNI_XTV_COLLECTION_INFO
    {
        jobject serviceLocator;
        jobject collectionNameDvbStr;
        jlong expirationDate;
        jlong startExtension;
        jlong endExtension;
        jint  recordStartTime;
        jint  recordDuration;
        jint  signupId;
        jint  seriesId;
        jint  maxRecordedSeriesEvents;
        jint  diskStoringType;
        jint  collectionType;
        jint  numOfRecordedEvents;
        jint  maxParentalRating;
        jint collectionQueryType;
        jboolean areSecondaryPropertiesLoaded;
        jboolean isAnyBookingPropertyUpdated;
    }JNI_XTV_COLLECTION_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_XTV_COLLECTION_INFO * JNI_XTV_COLLECTION_INFO_OBJREF;
#else
	typedef jobject JNI_XTV_COLLECTION_INFO_OBJREF;
#endif

/*
typedef struct
    _JNI_CONFLICT_INFO
    {
        jint jConflictIdentifier;
        jint jConflictType;
        jint jConflictReason;
    }JNI_CONFLICT_INFO;*/

typedef struct
    _JNI_CONFLICT_INFO
    {
        jint conflictIdentifier;
        jint conflictType;
        jint conflictReason;
    }JNI_CONFLICT_INFO;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_CONFLICT_INFO* JNI_CONFLICT_INFO_REF;
#else
typedef jobject JNI_CONFLICT_INFO_REF;
#endif


/* PPV History*/
typedef struct _JNI_HISTORY_INFO_FILTER_IMPL
{
    jint jContentTypeMask;
    jint jViewType;
    jint jMaxRecordCount;
    jint entitlementType;
    jint jexpirationStatus;
} JNI_HISTORY_INFO_FILTER_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_HISTORY_INFO_FILTER_IMPL * JNI_HISTORY_INFO_FILTER_IMPL_OBJREF;
#else
	typedef jobject JNI_HISTORY_INFO_FILTER_IMPL_OBJREF;
#endif

typedef struct _JNI_HEP_HISTORY_INFO_FILTER
{
    jobject historyInfoFilterObj;
    jstring jURI;       /* History query string */
    jint jHistoryType;  /* History type domain or device */
} JNI_HEP_HISTORY_INFO_FILTER;

typedef struct _JNI_HISTORY_INFO
{
    jobject eventNameWithDVBEncoding;
    jobject parsedEventNameWithDVBEncoding;
    jbooleanArray exPurchaseData; /*From NVRAM*/
    jstring eventName; /*From NVRAM*/
    jstring parsedEventName; /*From NVRAM*/
    jstring price; /*From NVRAM*/
    jstring contentIdentifier; /* From NVRAM*/
    jlong expirationDate; /*From CARD*/
    jlong purchaseDate; /*From CARD*/
    jint programeID; /*From NVRAM*/
    jint catalogID; /*From NVRAM*/
    jint contentType; /*From NVRAM*/
    jint viewed;/*From CARD*/
    jint slotNumber; /*NVRAM /card slot number */
} JNI_HISTORY_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_HISTORY_INFO * JNI_HISTORY_INFO_OBJREF;
#else
	typedef jobject JNI_HISTORY_INFO_OBJREF;
#endif

typedef struct _JNI_HEP_HISTORY_INFO
{
    jobject jEventNameWithDVBEncoding;
    jobject jParsedEventNameWithDVBEncoding;
    jbyteArray jExPurchaseData;
    jstring jEventName;
    jstring jParsedEventName;
    jstring jPrice;
    jstring contentIdentifier; /* From NVRAM*/
    jlong jExpirationDate;
    jlong jPurchaseDate;
    jint jProgramID;
    jint jCatalogID;
    jint jContentType;
    jint jViewed;
    jint jSlotNumber;
    jstring jDeviceID;
    jstring jPurchaseID;
    jstring jStartDate;
    jstring jPurchaseDateEx;
    jstring jExpirationDateEx;
    jstring jAuthorizationType;
    jlong jOfferID;
    jint jIdType;
    jint jPurchaseStatus;
    jint jSmsID;
    jint jPaymentType;
 } JNI_HEP_HISTORY_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_HEP_HISTORY_INFO * JNI_HEP_HISTORY_INFO_OBJREF;
#else
    typedef jobject JNI_HEP_HISTORY_INFO_OBJREF;
#endif

typedef struct _JNI_XTV_COLLECTION_FILTER
{
    jobject eventCategory;
    jobject serviceFilter;
    jintArray epgInfoMask;
    jint   collectionType;
    jint   sortType;
    jint   minimumNumOfRecordedEpisodes;
    jint   collectionListFilterMaskId;
    jint   negation;
    jint   collectionQueryType;
}JNI_XTV_COLLECTION_FILTER;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_XTV_COLLECTION_FILTER * JNI_XTV_COLLECTION_FILTER_OBJREF;
#else
	typedef jobject JNI_XTV_COLLECTION_FILTER_OBJREF;
#endif

typedef struct _JNI_SIDELOAD_INFO
{
    jobject evtLoc;
    jint    transcodeState;
    jint    transferState;
}JNI_SIDELOAD_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_SIDELOAD_INFO * JNI_SIDELOAD_INFO_OBJREF;
#else
    typedef jobject JNI_SIDELOAD_INFO_OBJREF;
#endif

typedef struct _JNI_XTV_CANCEL_OPTION
{
    jint   deleteType;
    jint   preference;
    jint   targetType;
    jint   isExplicit;
}JNI_XTV_CANCEL_OPTION;

typedef struct _JNI_XTV_DISK_STORE_OPTION
{
	jint diskStoreType;
	jint diskEventType;
	jint explicitBooking;
}JNI_XTV_DISK_STORE_OPTION;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_XTV_CANCEL_OPTION * JNI_XTV_CANCEL_OPTION_OBJREF;
#else
    typedef jobject JNI_XTV_CANCEL_OPTION_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_XTV_DISK_STORE_OPTION * JNI_XTV_DISK_STORE_OPTION_OBJREF;
#else
    typedef jobject JNI_XTV_DISK_STORE_OPTION_OBJREF;
#endif


typedef struct _JNI_CONTENT_OFFSET_INFO
{
    jint offsetType;
    jint offsetValue;/* time offset in msec duration */
}JNI_CONTENT_OFFSET_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_CONTENT_OFFSET_INFO * JNI_CONTENT_OFFSET_INFO_OBJREF;
#else
    typedef jobject JNI_CONTENT_OFFSET_INFO_OBJREF;
#endif


/* XTV SI Manager */
#define NATXTVSI_natSetXTVEventStatusListenerHandlerCallBack    \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetXTVEventStatusListenerHandlerCallBack

#define NATXTVSI_natSetReminderListenerHandlerCallBack          \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetReminderListenerHandlerCallBack

#define NATXTVSI_natSetRecordListenerHandlerCallBack            \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetRecordListenerHandlerCallBack

#define NATXTVSI_natBookEvent                                   \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natBookEvent

#define NATXTVSI_natBookOnceManualRecord                        \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natBookOnceManualRecord
#define NATXTVSI_natSaveRBRecordingEvent                        \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSaveRBRecordingEvent

#define NATXTVSI_natCommitBookedXTVEvent                        \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natCommitBookedXTVEvent

#define NATXTVSI_natCancelXTVEvent                              \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natCancelXTVEvent

#define NATXTVSI_natCancelGroupEvent                              \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natCancelGroupEvent

#define NATXTVSI_natIsUserRecordingScheduled					\
		Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natIsUserRecordingScheduled

#define NATXTVSI_natSetDiskStoreTypeForGroup                            \
	    Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetDiskStoreTypeForGroup

/* PDL Changes */
#define NATXTVSI_natBookIPEvent                               \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natBookIPEvent
/* PDL Changes - END */

/* XTV Event List implementation */
#define NATXTVSI_natCreateXTVEventListCache                     \
        Java_com_nds_core_epg_xtvsi_XTVEventListImpl_natCreateXTVEventListCache

#define NATXTVSI_natDestoryXTVEventListCache                    \
        Java_com_nds_core_epg_xtvsi_XTVEventListImpl_natDestoryXTVEventListCache

#define NATXTVSI_natGetXTVEventList                             \
        Java_com_nds_core_epg_xtvsi_XTVEventListImpl_natGetXTVEventList

#define NATXTVSI_natGetActualEventListSize                             \
        Java_com_nds_core_epg_xtvsi_XTVEventListImpl_natGetActualEventListSize

/* XTV Event implementation */
#define NATXTVSI_natIntializeXTVEvent                           \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natIntializeXTVEvent

#define NATXTVSI_natGetXTVEventScheduleServiceName              \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natGetXTVEventScheduleServiceName

#define NATXTVSI_natPopulateXTVEventScheduleServiceName         \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natpopulateXTVEventScheduleServiceName

#define NATXTVSI_natSetEventBookingAccepted	\
		Java_com_nds_core_epg_xtvsi_XTVEventImpl_natSetEventBookingAccepted

#define NATXTVSI_natGetRestartEventInfo \
    Java_com_nds_core_epg_xtvsi_XTVEventImpl_natGetRestartEventInfo

/* Disk Event implementation */

#define NATXTVSI_natGetXTVEventName                             \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventName

#define NATXTVSI_natGetXTVEventNameLang                             \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventNameLang

#define NATXTVSI_natGetParsedXTVEventName                             \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetParsedXTVEventName

#define NATXTVSI_natPopulateXTVEventName                             \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natPopulateXTVEventName

#if ((defined FEATURE_EPGE_UPNP_DEVICE_SETTINGS) || (defined FEATURE_MR_DVR_SERVER))
#define NATXTVSI_natIsPlayingRemotely                             \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natIsPlayingRemotely
#endif

#define NATXTVSI_natIsContentAvailable                        \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natIsContentAvailable

#define NATXTVSI_natGetXTVEventChapterNumber                            \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natGetXTVEventChapterNumber

#define NATXTVSI_natGetOPPVEventIdentifier                            \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natGetOPPVEventIdentifier

#define NATXTVSI_natGetXTVEventDescription                      \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventDescription

#define NATXTVSI_natPopulateXTVEventDescription	\
	Java_com_nds_core_epg_xtvsi_DiskEventImpl_natPopulateXTVEventDescription

#define NATXTVSI_natGetXTVEventLongDescription                  \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventLongDescription

#ifdef FEATURE_EXT_EVENT_INFO
#define NATXTVSI_natGetXTVExtendedEventDescription		\
	Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVExtendedEventDescription

#define NATXTVSI_natGetXTVExtendedEventDescriptionCharset	\
	Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVExtendedEventDescriptionCharset

#endif /*FEATURE_EXT_EVENT_INFO*/

#define NATXTVSI_natSetXTVEventDiskInfo                         \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetXTVEventDiskInfo

#define NATXTVSI_natGetXTVEventStatusInfo                       \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventStatusInfo

#define NATXTVSI_natGetXTVEventRecordTimeInfo                   \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventRecordTimeInfo

#define NATXTVSI_natGetXTVEventDiskInfo                         \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventDiskInfo

#define NATXTVSI_natSetXTVEventCopyPoperty                      \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetXTVEventCopyPoperty

#define NATXTVSI_natIsBookedEventAccepted \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natIsBookedEventAccepted

#define NATXTVSI_natUpdatePrimeTimeBookingType \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natUpdatePrimeTimeBookingType

#define NATXTVSI_natSetXTVEventBookingType                      \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetXTVEventBookingType

#define NATXTVSI_natGetEventPrivateData                      \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetEventPrivateData

/* XTV EventLocator Api's */
#define NATXTVSI_natGetXTVEventLocator                          \
        Java_com_nds_core_epg_xtvsi_XTVEventLocatorImpl_natGetXTVEventLocator

#define NATXTVSI_natGetXTVEventLocatorType                      \
        Java_com_nds_core_epg_xtvsi_XTVEventLocatorImpl_natGetXTVEventLocatorType

#ifdef FEATURE_BOOKMARKS

#define NATXTVSI_natCreateBookmarkListCache						\
		Java_com_nds_core_epg_xtvsi_BookmarkListImpl_natCreateBookmarkListCache

#define	NATXTVSI_natGetBookmarkList								\
		Java_com_nds_core_epg_xtvsi_BookmarkListImpl_natGetBookmarkList

#define NATXTVSI_natAddBookmark									\
		Java_com_nds_core_epg_xtvsi_XTVEventImpl_natAddBookmark

#define NATXTVSI_natDeleteBookmark								\
		Java_com_nds_core_epg_xtvsi_XTVEventImpl_natDeleteBookmark

#define NATXTVSI_natMoveToPreviousBookmark						\
		Java_com_nds_core_epg_xtvsi_XTVEventImpl_natMoveToPreviousBookmark

#define NATXTVSI_natMoveToNextBookmark						\
		Java_com_nds_core_epg_xtvsi_XTVEventImpl_natMoveToNextBookmark

#endif  /*FEATURE_BOOKMARKS*/

/* XTV RCM Api's */
#define NATXTVRCM_natCheckConflict                              \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natCheckConflict

#define NATXTVRCM_natCreateConflictEventListCache               \
        Java_com_nds_core_epg_xtvsi_rcm_ConflictEventListImpl_natCreateConflictEventListCache

#define NATXTVRCM_natGetConflictEventList                       \
        Java_com_nds_core_epg_xtvsi_rcm_ConflictEventListImpl_natGetConflictEventList

#define NATXTVRCM_natDestoryConflictEventListCache              \
        Java_com_nds_core_epg_xtvsi_rcm_ConflictEventListImpl_natDestoryConflictEventListCache

#define NATXTVRCM_natSetConflictListenerHandlerCallBack         \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natSetConflictListenerHandlerCallBack

#define NATXTVRCM_natNotifyConflictHandled                      \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natNotifyConflictHandled

#define NATXTVRCM_natOperateOnConflict                          \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natOperateOnConflict

#define NATXTVRCM_natGetConflictIdentifier                      \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natGetConflictIdentifier

#define NATXTVRCM_natCommitResolution                        \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natCommitResolution

#define NATXTVRCM_natGetConflictLiveLocator                 \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natGetConflictLiveLocator

#define NATXTVRCM_natCancelEventInResolution                        \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natCancelEventInResolution

#define NATXTVRCM_natResetEventInResolution                        \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natResetEventInResolution
#define NATXTVRCM_natgetConflictInitiator                        \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natgetConflictInitiator

#define NATXTVRCM_natGetNumberOfConflictLiveLocators                        \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natGetNumberOfConflictLiveLocators

#define NATXTVRCM_natGetConflictLiveLocators                        \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natGetConflictLiveLocators

/* Series related APIs */
#define NATXTVSI_natCreateXTVCollectionInfoListCache            \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoListImpl_natCreateXTVCollectionInfoListCache

#define NATXTVSI_natGetXTVCollectionInfoList                    \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoListImpl_natGetXTVCollectionInfoList

#define NATXTVSI_natDestoryXTVCollectionInfoListCache           \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoListImpl_natDestoryXTVCollectionInfoListCache

#define NATXTVSI_natMergeXTVEventToSeries                       \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natMergeXTVEventToSeries

#define NATXTVSI_natGetSeriesTitle                              \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natGetSeriesTitle

#define NATXTVSI_natGetSeriesTitleLang                              \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natGetSeriesTitleLang

#define NATXTVSI_natSetSeriesTitle                              \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natSetSeriesTitle

#define NATXTVSI_natSetStartExtension                           \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natSetStartExtension

#define NATXTVSI_natSetMaxRecordedSeriesEvents                  \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natSetMaxRecordedSeriesEvents

#define NATXTVSI_natSetPinProtectionEnable                          \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natSetPinProtectionEnable

#define NATXTVSI_natSetEndExtension                             \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natSetEndExtension

#define NATXTVSI_natDeleteSeries                                \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natDeleteSeries

#define NATXTVSI_natGetXTVManualRecordFrequency                   \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natGetXTVManualRecordFrequency

#define NATXTVSI_natGetXTVManualRecordServiceLocator                   \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natGetXTVManualRecordServiceLocator

#define NATXTVSI_natLoadSecondaryPropertiesOfCollection                   \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natLoadSecondaryPropertiesOfCollection

#define NATXTVSI_natRebookCollection                   \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natRebookCollection

#define NATXTVSI_natCheckIsInCollection                             \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natCheckIsInCollection

#define NATXTVSI_natIsSeriesLinked                             \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natIsSeriesLinked

#define NATXTVSI_natIsEventBooked                               \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natIsEventBooked

#define NATXTVSI_natBookRecurranceManualRecording               \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natBookRecurranceManualRecord

#define NATXTVSI_natBookPrimeTimeRecording               \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natBookPrimeTimeRecording

#define NATXTVSI_natGetManualRecordFrequency                        \
        Java_com_nds_core_epg_xtvsi_XTVEventImpl_natGetManualRecordFrequency

#define NATXTVSI_natQueryFECM       \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natQueryFECM

/* PDL Changes */
#define NATXTVSI_natIntializePDLEvent                           \
        Java_com_nds_core_epg_xtvsi_PDLEventImpl_natIntializePDLEvent

#define NATXTVSI_natGetContentStatus				\
	Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetDiskEventContentStatus

#define NATXTVSI_natGetDownloadStatus               \
    Java_com_nds_core_epg_xtvsi_PDLEventImpl_natGetDownloadStatus

#define NATXTVSI_natGetBytesTransferred             \
    Java_com_nds_core_epg_xtvsi_PDLEventImpl_natGetBytesTransferred

#define NATXTVSI_natGetTransferRate             \
        Java_com_nds_core_epg_xtvsi_PDLEventImpl_natGetTransferRate

#define NATXTVSI_natIsDownloadEvent				\
	Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natIsDownloadEvent

/* PDL Changes - END */
/* Set Purchase History Info to NVRAM */
#define NATXTVSI_natSetPPVHistoryInfo          \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetPPVHistoryInfo

/* PPV History Info List from NVRAM implementation */
#define NATXTVSI_natCreateHistoryInfoListCache                     \
        Java_com_nds_core_epg_xtvsi_HistoryInfoListImpl_natCreateHistoryInfoListCache

#define NATXTVSI_natDestoryHistoryInfoListCache                    \
        Java_com_nds_core_epg_xtvsi_HistoryInfoListImpl_natDestoryHistoryInfoListCache

#define NATXTVSI_natGetHistoryInfoList                            \
        Java_com_nds_core_epg_xtvsi_HistoryInfoListImpl_natGetHistoryInfoList
#define NATXTVSI_natIsValidXTVProgramID                            \
        Java_com_nds_core_epg_xtvsi_HistoryInfoImpl_natIsValidXTVProgramID

/* END PPV History Info List from NVRAM implementation */

void
    com_nds_core_epg_xtvsi_shutdown(void);

#define NATXTVRCM_natIsConflictExist                               \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natIsConflictExist


#define NATXTVSI_natIsTunerAvailable                               \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natIsTunerAvailable


#define NATXTVSI_natGetNextTunerSlot                               \
        Java_com_nds_core_epg_xtvsi_rcm_ResourceConflictManagerImpl_natGetNextTunerSlot

#ifdef FEATURE_XPUSH

#define NATXTVSI_natIsPushContentBlocked	\
	Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natIsPushContentBlocked

#define NATXTVSI_natGetPushBlockedMessageID	\
	Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natGetPushBlockedMessageID

#endif

#define NATXTVSI_natSetXTVEventNativeFinalizer \
	Java_com_nds_core_epg_xtvsi_XTVEventLocatorImpl_natSetXTVEventNativeFinalizer

#define NATXTVSI_natXTVEventFinalizer \
        Java_com_nds_core_epg_xtvsi_XTVEventLocatorImpl_natXTVEventFinalizer
#define NATXTVSI_natSetEventName          \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetEventName

#define NATXTVSI_natGetBookingInformation     \
        Java_com_nds_core_epg_xtvsi_BookingInformationImpl_natGetBookingInformation

#define NATXTVSI_natIsGroupNameSignalingUsed                              \
        Java_com_nds_core_epg_xtvsi_XTVCollectionInfoImpl_natIsGroupNameSignalingUsed

#ifdef FEATURE_HEADEND_PURCHASE_HISTORY
#define NATXTVSI_natRequestHistory \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natRequestHistory

#define NATXTVSI_natDestroyHistoryResponse \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natDestroyHistoryResponse

#define NATXTVSI_natSetPurchaseHistoryCallback \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetPurchaseHistoryCallback

#define NATXTVSI_natGetHEPHistoryInfoList \
        Java_com_nds_core_epg_xtvsi_HEPHistoryInfoListImpl_natGetHEPHistoryInfoList
#endif /* FEATURE_HEADEND_PURCHASE_HISTORY */

/*APIs to set and retrieve EST properties*/
#define  NATXTVSI_natSetESTEventFlag \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetESTEventFlag

#define  NATXTVSI_natGetESTEventFlag \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetESTEventFlag

#define NATXTVSI_natSetOfferID \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetOfferID

#define NATXTVSI_natGetOfferID \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetOfferID

#define NATXTVSI_natSetFECM \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetFECM
/*APIs to set and retrieve EST properties*/

#define NATXTVSI_natConvertEvent \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natConvertEvent

#define NATXTVSI_natGetXTVEventStorageLocation \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetXTVEventStorageLocation

#define NATXTVSI_natGetClientBits \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetClientBits

#define NATXTVSI_natUpdateClientBits \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natUpdateClientBits

#define NATXTVSI_natIsTempEvent \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natIsTempEvent

#define NATXTVSI_natGetPurchaseAuxData \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetPurchaseAuxData

#define NATXTVSI_natSetPurchaseAuxData \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetPurchaseAuxData

#ifdef FEATURE_SYNC_AND_GO
#define NATXTVSI_natGetSideloadInfoList \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetSideloadInfoList

#define NATXTVSI_natGetNoOfTranscodeEventLocators \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetNoOfTranscodeEventLocators
#endif /* FEATURE_SYNC_AND_GO */

#define NATXTVSI_natIsGroupLocked \
        Java_com_nds_core_epg_si_event_GroupContentImpl_natIsGroupLocked

#define NATXTVSI_natSetGroupEventCancelListener \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natSetGroupEventCancelListener

#define NATXTVSI_natSetEventContentType          \
        Java_com_nds_core_epg_xtvsi_PDLEventImpl_natSetEventContentType

#define NATXTVSI_natGetBookingLocator \
        Java_com_nds_core_epg_xtvsi_XTVManagerImpl_natGetBookingLocator

#define NATXTVSI_natSetEventOfferType          \
        Java_com_nds_core_epg_xtvsi_PDLEventImpl_natSetEventOfferType

#define NATXTVSI_natGetNumOfOffsetInfoList \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetNumOfOffsetInfoList

#define NATXTVSI_natSetOffsetInfo \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natSetOffsetInfo

#define NATXTVSI_natGetOffsetInfo \
        Java_com_nds_core_epg_xtvsi_DiskEventImpl_natGetOffsetInfo

#endif /*  _NAT_XTVSI_H_ */

