/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  DynamicLite                                         *
*  Task/Module Name    :  Native part of AdManager Module                     *
*  File Name           :  natepgads.h                                         *
*  Author              :  Venkata G                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with AdManager                    *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:    $$Date:                                      $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_EPG_ADS_H_
#define _NAT_EPG_ADS_H_

typedef struct _JNI_AD_ASSET
{
    jobject     jTextAsset;
    jstring     jImageAsset;
    jstring     jVideoAsset;
    jbyteArray  jLink;
    jint        jAssetType;
    jint        jZoneID;
    jint        jCampaignID;
    jint        jAssetID;
    jint        jDuration;
}JNI_AD_ASSET;

#define NATEPGADS_natSetAdAcquisitionStatusCallback  \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natSetAdAcquisitionStatusCallback

#define NATEPGADS_natStartAdAcquisition  \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natStartAdAcquisition

#define NATEPGADS_natGetAdAsset \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natGetAdAsset

#define NATEPGADS_natSetAutoAdCallback  \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natSetAutoAdCallback

#define NATEPGADS_natGetNumofAdAssets  \
    Java_com_nds_core_epg_epgads_AdAssetListImpl_natGetNumofAdAssets

#define NATEPGADS_natGetAdAssetList  \
    Java_com_nds_core_epg_epgads_AdAssetListImpl_natGetAdAssetList

#define NATEPGADS_natSetDisplayStatus \
    Java_com_nds_core_epg_epgads_AdAssetImpl_natSetDisplayStatus

#define NATEPGADS_natStartAdPersistence  \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natStartAdPersistence

#define NATEPGADS_natInitializeAdManager \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natInitializeAdManager

#define NATEPGADS_natGetAdAssetByAssetID \
    Java_com_nds_core_epg_epgads_AdManagerImpl_natGetAdAssetByAssetID

#endif /* _NAT_EPG_ADS_H_ */

