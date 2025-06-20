/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Rich Metadata
 *  Task/Module Name     : Rich Metadata
 *  File Name            : natmdm.h
 *  Author               : Abhoy Goyal
 *  Originated           : 28-09-2011
 *
 *  Description          : Native header file for rich metadata module.
 *
 *******************************************************************************/
#ifndef _NAT_MDM_H_
#define _NAT_MDM_H_

typedef struct _JNI_AUDIO_LANG
{
    jstring audioLang;
} JNI_AUDIO_LANG;

typedef struct _JNI_AWARD_INFO
{
    jstring awardInfo;
} JNI_AWARD_INFO;

typedef struct _JNI_BASE_CONTENT
{
    jobject groupInfo;
    jstring contentIdentifier;
    jstring productionLocation;
    jstring contentTitle;
    jstring serviceId;
    jbyteArray userNibble;
    jlong selfHandle;
    jlong contentDuration;
    jlong startTime;
    jlong endAvailibility;
    jint baseContentType;
    jint sourceType;
    jint parentalRating;
    jint starRating;
    jint audioType;
    jint aspectRatio;
    jint videoFormat;
    jint productionYear;
    jint eventId;
    /*Because of padding jint is being used in Native*/
    jint catchup;
    jint adult;
} JNI_BASE_CONTENT;

typedef struct _JNI_BASE_OFFER
{
    jstring offerDescription;
    jlong selfHandle;
    jlong offerId;
    jlong startTime;
    jlong expiryTime;
    jlong plannerRetention;
} JNI_BASE_OFFER;

typedef struct _JNI_CLASSIFICATION
{
    jobject mediaList;
    jobject subClassifDescriptorList;
    jobject  metadataDescriptor;
    jstring classificationKey;
    jstring classificationName;
    jstring shortClassificationName;
    jstring recAttributes;
    jlong selfHandle;
    jint classificationType;
    jint parentalRating;
    /*Request Type should not be filled here in Native*/
    jint requestType;
    /*Because of padding jint is being used in Native*/
    jint isAdult;
    jint isHidden;
    jint isDefault;
} JNI_CLASSIFICATION;

typedef struct _JNI_CONTENT_DELIVERY
{
    jstring contentIdentifier;
    jstring uri;
    jstring physicalContentId;
    jstring keyFileUrl;
    jlong selfHandle;
    jlong fileSize;
    jint deliveryType;
} JNI_CONTENT_DELIVERY;

typedef struct _JNI_CREDIT
{
    jobject mediaList;
    jstring personTitle;
    jstring personGivenName;
    jstring personFamilyName;
    jstring organisationName;
    jlong selfHandle;
    jint creditType;
} JNI_CREDIT;

typedef struct _JNI_CRITICS_REVIEW
{
    jstring criticsReview;
} JNI_CRITICS_REVIEW;

typedef struct _JNI_DRM_DETAILS
{
    jstring currencySymbol;
    jlong selfHandle;
    jlong price;
    jlong rentalDuration;
    /*Because of padding jint is being used in Native*/
    jint isIPPV;
    jint isOPPV;
    jint isSubscription;
    jint isFree;
    jint isISU;
} JNI_DRM_DETAILS;

typedef struct _JNI_OFFER_DRM_DETAILS
{
    jobject drmDetails;
    jint hasFECM;
    jint isBundle;
} JNI_OFFER_DRM_DETAILS;

typedef struct _JNI_CONTENT_DRM_DETAILS
{
    jobject drmDetails;
    jlong offerEndDateTime;
} JNI_CONTENT_DRM_DETAILS;

typedef struct _JNI_FECM
{
    jbyteArray fecmPayload;
} JNI_FECM;

typedef struct _JNI_GENRE
{
    jobject evtCategory;
    jstring name;
} JNI_GENRE;

typedef struct _JNI_GROUP_INFO
{
    jstring contentIdentifier;
    jstring episodeTitle;
    jlong seriesId;
    jlong seasonNumber;
    jlong episodeNumber;
    jlong numOfMembers;
    jint groupType;
} JNI_GROUP_INFO;

typedef struct _JNI_KEYWORD
{
    jstring keyword;
} JNI_KEYWORD;

typedef struct _JNI_MEDIA
{
    jstring uri;
    jlong selfHandle;
    jint mediaType;
} JNI_MEDIA;

typedef struct _JNI_METADATA_DESCRIPTOR
{
    jobjectArray metadataObj;
    jintArray propertyType;
    jobject metadata;
    jobject requestInfo;
    jstring contentIdentifier;
    jlong objHandle;
    jint respHandle;
    jint requestType;
    jint operationType;
} JNI_METADATA_DESCRIPTOR;

typedef struct _JNI_METADATA_REQUEST
{
    jobject reqInfo;
    jobject paramBag;
    jobject reqListener;
    jobject handler;
    jlong reqHndl;
    /*Because of padding jint is being used in Native*/
    jint reqInProgress;
} JNI_METADATA_REQUEST;

