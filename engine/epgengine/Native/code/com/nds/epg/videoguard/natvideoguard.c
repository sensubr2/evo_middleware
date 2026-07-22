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
*  File Name           :  natVideoguard.c                                     *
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
*  $Revision:   1.23  $$Author:   pramodk  $$Date:   Jun 13 2007 21:12:38  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include <string.h>
#include <time.h>
#include <stdint.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_cmm.h"
#include "apicontext.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "parental.h"
#include "videoguard.h"
#include "blocked.h"
#include "context.h"
#include "timebasedblock.h"
#include "streamstate.h"
#ifdef FEATURE_HEP_BILL_ON_VIEW
#include "billonview.h"
#endif

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "natutil.h"
#include "natlocator.h"
#include "natvideoguard.h"
#include "nds_comm.h"
#include "applog.h"

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
#include "caservicemapping.h"
#endif

#ifdef FEATURE_FP_MONITORING
#include "transportstream.h"
#include "fpmonitor.h"
#endif /* FEATURE_FP_MONITORING */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_VIDEOGUARD_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_DIGIT_IN_CARD_VERION		5


#define EPGE_MAX_ACCOUNT_BALANCE_INFO (255)

/* CA Status callback members */
static jobject   CAStatusCallbackObj    = 0;
static NAT_METHOD CAStatusCallbackMeth   = NULLVAL;

/* CA System callback members */
static jobject   CASystemCallbackObj    = 0;
static NAT_METHOD CASystemCallbackMeth   = NULLVAL;

/* Proximity Enforcement callback members */
static jobject   ProximityEnforcementCallbackObj    = 0;
static NAT_METHOD ProximityEnforcementCallbackMeth   = NULLVAL;

/* Watermark hanlder callback members */
static jobject   WatermarkCallbackObj    = 0;
static NAT_METHOD WatermarkCallbackMeth   = NULLVAL;

/* VG Status callback members */
static jobject   VGStatusCallbackObj    = 0;
static NAT_METHOD VGStatusCallbackMeth   = NULLVAL;

/* Subscription expiration callback members */
static jobject   SubscriptionExpirationCallbackObj = 0;
static NAT_METHOD SubscriptionExpirationCallbackMeth = NULL;

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
/* Purchase credential update call back methods */
static jobject   PurchaseCredentialUpdateCallbackObj = 0;
static NAT_METHOD PurchaseCredentialUpdateCallbackMeth = NULLVAL;
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
/* authorization update call back methods */
static jobject   AuthorizationUpdateCallbackObj = 0;
static NAT_METHOD AuthorizationUpdateCallbackMeth = NULLVAL;
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
static jobject   CaServiceMapperStatusCallbackObj    = 0;
static NAT_METHOD CaServiceMapperStatusCallbackMeth   = NULLVAL;
#endif

#ifdef FEATURE_FP_MONITORING
/* FP Sanction OSD callback members */
static jobject    FPSanctionOSDCallbackObj   = 0;
static NAT_METHOD FPSanctionOSDCallbackMeth  = NULLVAL;
#endif /* FEATURE_FP_MONITORING */

static NatEnv * gEnv = NULL;
/* Purchase Option callback members for future PPV events - Latish*/
/*static jobject   PurchaseOptionCallbackObj    = 0;
static FDMethod *PurchaseOptionCallbackMeth   = NULL;
*/

#ifdef FEATURE_HEP_BILL_ON_VIEW
/* View Report Event callback objext & method.*/
static jobject   ViewReportCallbackObj    = 0;
static NAT_METHOD ViewReportCallbackMeth   = NULLVAL;
#endif

void
    NotifyJava_VGStatusChange( _in_ VG_STATUS_EVENT_TYPE event_type, _in_ USHORT event_status,
        _in_ USHORT ca_message);

void
    NotifyJava_CAStatusChange(USHORT notification_event, LOCATOR* locator,
        USHORT purchase_status);

void
    NotifyJava_CASystemChange( ULONG notification_event);

void NotifyJava_ProximityEnforcementChange(ULONG notification_event);

void NotifyJava_WatermarkEvent(ULONG wm_api, ULONG wm_error);

void NotifyJava_SubscriptionExpiration(void);

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
void   NotifyJava_CaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS status);
#endif

#ifdef FEATURE_FP_MONITORING
STATUS NotifyJava_FPSanctionOSD(_in_ UBYTE auto_tune_time);
#endif /* FEATURE_FP_MONITORING */

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
void NotifyJava_PurchaseCredentialUpdate(UBYTE updateStatus, PPV_TYPE ppvType);
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
void NotifyJava_HepAuthorizationUpdate(ULONG request_tag,
                CASM_AUTHORIZATION_REPONSE_STATUS reponse_status, ULONG num_of_result);
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

void
    com_nds_core_epg_videoguard_shutdown(void);

/* Converts a VIDEOGUARD_CA_STATUS structure to a JNI_CA_STATUS_DATA structure */
static STATUS
    SerialiseCAStatusData(_in_ NatEnv * env, _in_ VIDEOGUARD_CA_STATUS* ca_status,
            _out_ jobject jObjCAStatusData);

/* This function is to serialize the date object */
static STATUS
    SerializeDate(_in_ NatEnv * env, _out_ jobject jDate, _in_ ULONG date);

static STATUS SerialiseExpirationInfo(_in_ NatEnv *env,
     _in_ SUBSCRIPTION_EXPIRATION_INFO *expiry_info, _out_ jobject jObjExpirationInfo);

static STATUS SerialiseExpirationParams(_in_ NatEnv *env,
        _in_ SUBSCRIPTION_EXPIRATION_PARAMS *expiry_info, _out_ jobject jObjExpirationInfo);

#ifdef FEATURE_ACCOUNT_BALANCE
static void SerialiseAccountBalanceInfo(_in_ NatEnv *env,
             _in_ ACCOUNT_BALANCE_INFO *balance_info, _out_ jobject jAccountBalanceInfo);
#endif /* FEATURE_ACCOUNT_BALANCE */

static void SerialiseSubscriptionEndDate(_in_ ULONG end_date, _out_ jlong *returnValue);

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
static void PurchaseCredentialUpdateShutdown(void);
#endif /* #ifdef FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_HEP_BILL_ON_VIEW
static void NotifyJava_ViewReportEvent(USHORT view_report_status, USHORT reason_code);
#endif /* FEATURE_HEP_BILL_ON_VIEW */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
static void PurchaseAuthorizationUpdateShutdown(void);
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

/* Converts a VIDEOGUARD_CA_STATUS structure to a JNI_CA_STATUS_DATA structure */
static STATUS SerialiseCAStatusData(_in_ NatEnv * env, _in_ VIDEOGUARD_CA_STATUS* ca_status,_out_ jobject jObjCAStatusData)
{
    STATUS status = ERROR;
    jintArray jtempCAIds = 0;
	JNI_CA_STATUS_DATA_OBJREF jni_ca_status_data = NULLVAL;

	 jni_ca_status_data = (JNI_CA_STATUS_DATA_OBJREF) NAT_GET_OBJREF(env, jObjCAStatusData);

    if ((ca_status != NULL) && (jni_ca_status_data != NULLVAL))
    {
        /* update the viewing event ref */
        NATLOCATOR_SerialiseLocatorFromEngineLocator(env,NAT_GET_OBJECT(env, jni_ca_status_data, eventLoc, "Lcom/nds/epg/appbase/Locator;"), &ca_status->locator);

        if (ca_status->number_of_unknown_ca_system_id > 0)
        {
            jtempCAIds = JavaIntArrayFromCShortArray(env, ca_status->unknown_ca_system_id,ca_status->number_of_unknown_ca_system_id);
	      	 jni_ca_status_data = (JNI_CA_STATUS_DATA_OBJREF) NAT_GET_OBJREF(env, jObjCAStatusData);
		 NAT_SET_OBJECT(env, jni_ca_status_data, unknownCASystemIDs,"[I",jtempCAIds);
        }
        /* other primitive data type member */
        NAT_SET_INT(env, jni_ca_status_data, cardStatus, (jint)(ca_status->card_status));

        NAT_SET_INT(env, jni_ca_status_data, messageNumber, (jint)(ca_status->msg_number));
        NAT_SET_INT(env, jni_ca_status_data, viewingProblemStreamComponentType, (jint)(ca_status->ca_viewing_problem_stream_type));
        if(ca_status->ca_component_viewing_status.ca_current_secondary_component != INVALID_COMPONENT_TYPE)
        {
            if( CADRM_ENCRYPTION_TYPE_DRM == ca_status->encryption_type )
            {
                NAT_SET_INT(env, jni_ca_status_data, secondaryViewingProblem, ca_status->ca_component_viewing_status.comp_viewing_problem.drm[0]\
                [ca_status->ca_component_viewing_status.ca_current_secondary_component]);

                NAT_SET_INT(env, jni_ca_status_data, viewingProblem, (jint)(ca_status->viewing_problem));
            }
            else
            {
                NAT_SET_INT(env, jni_ca_status_data, secondaryViewingProblem, ca_status->ca_component_viewing_status.comp_viewing_problem.ca[0]\
                [ca_status->ca_component_viewing_status.ca_current_secondary_component]);

                /*primary viewing problem*/
                NAT_SET_INT(env, jni_ca_status_data, viewingProblem, (jint)(ca_status->viewing_problem));
            }
        }

        /* clear mode allowed flag */
        if(ca_status->clear_mode_allowed == TRUE)
        {
		NAT_SET_BOOLEAN(env, jni_ca_status_data, clearModeAllowed, NAT_TRUE);
        }
        else
        {
		NAT_SET_BOOLEAN(env, jni_ca_status_data, clearModeAllowed, NAT_FALSE);
        }

    NAT_SET_INT(env, jni_ca_status_data, purchasable, (jint)(ca_status->is_purchasable));
        /* Entitlement status and type */

	NAT_SET_INT(env, jni_ca_status_data, entitlementStatus, (jint)(ca_status->entitlement_status));
	NAT_SET_INT(env, jni_ca_status_data, entitlementType, (jint)(ca_status->entitlement_type));
        status = OK;
    }

    return status;
}

