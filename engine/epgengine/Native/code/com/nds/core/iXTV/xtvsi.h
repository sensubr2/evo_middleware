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
*  Project Name        :  EPG engine core package                                           *
*  Task/Module Name    :  IXTV                     *
*  File Name           : xtvsi.h                                       *
*  Author              :                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#ifndef _XTVSI_H
#define _XTVSI_H

#ifdef FEATURE_IXTV
typedef enum
    _RECORD_TIME_INFO
    {
        RECORD_TIME_INFO_START_TIME = 0,
        RECORD_TIME_INFO_DURATION   = 1
    } RECORD_TIME_INFO;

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

typedef struct
    _JNI_XTV_EVENT_IMPL
    {
        jobject		evtLoc		;
        jobject		evtCategory		;
		jlong 		finalExpirationDate;
		jlong       expirationDate;
        jint		evtRating          ;
        jint		evtContent         ;
        jint		evtStratTime       ;
        jint		evtDuration         ;
		jint		evtBookingType     ;
		jint		eventResolutionType;
		jint		evtUserNibble	    ;
		jint        isSeriesEvent		;
        jint		evtMultiLangFlag   ;
        jint		evtSvcChannelNumber;
    } JNI_XTV_EVENT_IMPL;




typedef struct
    _JNI_IXTV_EVENT_FILTER_IMPL
    {
        jobject EventCategory    ;
        jlong UCRID		    	;
        jint numberOfEvents      ;
        jint xtvFilterType         ;
        jint sortType           ;
        jint filterMaskId        ;
        jint checkUCRIDExpiry	;
    } JNI_IXTV_EVENT_FILTER_IMPL;

typedef struct
    _JNI_IGENERIC_EVENT_CATEGORY
    {
        jint EventCategory;
    }JNI_IGENERIC_EVENT_CATEGORY;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_XTV_EVENT_IMPL* JNI_XTV_EVENT_IMPL_OBJREF;
	typedef JNI_IXTV_EVENT_FILTER_IMPL* JNI_IXTV_EVENT_FILTER_IMPL_OBJREF;
	typedef JNI_IGENERIC_EVENT_CATEGORY* JNI_IGENERIC_EVENT_CATEGORY_OBJREF;
#else
	typedef jobject JNI_XTV_EVENT_IMPL_OBJREF;
	typedef jobject JNI_IXTV_EVENT_FILTER_IMPL_OBJREF;
	typedef jobject JNI_IGENERIC_EVENT_CATEGORY_OBJREF;
#endif


typedef enum
    _DISK_RECORD_INFO
    {
        DISK_RECORD_INFO_ESTIMATED_SIZE     = 0,
        DISK_RECORD_INFO_ACUTAL_SIZE        = 1,
        DISK_RECORD_INFO_PARTION_TYPE       = 2,
        DISK_RECORD_INFO_STORE_TYPE         = 3,
        DISK_RECORD_INFO_SET_PARTION_TYPE   = 4,
        DISK_RECORD_INFO_SET_STORE_TYPE     = 5
    } DISK_RECORD_INFO;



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


typedef struct
    _JNI_IBOOKING_OPTION_IMPL
    {
        jint    	bookingType                ;
      
    } JNI_IBOOKING_OPTION_IMPL;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_IBOOKING_OPTION_IMPL * JNI_IBOOKING_OPTION_IMPL_OBJREF;
#else
	typedef jobject JNI_IBOOKING_OPTION_IMPL_OBJREF;
#endif

#endif /*FEATURE_IXTV*/
#endif /* _XTVSI_H*/