typedef struct _JNI_RELATED_MATERIAL
{
    jstring contentIdentifier;
    jlong selfHandle;
    jint materialClassificationType;
    jint materialContentType;
} JNI_RELATED_MATERIAL;

typedef struct _JNI_REQUEST_INFO
{
    jobject reqDataTable;
    jobject filter;
    jobject sortCriteria;
    jint requestType;
    jint filterMask;
} JNI_REQUEST_INFO;

typedef struct _JNI_FILTER_DATA
{
    jobjectArray filterData;
    jintArray filterType;
} JNI_FILTER_DATA;

typedef struct _JNI_SORT_DATA
{
    jint order;
    jint type;
} JNI_SORT_DATA;

typedef struct _JNI_SUBTITLE_LANG
{
    jstring subLang;
} JNI_SUBTITLE_LANG;

typedef struct _JNI_WEB_KEY
{
    jstring webKey;
    jstring sourceName;
    jstring sourceLogo;
    jstring sourceHomePage;
    jstring sourceUri;
    jlong selfHandle;
} JNI_WEB_KEY;

typedef struct _JNI_PARAM_BAG
{
    jobjectArray strParamArray;
    jintArray intParamArray;
    jlong datasetHandle;
} JNI_PARAM_BAG;

typedef struct _JNI_EXTENDED_DESCRIPTION
{
    jstring descKey;
    jstring descValue;
    jlong selfHandle;
} JNI_EXTENDED_DESCRIPTION;

typedef struct _JNI_STAR_RATINGS
{
    jstring descKey;
    jlong selfHandle;
    jint descValue;
} JNI_STAR_RATINGS;

typedef struct _JNI_CLASSIFICATION_ID_MAP
{
    jobject nodeList;
    jstring clasificationKey;
    jlong selfHandle;
} JNI_CLASSIFICATION_ID_MAP;

typedef struct _JNI_CLASSIFICATION_NODE
{
    jstring cid; /* classificationId */
    jstring pathName;
    jstring nodeIdPath;
    jlong selfHandle;
}JNI_CLASSIFICATION_NODE;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_AUDIO_LANG* JNI_AUDIO_LANG_REF;
    typedef JNI_AWARD_INFO* JNI_AWARD_INFO_REF;
    typedef JNI_BASE_CONTENT* JNI_BASE_CONTENT_REF;
    typedef JNI_BASE_OFFER* JNI_BASE_OFFER_REF;
    typedef JNI_CLASSIFICATION* JNI_CLASSIFICATION_REF;
    typedef JNI_CONTENT_DELIVERY* JNI_CONTENT_DELIVERY_REF;
    typedef JNI_CREDIT* JNI_CREDIT_REF;
    typedef JNI_CRITICS_REVIEW* JNI_CRITICS_REVIEW_REF;
    typedef JNI_DRM_DETAILS* JNI_DRM_DETAILS_REF;
    typedef JNI_OFFER_DRM_DETAILS* JNI_OFFER_DRM_DETAILS_REF;
    typedef JNI_CONTENT_DRM_DETAILS* JNI_CONTENT_DRM_DETAILS_REF;
    typedef JNI_FECM* JNI_FECM_REF;
    typedef JNI_GENRE* JNI_GENRE_REF;
    typedef JNI_GROUP_INFO* JNI_GROUP_INFO_REF;
    typedef JNI_KEYWORD* JNI_KEYWORD_REF;
    typedef JNI_MEDIA* JNI_MEDIA_REF;
    typedef JNI_METADATA_DESCRIPTOR* JNI_METADATA_DESCRIPTOR_REF;
    typedef JNI_METADATA_REQUEST* JNI_METADATA_REQUEST_REF;
    typedef JNI_RELATED_MATERIAL* JNI_RELATED_MATERIAL_REF;
    typedef JNI_REQUEST_INFO* JNI_REQUEST_INFO_REF;
    typedef JNI_FILTER_DATA* JNI_FILTER_DATA_REF;
    typedef JNI_SUBTITLE_LANG* JNI_SUBTITLE_LANG_REF;
    typedef JNI_WEB_KEY* JNI_WEB_KEY_REF;
    typedef JNI_PARAM_BAG* JNI_PARAM_BAG_REF;
    typedef JNI_EXTENDED_DESCRIPTION* JNI_EXTENDED_DESCRIPTION_REF;
    typedef JNI_STAR_RATINGS* JNI_STAR_RATINGS_REF;
    typedef JNI_SORT_DATA* JNI_SORT_DATA_REF;
    typedef JNI_CLASSIFICATION_ID_MAP *JNI_CLASSIFICATION_ID_MAP_REF;
    typedef JNI_CLASSIFICATION_NODE *JNI_CLASSIFICATION_NODE_REF;
