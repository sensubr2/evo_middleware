/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of Recommendation Module                 *
*  File Name           :  natrecommendations.h                                         *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Recommendations                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_RECOMMENDATIONS_H_
#define _NAT_RECOMMENDATIONS_H_

typedef struct _JNI_SWIMLANE
{
    jstring     jTitle;
    jstring     jTitleLanguageCode;
    jint        jType;
    jint        jId;
}JNI_SWIMLANE;

typedef struct _JNI_SWIMLANE_ASSET
{
    jobject     jAsset;
    jint        jType;
    jint        jId;
}JNI_SWIMLANE_ASSET;

typedef struct _JNI_CHANNEL_RECOMMENDATION_ASSET
{
    jobject     jLocator;
    jstring     jImagePath;
    jbyteArray  jLink;
}JNI_CHANNEL_RECOMMENDATION_ASSET;

typedef struct _JNI_PROMOTION_ASSET
{
    jstring     jImagePath;
    jbyteArray  jLink;
    jint        jZoneID;
    jint        jCampaignID;
    jint        jAssetID;
}JNI_PROMOTION_ASSET;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_SWIMLANE* JNI_SWIMLANE_OBJREF;
    typedef JNI_SWIMLANE_ASSET* JNI_SWIMLANE_ASSET_OBJREF;
    typedef JNI_CHANNEL_RECOMMENDATION_ASSET* JNI_CHANNEL_RECOMMENDATION_ASSET_OBJREF;
    typedef JNI_PROMOTION_ASSET* JNI_PROMOTION_ASSET_OBJREF;
#else
    typedef jobject JNI_SWIMLANE_OBJREF;
    typedef jobject JNI_SWIMLANE_ASSET_OBJREF;
    typedef jobject JNI_CHANNEL_RECOMMENDATION_ASSET_OBJREF;
    typedef jobject JNI_PROMOTION_ASSET_OBJREF;	
#endif

#define NATRECOMMENDATIONS_natGetNumofSwimlanes  \
    Java_com_nds_core_epg_recommendations_SwimlaneListImpl_natGetNumofSwimlanes

#define NATRECOMMENDATIONS_natGetSwimlaneList  \
    Java_com_nds_core_epg_recommendations_SwimlaneListImpl_natGetSwimlaneList
    
#define NATRECOMMENDATIONS_natCreateSwimlaneItemList  \
    Java_com_nds_core_epg_recommendations_SwimlaneItemListImpl_natCreateSwimlaneItemList
    
#define NATRECOMMENDATIONS_natGetSwimlaneItemList  \
    Java_com_nds_core_epg_recommendations_SwimlaneItemListImpl_natGetSwimlaneItemList
    
#define NATRECOMMENDATIONS_natDestroySwimlaneItemList  \
    Java_com_nds_core_epg_recommendations_SwimlaneItemListImpl_natDestroySwimlaneItemList

#define NATRECOMMENDATIONS_natGetMostViewedGenres  \
    Java_com_nds_core_epg_recommendations_RecommendationManagerImpl_natGetMostViewedGenres

#endif /* _NAT_RECOMMENDATIONS_H_ */

