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
*  Task/Module Name    :  Native part of offerModule                        *
*  File Name           :  natoffer.h                                         *
*  Author              :  amitg                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with PPV Offer                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:     $$Date:   $ *
*                                                                             *
******************************************************************************/

#ifdef FEATURE_MULTI_OFFER

#ifndef _NAT_OFFER_H_
#define _NAT_OFFER_H_
/*
typedef struct _JNI_PPV_OFFER_FILTER_IMPL
{
    jobject jeventobj;
    jint jOfferFilterType;
    jint jOfferId;
    jint jPageNum;
    jint jGenreId;
}JNI_PPV_OFFER_FILTER_IMPL;*/

typedef struct _JNI_PPV_OFFER_FILTER_IMPL
{
    jobject evtLoc;
    jint offerFilterType;
    jint offerId;
    jint pageNumber;
    jint genreId;
}JNI_PPV_OFFER_FILTER_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PPV_OFFER_FILTER_IMPL* JNI_PPV_OFFER_FILTER_IMPL_REF;
#else
typedef jobject JNI_PPV_OFFER_FILTER_IMPL_REF;
#endif


/*
typedef struct _JNI_PPV_OFFER_IMPL
{
    jstring jOfferName;
    jstring jOfferRef;
    jstring jOfferPrice;
    jbyteArray jOfferFecm;
    jint jofferId;
    jint jOfferType;
    jint jNumOfItemsInThisOffer;
    jint jCopyProtectionFlag;
    jint jGenreCode;
    jint jLastBroadcastDay;
    jint jLastBroadcastTime;
    jint jOfferNameCharSet;		
}JNI_PPV_OFFER_IMPL;*/

typedef struct _JNI_PPV_OFFER_IMPL
{
    jstring offerName;
    jstring offerReference;
    jstring offerPrice;
    jbyteArray offerFecm;
    jint offerId;
    jint offerType;
    jint numOfItemsInThisOffer;
    jint copyProtectionFlag;
    jint genreCode;
    jint lastBroadcastDay;
    jint lastBroadcastTime;
    jint offerNameCharSet;
}JNI_PPV_OFFER_IMPL;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_PPV_OFFER_IMPL* JNI_PPV_OFFER_IMPL_REF;
#else
typedef jobject JNI_PPV_OFFER_IMPL_REF;
#endif

typedef enum
{
    OFFER_FILTER_NONE = 0,
    OFFER_FILTER_EVENT,
    OFFER_FILTER_PROGRAM,
    OFFER_FILTER_PACKAGE
}OFFER_FILTER_TYPE;

#define NATOFFER_natGetNumberOfOffers     \
        Java_com_nds_core_epg_si_offer_PPVOfferListImpl_natGetNumberOfOffers
        
#define NATOFFER_natGetOfferList     \
        Java_com_nds_core_epg_si_offer_PPVOfferListImpl_natGetOfferList

#define NATOFFER_natGetProgramOffersInPackage     \
        Java_com_nds_core_epg_si_offer_PPVOfferListImpl_natGetProgramOffersInPackage

#define NATOFFER_natGetMultiofferSiQueryResponse   \
		Java_com_nds_core_epg_si_offer_MultiOfferSiQueryResponseImpl_natGetMultiOfferSiQueryResponse

#define NATOFFER_natGetNumberOfItemsInThisOffer     \
        Java_com_nds_core_epg_si_offer_PPVOfferEventListImpl_natGetNumberOfItemsInThisOffer

#define NATOFFER_natGetEventListInThisOffer     \
        Java_com_nds_core_epg_si_offer_PPVOfferEventListImpl_natGetEventListInThisOffer

#define NATOFFER_natGetMultiOfferSiQueryResponseCharset		\
		Java_com_nds_core_epg_si_offer_MultiOfferSiQueryResponseImpl_natGetMultiOfferSiQueryResponseCharset
        
#endif /* _NAT_OFFER_H_ */

#endif /* FEATURE_MULTI_OFFER */