#else
    typedef jobject JNI_AUDIO_LANG_REF;
    typedef jobject JNI_AWARD_INFO_REF;
    typedef jobject JNI_BASE_CONTENT_REF;
    typedef jobject JNI_BASE_OFFER_REF;
    typedef jobject JNI_CLASSIFICATION_REF;
    typedef jobject JNI_CONTENT_DELIVERY_REF;
    typedef jobject JNI_CREDIT_REF;
    typedef jobject JNI_CRITICS_REVIEW_REF;
    typedef jobject JNI_DRM_DETAILS_REF;
    typedef jobject JNI_OFFER_DRM_DETAILS_REF;
    typedef jobject JNI_CONTENT_DRM_DETAILS_REF;
    typedef jobject JNI_FECM_REF;
    typedef jobject JNI_GENRE_REF;
    typedef jobject JNI_GROUP_INFO_REF;
    typedef jobject JNI_KEYWORD_REF;
    typedef jobject JNI_MEDIA_REF;
    typedef jobject JNI_METADATA_DESCRIPTOR_REF;
    typedef jobject JNI_METADATA_REQUEST_REF;
    typedef jobject JNI_RELATED_MATERIAL_REF;
    typedef jobject JNI_REQUEST_INFO_REF;
    typedef jobject JNI_FILTER_DATA_REF;
    typedef jobject JNI_SUBTITLE_LANG_REF;
    typedef jobject JNI_WEB_KEY_REF;
    typedef jobject JNI_PARAM_BAG_REF;
    typedef jobject JNI_EXTENDED_DESCRIPTION_REF;
    typedef jobject JNI_STAR_RATINGS_REF;
    typedef jobject JNI_SORT_DATA_REF;
    typedef jobject JNI_CLASSIFICATION_ID_MAP_REF;
    typedef jobject JNI_CLASSIFICATION_NODE_REF;
#endif

void com_nds_core_epg_metadata_shutdown(void);

/* Native methods of ParamBag */
#define NATMDM_natCreateParamBag \
    Java_com_nds_core_epg_metadata_ParamBagImpl_natCreateParamBag

#define NATMDM_natDispose \
    Java_com_nds_core_epg_metadata_ParamBagImpl_natDispose

/* Native methods of MetadataRequestImpl */
#define NATMDM_natConfigureRequest \
    Java_com_nds_core_epg_metadata_MetadataRequestImpl_natConfigureRequest

#define NATMDM_natCreateMetadataRequest \
    Java_com_nds_core_epg_metadata_MetadataRequestImpl_natCreateMetadataRequest

#define NATMDM_natSend \
    Java_com_nds_core_epg_metadata_MetadataRequestImpl_natSend

#define NATMDM_natCancel \
    Java_com_nds_core_epg_metadata_MetadataRequestImpl_natCancel

#define NATMDM_natDestroy \
    Java_com_nds_core_epg_metadata_MetadataRequestImpl_natDestroy

/* Native methods of MetadataDescriptorListImpl */
#define NATMDM_natGetDescriptorListSize \
    Java_com_nds_core_epg_metadata_MetadataDescriptorListImpl_natGetDescriptorListSize

#define NATMDM_natGetDatasetHandles \
    Java_com_nds_core_epg_metadata_MetadataDescriptorListImpl_natGetDatasetHandles

#define NATMDM_natGetDescriptorListCount \
    Java_com_nds_core_epg_metadata_MetadataDescriptorListImpl_natGetDescriptorListCount

#define NATMDM_natFillDescriptors \
    Java_com_nds_core_epg_metadata_MetadataDescriptorListImpl_natFillDescriptors

#define NATMDM_natDestroyRequestSync \
    Java_com_nds_core_epg_metadata_MetadataDescriptorListImpl_natDestroyRequestSync

/* MetadataResponseEventImpl.java */
#define NATMDM_natDestroyResponse \
    Java_com_nds_core_epg_metadata_MetadataResponseEventImpl_natDestroyResponse

/* Native methods of MetadataDescriptorImpl. */
#define NATMDM_natGetProperty \
    Java_com_nds_core_epg_metadata_MetadataDescriptorImpl_natGetProperty

#define NATMDM_natGetPropertyByName \
    Java_com_nds_core_epg_metadata_MetadataDescriptorImpl_natGetPropertyByName

#define NATMDM_natGetProperties \
    Java_com_nds_core_epg_metadata_MetadataDescriptorImpl_natGetProperties

/* Native methods of MetadataListImpl */
#define NATMDM_natGetMetadataListSize \
    Java_com_nds_core_epg_metadata_MetadataListImpl_natGetMetadataListSize

#define NATMDM_natGetMetadataPropertyList \
    Java_com_nds_core_epg_metadata_MetadataListImpl_natGetMetadataPropertyList

#ifdef FEATURE_SYSTEM_HEALTH_REPORT
#define NATMDM_natGetSystemReport \
    Java_com_nds_core_epg_metadata_MetadataRequestStatusImpl_natGetSystemReport
#endif /* FEATURE_SYSTEM_HEALTH_REPORT */

#endif /* _NAT_MDM_H_ */

