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
*  Task/Module Name    :  Native part of Global Search Module                 *
*  File Name           :  natglobalsearch.h                                   *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Global Search                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0  $$Author:   abhoyg  $$Date:     $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_GLOBALSEARCH_H_
#define _NAT_GLOBALSEARCH_H_

typedef enum JNI_GS_PARAM_TYPE_
{
    PROPERTY_CLASSIFICATION_KEY_LIST    = 1,
    PROPERTY_EXTENDED_DESCRIPTION_LIST  = 2
}JNI_GS_PARAM_TYPE;

typedef struct _JNI_AUTOCOMPLETE_SEARCH_PROVIDER
{
    jobject searchHandler;
    jobject searchFilter;
    jobject resultList;
    jlong   sessionHandle;
} JNI_AUTOCOMPLETE_SEARCH_PROVIDER;

typedef struct _JNI_AUTOCOMPLETE_SEARCH_FILTER
{
    jobjectArray dvrFilters;
    jobjectArray locators;
    jobjectArray originFilters;
    jstring searchLanguage;
    jstring audioLang;
    jstring subLang;
    jstring audioOrSubtitleLang;
    jstring broadcasterName;
    jstring regionId;
    jstring countryOfProduction;
    jstring profileId;
    jstring currencyCode;
    jlong   criteriaFlags;
    jlong   filterMask;
    jint    maxResults;
    jint    sourceType;
    jint    timeLimit;
    jint    searchField;
    jint    mainCategory;
    jint    subCategory;
    jint    startTime;
    jint    endTime;
    jint    minParentalRating;
    jint    maxParentalRating;
    jint    maxStarRating;
    jint    minStarRating;
    jint    catalogueId;
    jint    classificationId;
    jint    posterClassificationMediaId;
    jint    thumbnailMediaClassificationId;
    jint    endYearOfRelease;
    jint    startYearOfRelease;
    jint    searchType;
    jint    resultElementType;
    jint    offerType;
    jint    purchasableProperty;
    jint    hasParentGroup;
    /* Because of padding jint is being used in Native */
    jint    subscriptionEntitlementEnabled;
    jint    enableNextChar;
} JNI_AUTOCOMPLETE_SEARCH_FILTER;

typedef struct _JNI_GLOBAL_SEARCH_PROVIDER
{
    jobjectArray sortCriteria;
    jobject globalSearchFilter;
    jobject globalSearchHandler;
    jobject resultList;
    jlong   sessionHandle;
} JNI_GLOBAL_SEARCH_PROVIDER;

typedef struct _JNI_CONTENT_GLOBAL_SEARCH_MULTI_PROVIDER
{
    jobjectArray globalSearchFilters;
    jobjectArray sortCriteria;
    jobject globalSearchMultiHandler;
    jlong   sessionHandle;
	jint    sessionStatus;
}JNI_CONTENT_GLOBAL_SEARCH_MULTI_PROVIDER;

typedef struct _JNI_EXTENDED_SEARCH_PARAM
{
    jobjectArray devUdnUrl;
    jobjectArray relativePath;
    jint itemTypeMask;
    jint numOfUrl;
} JNI_EXTENDED_SEARCH_PARAM;

typedef struct _JNI_RECS_FILTER_PARAM
{
    jint panelId;
    jint recsType;
    jint orgType;
} JNI_RECS_FILTER_PARAM;

typedef struct _JNI_DLNA_FILTER_PARAM
{
    jobjectArray devUdnUrl;
    jobjectArray relativePath;
    jint itemTypeMask;
    jint numOfUrl;
} JNI_DLNA_FILTER_PARAM;

typedef struct _JNI_DVR_FILTER_
{
    jintArray originTypes;
    jlong eventStatus;
    jint bookingType;
    jint classificationType;
    jint playableState;
} JNI_DVR_FILTER;

typedef struct _JNI_CONTENT_ORIGIN_FILTER
{
    jintArray originTypes;
    jint source;
} JNI_CONTENT_ORIGIN_FILTER;

