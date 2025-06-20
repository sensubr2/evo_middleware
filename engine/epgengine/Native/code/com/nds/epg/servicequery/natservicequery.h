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
*  Task/Module Name    :  Native part of Sevice query Module                  *
*  File Name           :  natservicequery.h                                   *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.16  $$Author:   surendras  $$Date:   Jun 04 2007 23:22:48  $*
*                                                                             *
******************************************************************************/
#ifndef _NAT_SERVICE_QUERY_H_
#define _NAT_SERVICE_QUERY_H_


#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct
    _JNI_EPG_SERVICE_LIST_IMPL
    {
        jint    listSize;
        jint    listID;
        jint    listCategory;
        jint    listType;
        jint    listSubType;
        jint    numOfValidServices;
    } JNI_EPG_SERVICE_LIST_IMPL;
#ifndef FEATURE_STANDARD_JNI
typedef JNI_EPG_SERVICE_LIST_IMPL* JNI_EPG_SERVICE_LIST_IMPL_OBJREF;
#else
typedef jobject JNI_EPG_SERVICE_LIST_IMPL_OBJREF;
#endif

typedef struct
   _JNI_COMPOSITE_FILTER_IMPL
    {
        jobjectArray compositeFilter;
        jint	filterCount;
    } JNI_COMPOSITE_FILTER_IMPL;

typedef struct
    _JNI_EPG_SERVICE_LIST_FILTER_IMPL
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
        jint serviceSubscriptionFlags;
        jint userCriteriaFlags;
        jint windowListTypeMask;
        jint windowListSubTypeMask;
    }JNI_EPG_SERVICE_LIST_FILTER_IMPL;

typedef struct  _JNI_LIST_PROPERTY
{
    jint listSize;
    jint listID;
    jint listCategory;
    jint listType;
    jint listSubType;
    jint numOfValidServices;
    jint listAccessMode;
}JNI_LIST_PROPERTY;

typedef struct _JNI_LIST_SORT_CRITERIA
{
  jint  sortType;
  jint  sortOrder;
}JNI_LIST_SORT_CRITERIA;

typedef struct
    _JNI_SERVICE_EXCLUSION_CRITERIA
    {
        jint      exclusionCriteriMask;
        jint      userIDMask;
        jint      sourceMask;
        jint      simulcastServiceLinkageId;
    }JNI_SERVICE_EXCLUSION_CRITERIA; 

#ifndef FEATURE_STANDARD_JNI
typedef JNI_SERVICE_EXCLUSION_CRITERIA* JNI_SERVICE_EXCLUSION_CRITERIA_REF; 
#else
typedef jobject JNI_SERVICE_EXCLUSION_CRITERIA_REF; 
#endif

#ifndef FEATURE_STANDARD_JNI

	typedef JNI_LIST_PROPERTY * JNI_LIST_PROPERTY_OBJREF;
	typedef JNI_COMPOSITE_FILTER_IMPL * JNI_COMPOSITE_FILTER_IMPL_OBJREF;
	typedef JNI_EPG_SERVICE_LIST_FILTER_IMPL * JNI_EPG_SERVICE_LIST_FILTER_IMPL_OBJREF;
	typedef JNI_LIST_SORT_CRITERIA * JNI_LIST_SORT_CRITERIA_OBJREF;

#else

	typedef jobject JNI_LIST_PROPERTY_OBJREF;
	typedef jobject JNI_COMPOSITE_FILTER_IMPL_OBJREF;
	typedef jobject JNI_EPG_SERVICE_LIST_FILTER_IMPL_OBJREF;
	typedef jobject JNI_LIST_SORT_CRITERIA_OBJREF;

#endif
STATUS
    NATSERVICEQUERY_SerialiseEPGServiceInfo(NatEnv *env, jobject jni_dvb_service,
								EPG_SERVICE_INFO *service_info, DVB_SERVICE_INFO_EXTN *service_info_extn);

STATUS
    NATSERVICEQUERY_DeSerialiseEPGServiceInfo(NatEnv *env, jobject jDVBService,
                                EPG_SERVICE_INFO *service_info, DVB_SERVICE_INFO_EXTN *service_info_extn);


#define NATSERVICEQUERY_natGetServiceAtIndex                                \
		Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natGetServiceAtIndex

#define NATSERVICEQUERY_natFindServiceByLocator                         \
		Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natFindServiceByLocator

#define NATSERVICEQUERY_natFindServiceByChannelNumber                   \
		Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natFindServiceByChannelNumber

#define NATSERVICEQUERY_natFindService                                  \
        Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natFindService


#define NATSERVICEQUERY_natDestroyEPGServiceList                        \
		Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natDestroyEPGServiceList

#define NATSERVICEQUERY_natAddService                       \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natAddService

#define NATSERVICEQUERY_natAddServiceByLocator              \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natAddServiceByLocator

#define NATSERVICEQUERY_natSetService                       \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natSetService

#define NATSERVICEQUERY_natRemoveServiceAtIndex             \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natRemoveServiceAtIndex

#define NATSERVICEQUERY_natRemoveAllService                 \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natRemoveAllService

#define NATSERVICEQUERY_natMoveService                      \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natMoveService

#define NATSERVICEQUERY_natDeFragment                      \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natDeFragment

#define NATSERVICEQUERY_natSwapService                      \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natSwapService

#define NATSERVICEQUERY_natGetFirstFreeSlot                 \
        Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natGetFirstFreeSlot

#define NATSERVICEQUERY_natGetEPGServiceList             \
        Java_com_nds_epg_servicequery_ServiceListFactory_natGetEPGServiceList

#define NATSERVICEQUERY_natGetMaxNetworkIDs             \
        Java_com_nds_epg_servicequery_EnhancedServiceFilter_natGetMaxNetworkIDs

#define NATSERVICEQUERY_natMarkUnmarkServiceAtIndex        \
    Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natMarkUnmarkServiceAtIndex

#define NATSERVICEQUERY_natMarkUnmarkAllServices        \
    Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natMarkUnmarkAllServices

#define NATSERVICEQUERY_natRemoveAllMarkedServices        \
	Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natRemoveAllMarkedServices

#define NATSERVICEQUERY_natCopyEPGServiceList             \
	Java_com_nds_core_epg_servicequery_ModifiableServiceListImpl_natCopyEPGServiceList

#define NATSERVICEQUERY_natIsServiceMarked     \
        Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natIsServiceMarked

#define NATSERVICEQUERY_natMarkFirstNNonStoredItems     \
        Java_com_nds_core_epg_servicequery_GenericServiceListImpl_natMarkFirstNNonStoredItems
#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
#define NATSERVICEQUERY_natGetAssociatedDeliveryType \
        Java_com_nds_core_epg_si_service_DVBServiceImpl_natGetAssociatedDeliveryType
#endif

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
#endif /* _NAT_SERVICE_QUERY_H_ */