static
    STATUS SerializeDate(NatEnv * env, jobject jObjDate, ULONG exp_date )
    {
        STATUS              status  = ERROR         ;
       JNI_DATE_OBJREF          date    = NULLVAL          ;
        jlong               expiry_date_in_seconds = {0};
        jlong               convert_milli_seconds  = {0};

            date = (JNI_DATE_OBJREF)NAT_GET_OBJREF(env, jObjDate);
        if (date != NULLVAL)
        {
            NAT_SET_LONG_LO(expiry_date_in_seconds, exp_date);
            NAT_SET_LONG_HI(expiry_date_in_seconds, 0)                                     ;
            NAT_SET_LONG_LO(convert_milli_seconds,    NUMBER_OF_MILLISECONDS_PER_SEC) ;
            NAT_SET_LONG_HI(convert_milli_seconds, 0);
	     NAT_SET_LONG(env, date, msec, JLONG_MUL(expiry_date_in_seconds, convert_milli_seconds));
            status = OK;
        }
        return status;
    }

static STATUS SerialiseExpirationInfo(_in_ NatEnv *env, _in_ SUBSCRIPTION_EXPIRATION_INFO *expiry_info, _out_ jobject jObjExpirationInfo)
{
    STATUS status = ERROR;
    JNI_SUBSCRIPTION_EXPIRATION_DATA_OBJREF jni_expiration_data = NULL;

    jni_expiration_data = (JNI_SUBSCRIPTION_EXPIRATION_DATA_OBJREF) NAT_GET_OBJREF(env, jObjExpirationInfo);

    if (jni_expiration_data != NULL)
    {
        NAT_SET_INT(env, jni_expiration_data, thresholdType, expiry_info->threshold_type);
        NAT_SET_INT(env, jni_expiration_data, daysRemaining, expiry_info->days_remaining);
        NAT_SET_INT(env, jni_expiration_data, minRechargeAmount, expiry_info->min_recharge_amount);
        NAT_SET_INT(env, jni_expiration_data, notificationReason, expiry_info->notification_reason);
        NAT_SET_INT(env, jni_expiration_data, featureState, expiry_info->feature_active);
        NAT_SET_INT(env, jni_expiration_data, displayDuration, expiry_info->display_duration);
        NAT_SET_INT(env, jni_expiration_data, notificationType, expiry_info->notification_type);
        NAT_SET_INT(env, jni_expiration_data, caServiceId, expiry_info->ca_service_id);
        NAT_SET_INT(env, jni_expiration_data, timeOfDay, expiry_info->time_of_day);

        status = OK;
    }

    return status;
}

static STATUS SerialiseExpirationParams(_in_ NatEnv *env, _in_ SUBSCRIPTION_EXPIRATION_PARAMS *expiry_info, _out_ jobject jObjExpirationInfo)
{
    STATUS status = ERROR;
    JNI_SUBSCRIPTION_EXPIRATION_PARAMS_OBJREF jni_expiration_params = NULL;
    jlong expiry_date = {0};

    jni_expiration_params = (JNI_SUBSCRIPTION_EXPIRATION_PARAMS_OBJREF) NAT_GET_OBJREF(env, jObjExpirationInfo);

    if (jni_expiration_params != NULL)
    {
        NAT_SET_LONG_LO(expiry_date,  expiry_info->expiration_date);
        NAT_SET_LONG_HI(expiry_date, 0);
        NAT_SET_LONG(env, jni_expiration_params, expirationDate, expiry_date);
        NAT_SET_INT(env, jni_expiration_params, warningThreshold, expiry_info->warning_threshold);
        NAT_SET_INT(env, jni_expiration_params, criticalThreshold, expiry_info->critical_threshold);
        NAT_SET_INT(env, jni_expiration_params, minRechargeAmount, expiry_info->min_recharge_amount);
        NAT_SET_INT(env, jni_expiration_params, timeOfDay, expiry_info->time_of_day);
        NAT_SET_INT(env, jni_expiration_params, periodicity, expiry_info->periodicity);
        NAT_SET_INT(env, jni_expiration_params, featureState, expiry_info->feature_active);

        status = OK;
    }

    return status;
}

#ifdef FEATURE_ACCOUNT_BALANCE
static void SerialiseAccountBalanceInfo(_in_ NatEnv *env,
              _in_ ACCOUNT_BALANCE_INFO *balance_info, _out_ jobject jAccountBalanceInfo)
{
    JNI_ACCOUNT_BALANCE_INFO_OBJREF jni_balance_info = NULLVAL;

    jni_balance_info = (JNI_ACCOUNT_BALANCE_INFO_OBJREF) NAT_GET_OBJREF(env, jAccountBalanceInfo);

    if (jni_balance_info != NULLVAL)
    {
        NAT_SET_INT(env, jni_balance_info, balanceGenerationDate, balance_info->balance_generation_date);
        NAT_SET_INT(env, jni_balance_info, previousRechargeDate, balance_info->previous_recharge_date);
        NAT_SET_INT(env, jni_balance_info, nextRechargeDate, balance_info->next_recharge_date);
        NAT_SET_INT(env, jni_balance_info, originalBalance, balance_info->original_balance);
        NAT_SET_INT(env, jni_balance_info, currentBalance, balance_info->current_balance);
        NAT_SET_INT(env, jni_balance_info, dailyBurnRate, balance_info->daily_burn_rate);
        NAT_SET_INT(env, jni_balance_info, previousRechargeAmount, balance_info->previous_recharge_amount);
        NAT_SET_INT(env, jni_balance_info, monthlyRent, balance_info->monthly_rent);
    }
}
#endif /* FEATURE_ACCOUNT_BALANCE */

static void SerialiseSubscriptionEndDate(ULONG end_date, jlong *jReturnValue)
{
    NAT_SET_LONG_LO((*jReturnValue), end_date);
    NAT_SET_LONG_HI((*jReturnValue), 0);
}
/* Removed the implementation */
/* callback function for the CA status change */
void
    NotifyJava_CAStatusChange(USHORT notification_event, LOCATOR* locator,
        USHORT purchase_status)
    {
        jstring jTempString = 0;

        if ( CAStatusCallbackMeth != NULLVAL )
        {

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            if (locator->content_identifier != NULL)
            {
                /* Convert the plain string to the buffer. */
                jTempString = JavaStringFromCByteArray(gEnv, locator->content_identifier);
                SET_PERSISTENT_FLAG(gEnv, jTempString);
            }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

            if( (locator->loc_type == LOCATOR_TYPE_IP_EVENT) ||
                (locator->loc_type == LOCATOR_TYPE_GROUP_CONTENT) )
            {

                CALL_VOID_METHOD_NPARAMS(gEnv, CAStatusCallbackMeth, CAStatusCallbackObj, 0x01,9,
                    jTempString,
                    (jint)notification_event, (jint)(locator->loc_type),
                    (jint)(locator->loc.ip_evt_loc.programme_id),
                    (jint)(locator->loc.evt_ref.event_id),
                    (jint)(locator->loc.evt_ref.original_network_id),
                    (jint)(locator->loc.evt_ref.service_id),
                    (jint)(locator->loc.ip_evt_loc.catalogue_id),
                    (jint)purchase_status);
            }
            else
            {
                CALL_VOID_METHOD_NPARAMS(gEnv, CAStatusCallbackMeth, CAStatusCallbackObj, 0x01,9,
                    jTempString,
                    (jint)notification_event, (jint)(locator->loc_type),
                    (jint)(locator->loc.xtv_prog_id),
                    (jint)(locator->loc.evt_ref.event_id),
                    (jint)(locator->loc.evt_ref.original_network_id),
                    (jint)(locator->loc.evt_ref.service_id),
                    (jint)(locator->loc.evt_ref.transport_stream_id),
                    (jint)purchase_status);
            }

            if (jTempString != 0)
            {
                /* Clear the persistence flag for the created temp string. */
                CLEAR_PERSISTENT_FLAG(gEnv, jTempString);
            }
        }

    }

/* callback function for the CA status change */
void
    NotifyJava_CASystemChange(ULONG notification_type)
   {


        if ( CASystemCallbackMeth != NULLVAL)
        {
		CALL_VOID_METHOD_NPARAMS(gEnv, CASystemCallbackMeth, CASystemCallbackObj, 0, 1,(jint)notification_type);
        }
   }

void NotifyJava_ProximityEnforcementChange(ULONG notification_type)
   {

        if (ProximityEnforcementCallbackMeth != NULLVAL)
        {
			CALL_VOID_METHOD_NPARAMS(gEnv, ProximityEnforcementCallbackMeth , ProximityEnforcementCallbackObj , 0, 1,(jint)notification_type);
        }
   }

void NotifyJava_WatermarkEvent(ULONG wm_api, ULONG wm_error)
    {
        if(WatermarkCallbackMeth != NULLVAL)
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, WatermarkCallbackMeth , WatermarkCallbackObj , 0, 2,(jint)wm_api,(jint)wm_error);
        }
   }

