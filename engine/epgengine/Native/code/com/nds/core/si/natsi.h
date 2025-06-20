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
*  File Name           :  natSI.h                                            *
*  Author              :  Sunil H                                       *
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

STATUS NATSI_SerialiseGenericEventCategoryImplObj(NatEnv *env, jobject jObjEventCategoryImpl, UBYTE *genre_data);

STATUS ENGAPIExtEvtSearchGetEventInfo(_in_ LOCATOR *loc, _out_ SCHEDULE_EVENT *sch_event_info);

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
    _JNI_IDVB_EVENT_IMPL
    {
        jobject evtLoc;
        jobject evtCategory;
        jobject evtName;
        jobject evtDesc;
        jint evtRating;
        jint evtContent;
        jint evtStratTime;
        jint evtDuration;
        jint isSeriesEvent;
 } JNI_IDVB_EVENT_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_IDVB_EVENT_IMPL* JNI_IDVB_EVENT_IMPL_REF;
#else
typedef jobject JNI_IDVB_EVENT_IMPL_REF;
#endif

#endif /*  _NAT_SI_H_ */


