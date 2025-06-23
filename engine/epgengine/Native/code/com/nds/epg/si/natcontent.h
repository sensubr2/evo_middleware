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
*  Task/Module Name    :  Native part of Group Content                        *
*  File Name           :  natcontent.h                                        *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various Group Contents       *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#ifndef _NAT_CONTENT_H_
#define _NAT_CONTENT_H_

/* Structure for Group Content */
typedef struct
    _JNI_GROUP_CONTENT
    {
        jobjectArray extDescriptions;
        jobjectArray classificationKeys;
        jobject     serviceLocator;
        jobject     loc;
        jobject     parentLoc;
        jstring     title;
        jstring     offerTitle;
        jstring     thumbnailURL;
        jstring     channelName;
        jstring     currencySymbol;
        jstring     priceStr;/*Dummy price string added for JNI Mapping*/
        jstring     cmdcContentLocator;
        jstring     billboardURL;
        jstring     sortTitle;
        jlong       exhibitionTime;
        jlong       price;
        jint        contentBits;
        jint        groupType;
        jint        seriesId;
        jint        starRating;
        jint        parentalRating;
        jint        seasonNumber;
        jint        numberOfMembers;
        jint        yearOfRelease;
        jint        mainGenre;
        jint        subGenre;
        jint        lastEpRecDur; /*this is recorded duration of last recorded episode of the series*/
        jint        channelNumber;
        jboolean    lockStatus;
    }JNI_GROUP_CONTENT;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_GROUP_CONTENT * JNI_GROUP_CONTENT_REF;
#else
    typedef jobject JNI_GROUP_CONTENT_REF;
#endif

#endif /*_NAT_CONTENT_H_*/