typedef struct _JNI_GLOBAL_SEARCH_FILTER_
{
    jobjectArray dvrFilters;
    jobjectArray locators;
    jobjectArray originFilters;
    jobjectArray classificationKeys;
    jobject groupLocator;
    jobject jumpLocator;
    jobject recsFilter;
    jobject dlnaFilter;
    jobject collapsedInfo;
    jobject historyFilter;
    jobject serviceFilter;
    jstring searchString;
    jstring searchLanguage;
    jstring audioLang;
    jstring subLang;
    jstring audioOrSubtitleLang;
    jstring broadcasterName;
    jstring regionId;
    jstring countryOfProduction;
    jstring profileId;
    jstring currencyCode;
    jstring startString;
    jstring cmdcContentLocator;
    jlong   criteriaFlags;
    jlong   filterMask;
    jlong   offerId;
    jlong   expiryDate;
    jint    maxResults;
    jint    threshold;
    jint    source;
    jint    timeLimit;
    jint    searchField;
    jint    mainCategory;
    jint    subCategory;
    jint    startTime;
    jint    endTime;
    jint    content;
    jint    minParentalRating;
    jint    maxParentalRating;
    jint    maxStarRating;
    jint    minStarRating;
    jint    catalogueId;
    jint    classificationId;
    jint    posterClassificationMediaId;
    jint    thumbnailMediaClassificationId;
    jint    thumbnailUrlType;
    jint    endYearOfRelease;
    jint    startYearOfRelease;
    jint    circularMode;
    jint    skipCount;
    jint    channelNumber;
    jint    contentResidentStatus;
    jint    contentViewedStatus;
    jint    entitlement;
    jint    searchType;
    jint    direction;
    jint    purchasableProperty;
    jint    hasParentGroup;
    jint    resultElementType;
    jint    groupType;
    jint    resultWindowSize;
    jint    gridItemType;
    jint    gridQueryDirection;
    jint    epgInfoMask;
    jint    offerType;
    jint    episodeNumber;
    jint    seasonNumber;
    jint    isArchivedContent;
    /* Because of padding jint is being used in Native */
    jint    collapseEnabled;
    jint    subscriptionEntitlementEnabled;
    jint    negateEpgInfoMask;
    jint    isClientIdEnabled;
} JNI_GLOBAL_SEARCH_FILTER;

typedef struct _JNI_AUTOCOMPLETE_RESULT
{
    jstring     autoCompletedString;
    jlong       resultAttributes;
    jint        resultSource;
    jint        numInstance;
    jint        searchField;
} JNI_AUTOCOMPLETE_RESULT;

typedef struct _JNI_SEARCH_HISTORY_INFO
{
    jobject    sortCriteria;
    jobject    loc;
    jstring    searchString;
    jstring    broadcasterName;
    jstring    countryOfProduction;
    jstring    audioLanguage;
    jstring    subtitleLanguage;
    jstring    audioOrSubtitleLanguage;
    jlong      criteriaFlags;
    jlong      offerId;
    jint       source;
    jint       searchField;
    jint       mainCategory;
    jint       subCategory;
    jint       minParentalRating;
    jint       maxParentalRating;
    jint       minStarRating;
    jint       maxStarRating;
    jint       contentType;
    jint       startTime;
    jint       endTime;
    jint       catalogueId;
    jint       classificationId;
    jint       posterMediaClassificationId;
    jint       thumbnailMediaClassificationId;
    jint       endYearOfRelease;
    jint       startYearOfRelease;
    jint       itemTypeMask;
    jint       resultElementType;
    jint       groupType;
    /* Because of padding jint is being used in Native */
    jint       isCollapseEnabled;
    jint       subscriptionEntitlementEnabled;
} JNI_SEARCH_HISTORY_INFO;

typedef struct _JNI_SORT_CRITERIA
{
    jint    order;
    jint    type;
} JNI_SORT_CRITERIA;

typedef struct _JNI_COLLAPSED_INFO
{
    jstring  collapsedTitle;
    jstring  collapseId;
} JNI_COLLAPSED_INFO;

typedef struct _JNI_SERVICE_FILTER
{
    jlong  serviceTypeMask;
	jint    negate;
} JNI_SERVICE_FILTER;

typedef struct _JNI_SEARCH_RESULT
{
    jobject   resultElement;
    jobject   collapsedInfo;
    jlong     resultAttributes;
    jint      relevancyScore;
    jboolean  isCollapsed;
} JNI_SEARCH_RESULT;

typedef struct _JNI_RETRIEVAL_CONFIG
{
    jint skipCount;
    jint retrievalDirection;
    jint retrievalSize;
} JNI_RETRIEVAL_CONFIG;

typedef struct _JNI_PURCHASE_HISTORY_FILTER_PARAM
{
    jobject filterHashTable;
    jobject filterInfo;
}JNI_PURCHASE_HISTORY_FILTER_PARAM;

typedef struct _JNI_PURCHASE_HISTORY_FILTER_INFO
{
    jobjectArray filterData;
    jintArray filterType;
}JNI_PURCHASE_HISTORY_FILTER_INFO;