void NotifyJava_SubscriptionExpiration(void)
   {
        if (SubscriptionExpirationCallbackMeth != NULL)
        {
		CALL_VOID_METHOD_0PARAM(gEnv, SubscriptionExpirationCallbackMeth, SubscriptionExpirationCallbackObj);
        }
   }

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
void NotifyJava_PurchaseCredentialUpdate(UBYTE updateStatus, PPV_TYPE ppvType)
{
    if (NULL != PurchaseCredentialUpdateCallbackMeth)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, PurchaseCredentialUpdateCallbackMeth , PurchaseCredentialUpdateCallbackObj , 0, 2,(jbyte)updateStatus, (jint)ppvType);
    }
}

static void PurchaseCredentialUpdateShutdown(void)
{
    PurchaseCredentialUpdateCallbackObj = 0;
    PurchaseCredentialUpdateCallbackMeth = NULLVAL;
    ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb(NULL);
}
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

void
    com_nds_core_epg_videoguard_shutdown(void)
    {
        VGStatusCallbackObj    = 0;
        VGStatusCallbackMeth   = NULLVAL;
        CAStatusCallbackObj    = 0;
        CAStatusCallbackMeth   = NULLVAL;
        CASystemCallbackObj    = 0;
        CASystemCallbackMeth   = NULLVAL;
		ProximityEnforcementCallbackObj = 0;
        ProximityEnforcementCallbackMeth   = NULLVAL;
        WatermarkCallbackObj = 0;
        WatermarkCallbackMeth   = NULLVAL;
        SubscriptionExpirationCallbackObj = 0;
        SubscriptionExpirationCallbackMeth = NULL;
        ENGAPIVideoguardRegisterCAStatusHandler(NULL);
        ENGAPIVideoguardRegisterCASystemHandler(NULL);
        ENGAPIVideoguardRegisterSEHandler(NULL);
#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
        PurchaseCredentialUpdateShutdown();
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
        PurchaseAuthorizationUpdateShutdown();
#endif /* FEATURE_ENABLE_HEP_SUPPORT */
        gEnv = NULL;

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
       CaServiceMapperStatusCallbackObj    = 0;
       CaServiceMapperStatusCallbackMeth   = NULLVAL;
       ENGAPICaServiceMappingRegisterCaServiceMapperStatusHandler(NULL);
#endif

#ifdef FEATURE_FP_MONITORING
       FPSanctionOSDCallbackObj   = 0;
       FPSanctionOSDCallbackMeth  = NULLVAL;
       ENGAPIRegisterFPMonitorSanctionOSDHandler(NULL);
#endif /* FEATURE_FP_MONITORING */
    }

/* callback setting function for the CA status change */
NATEXPORT void NATCALL NATVIDEOGUARD_natSetCAStatusCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
    	int meth_index = 0;
		NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (callbackObject == 0))
        {
            ENGAPIVideoguardRegisterCAStatusHandler(NULL);
            if (CAStatusCallbackObj != 0)
            {
			NAT_CLEAR_PERSIST_OBJECT(env, CAStatusCallbackObj);
            }
            CAStatusCallbackMeth    = NULLVAL;
            CAStatusCallbackObj     = 0;
        }
        else
        {
		clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULL)
        	{
	            CAStatusCallbackObj   = callbackObject;
			#ifndef FEATURE_STANDARD_JNI
				meth_index = clsp->first_method_index;
			#endif
			CAStatusCallbackMeth  = NAT_GET_METHOD(env, clsp, meth_index, "event", "(Ljava/lang/String;IIIIIIII)V");
			if(CAStatusCallbackObj != (jobject)0)
			{
				CAStatusCallbackObj =NAT_SET_PERSIST_OBJECT(env, CAStatusCallbackObj);
			}
				gEnv = env;
	            ENGAPIVideoguardRegisterCAStatusHandler((CAStatusHandler)NotifyJava_CAStatusChange);
		}
        }
    }

/* callback setting function for the subscription expiration notification */
NATEXPORT void NATCALL NATVIDEOGUARD_natSetSubscriptionExpirationCallback(NatEnv * env, jclass thisClass, jobject callbackObject)
    {
       NAT_CLASSREF clsp = NULLVAL;
	int meth_index = 0;
	if ((env == NULL) || (callbackObject == 0))
	{
		ENGAPIVideoguardRegisterSEHandler(NULL);
		if (SubscriptionExpirationCallbackObj != 0)
		{
			NAT_CLEAR_PERSIST_OBJECT(env, SubscriptionExpirationCallbackObj);
			SubscriptionExpirationCallbackObj = 0;
		}
		SubscriptionExpirationCallbackMeth = NULL;
	}
	else
	{
		clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
#ifndef FEATURE_STANDARD_JNI
		meth_index = clsp->first_method_index;
#endif

		SubscriptionExpirationCallbackObj = callbackObject;
		SubscriptionExpirationCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifyExpirationDate", "()V");
		SubscriptionExpirationCallbackObj = NAT_SET_PERSIST_OBJECT(env, SubscriptionExpirationCallbackObj);
		ENGAPIVideoguardRegisterSEHandler(NotifyJava_SubscriptionExpiration);
        }
    }
}

NATEXPORT void NATCALL NATVIDEOGUARD_natSetVideoGuardStatusCallBack(NatEnv * env, jclass thisClass, jobject callbackObject)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    if ((env == NULL) || (callbackObject == 0))
    {
    	ENGAPIVideoguardRegisterVGStatusHandler(NULL);
    	if (VGStatusCallbackObj != 0)
    	{
    		NAT_CLEAR_PERSIST_OBJECT(env, VGStatusCallbackObj);
    		VGStatusCallbackObj = 0;
    	}
    	VGStatusCallbackMeth = NULL;
    }
    else
    {
    	clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
    	if(clsp != NULLVAL)
    	{
#ifndef FEATURE_STANDARD_JNI
        	meth_index = clsp->first_method_index;
#endif

        	VGStatusCallbackObj = callbackObject;
        	VGStatusCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifyVideoGuardStatus", "()V");
        	VGStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, VGStatusCallbackObj);
        	ENGAPIVideoguardRegisterVGStatusHandler(NotifyJava_VGStatusChange);
        }
    }
}

#ifdef FEATURE_CHANNEL_SUBSCRIPTION
NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCaServiceMapperStatus(NatEnv *env, jclass thisClass)
{
	return (jint)ENGAPICaServiceMappingGetCaServiceMapperStatus();
}

/* callback setting function for the Service Subscription status change */
NATEXPORT void NATCALL NATVIDEOGUARD_natSetCaServiceMapperStatusListener(NatEnv *env, jclass thisClass, jobject callbackObject)
 {
     int meth_index = 0;
        NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (callbackObject == 0))
        {
            ENGAPICaServiceMappingRegisterCaServiceMapperStatusHandler(NULL);
            if (CaServiceMapperStatusCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, CaServiceMapperStatusCallbackObj);
            }
            CaServiceMapperStatusCallbackMeth    = NULLVAL;
            CaServiceMapperStatusCallbackObj     = 0;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
            if(clsp != NULL)
                {
                    CaServiceMapperStatusCallbackObj   = callbackObject;
#ifndef FEATURE_STANDARD_JNI
                     meth_index = clsp->first_method_index;
#endif
                    CaServiceMapperStatusCallbackMeth  = NAT_GET_METHOD(env, clsp, meth_index, "CaServiceMapperStatusUpdate", "(I)V");
                    if(CaServiceMapperStatusCallbackObj != (jobject)0)
                    {
                        CaServiceMapperStatusCallbackObj =NAT_SET_PERSIST_OBJECT(env, CaServiceMapperStatusCallbackObj);
                    }
                    gEnv = env;
                    ENGAPICaServiceMappingRegisterCaServiceMapperStatusHandler(NotifyJava_CaServiceMapperStatus);
            }
        }
    }

/* callback function for the CA status change */
void
    NotifyJava_CaServiceMapperStatus(CA_SERVICE_MAPPER_STATUS status)
   {

        if ( CaServiceMapperStatusCallbackMeth != NULLVAL)
        {
                CALL_VOID_METHOD_NPARAMS(gEnv, CaServiceMapperStatusCallbackMeth, CaServiceMapperStatusCallbackObj, 0, 1,(jint)status);
        }
   }

#endif

#ifdef FEATURE_FP_MONITORING
/* callback setting function for the FP Sanction OSD notification */
NATEXPORT void NATCALL NATVIDEOGUARD_natSetFPSanctionOSDListener(NatEnv *env, jclass thisClass, jobject callbackObject)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (callbackObject == 0))
    {
        ENGAPIRegisterFPMonitorSanctionOSDHandler(NULL);
        if (FPSanctionOSDCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, FPSanctionOSDCallbackObj);
        }
        FPSanctionOSDCallbackMeth = NULLVAL;
        FPSanctionOSDCallbackObj  = 0;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if (clsp != NULL)
        {
            FPSanctionOSDCallbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            FPSanctionOSDCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "onFPSanctionOSD", "(I)V");
            if (FPSanctionOSDCallbackObj != (jobject)0)
            {
                FPSanctionOSDCallbackObj = NAT_SET_PERSIST_OBJECT(env, FPSanctionOSDCallbackObj);
            }
            gEnv = env;
            ENGAPIRegisterFPMonitorSanctionOSDHandler(NotifyJava_FPSanctionOSD);
        }
    }
}

