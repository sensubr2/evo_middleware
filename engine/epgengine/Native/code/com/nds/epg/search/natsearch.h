/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  VMEngine											  *
*  Task/Module Name    :  Native part of SI Module							  *
*  File Name		   :  natSIM.h											  *
*  Author			   :  Dipankar Dey										  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with EPG SI 					  *
*					   :													  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*  $Revision:   1.2  $$Author:   raghug  $$Date:   Apr 09 2007 16:28:22  $ *
*																			  *
******************************************************************************/
#ifndef _NAT_SEARCH_H_
#define _NAT_SEARCH_H_

/*
typedef struct 
    _JNI_SEARCH_FILTER_IMPL
    {
        jobject     jEventCategory;
        jobject     jServiceCategory;
        jobject     jServiceFilter;
        jstring      jSearchString;
        jbyteArray  jEpgInfoBytes;
        jint             jSearchTime;  
        jint        jWindowNumberOfEvents;
        jint        jWindowDuration;
        jint        jWindowEventFilterMaskId;
        jint        jEventStartTime;
        jint        jEventType;
        jint        jSearchType;
        jint        jTableType;
        jint        jUserId;
        jint        jSearchField;
        jint        jSortField;
        jint        jSearchEndTime;
        jbyte     jEventRating;
        jbyte     jEventContent;
    } JNI_SEARCH_FILTER_IMPL;*/

typedef struct 
    _JNI_SEARCH_FILTER_IMPL
    {
        jobject     eventCategory;
        jobject     serviceCategory;
        jobject     serviceFilter;
        jstring      searchString;
        jbyteArray  epgInfoBytes;
        jint             searchTime;  
        jint        windowNumberOfEvents;
        jint        windowDuration;
        jint        windowEventFilterMaskId;
        jint        eventStartTime;
        jint        eventType;
        jint        searchType;
        jint        tableType;
        jint        userId;
        jint        searchField;/*For Adv search- why byte is not enough?*/
        jint        sortField;
        jint        searchEndTime;
        jbyte     eventRating;
        jbyte     eventContent;
    } JNI_SEARCH_FILTER_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SEARCH_FILTER_IMPL* JNI_SEARCH_FILTER_IMPL_REF;
#else
typedef jobject JNI_SEARCH_FILTER_IMPL_REF;
#endif



/* AZ Event */
#define NATSEARCH_natStartSearch							\
		Java_com_nds_core_epg_search_SearchManagerImpl_natStartSearch

#define NATSEARCH_natSetSearchCallback						\
		Java_com_nds_core_epg_search_SearchManagerImpl_natSetSearchCallback

#define NATSEARCH_natStopSearch 							\
		Java_com_nds_core_epg_search_SearchManagerImpl_natStopSearch

#ifdef FEATURE_AZ_SEARCH
/* AZ EventList */

#define NATSEARCH_natGetEvenIndexFromList					\
		Java_com_nds_core_epg_search_AZEventListImpl_natGetEvenIndexFromList

#define NATSEARCH_natGetAZEventAt							\
		Java_com_nds_core_epg_search_AZEventListImpl_natGetAZEventAt

#define NATSEARCH_natGetNormalAZEventListSize				\
		Java_com_nds_core_epg_search_AZEventListImpl_natGetNormalAZEventListSize

#define NATSEARCH_natGetCollapsedAZEventListSize			\
		Java_com_nds_core_epg_search_AZEventListImpl_natGetCollapsedAZEventListSize

#define NATSEARCH_natGetAZEvent 							\
		Java_com_nds_core_epg_search_AZEventListImpl_natGetAZEvent

#define NATSEARCH_natSetCurrentIndex						\
		Java_com_nds_core_epg_search_AZEventListImpl_natSetCurrentIndex
#endif /* FEATURE_AZ_SEARCH */

/*	Extended event list */
#define NATSEARCH_natGetExtendedEventListCacheSize			\
		Java_com_nds_core_epg_search_SearchListImpl_natGetExtendedEventListCacheSize

#define NATSEARCH_natUpdateExtendedEventList				\
		Java_com_nds_core_epg_search_SearchListImpl_natUpdateExtendedEventList

#define NATSEARCH_natGetExtendedEvent						\
		Java_com_nds_core_epg_search_SearchListImpl_natGetExtendedEvent

#define NATSEARCH_natIsUpdatable							\
		Java_com_nds_core_epg_search_SearchListImpl_natIsUpdatable
#ifdef FEATURE_ADVANCE_SEARCH
#define NATSEARCH_natCreateAdvanceSearchResListCache		\
		Java_com_nds_core_epg_search_AdvanceSearchListImpl_natCreateAdvanceSearchResListCache
		
	
#define NATSAERCH_natGetAdvanceSearchResList		\
		Java_com_nds_core_epg_search_AdvanceSearchListImpl_natGetAdvanceSearchResList

#define NATSEARCH_natSetAdvanceSearchCallback		\
		Java_com_nds_core_epg_search_SearchManagerImpl_natSetAdvanceSearchCallback

#endif /*FEATURE_ADVANCE_SEARCH*/

#endif /*  _NAT_SEARCH_H_ */