typedef struct _JNI_SEARCH_FAILURE_RESPONSE
{
    jstring errorDesc;
    jint errorSource;
    jint errorID;
}JNI_SEARCH_FAILURE_RESPONSE;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_AUTOCOMPLETE_SEARCH_PROVIDER* JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF;
    typedef JNI_AUTOCOMPLETE_SEARCH_FILTER* JNI_AUTOCOMPLETE_SEARCH_FILTER_REF;
    typedef JNI_GLOBAL_SEARCH_PROVIDER* JNI_GLOBAL_SEARCH_PROVIDER_REF;
    typedef JNI_EXTENDED_SEARCH_PARAM* JNI_EXTENDED_SEARCH_PARAM_REF;
    typedef JNI_GLOBAL_SEARCH_FILTER* JNI_GLOBAL_SEARCH_FILTER_REF;
    typedef JNI_AUTOCOMPLETE_RESULT* JNI_AUTOCOMPLETE_RESULT_REF;
    typedef JNI_SEARCH_HISTORY_INFO* JNI_SEARCH_HISTORY_INFO_REF;
    typedef JNI_SORT_CRITERIA* JNI_SORT_CRITERIA_REF;
    typedef JNI_COLLAPSED_INFO* JNI_COLLAPSED_INFO_REF;
    typedef JNI_SERVICE_FILTER* JNI_SERVICE_FILTER_REF;
    typedef JNI_SEARCH_RESULT* JNI_SEARCH_RESULT_REF;
    typedef JNI_RETRIEVAL_CONFIG* JNI_RETRIEVAL_CONFIG_REF;
    typedef JNI_RECS_FILTER_PARAM* JNI_RECS_FILTER_PARAM_REF;
    typedef JNI_DLNA_FILTER_PARAM* JNI_DLNA_FILTER_PARAM_REF;
    typedef JNI_DVR_FILTER* JNI_DVR_FILTER_REF;
    typedef JNI_CONTENT_ORIGIN_FILTER* JNI_CONTENT_ORIGIN_FILTER_REF;
    typedef JNI_PURCHASE_HISTORY_FILTER_PARAM* JNI_PURCHASE_HISTORY_FILTER_PARAM_REF;
    typedef JNI_PURCHASE_HISTORY_FILTER_INFO* JNI_PURCHASE_HISTORY_FILTER_INFO_REF;
    typedef JNI_CONTENT_GLOBAL_SEARCH_MULTI_PROVIDER* JNI_CONTENT_GLOBAL_SEARCH_MULTI_PROVIDER_REF;
    typedef JNI_SEARCH_FAILURE_RESPONSE* JNI_SEARCH_FAILURE_RESPONSE_REF;
#else
    typedef jobject JNI_AUTOCOMPLETE_SEARCH_PROVIDER_REF;
    typedef jobject JNI_AUTOCOMPLETE_SEARCH_FILTER_REF;
    typedef jobject JNI_GLOBAL_SEARCH_PROVIDER_REF;
    typedef jobject JNI_EXTENDED_SEARCH_PARAM_REF;
    typedef jobject JNI_GLOBAL_SEARCH_FILTER_REF;
    typedef jobject JNI_AUTOCOMPLETE_RESULT_REF;
    typedef jobject JNI_SEARCH_HISTORY_INFO_REF;
    typedef jobject JNI_SORT_CRITERIA_REF;
    typedef jobject JNI_COLLAPSED_INFO_REF;
    typedef jobject JNI_SERVICE_FILTER_REF;
    typedef jobject JNI_SEARCH_RESULT_REF;
    typedef jobject JNI_RETRIEVAL_CONFIG_REF;
    typedef jobject JNI_RECS_FILTER_PARAM_REF;
    typedef jobject JNI_DLNA_FILTER_PARAM_REF;
    typedef jobject JNI_DVR_FILTER_REF;
    typedef jobject JNI_CONTENT_ORIGIN_FILTER_REF;
    typedef jobject JNI_PURCHASE_HISTORY_FILTER_PARAM_REF;
    typedef jobject JNI_PURCHASE_HISTORY_FILTER_INFO_REF;
    typedef jobject JNI_CONTENT_GLOBAL_SEARCH_MULTI_PROVIDER_REF;
    typedef jobject JNI_SEARCH_FAILURE_RESPONSE_REF;
#endif

void com_nds_core_epg_globalsearch_shutdown(void);

/* Native Methods of AutoCompleteSearchProviderImpl */
#define NATAUTOCOMPLETE_natStartSearch        \
        Java_com_nds_core_epg_globalsearch_AutoCompleteSearchProviderImpl_natStartSearch

#define NATAUTOCOMPLETE_natStopSearch        \
        Java_com_nds_core_epg_globalsearch_AutoCompleteSearchProviderImpl_natStopSearch

