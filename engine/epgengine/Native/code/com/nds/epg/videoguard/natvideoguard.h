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
*  File Name           :  natVideoguard.h                                     *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG CAManager                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.10  $$Author:   pramodk  $$Date:   Jun 13 2007 21:13:54  $ *
*                                                                             *
******************************************************************************/
#ifndef _NAT_VIDEOGUARD_H_
#define _NAT_VIDEOGUARD_H_

#ifndef COUNTRY_CODE_MAX_LENGTH
#define COUNTRY_CODE_MAX_LENGTH	3
#endif

/* Smart card chaining options */
#define CARD_CHAINING_START     0
#define CARD_CHAINING_CONTINUE  1
#define CARD_CHAINING_FINISH    2

#define RESPONSE_STATUS_FAILURE    0
#define RESPONSE_STATUS_SUCCESS    1


/* jni structure for serialisations */


typedef struct
    _JNI_CA_STATUS_DATA
    {
        jobject           eventLoc;
        jintArray        unknownCASystemIDs;
        jint                cardStatus;
        jint                viewingProblem;
        jint                secondaryViewingProblem;
        jint                messageNumber;
        jint                entitlementStatus;
        jint                entitlementType;
        jint                viewingProblemStreamComponentType;
        jint                purchasable;
        jboolean         clearModeAllowed;
    } JNI_CA_STATUS_DATA;

typedef struct 
    _JNI_VIDEOGUARD_MESSAGE
    {
        jint messageNumber;
    }JNI_VIDEOGUARD_MESSAGE;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_VIDEOGUARD_MESSAGE *JNI_VIDEOGUARD_MESSAGE_OBJREF;
#else
	typedef jobject JNI_VIDEOGUARD_MESSAGE_OBJREF;
#endif

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_CA_STATUS_DATA * JNI_CA_STATUS_DATA_OBJREF;
#else
	typedef jobject JNI_CA_STATUS_DATA_OBJREF;
#endif



typedef struct
	_JNI_DATE
	{
	    jlong msec;
	}JNI_DATE;
#ifndef FEATURE_STANDARD_JNI
	typedef JNI_DATE * JNI_DATE_OBJREF;
#else
	typedef jobject JNI_DATE_OBJREF;
#endif

typedef struct _JNI_SUBSCRIPTION_EXPIRATION_DATA
{
    jint thresholdType;        /* o == safe; 1 == warning; 2 == critical */
    jint daysRemaining;        /* Number of days remaining from current date to subscription expiration date*/
    jint minRechargeAmount;    /* Minimum recharge amount required for subscription */
    jint notificationReason;   /* Notified reason */
    jint featureState;         /* Feature active state */
    jint displayDuration;      /* Duration of Expiration date of the service on OSD -> For Prepaid Service Exp Feature*/
    jint notificationType;     /* Gets the Notification type. Low balance/Prepaid Service expiration. */
    jint caServiceId;          /* Ca service id of the current viewing service */
	jint timeOfDay; 		 /* Time of day to show OSD. Format is 0800 for 8AM, 2000 for 8 PM*/	
}JNI_SUBSCRIPTION_EXPIRATION_DATA;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_SUBSCRIPTION_EXPIRATION_DATA * JNI_SUBSCRIPTION_EXPIRATION_DATA_OBJREF;
#else
	typedef jobject JNI_SUBSCRIPTION_EXPIRATION_DATA_OBJREF;

#endif

typedef struct _JNI_SUBSCRIPTION_EXPIRATION_PARAMS
{
	jlong expirationDate;
	jint warningThreshold;
	jint criticalThreshold;
	jint minRechargeAmount; /* Minimum recharge amount required for subscription */
	jint timeOfDay; 		 /* Time of day to show OSD. Format is 0800 for 8AM, 2000 for 8 PM*/
	jint periodicity;	
	jint featureState;         /* Feature active state */
}JNI_SUBSCRIPTION_EXPIRATION_PARAMS;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_SUBSCRIPTION_EXPIRATION_PARAMS * JNI_SUBSCRIPTION_EXPIRATION_PARAMS_OBJREF;
#else
	typedef jobject JNI_SUBSCRIPTION_EXPIRATION_PARAMS_OBJREF;
#endif

#ifdef FEATURE_ACCOUNT_BALANCE
typedef struct _JNI_ACCOUNT_BALANCE_INFO
{
    jint balanceGenerationDate;
    jint previousRechargeDate;
    jint nextRechargeDate;
    jint originalBalance;
    jint currentBalance;
    jint dailyBurnRate;
    jint previousRechargeAmount;
    jint monthlyRent;
}JNI_ACCOUNT_BALANCE_INFO;

#ifndef FEATURE_STANDARD_JNI
	typedef JNI_ACCOUNT_BALANCE_INFO * JNI_ACCOUNT_BALANCE_INFO_OBJREF;