/* callback function for the FP Sanction OSD notification */
STATUS NotifyJava_FPSanctionOSD(_in_ UBYTE auto_tune_time)
{
    if (FPSanctionOSDCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, FPSanctionOSDCallbackMeth, FPSanctionOSDCallbackObj, 0, 1, (jint)auto_tune_time);
        return OK;
    }
    return ERROR;
}
/* JNI function to clear FP sanction state before auto-tune */
NATEXPORT void NATCALL NATVIDEOGUARD_natFPMonitorClearSanctionState(NatEnv *env, jclass thisClass)
{
    ENGAPIFPMonitorClearSanctionState();
}

#endif /* FEATURE_FP_MONITORING */

/* callback function for the CA status change */
void
    NotifyJava_VGStatusChange( _in_ VG_STATUS_EVENT_TYPE event_type, _in_ USHORT event_status,
        _in_ USHORT ca_message)
{
    if ( VGStatusCallbackMeth != NULLVAL )
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, VGStatusCallbackMeth, VGStatusCallbackObj, 0,3,
        (jint)(event_type), (jint)(event_status), (jint)(ca_message));
    }
}

NATEXPORT void NATVIDEOGUARD_natGetSubscriptionExpirationInfo(NatEnv *env, jclass thisClass, jobject jObjExpirationInfo)
{
    SUBSCRIPTION_EXPIRATION_INFO expiry_info = {0};

    if ((env != NULL) && (jObjExpirationInfo != 0))
    {
        ENGAPIVideoguardGetSubscriptionExpiryInfo(&expiry_info);
        SerialiseExpirationInfo(env, &expiry_info, jObjExpirationInfo);
    }
}

NATEXPORT jint NATVIDEOGUARD_natGetSubscriptionExpirationParams(NatEnv *env, jclass thisClass, jobject jObjExpirationInfo)
{
    SUBSCRIPTION_EXPIRATION_PARAMS expiry_info = {0};
    STATUS status = NOT_OK;
    jint jRet = JNI_ERROR;

    if ((env != NULL) && (jObjExpirationInfo != 0))
    {
        status = ENGAPIVideoguardGetSubscriptionExpirationParams(&expiry_info);
        if(status == OK){
            SerialiseExpirationParams(env, &expiry_info, jObjExpirationInfo);
            jRet = JNI_OK;
        }
    }

    return jRet;
}

NATEXPORT void NATVIDEOGUARD_natSetExpirationDetailsViewed(NatEnv *env, jclass thisClass)
{
    ENGAPIVideoguardSetExpirationDetailsViewed();
}

NATEXPORT jlong NATVIDEOGUARD_natGetSubscriptionEndDate(NatEnv *env, jclass thisclass)
{
    jlong jReturnValue = {0};
    ULONG end_date = 0;

    if ( env != NULL)
    {
        end_date = ENGAPIVideoguardGetSubscriptionEndDate();
        SerialiseSubscriptionEndDate(end_date, &jReturnValue);
    }

    return jReturnValue;
}

/* verification of the user password */
NATEXPORT jboolean NATCALL NATVIDEOGUARD_natVerifyPassword(NatEnv *env, jclass thisClass , jbyteArray jPassword)
    {
        jboolean            ret                     = NAT_FALSE          ;
        STATUS              status                  = ERROR             ;
	jsize password_len            = 0                 ;
        UBYTE*              password_data           = NULL              ;

        if((env != NULL) && (jPassword != 0))
        {
           password_len  = NAT_GET_ARRAY_LEN(env, jPassword);
            password_data =(UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jPassword);

		if(password_data != NULL)
		{
            status = ENGAPIVideoguardVerifyPassword(CA_SUPER_USER_ID,password_data, (UBYTE)password_len);
            if(status == OK)
            {
				ret = NAT_TRUE;
            }
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPassword, password_data);
        }
	}
        return ret;
    }

/* Get the CA message number and text from the CA problem    */
NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCAMessageFromProblem(NatEnv *env, jclass thisClass, jint jCaProblem)
    {
        jint                jRet                    = JNI_ERROR     ;
        STATUS              status                  = ERROR         ;
        ULONG               message_number          = 0             ;

        /* Get the CA message from the CA problem   */
        status = ENGAPIVideoguardGetCAMessageNumberFromProblem((ULONG*)(&jCaProblem),
                                        &message_number,PT_PURCHASE_PROBLEM);

        if(status == OK)
        {
            jRet = (jint) message_number;
        }

        return jRet;
    }

/* Get the CA message number and text from the CA problem    */
NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCAMessageFromProblemArray(NatEnv *env, jclass thisClass, jintArray jCaProblem)
    {
        jint                jRet                    = JNI_ERROR     ;
        STATUS              status                  = ERROR         ;
        ULONG               message_number          = 0             ;
        ULONG*				problem_data			= NULL			;

        if((env != NULL) && (jCaProblem != 0))
        {
            problem_data = (ULONG *)NAT_GET_INTARRAY_ELEMENTS(env, jCaProblem);

            if(problem_data != NULL)
            {
                /* Get the CA message from the CA problem   */
                status = ENGAPIVideoguardGetCAMessageNumberFromProblem(problem_data,
                                        &message_number, PT_PURCHASE_PROBLEM);

                if(status == OK)
                {
                    jRet = (jint) message_number;
                }
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jCaProblem, problem_data);
            }
        }
        return jRet;
    }

/* over ride user restrictions */
NATEXPORT jboolean NATCALL NATVIDEOGUARD_natOverrideUserRestrictions(NatEnv *env, jclass thisClass, jint jUserRestrictions)
    {
        jboolean            jRet                    = NAT_FALSE      ;
        BOOLEAN             over_ride               = FALSE         ;

		if(jUserRestrictions & BLOCKED_SERVICE_MASK)
		{
			if (OK == ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT_OVERRIDE_BLOCKING))
			{
				over_ride = TRUE;
			}
		}

		if(jUserRestrictions & PARENTAL_SPENDING_LIMIT_MASK)
		{
			over_ride =  ENGAPIVideoguardOverrideParentalRating();
		}

#ifdef FEATURE_TIME_BASED_BLOCK
		if(jUserRestrictions & TIME_BASED_BLOCK_MASK)
		{
			over_ride = ENGAPITimeBasedBlockOverrideBlocking();
		}
#endif
        if(over_ride == TRUE)
        {
            jRet = NAT_TRUE;
        }

        return jRet;
    }


/* begins a smart card chaining process */
NATEXPORT void NATCALL NATVIDEOGUARD_natSmartCardChaining(NatEnv *env, jclass thisClass, jint jCardChaningOption)
    {
        switch(jCardChaningOption)
        {
        case CARD_CHAINING_START:
            ENGAPIVideoguardStartCaCardChain();
            break;

        case CARD_CHAINING_CONTINUE:
            ENGAPIVideoguardStartCaCardChain();
            break;

        case CARD_CHAINING_FINISH:
            ENGAPIVideoguardFinishCaCardChain();
            break;
        default:
            break;
        }

    }
NATEXPORT jint NATCALL NATVIDEOGUARD_natIsCardActivated(NatEnv *env, jclass thisClass)
    {

        BOOLEAN is_card_activated   = FALSE;

        is_card_activated = ENGAPIVideoguardIsCardActivated();

        return (is_card_activated == TRUE)? JNI_OK : JNI_ERROR;

    }



/* copy the application data from infrastructure to application */
NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCurrentCAStatus(NatEnv *env, jclass thisClass , jobject jObjCAStatusData)
    {
        jint                    ret                 = JNI_ERROR         ;
        VIDEOGUARD_CA_STATUS    ca_status           = {0}               ;
        CONTEXT_ID    context_id        = CONTEXT_ID_INVALID        ;

        if((env != NULL) && (jObjCAStatusData != 0))
        {
            /* Read CA data from Core NVRAM and maintains a local cache in engine */
            if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
            {
                ENGAPIVideoguardGetCAStatus(context_id, &ca_status);
                SerialiseCAStatusData(env, &ca_status, jObjCAStatusData);
                ret = JNI_OK;
            }
        }

        return ret;
    }

/*Get the secondary viewing problem for respective component type */
NATEXPORT jint NATCALL
    NATVIDEOGUARD_natGetComponentViewingProblem(NatEnv *env,jclass thisClass, jint jcomponentType,jobject jViewingProblem)
    {
        jint        ret                 = JNI_ERROR;
        STATUS      status              = ERROR;
        ULONG       viewing_problem     = 0;
        NAT_INT_OBJREF jProblem           = NULLVAL;
        CONTEXT_ID      context_id      = CONTEXT_ID_INVALID;

        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            status = ENGAPIVideoguardGetComponentViewingProblem(context_id, (ULONG)jcomponentType,&viewing_problem);
        }
        if(status == OK)
        {
	           if((jProblem = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jViewingProblem)) != NULLVAL)
            {
			NAT_SET_INT(env, jProblem, value, viewing_problem);
                ret = JNI_OK;
            }
        }
        return ret;
    }


/* Get the current high priority CA message from CA status for given CA message category */
NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCAMessage(NatEnv *env, jclass thisClass, jint jcaMessageType)
    {
        ULONG ca_message = APP_CA_MSG_CLEAR;
		USHORT encryption_type = 0;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        STATUS status = ERROR;

        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            ENGAPIVideoguardGetCAMsgNumber((USHORT)jcaMessageType, context_id, &ca_message, PT_VIEWING_PROBLEM, &encryption_type);
        }

        return ((jint)ca_message);
    }

NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetVideoGuardMessageText(NatEnv *env, jclass thisClass, jint jMessageNumber)
    {
        STATUS  status      =   ERROR;
        jstring jRet         =   0;
        UBYTE   message_text[APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE]  =   {0};

        status = ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber((ULONG)jMessageNumber, (UBYTE*) message_text);

        if(status == OK)
        {
            jRet    =   JavaStringFromCByteArray(env, (UBYTE *) message_text);
        }

        return jRet;
    }


NATEXPORT jint NATCALL NATVIDEOGUARD_natGetVideoGuardMessageTextCharacterSet(NatEnv *env, jclass thisClass, jint jMessageNumber)
    {
         jint                jRet			= JNI_ERROR;
            STATUS         status			= ERROR;
            UBYTE      character_set_type   = 0 ;

            status = ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber((ULONG)jMessageNumber,&character_set_type);

            if(status == OK)
            {
                jRet = (jint)character_set_type;
            }

            return jRet;
    }


/************************************************************************/
/* PPV                                                           */
/************************************************************************/

/* Future event enquiry */
NATEXPORT jint NATCALL NATVIDEOGUARD_natFutureEventEnquiry(NatEnv *env, jclass thisClass, jobject jEventLocator)
    {
        jint    retVal  = JNI_ERROR;
        LOCATOR locator = {0};
        STATUS  status  = ERROR;

        status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);
        status |= ENGAPIVideoguardFutureEventEnquiry(&locator);

        if (OK == status)
        {
            retVal = JNI_OK;
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATVIDEOGUARD_natFutureEventEnquiryFECM(NatEnv *env, jclass thisClass, jobject jEventLocator, jbyteArray jbyteArrayFECM )
    {
        jint    retVal  = JNI_ERROR;
        LOCATOR locator = {0};
        STATUS  status  = ERROR;

        /* CQ 244346 - made fecm dynamic to avoid big variables on stack */
        UBYTE* 	fecm	= NULL;

        fecm = (UBYTE*)APIMalloc((sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));

        if(fecm != NULL)
        {
            status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);
            JavaByteArrayToCUBYTEArray(env, jbyteArrayFECM, fecm, CASM_MAX_PURCHASE_BUNDLE_SIZE);

            if ( status == OK )
            {
                status = ENGAPIVideoguardFutureEventEnquiryFECM(&locator, fecm);
            }

            if (OK == status)
            {
                retVal = JNI_OK;
            }

            APIFree(fecm);
        }

        return retVal;
    }

/* Cancelling the purchase option enquiry in-between */
NATEXPORT jint NATCALL NATVIDEOGUARD_natCancelFutureEventEnquiryFECM(NatEnv *env, jclass thisClass, jobject jEventLocator)
    {
        jint    retVal  = JNI_ERROR;
        LOCATOR locator = {0};
        STATUS  status  = ERROR;

        if(jEventLocator != 0)
        {
            status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);
        }

        if (status == OK)
        {
            status = ENGAPIVideoguardCancelFutureEventEnquiryFECM(&locator);
        }

        if (status == OK)
        {
            retVal = JNI_OK;
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATVIDEOGUARD_natInitiateSilentPurchaseProcess(
                NatEnv *env, jclass thisClass, jobject jEventLocator,
                jbyteArray jbyteArrayFECM)
    {
        jint    retVal  = JNI_ERROR;
#ifdef EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE
        LOCATOR locator = {0};
        STATUS  status  = ERROR;
        UBYTE*  fecm    = NULL;

        status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                                                    jEventLocator, &locator);
        if (status == OK)
        {
            /* Get the FECM bundle only if locator type is IP event */
            if (locator.loc_type == LOCATOR_TYPE_IP_EVENT)
            {
                fecm = (UBYTE*)APIMalloc((sizeof(UBYTE) * CASM_MAX_PURCHASE_BUNDLE_SIZE));

                if (fecm != NULL)
                {
                    JavaByteArrayToCUBYTEArray(env, jbyteArrayFECM,
                                               fecm, CASM_MAX_PURCHASE_BUNDLE_SIZE);
                }
            }

            status = ENGAPIVideoguardInitiateSilentPurchaseProcess(
                                                            &locator, fecm);
        }

        if (status == OK)
        {
            retVal = JNI_OK;
        }

        if (fecm != NULL)
        {
            APIFree(fecm);
        }
#endif /* EPGENGINE_CONFIG_PDL_IPPV_PURCHASE_WHEN_PLAYABLE */

        return retVal;
    }

NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetOPPVEventIdentifier(NatEnv *env, jclass thisClass, jobject jEventLocator)
    {

        jstring jOPPVEventID                                    = 0;
        LOCATOR locator                                         = {0};
        STATUS  status                                          = ERROR;
        UBYTE   oppv_identifier[OPPV_CONTENT_IDENTIFIER_SIZE+1]   = {0} ;

        status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);
        status |= ENGAPIVideoguardGetOPPVEventIdentifier(&locator, oppv_identifier);

        if (OK == status)
        {
            jOPPVEventID = JavaStringFromCByteArray(env, oppv_identifier);
        }

        return jOPPVEventID;
    }

/* Get the current smart card status */
NATEXPORT jint NATCALL NATVIDEOGUARD_natGetSmartCardStatus(NatEnv *env, jclass thisClass)
    {
        jint	jCardStatus	= JNI_ERROR;
        UBYTE	card_status	= 0;
        STATUS	status		= ERROR;

        status = ENGAPIVideoguardGetCardStatus(&card_status);
        if (status == OK)
        {
            jCardStatus = card_status;
        }

        return jCardStatus;
    }

/* Get the current image version */
NATEXPORT jbyteArray NATCALL NATVIDEOGUARD_natImageVersionInSmartCard(NatEnv *env, jclass thisClass)
    {
        jbyteArray jret											= 0;
        UBYTE image_version[MAX_DIGIT_IN_CARD_VERION] 			= {0};
        STATUS  status      									= ERROR;

        if(env != NULL)
        {
            status = ENGAPIVideoguardGetImageVersionInSmartCard(image_version);

            if(status == OK)
            {
                jret = JavaByteArrayFromCDataArray(env, image_version,MAX_DIGIT_IN_CARD_VERION);
            }
        }

        return jret;
    }
NATEXPORT jboolean NATCALL NATVIDEOGUARD_natIsXtvSupported(NatEnv *env, jclass thisClass)
    {
        return ENGAPIVideoguardIsXtvSupported();
    }

NATEXPORT jboolean NATCALL NATVIDEOGUARD_natIsSmartCardPaired(NatEnv *env, jclass thisClass)
        {
            jboolean    ret         = NAT_FALSE;
            BOOLEAN     is_paired   = FALSE;

            ENGAPIVideoguardGetSmartCardPairedStatus(&is_paired);
            if(is_paired == TRUE)
            {
                ret = NAT_TRUE;
            }

            return ret;
        }


NATEXPORT jint NATCALL NATVIDEOGUARD_natSetCountryAndRegion(NatEnv *env, jclass thisClass, jstring jcountry, jbyte jregion)
    {
        jint           jRet			= JNI_ERROR ;
        STATUS	status			= ERROR;
        COUNTRY_CODE   country_code 	= {{0}};

        JavaStringToCUBYTEArray(env, jcountry, country_code.country, COUNTRY_CODE_MAX_LENGTH);
        status = ENGAPIVideoguardSetCountryAndRegion(country_code, (UBYTE)jregion);

        if(status == OK)
        {
            jRet = JNI_OK;
        }
        return jRet;
    }

NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetCountryCode(NatEnv *env, jclass thisClass)
{
    jstring jCountryStr = 0;
    COUNTRY_CODE country_code = {{0}};
    UBYTE region_id = 0;

    if (ENGAPIVideoguardGetCountryAndRegion(&country_code, &region_id) == OK)
    {
        jCountryStr = JavaStringFromCDataArray(env, country_code.country, sizeof(COUNTRY_CODE));
    }

    return jCountryStr;
}

NATEXPORT jbyte NATVIDEOGUARD_natGetRegionID(NatEnv *env, jclass thisClass)
{
    jbyte jRegionID = JNI_ERROR;
    UBYTE region_id = 0;
    COUNTRY_CODE country_code = {{0}};

    if (ENGAPIVideoguardGetCountryAndRegion(&country_code, &region_id) == OK)
    {
        jRegionID = (jbyte)region_id;
    }

    return jRegionID;
}