#define NATAUTOCOMPLETE_natDestroy        \
        Java_com_nds_core_epg_globalsearch_AutoCompleteSearchProviderImpl_natDestroy

#define NATAUTOCOMPLETE_natGetSuggestionLetters        \
        Java_com_nds_core_epg_globalsearch_AutoCompleteSearchProviderImpl_natGetSuggestionLetters

/* Native Methods of GlobalSearchProviderImpl */
#define NATGLOBALSEARCH_natSearchStart        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natSearchStart

#define NATGLOBALSEARCH_natSearchStop        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natSearchStop

#define NATGLOBALSEARCH_natSearchClose        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natSearchClose

#define NATGLOBALSEARCH_natRetrievePage        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natRetrievePage

#define NATGLOBALSEARCH_natExpandResults        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natExpandResults

#define NATGLOBALSEARCH_natGetResultCount        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natGetResultCount

#define NATGLOBALSEARCH_natGetLastRetrievedStartIndex        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natGetLastRetrievedStartIndex

#define NATGLOBALSEARCH_natSetSearchListener             \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natSetSearchListener

#define NATGLOBALSEARCH_natGetSearchFailureReason            \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natGetSearchFailureReason

#define NATGLOBALSEARCH_natGetSearchFailureResponse            \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natGetSearchFailureResponse

/* Native Methods of GlobalSearchMultiProviderImpl */
#define NATGLOBALSEARCH_natMultiSearchStart      \
        Java_com_nds_core_epg_globalsearch_GlobalSearchMultiProviderImpl_natMultiSearchStart

#define NATGLOBALSEARCH_natMultiSearchStop      \
        Java_com_nds_core_epg_globalsearch_GlobalSearchMultiProviderImpl_natMultiSearchStop

#define NATGLOBALSEARCH_natMultiSearchClose      \
        Java_com_nds_core_epg_globalsearch_GlobalSearchMultiProviderImpl_natMultiSearchClose

#define NATGLOBALSEARCH_natMultiSearchGetSessionHandles      \
        Java_com_nds_core_epg_globalsearch_GlobalSearchMultiProviderImpl_natMultiSearchGetSessionHandles

/* Native Methods of AutoCompleteSearchResultListImpl */
#define NATAUTOCOMPLETE_natCreateAutoCompleteListCache        \
        Java_com_nds_core_epg_globalsearch_AutoCompleteSearchResultListImpl_natCreateAutoCompleteListCache

#define NATAUTOCOMPLETE_natFillAutoCompleteListCache        \
        Java_com_nds_core_epg_globalsearch_AutoCompleteSearchResultListImpl_natFillAutoCompleteListCache

/* Native Methods of GlobalSearchResultListImpl */
#define NATGLOBALSEARCH_natGetSearchEventListCacheSize        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchResultListImpl_natGetSearchEventListCacheSize

#define NATGLOBALSEARCH_natGetResultSourceType        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchResultListImpl_natGetResultSourceType

#define NATGLOBALSEARCH_natGetResultList        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchResultListImpl_natGetResultList

/* Native Methods of SearchHistoryListImpl */
#define NATSEARCHHISTORY_natGetSearchHistorySize        \
        Java_com_nds_core_epg_globalsearch_SearchHistoryListImpl_natGetSearchHistorySize

#define NATSEARCHHISTORY_natSaveRecentSearchQuery        \
        Java_com_nds_core_epg_globalsearch_GlobalSearchProviderImpl_natSaveRecentSearchQuery

#define NATSEARCHHISTORY_natGetSearchHistory \
        Java_com_nds_core_epg_globalsearch_SearchHistoryListImpl_natGetSearchHistory

#define NATSEARCHHISTORY_natClearSearchHistory \
        Java_com_nds_core_epg_globalsearch_GlobalSearchManagerImpl_natClearSearchHistory

/* Native Methods of GridItemContentListIteratorImpl */
#define NATGLOBALSEARCH_natGetGridItemContentListCacheSize \
    Java_com_nds_core_epg_globalsearch_GridItemContentListIteratorImpl_natGetGridItemContentListCacheSize

#define NATGLOBALSEARCH_natGetGridItemContentList \
    Java_com_nds_core_epg_globalsearch_GridItemContentListIteratorImpl_natGetGridItemContentList

#define NATGLOBALSEARCH_natGetAggregateSize  \
    Java_com_nds_core_epg_globalsearch_GlobalSearchResultListImpl_natGetAggregateSize

#endif /* #ifndef _NAT_GLOBALSEARCH_H_ */