#else
	typedef jobject JNI_ACCOUNT_BALANCE_INFO_OBJREF;
#endif
#endif /* FEATURE_ACCOUNT_BALANCE */

#ifdef FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT
typedef struct _JNI_DRMA_STATUS
{
    jint drmaStatus;
}JNI_DRMA_STATUS;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_DRMA_STATUS * JNI_DRMA_STATUS_OBJREF;
#else
    typedef jobject JNI_DRMA_STATUS_OBJREF;
#endif
#endif /* FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT */

/* SI Manager */
#define NATVIDEOGUARD_natSetCAStatusCallback                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetCAStatusCallback

#define NATVIDEOGUARD_natGetCurrentCAStatus                 \
    Java_com_nds_core_epg_videoguard_CAStatusImpl_natGetCurrentCAStatus

#define NATVIDEOGUARD_natGetCAMessage         				\
	Java_com_nds_core_epg_videoguard_CAStatusImpl_natGetCAMessage

#define NATVIDEOGUARD_natVerifyPassword                     \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natVerifyPassword

#define NATVIDEOGUARD_natGetCAMessageFromProblem            \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCAMessageFromProblem

#define NATVIDEOGUARD_natGetCAMessageFromProblemArray            \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCAMessageFromProblemArray

#define NATVIDEOGUARD_natOverrideUserRestrictions           \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natOverrideUserRestrictions

#define NATVIDEOGUARD_natSmartCardChaining                  \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSmartCardChaining

#define NATVIDEOGUARD_natIsCardActivated                  \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natIsCardActivated

#define NATVIDEOGUARD_natFutureEventEnquiry                 \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natFutureEventEnquiry

#define NATVIDEOGUARD_natFutureEventEnquiryFECM                 \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natFutureEventEnquiryFECM

#define NATVIDEOGUARD_natCancelFutureEventEnquiryFECM   \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natCancelFutureEventEnquiryFECM

#define NATVIDEOGUARD_natInitiateSilentPurchaseProcess       \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natInitiateSilentPurchaseProcess

#define NATVIDEOGUARD_natGetOPPVEventIdentifier             \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetOPPVEventIdentifier

#define NATVIDEOGUARD_natGetSmartCardStatus		             \
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetSmartCardStatus

#define NATVIDEOGUARD_natImageVersionInSmartCard		             \
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natImageVersionInSmartCard

#define NATVIDEOGUARD_natIsXtvSupported						\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natIsXtvSupported

#define NATVIDEOGUARD_natIsSmartCardPaired						\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natIsSmartCardPaired

#define NATVIDEOGUARD_natSetCountryAndRegion					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetCountryAndRegion
#define NATVIDEOGUARD_natGetRegionID \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetRegionID
#define NATVIDEOGUARD_natGetCountryCode \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCountryCode

#define NATVIDEOGUARD_natSetBouquetID                       \
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetBouquetID

#define NATVIDEOGUARD_natGetBouquetID                       \
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetBouquetID

#define NATVIDEOGUARD_natReadCAPersonalBytes					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natReadCAPersonalBytes
	
#define NATVIDEOGUARD_natReadServiceBitmapBlock					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natReadServiceBitmapBlock

#define NATVIDEOGUARD_natReadPpvSeries					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natReadPpvSeries

#define NATVIDEOGUARD_natReadOppvTable					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natReadOppvTable

#define NATVIDEOGUARD_natReadExtDiagData					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natReadExtDiagData

#define NATVIDEOGUARD_natGetRegionProperties					\
	Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetRegionProperties

#define NATVIDEOGUARD_natIsCurrentServiceComponentScrambled		             \
		Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natIsCurrentServiceComponentScrambled

#define NATVIDEOGUARD_natGetCurrencyID                       \
        Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCurrencyID

#define NATVIDEOGUARD_natGetPriceStringFromToken                       \
        Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetPriceStringFromToken

#define NATVIDEOGUARD_natGetZipCode                       \
        Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetZipCode

#define NATVIDEOGUARD_natSetCASystemCallback                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetCASystemCallback

#define NATVIDEOGUARD_natSetExtendedPurchaseData				\
	Java_com_nds_epg_videoguard_VideoGuardManager_natSetExtendedPurchaseData

#define NATVIDEOGUARD_natGetComponentViewingProblem             \
	Java_com_nds_core_epg_videoguard_CAStatusImpl_natGetComponentViewingProblem

#define NATVIDEOGUARD_natGetExpirationDateFromCAServiceId           \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetExpirationDateFromCAServiceId

#define NATVIDEOGUARD_natSetProximityEnforcementCallback                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetProximityEnforcementCallback

#define NATVIDEOGUARD_natGetOPPVEventPrice \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetOPPVEventPrice

#define NATVIDEOGUARD_natInitiateCACallback \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natInitiateCACallback

#define NATVIDEOGUARD_natGetCASubscriptionStatus				\
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCASubscriptionStatus


#define NATVIDEOGUARD_natSetSubscriptionExpirationCallback                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetSubscriptionExpirationCallback

#define NATVIDEOGUARD_natGetSubscriptionExpirationInfo  \
    Java_com_nds_core_epg_videoguard_SubscriptionExpirationInfoImpl_natGetSubscriptionExpirationInfo

#define NATVIDEOGUARD_natGetSubscriptionExpirationParams  \
		Java_com_nds_core_SubscriptionExpirationInfo_natGetSubscriptionExpirationParams

#define NATVIDEOGUARD_natGetSubscriptionEndDate \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetSubscriptionEndDate

#define NATVIDEOGUARD_natGetCASubscriptionStatus          \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCASubscriptionStatus

#ifdef FEATURE_ACCOUNT_BALANCE
#define NATVIDEOGUARD_natGetPackageName  \
    Java_com_nds_core_AccountBalanceInfo_natGetPackageName
	
#define NATVIDEOGUARD_natGetAccountBalanceInfo  \
    Java_com_nds_core_AccountBalanceInfo_natGetAccountBalanceInfo
#define NATVIDEOGUARD_natGetAccountBalanceData  \
    Java_com_nds_core_AccountBalanceInfo_natGetAccountBalanceData
#endif /* FEATURE_ACCOUNT_BALANCE */

#define NATVIDEOGUARD_natSetLowBalanceBmailAsRead \
    Java_com_nds_core_SubscriptionExpirationInfo_natSetLowBalanceBmailAsRead

#define NATVIDEOGUARD_natGetLowBalanceBmailReadStatus \
    Java_com_nds_core_SubscriptionExpirationInfo_natGetLowBalanceBmailReadStatus

#define NATVIDEOGUARD_natSetExpirationDetailsViewed  \
   Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetExpirationDetailsViewed

#define NATVIDEOGUARD_natSetVideoGuardStatusCallBack  \
    Java_com_nds_core_epg_videoguard_VideoGuardStatusEventHandler_natSetVideoGuardStatusCallBack

#define NATVIDEOGUARD_natGetFutureEventLocator  \
    Java_com_nds_core_epg_videoguard_PurchaseStatusFutureEventImpl_natGetFutureEventLocator

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT

#define NATVIDEOGUARD_natSetPurchaseCredentialsUpdateCb \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetPurchaseCredentialsUpdateCb

#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT*/

#define NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled  \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natIsThirdPartyFTASubscriptionEnabled

#ifdef FEATURE_HEP_BILL_ON_VIEW
#define NATVIDEOGUARD_natSetViewReportEventCallback \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetViewReportEventCallback    
#endif /* FEATURE_HEP_BILL_ON_VIEW */

#define NATVIDEOGUARD_natGetVideoGuardMessageText  \
    Java_com_nds_core_epg_videoguard_VideoGuardMessageImpl_natGetVideoGuardMessageText

#define NATVIDEOGUARD_natGetVideoGuardMessageTextCharacterSet  \
    Java_com_nds_core_epg_videoguard_VideoGuardMessageImpl_natGetVideoGuardMessageTextCharacterSet

#ifdef FEATURE_ENABLE_HEP_SUPPORT

#define NATVIDEOGUARD_natSetAuthorizationEventCallback \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetAuthorizationEventCallback

#endif /* FEATURE_ENABLE_HEP_SUPPORT*/

#ifdef FEATURE_DRM_SUPPORT
#define NATVIDEOGUARD_natGetDRMActiveServices \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetDRMActiveServices
#endif /* FEATURE_DRM_SUPPORT*/

#ifdef FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT
#define NATVIDEOGUARD_natGetDRMAStatus \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetDRMAStatus

#define NATVIDEOGUARD_natGetDRMDomainId \
        Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetDRMDomainId
#endif /* FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT */

#define NATVIDEOGUARD_natGetCASubscriptionMonitoringStatus              \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCASubscriptionMonitoringStatus

#define NATVIDEOGUARD_natSetWhitelistedFTAServices      \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetWhitelistedFTAServices
    
#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#define NATVIDEOGUARD_natGetCaServiceMapperStatus                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natGetCaServiceMapperStatus

#define NATVIDEOGUARD_natSetCaServiceMapperStatusListener                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetCaServiceMapperStatusListener
#endif

#ifdef FEATURE_FP_MONITORING
#define NATVIDEOGUARD_natSetFPSanctionOSDListener \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetFPSanctionOSDListener

#define NATVIDEOGUARD_natFPMonitorClearSanctionState \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natFPMonitorClearSanctionState
#endif /* FEATURE_FP_MONITORING */

#define NATVIDEOGUARD_natSetWatermarkEventCallback                \
    Java_com_nds_core_epg_videoguard_VideoGuardManagerImpl_natSetWatermarkEventCallback

#endif /*  _NAT_VIDEOGUARD_H_ */