NATEXPORT jint NATCALL NATVIDEOGUARD_natSetBouquetID(NatEnv *env, jclass thisClass, jint BouquetID)
    {
        jint           jRet				= JNI_ERROR ;
        STATUS         status           = ERROR;

        /* Get the CA message from the CA problem   */
        status = ENGAPIVideoguardSetBouquetID((USHORT)BouquetID);

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATVIDEOGUARD_natGetBouquetID(NatEnv *env, jclass thisClass)
    {
        jint			jRet		= JNI_ERROR;
        STATUS          status      = ERROR;
        USHORT 			BouquetID   = 0;

        status = ENGAPIVideoguardGetBouquetID(&BouquetID);
        if(status == OK)
        {
            jRet = BouquetID;
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATVIDEOGUARD_natGetRegionProperties(NatEnv *env, jclass thisClass, jintArray jRegionProperties)
    {
        jint			jRet					= JNI_ERROR;
        STATUS          status      			= ERROR;
        UBYTE 			no_of_region_block   	= 0;
        UBYTE 		    region_block_size    	= 0;
		jint * region_properties		= NULL;
 		jsize length					= 0;

	region_properties = NAT_GET_INTARRAY_ELEMENTS(env, jRegionProperties);
	length 		     = NAT_GET_ARRAY_LEN(env, jRegionProperties);

        /* Array of 2 integers, holding number of regions and region size */
        if ((region_properties != NULL) && (length >= 2))
        {
            status = ENGAPIVideoguardGetCARegionBlockProperty(&no_of_region_block, &region_block_size);
            if(status == OK)
            {
                region_properties[0] = no_of_region_block;
                region_properties[1] = region_block_size;
                jRet = JNI_OK;
            }

            NAT_RELEASE_INTARRAY_ELEMENTS(env, jRegionProperties, region_properties);
        }

        return jRet;
    }

NATEXPORT jbyteArray NATCALL NATVIDEOGUARD_natReadCAPersonalBytes(NatEnv *env, jclass thisClass,
                                         jbyte jRegionBlockIndex,
                                         jbyte jStartPos,
                                         jbyte jNumBytes,
                                         jint  jBlockSize)
    {
        STATUS          status      			= ERROR;
        jbyteArray      jCARegionBlock 			= 0;
        UBYTE           start_pos 				= (UBYTE)jStartPos;
        UBYTE           num_bytes 				= (UBYTE)jNumBytes;
        UBYTE* 			region_data_block 		= 0 ;

        if (jBlockSize > 0)
        {
            region_data_block  = (UBYTE*)APIMalloc((size_t)jBlockSize);
        }

        if( NULL != region_data_block)
        {
            status = ENGAPIVideoguardReadCARegionBlock((UBYTE)jRegionBlockIndex, region_data_block);

            if(OK == status)
            {
                jCARegionBlock = JavaByteArrayFromCDataArray(env, (region_data_block+start_pos), num_bytes);
            }

            APIFree(region_data_block);
        }

        return jCARegionBlock;
    }
NATEXPORT jbyteArray NATCALL NATVIDEOGUARD_natReadServiceBitmapBlock(NatEnv *env, jclass thisClass,
	                             jshort jSlot)
	{
		STATUS			status				= ERROR;
		jbyteArray      jCAServiceBitmap	= 0;
		UBYTE           output_data[256]	= {0};
		ULONG           output_data_size	= 0;

		if( env != NULL)
		{
		    status = ENGAPIVideoguardGetServiceBitmapBlock((USHORT)jSlot, output_data, &output_data_size);

		    if(OK == status)
		    {
		        jCAServiceBitmap = JavaByteArrayFromCDataArray(env, output_data, output_data_size);

			}
		}

		return jCAServiceBitmap;
	}

NATEXPORT jbyteArray NATCALL NATVIDEOGUARD_natReadPpvSeries(NatEnv *env, jclass thisClass,
	                                 jshort jSlot)
	{
		STATUS          status      		= ERROR;
		jbyteArray     	jCAPppvSeries 		= 0;
		UBYTE			output_data[256] 	= {0};
		ULONG			output_data_size    = 0;

		if( env != NULL)
		{
	        status = ENGAPIVideoguardGetPPVSeries((USHORT)jSlot, output_data, &output_data_size);

	        if(OK == status)
	        {
	            jCAPppvSeries = JavaByteArrayFromCDataArray(env, output_data, output_data_size);
	        }
		}

		return jCAPppvSeries;
	}

NATEXPORT jbyteArray NATCALL NATVIDEOGUARD_natReadOppvTable(NatEnv *env, jclass thisClass,
	                                 jshort jSlot)
	{
		STATUS          status      		= ERROR;
		jbyteArray	    jCAOppvTable 		= 0;
		UBYTE			output_data[256] 	={0};
		ULONG			output_data_size    = 0;

		if( env != NULL)
		{
	        status = ENGAPIVideoguardGetOPPVTable((USHORT)jSlot, output_data, &output_data_size);

	        if(OK == status)
	        {
	            jCAOppvTable = JavaByteArrayFromCDataArray(env, output_data, output_data_size);
	        }
		}

		return jCAOppvTable;
	}

NATEXPORT jstring NATCALL NATVIDEOGUARD_natReadExtDiagData(NatEnv *env, jclass thisClass,
	                                 jshort jParameterType)
	{
		STATUS          status      		= ERROR;
        jstring         jExtDiagData        = 0;
		UBYTE			output_data[256] 	= {0};
		ULONG			output_data_size    = 0;

		if( env != NULL)
		{
	        status = ENGAPIVideoguardReadExtDiagData((USHORT)jParameterType,output_data, &output_data_size);

	        if(OK == status)
	        {
	            jExtDiagData = JavaStringFromCDataArray(env, output_data, output_data_size);
	        }
		}

		return jExtDiagData;
	}

NATEXPORT jint NATCALL NATVIDEOGUARD_natIsCurrentServiceComponentScrambled(NatEnv *env, jclass thisClass, jint jComponentType, jobject isScrambledoObj)
    {
        STATUS  status = ERROR;
        jint    jRet   = JNI_ERROR;
        BOOLEAN	is_scrambled = FALSE;
        NAT_INT_OBJREF jni_boolean = NULLVAL;

        if(isScrambledoObj != 0)
        {
	         jni_boolean = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, isScrambledoObj);

            if(jni_boolean != NULLVAL )
            {
                status =  ENGAPIVideoguardIsCurrentServiceComponentScrambled( (USHORT)jComponentType, &is_scrambled);

                if (status == OK)
                {
				NAT_SET_INT(env, jni_boolean, value, is_scrambled);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }





NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCurrencyID(NatEnv *env, jclass thisClass)
{
    jint            jRet        = JNI_ERROR;
    STATUS          status      = ERROR;
    USHORT          CurrencyID   = 0;


    status = ENGAPIVideoguardGetCurrencyID(&CurrencyID);


    if(status == OK)
    {
        jRet = CurrencyID;
    }
    return jRet;
}
NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetPriceStringFromToken(NatEnv *env, jclass thisClass, jint jTokenPrice)
{
    STATUS          status      = ERROR;
    UBYTE           CurrencyString[EPGE_MAX_PRICE_STRING_LENGTH]  = {0};
    jstring         jCurrencyStr        = 0;
    int             Token_price         = (int)jTokenPrice;
    /*direct initializing of UBYTE* member of CA_DATA with variable CurrencyString gives compl.err. in DNCU platfrm */
    CA_DATA         Price_string      = {NULL, EPGE_MAX_PRICE_STRING_LENGTH, 0};

    Price_string.buffer = CurrencyString;

    status = ENGAPIVideoguardGetPriceStringFromToken(&Price_string, Token_price);

    if(status == OK)
    {
        jCurrencyStr = JavaStringFromCDataArray(env, CurrencyString, Price_string.data_length);
    }

    return jCurrencyStr;
    }

/* Get the zipcode, read from the smart card */
NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetZipCode(NatEnv *env, jclass thisClass)
{
    STATUS   status            =   ERROR;
    jstring  jZipCodeStr   	   =   0;
    UBYTE    ZipCodeString[MAX_ZIPCODE_STRING_LENGTH]  =   {0};

    status = ENGAPIVideoguardGetZipCode(ZipCodeString);

    if(status == OK)
    {
        jZipCodeStr = JavaStringFromCDataArray(env, ZipCodeString, MAX_ZIPCODE_STRING_LENGTH);
    }

    return jZipCodeStr;
}

NATEXPORT void NATCALL NATVIDEOGUARD_natSetCASystemCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
    {
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;
        if ((env == NULL) || (callbackObject == 0))
        {
            ENGAPIVideoguardRegisterCASystemHandler(NULL);
            if (CASystemCallbackObj != 0)
            {
			NAT_CLEAR_PERSIST_OBJECT(env, CASystemCallbackObj);
            }
		CASystemCallbackMeth    = NULLVAL;
            CASystemCallbackObj     = 0;;
        }
        else
        {
		clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULL)
		{
            CASystemCallbackObj   = callbackObject;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			CASystemCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(I)V");
			if(CASystemCallbackObj != (jobject)0)
			{
				CASystemCallbackObj = NAT_SET_PERSIST_OBJECT(env, CASystemCallbackObj);
			}
			gEnv = env;
            ENGAPIVideoguardRegisterCASystemHandler((CASystemHandler)NotifyJava_CASystemChange);
        }
    }
}

NATEXPORT void NATCALL NATVIDEOGUARD_natSetProximityEnforcementCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

    if (callbackObject == 0)
    {
        ENGAPIVideoguardRegistertProximityEnforcementHandler(NULL);
        if (ProximityEnforcementCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT(env, ProximityEnforcementCallbackObj);
        }
		ProximityEnforcementCallbackMeth    = NULLVAL;
        ProximityEnforcementCallbackObj     = 0;;
    }
    else
    {
		clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULL)
		{
        ProximityEnforcementCallbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			ProximityEnforcementCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(I)V");
			if(ProximityEnforcementCallbackObj != (jobject)0)
			{
				ProximityEnforcementCallbackObj = NAT_SET_PERSIST_OBJECT(env, ProximityEnforcementCallbackObj);
			}
			gEnv = env;
        ENGAPIVideoguardRegistertProximityEnforcementHandler(NotifyJava_ProximityEnforcementChange);
		}
    }
}

NATEXPORT void NATCALL NATVIDEOGUARD_natSetWatermarkEventCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if (callbackObject == 0)
    {
        ENGAPIVideoguardRegisterWatermarkEvent(NULL);
        if (WatermarkCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, WatermarkCallbackObj);
        }
        WatermarkCallbackMeth    = NULLVAL;
        WatermarkCallbackObj     = 0;;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if(clsp != NULL)
        {
            WatermarkCallbackObj = callbackObject;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            WatermarkCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "II)V");
            if(WatermarkCallbackObj != (jobject)0)
            {
                WatermarkCallbackObj = NAT_SET_PERSIST_OBJECT(env,WatermarkCallbackObj);
            }
            gEnv = env;
            ENGAPIVideoguardRegisterWatermarkEvent(NotifyJava_WatermarkEvent);
        }
    }
}

