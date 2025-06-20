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
*  Task/Module Name    :  Native part of CA Module                            *
*  File Name           :  natPurchase.h                                       *
*  Author              :  Latish Gianchandani                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG CAManager                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.3  $$Author:   latishg  $$Date:   Oct 16 2006 20:19:52  $ *
*                                                                             *
******************************************************************************/

#ifndef _NAT_PURCHASE_H_
#define _NAT_PURCHASE_H_



typedef struct
    _JNI_PURCHASE_OPTION
    {
        jobject     eventLocator;
        jintArray   purchaseProblem;
        jstring     price;
        jlong       endOfBlackout;
        jlong       rentDuration;
        jlong       expirationDate;
        jlong       finalExpirationDate;
        jlong       purchaseDate;
        jint        index;
        jint        entitlementType;
        jint        entitlementStatus;
        jint        componentTypes;
        jint        optionID;
        jint        CAServiceID;
        jint        accountTag;
        jint        entitlementSlotNumber;
        jint        entitlementLocation;
        jint        purchaseType;
        jint        thresholdExceeded;
        jint        ppvSlotsAlmostFull;
        jint        overridden;
        jint        purchaseSlotNumber;
    } JNI_PURCHASE_OPTION;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_PURCHASE_OPTION * JNI_PURCHASE_OPTION_OBJREF;
#else
    typedef jobject JNI_PURCHASE_OPTION_OBJREF;
#endif



typedef struct
    _JNI_PURCHASE
    {
        jobject     xtvEventLocator;
        jobject     locator;
        jobject     price;
        jbyteArray  exPurchaseData;
        jlong       expirationDate;
        jlong       purchaseDate;
        jlong       rentDuration;
        jlong       finalExpirationDate;
        jint        slotNumber;
        jint        CAServiceID;
		jint        seriesID;
        jint        purchaseType;
        jint        viewed;
        jint        cancelled;
        jint        reported;
        jint        xtvLocatorValid;
        jint        nvramSlotNumber;
        jint        entitlementType;
        jint        entitlementStatus;
    } JNI_PURCHASE;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_PURCHASE * JNI_PURCHASE_OBJREF;
#else
	typedef jobject JNI_PURCHASE_OBJREF;
#endif


typedef struct
	_JNI_PURCHASE_OPTION_FILTER
	{
		jint    optionType;
		jint    bestOption;
	} JNI_PURCHASE_OPTION_FILTER;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_PURCHASE_OPTION_FILTER * JNI_PURCHASE_OPTION_FILTER_OBJREF;
#else
	typedef jobject JNI_PURCHASE_OPTION_FILTER_OBJREF;
#endif


typedef struct _JNI_PURCHASE_AUXILIARY_DATA
{
    jstring productName;   /* productName */
    jstring productPrice;   /* productPrice */
    jlong   offerId;
    jint    entityType;    /* PPV or PDL or package or IAPP*/
    jint    purchaseType;  /* device or domain */
    jint    actionType;    /* regular purchase or Hed End Purchase */
    jint    paymentType;   /* paymentType*/
} JNI_PURCHASE_AUXILIARY_DATA;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_PURCHASE_AUXILIARY_DATA * JNI_PURCHASE_AUXILIARY_DATA_OBJREF;
#else
	typedef jobject JNI_PURCHASE_AUXILIARY_DATA_OBJREF;
#endif

#ifdef FEATURE_ENABLE_HEP_SUPPORT

typedef struct _JNI_AUTHORIZATION_STATUS
{
    jlong expiryDate;
    jlong  authorizeItemId;
    jint  authorizationStatus;
} JNI_AUTHORIZATION_STATUS;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_AUTHORIZATION_STATUS * JNI_AUTHORIZATION_STATUS_OBJREF;
#else
	typedef jobject JNI_AUTHORIZATION_STATUS_OBJREF;
#endif

typedef struct _JNI_AUTHORIZATION_AUXILIARY_DATA
{
    jlongArray  offerIDs;
    jlongArray  assetIDs;
    jlong deviceIdInfo;
    jint exclusionCriteriaMask;
} JNI_AUTHORIZATION_AUXILIARY_DATA;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_AUTHORIZATION_AUXILIARY_DATA * JNI_AUTHORIZATION_AUXILIARY_DATA_OBJREF;
#else
	typedef jobject JNI_AUTHORIZATION_AUXILIARY_DATA_OBJREF;