NATEXPORT jint NATCALL NATVIDEOGUARD_natSetExtendedPurchaseData(NatEnv *env, jclass thisClass, jint slotNum, jbyteArray jDataIn)
{
    jint		retVal				= JNI_ERROR;
    XSTATUS 	xstatus 			= XSTATUS_ERROR ;
    UBYTE   	*jExPPVData			= NULL;
    USHORT 		ex_ppv_data_length  = 0;

    if(jDataIn != 0)
    {
        ex_ppv_data_length = NAT_GET_ARRAY_LEN(env,jDataIn);

        jExPPVData = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jDataIn);

        if(jExPPVData != NULL)
        {
            xstatus = ENGAPIXTVEIMSetExPurchaseData((USHORT)slotNum, ex_ppv_data_length,
                                                   (UBYTE*)jExPPVData);
            if(xstatus == XSTATUS_OK)
            {
                retVal = JNI_OK;
            }
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jDataIn, jExPPVData);
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATVIDEOGUARD_natGetExpirationDateFromCAServiceId(NatEnv* env,
                                                                         jclass thisClass,
                                                                         jintArray jCaServiceId,
                                                                         jint size,
                                                                         jobjectArray jExpirationDates)
{
    jint        jRet                    = JNI_ERROR         ;
    STATUS      status                  = ERROR             ;
    uint32_t*   ca_srv_ids              = NULL              ;
    ULONG*      exp_date                = NULL              ;
    jint        search_index            = 0                 ;

    if ( ( env != NULL ) && ( jCaServiceId != 0 ) && (jExpirationDates != 0) )
    {
        ca_srv_ids = (uint32_t*)NAT_GET_INTARRAY_ELEMENTS(env, jCaServiceId);

        if(ca_srv_ids != NULL)
        {
            exp_date = (ULONG*)APIMalloc(size * sizeof(ULONG));

            if(exp_date != NULL)
            {
                status = ENGAPIGetExpirationDateFromCAServiceId(ca_srv_ids, size, exp_date);

                if (status == OK)
                {
                    for ( ; ( search_index < size ) && ( status == OK ); search_index++ )
                    {
	                     status = SerializeDate(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jExpirationDates, search_index), exp_date[search_index]);
                    }

                    if ( status == OK )
                    {
                        jRet = JNI_OK;
                    }
                }
                APIFree(exp_date);
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jCaServiceId, ca_srv_ids);
        }
    }

    return jRet;
}

NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetOPPVEventPrice(NatEnv *env, jclass thisClass, jobject jEventLocator)
{
    jstring jOPPVEventPrice = 0;
    LOCATOR locator = {0};
    STATUS status = ERROR;
    UBYTE price[EPGE_MAX_PRICE_STRING_LENGTH + 1] = {0};
    ULONG price_info_length = EPGE_MAX_PRICE_STRING_LENGTH;
    EVENT_PRICE_INFO price_info = {0};

    price_info.price = price;
    price_info.price_info_length = &price_info_length;

    status  = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jEventLocator, &locator);

    status |= ENGAPIVideoguardGetOPPVEventPriceInfo(&locator, &price_info);

    if (OK == status)
    {
        jOPPVEventPrice = JavaStringFromCDataArray(env, price, price_info_length);
    }

    return jOPPVEventPrice;
}


NATEXPORT jint NATCALL NATVIDEOGUARD_natInitiateCACallback(NatEnv *env,
    jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    USHORT casm_status = 0;

    status = ENGAPIVideoguardInitiateCACallback(EPG_REPORTBACK_TYPE_NONE, (void*)NULL, &casm_status);
    if (status == OK)
    {
        jRet = JNI_OK;
    }
    else
    {
        jRet = casm_status;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCASubscriptionStatus(NatEnv *env,
                                    jclass thisClass, jint jCaServiceID)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    SUBSCRIPTION_STATUS subscription_status = CA_INVALID_SUBSCRIPTION;

    status = ENGAPIVideoguardGetCASubscriptionStatus((USHORT)jCaServiceID, &subscription_status);

    if (status == OK)
    {
        jRet = (jint) subscription_status;
    }

    return jRet;
}

NATEXPORT jint NATCALL
    NATVIDEOGUARD_natGetFutureEventLocator(NatEnv *env, jobject jObjThis,
                jobject jObjEventLocator)
    {
        STATUS status = ERROR;
        LOCATOR locator =   {0};

        if (0 != jObjEventLocator)
        {
            status = ENGAPIVideoGuardGetFutureEventLocator( &locator );
            if ((OK == status) && (LOCATOR_TYPE_XTV_EVENT != locator.loc_type))
            {
                 status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jObjEventLocator, &locator);
            }
        }
        return (status == OK)? JNI_OK: JNI_ERROR ;
    }

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
/* callback setting function for the purchase credential update notification */
NATEXPORT void NATCALL NATVIDEOGUARD_natSetPurchaseCredentialsUpdateCb(NatEnv * env, jclass thisClass, jobject callbackObject)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    if ((env == NULL) || (callbackObject == 0))
    {
        ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb(NULL);
        if (PurchaseCredentialUpdateCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, PurchaseCredentialUpdateCallbackObj);
            PurchaseCredentialUpdateCallbackObj = 0;
        }
        PurchaseCredentialUpdateCallbackMeth = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if(clsp != NULLVAL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif

            PurchaseCredentialUpdateCallbackObj = callbackObject;
            PurchaseCredentialUpdateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(II)V");
            PurchaseCredentialUpdateCallbackObj = NAT_SET_PERSIST_OBJECT(env, PurchaseCredentialUpdateCallbackObj);
            ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb(NotifyJava_PurchaseCredentialUpdate);
        }
    }
}

#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

NATEXPORT jboolean NATCALL NATVIDEOGUARD_natIsThirdPartyFTASubscriptionEnabled(NatEnv *env, jclass thisClass)
{
    return (jboolean)ENGAPIVideoguardGetTPFTASubscriptionStatus();
}

#ifdef FEATURE_DRM_SUPPORT
NATEXPORT jint NATVIDEOGUARD_natGetDRMActiveServices(NatEnv *env,jclass thisClass)
{
    jint jRet                               = JNI_ERROR;
    STATUS status                           = ERROR;
    VGDRM_ACTIVE_SERVICE active_services    = VGDRM_ACTIVE_SERVICE_NONE;

    status = ENGAPIVideoguardGetDRMActiveServices(&active_services);

    jRet = (jint) active_services;

    return jRet;
}
#endif /* FEATURE_DRM_SUPPORT*/

#ifdef FEATURE_ACCOUNT_BALANCE

NATEXPORT jstring NATVIDEOGUARD_natGetPackageName(NatEnv *env,
                          jclass thisClass, jstring jfilePath, jint jPackageID)
{
    UBYTE fileName[FFS_MAX_FILENAME_LENGTH + 1] = {0};
    UBYTE packageName[EPGE_MAX_ACCOUNT_BALANCE_PACKAGE_NAME] = {0};
    jstring jPackageName = 0;
    STATUS status = NOT_OK;

    JavaStringToCUBYTEArray(env, jfilePath, fileName, FFS_MAX_FILENAME_LENGTH);
    status = ENGAPIVideoguardGetPackageName (fileName,jPackageID,packageName);
    if (status == OK)
    {
        jPackageName = JavaStringFromCDataArray(env, packageName,strlen((const char*)packageName));
    }
    return jPackageName;
}

NATEXPORT jbyteArray NATCALL NATVIDEOGUARD_natGetAccountBalanceData(NatEnv *env, jclass thisClass,
                                                jint jByteNum,jint jBitNum)
{
    jbyteArray jret = 0;
    UBYTE data[EPGE_MAX_ACCOUNT_BALANCE_INFO] = {0};
    UBYTE length = 0;
    STATUS  status = ERROR;

    status = ENGAPIVideoguardGetAccountBalanceData((USHORT)jByteNum,(USHORT)jBitNum,data, &length);
    if(status == OK)
    {
        jret = JavaByteArrayFromCDataArray(env, data,length);
    }
    return jret;
}

NATEXPORT jint NATVIDEOGUARD_natGetAccountBalanceInfo(NatEnv *env,
                      jclass thisClass, jobject jAccountBalanceInfo)
{
    STATUS status = NOT_OK;
    jint jRet = JNI_ERROR;
    ACCOUNT_BALANCE_INFO account_balance_info = {0};

    if ((env == NULL) && (jAccountBalanceInfo == 0))
    {
        return (jint)status;
    }

    status = ENGAPIVideoguardGetAccountBalanceInfo(&account_balance_info);

    if (status == OK)
    {
        SerialiseAccountBalanceInfo(env, &account_balance_info, jAccountBalanceInfo);
        jRet = JNI_OK;
    }
    else if (status == NOT_OK)
    {
        return (jint)status;
    }

    return jRet;
}
#endif /* FEATURE_ACCOUNT_BALANCE */

NATEXPORT void NATVIDEOGUARD_natSetLowBalanceBmailAsRead
                                    (NatEnv *env, jclass thisClass)
{
    ENGAPIVideoguardSetLowBalanceBmailAsRead();
}

NATEXPORT jboolean NATVIDEOGUARD_natGetLowBalanceBmailReadStatus(NatEnv *env, jclass thisClass)
{
    BOOLEAN bmail_status = TRUE;

    if (env != NULL)
    {
       ENGAPIVideoguardGetLowBalanceBmailReadStatus(&bmail_status);
    }

    return (jboolean)bmail_status;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW
NATEXPORT void NATCALL NATVIDEOGUARD_natSetViewReportEventCallback(NatEnv *env,
                                    jclass thisClass, jobject callbackObject)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if (callbackObject == 0)
    {
        ENGAPIBillOnViewRegisterViewReportCallback(NULL);
        if (ViewReportCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, ViewReportCallbackObj);
        }
        ViewReportCallbackMeth = NULLVAL;
        ViewReportCallbackObj = 0;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if(clsp != NULLVAL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            gEnv = env;
            ViewReportCallbackObj = callbackObject;
            ViewReportCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index,"event","(II)II");
            ViewReportCallbackObj = NAT_SET_PERSIST_OBJECT(env, ViewReportCallbackObj);

            ENGAPIBillOnViewRegisterViewReportCallback(NotifyJava_ViewReportEvent);
        }
    }
}

static void NotifyJava_ViewReportEvent(USHORT view_report_status, USHORT reason_code)
{

    if (ViewReportCallbackMeth != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, ViewReportCallbackMeth,
                                 ViewReportCallbackObj,
                                 0,   /* refs mask */
                                 2,   /* num params */
                                 (jint)view_report_status,
                                 (jint)reason_code);
    }
}
#endif

#ifdef FEATURE_ENABLE_HEP_SUPPORT

NATEXPORT void NATCALL NATVIDEOGUARD_natSetAuthorizationEventCallback(NatEnv *env, jclass thisClass, jobject callbackObject)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    if ((env == NULL) || (callbackObject == 0))
    {
        ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler(NULL);
        if (AuthorizationUpdateCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, AuthorizationUpdateCallbackObj);
            AuthorizationUpdateCallbackObj = 0;
        }
        AuthorizationUpdateCallbackMeth = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, callbackObject);
        if(clsp != NULLVAL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            AuthorizationUpdateCallbackObj = callbackObject;
            AuthorizationUpdateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "authorizeStatusEvent", "(III)V");
            AuthorizationUpdateCallbackObj = NAT_SET_PERSIST_OBJECT(env, AuthorizationUpdateCallbackObj);
            ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler(NotifyJava_HepAuthorizationUpdate);
            EPGE_DBG(("NATVIDEOGUARD_natSetAuthorizationEventCallback AuthorizationUpdateCallbackObj = %p", AuthorizationUpdateCallbackObj));
            EPGE_DBG(("NATVIDEOGUARD_natSetAuthorizationEventCallback AuthorizationUpdateCallbackMeth = %p", AuthorizationUpdateCallbackMeth));
        }
    }
}

void NotifyJava_HepAuthorizationUpdate(ULONG request_tag,
            CASM_AUTHORIZATION_REPONSE_STATUS reponse_status, ULONG num_of_result)
{
    jlong jreqTag = {0,};
    jint jnumberOfResult = (jint)num_of_result;
    jint jresponseStatus = 0;
    i32 jreqTagLo = 0;
    i32 jreqTagHi = 0;

    if (NULL != AuthorizationUpdateCallbackMeth)
    {
        /* Need to check and ensure whether (jint) type casting is necessary, because i may loose precision */
        NAT_SET_LONG_VAL(jreqTag, 0, (jint)request_tag);
        jresponseStatus = (reponse_status == CASM_REQUEST_STATUS_OK)? RESPONSE_STATUS_SUCCESS: RESPONSE_STATUS_FAILURE;

#ifndef FEATURE_STANDARD_JNI
        /* From Native 7 parameters are passed to Java but in Java only 6 parameters
        are read. This is because the 6th parameter is jlong variable
        and MCHAI does not support sending 8 byte data. For that the jlong
        data has to be splitted into 2 4 byte data and passed back to
        java layer. */
        jreqTagLo = I64_LO(jreqTag);
        jreqTagHi = I64_HI(jreqTag);
        CALL_VOID_METHOD_NPARAMS(gEnv, AuthorizationUpdateCallbackMeth,
                AuthorizationUpdateCallbackObj , 0, 4, jnumberOfResult, jresponseStatus, jreqTagHi, jreqTagLo);
#else
        CALL_VOID_METHOD_NPARAMS(gEnv, AuthorizationUpdateCallbackMeth,
                AuthorizationUpdateCallbackObj , 0, 3, jnumberOfResult, jresponseStatus, jreqTag);
#endif
        EPGE_DBG(("NotifyJava_HepAuthorizationUpdate Exit::CALL_VOID_METHOD invoked"));
    }
}

static void PurchaseAuthorizationUpdateShutdown(void)
{
    ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler(NULL);
    AuthorizationUpdateCallbackObj = 0;
    AuthorizationUpdateCallbackMeth = NULLVAL;
}

#endif /* FEATURE_ENABLE_HEP_SUPPORT */

#ifdef FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT
static STATUS SerializeDRMAStatus(NatEnv*           env,
                                  jobject           jDrmaStatus,
                                  VGDRM_DRMA_STATUS drma_status)
{
    STATUS                  status = ERROR;
    JNI_DRMA_STATUS_OBJREF  jni_drma_status = NULLVAL;

    jni_drma_status = (JNI_DRMA_STATUS_OBJREF) NAT_GET_OBJREF(env, jDrmaStatus);
    if (NULLVAL != jni_drma_status)
    {
        NAT_SET_INT(env, jni_drma_status, drmaStatus, drma_status);
        status = OK;
    }
    return status;
}

NATEXPORT jint NATCALL NATVIDEOGUARD_natGetDRMAStatus(NatEnv    *env,
                                                      jclass    thisClass,
                                                      jobject   jDrmaStatus)
{
    STATUS              status = ERROR;
    jint                jRet = JNI_ERROR;
    VGDRM_DRMA_STATUS   drma_status = VGDRM_DRMA_STATUS_ERROR;

    if (jDrmaStatus != 0)
    {
        status = ENGAPIVideoguardGetDRMAStatus(&drma_status);
        if (OK == status)
        {
            status = SerializeDRMAStatus(env, jDrmaStatus, drma_status);
            if (OK == status)
            {
                jRet = JNI_OK;
            }
        }
    }
    EPGE_DBG(("NATVIDEOGUARD_natGetDRMAStatus: jRet[%d] status[%d] "
            "drma_status[0x%X]", jRet, status, drma_status));
    return jRet;
}

NATEXPORT jstring NATCALL NATVIDEOGUARD_natGetDRMDomainId(NatEnv *env, jclass thisClass)
{
    STATUS  status = ERROR;
    UBYTE   domain_id[VGDRM_DOMAIN_ID_LENGTH] = {0};
    USHORT  str_len = VGDRM_DOMAIN_ID_LENGTH;
    jstring jDomainId = 0;

    status = ENGAPIVideoGuardGetDRMDomainId(domain_id, &str_len);
    EPGE_DBG(("NATVIDEOGUARD_natGetDRMDomainId: ENGAPIVideoGuardGetDRMDomainId: "
                "status[%d] domain_id[%s] len[%d]", status, domain_id, str_len));
    if (OK == status)
    {
        jDomainId = JavaStringFromCDataArray(env, domain_id, (ULONG)str_len);
    }
    return jDomainId;
}
#endif /* FEATURE_EPGE_INTERNAL_DRM_MAINTENANCE_OBJECT_SUPPORT */

NATEXPORT jint NATCALL NATVIDEOGUARD_natGetCASubscriptionMonitoringStatus(NatEnv *env,
                                    jclass thisClass )
{
    STATUS              status              = NOT_OK;
    jint                jRet                = JNI_ERROR;
    SUBSCRIPTION_STATUS subscription_status = CA_INVALID_SUBSCRIPTION;

    status = ENGAPIVideoguardGetCASubscriptionMonitoringStatus(&subscription_status);

    if(OK == status)
    {
        jRet = (jint) subscription_status;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATVIDEOGUARD_natSetWhitelistedFTAServices(NatEnv *env, jclass thisClass, jint size, jobjectArray jObjLocators)
{
    STATUS              status              = NOT_OK;
    jint                jRet                = JNI_ERROR;
    LOCATOR             *locators           = NULL;
    USHORT              index;
    DVB_EVENT_REF       event_ref[NUM_WHITELIST_FTA_SERVICES] = {0};

    if((0 != jObjLocators) && (0 != size) && (size <= NUM_WHITELIST_FTA_SERVICES))
    {
        locators = (LOCATOR*) APIMalloc(sizeof(LOCATOR) * size);

        if(NULL != locators)
        {
            status = NATLOCATOR_DeSerialiseLocatorArray(env, jObjLocators,
                    locators, size);
        }
    }

    for(index = 0; ((OK == status) && (index < size)); ++index)
    {
        if(LOCATOR_TYPE_DVB_SERVICE == locators[index].loc_type)
        {
            event_ref[index].service_id          = locators[index].loc.srv_ref.service_id;
            event_ref[index].transport_stream_id = locators[index].loc.srv_ref.transport_stream_id;
            event_ref[index].original_network_id = locators[index].loc.srv_ref.original_network_id;
        }
        else
        {
            status = NOT_OK;
        }
    }

    if(OK == status)
    {
        status = ENGAPIVideoguardSetWhitelistedFTAServices(event_ref, size);

        if(OK == status)
        {
            jRet = (jint) JNI_OK;
        }
    }

    if(NULL != locators)
    {
        APIFree(locators);
    }

    return jRet;
}