#endif

#endif /* FEATURE_ENABLE_HEP_SUPPORT */

typedef struct
	_JNI_CA_ACCOUNT_INFO
	{
		jstring limit;
		jstring balance;
		jstring bonus;
		jstring purchased;
		jint	accountId;
	} JNI_CA_ACCOUNT_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_CA_ACCOUNT_INFO * JNI_CA_ACCOUNT_INFO_OBJREF;
#else
	typedef jobject JNI_CA_ACCOUNT_INFO_OBJREF;
#endif


STATUS
    NATPURCHASE_DeSerializePurchaseOption(NatEnv* env, jobject jPurchaseOption, PURCHASE_OPTION* purchase_option);

STATUS
    NATPURCHASE_SerializePurchase(NatEnv* env, jobject jPurchase, PURCHASE_INFO* purchase);

STATUS
    NATPURCHASE_DeSerializePurchase(NatEnv* env, jobject jPurchase, PURCHASE_INFO* purchase);

STATUS 
    NATPURCHASE_SerializePurchaseAuxiliaryData(NatEnv* env, jobject jPurchaseAuxiliaryData, PURCHASE_AUXILIARY_DATA* aux_data);

STATUS 
    NATPURCHASE_DeSerializePurchaseAuxiliaryData(void * env, jobject jPurchaseAuxiliaryData, PURCHASE_AUXILIARY_DATA *aux_data);

#define NATPURCHASE_natCreatePurchaseOptionList     \
    Java_com_nds_core_epg_videoguard_PurchaseOptionListImpl_natCreatePurchaseOptionList

#define NATPURCHASE_natGetPurchaseOptionList        \
    Java_com_nds_core_epg_videoguard_PurchaseOptionListImpl_natGetPurchaseOptionList

#define NATPURCHASE_natDestroyPurchaseOptionList    \
    Java_com_nds_core_epg_videoguard_PurchaseOptionListImpl_natDestroyOptionList

#define NATPURCHASE_natGetPurchaseOption            \
    Java_com_nds_core_epg_videoguard_PurchaseOptionImpl_natGetPurchaseOption

#define NATPURCHASE_natPurchase                     \
    Java_com_nds_core_epg_videoguard_PurchaseImpl_natPurchase

#define NATPURCHASE_natCancelPurchase               \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natCancelPurchase

#define NATPURCHASE_natPurchaseEx \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natPurchaseEx

#define NATPURCHASE_natSetPurchaseEventCallback \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetPurchaseEventCallback

#define NATPURCHASE_natGetPurchaseInfo              \
    Java_com_nds_core_epg_videoguard_PurchaseImpl_natGetPurchaseInfo

#define NATPURCHASE_natSetPurchaseInfo              \
    Java_com_nds_core_epg_videoguard_PurchaseImpl_natSetPurchaseInfo

#define  NATPURCHASE_natGetCAAccountInfo            \
    Java_com_nds_core_epg_videoguard_CASubscriberAccountImpl_natGetCAAccountInfo

#define NATPURCHASE_natGetPurchaseInfoEx \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetPurchaseInfoEx

/* ULive01726462-[Engine]-Extending QR Code feature for OPPV mode */
#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
#define NATPURCHASE_natRequestQRCode \
    Java_com_nds_core_epg_videoguard_PurchaseOptionImpl_natRequestQRCode

#define NATPURCHASE_natAddQRCodeListener \
    Java_com_nds_core_epg_videoguard_PurchaseOptionImpl_natAddQRCodeListener

#define NATPURCHASE_natGetNativeCanvasReference \
    Java_com_nds_core_epg_videoguard_PurchaseOptionImpl_natGetNativeCanvasReference
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT*/

#ifdef FEATURE_ENABLE_HEP_SUPPORT

#define NATPURCHASE_natRequestAuthorization \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natRequestAuthorization

#define NATPURCHASE_natGetAuthorizationStatusInfo \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetAuthorizationStatusInfo

#define NATPURCHASE_natCancelAuthorizationRequest \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natCancelAuthorizationRequest
#define NATPURCHASE_natRequestPullEmm \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natRequestPullEmm

#endif /* FEATURE_ENABLE_HEP_SUPPORT*/

#endif /*  _NAT_PURCHASE_H_ */



