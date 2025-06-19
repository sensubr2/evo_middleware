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
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  natSystem.c                                         *
*  Author              :  Raghu G, Dipankar D                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.25  $$Author:   satisha  $$Date:   Jun 26 2007 14:31:24  $ *
*                                                                             *
******************************************************************************/

/*  System common headers  */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidlddg.h"
#include "api_ieng.h"
#include "apidld.h"
#include "apiofs.h"
#include "apidev.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "apiinit.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicontext.h"
#include "api_upnp.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* MSP specific defines*/
#include "msptypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appevent.h"
#include "states.h"
#include "transportstream.h"
#include "networksearch.h"
#include "storage.h"
#include "system.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "favourites.h"
#include "onsim.h"
#include "frontpanel.h"
#include "sevensegmentdisplay.h"
#include "ledfrontpanel.h"
#include "vfdfrontpanel.h"
#include "leddisplaycontroller.h"

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "purchase.h"
#include "xtveim.h"
#include "xtvrcm.h"
#include "diagnostics.h"
#include "stream.h"
#include "usermonitoring.h"
#include "swdownload.h"
#include "simonitoring.h"
#include "pmm.h"
#include "pluggabledevice.h"
#include "pinman.h"
#include "xtvdevicevalidation.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "nds_comm.h"
#include "jni.h"
#include "natdata.h"
#include "natutil.h"
#include "natlocator.h"
#include "natsystem.h"
#include "natxtvsi.h"
#include "natpluggabledevice.h"
#include "nattransportstream.h"

/* Header for setting default HourGlass */
#include "respool.h"
#ifdef FEATURE_PROMO_EX_SUPPORT
#include "promoinfo.h"
#endif
#include "natrputil.h"
#ifdef FEATURE_RESOURCE_POOL
#include "resourcepool.h"
#endif
#include "nateventman.h"
#include "remoteaction.h"
#include "natremoteaction.h"

/*For Logger*/
#include "applog.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */

/*Macros*/

/* Logger Macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) \
    { \
          EPGE_NATSYSTEM_DBG(params); \
    }
#else
    #define EPGE_DBG(params)
#endif

#define NAT_MAX_DISPLAY_ITEMS (2)
extern STATUS ENGAPIAppStateSetLastEPGServiceViewed(_in_ LOCATOR *service_locator);
extern STATUS ENGAPIgetCachedTriggerUrl(UBYTE* trigger_url);
extern USHORT ENGAPIgetCachedTriggerUrlLength(void);
extern LNB_CONFIG_EX* ENGAPISystemGetDefaultLNBListinfo(USHORT *LnbListSize);
static STATUS SerialiseFrontEndConfiguration( NatEnv *env, jobject jFrontEndConfigObject, FRONTEND_CONFIGURATION *front_end_config ) ;

static STATUS
    DeSerialiseFrontEndConfiguration( NatEnv *env, jobject jFrontEndConfigObject, FRONTEND_CONFIGURATION *front_end_config ) ;

#ifdef FEATURE_HOUSEKEEPING
   extern  void com_nds_core_epg_system_housekeeping_shutdown(void);
#endif

void     com_nds_core_epg_system_shutdown( void );

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
static void SerialiseUSBWhiteList ( NatEnv* env, jobjectArray jbusObj,DEVICE_INFORMATION *device_info);

static void SerialiseESATAWhiteList ( NatEnv* env, jobjectArray jbusObj,DEVICE_INFORMATION *device_info);
#endif

#ifdef FEATURE_CALLER_ID_SUPPORT
static STATUS
    SerialiseCallerIDDetails(_in_ NatEnv* env, _in_ SYSTEM_CALLER_ID_DETAILS* caller_id_details,
                          _in_ jobject jCallerIDDetailsInfoObject);

static STATUS
    SerialiseModemLineStatusInfo(_in_ NatEnv* env, _in_ SYSTEM_MODEM_LINE_STATUS_CHANGE* modem_line_status_info,
                          _out_ JNI_MODEM_LINE_STATUS_CHANGE_REF jni_modem_line_status_info);

static jobject      f_CallerIDDetailsCallbackObj                    = 0;
static NAT_METHOD f_CallerIDDetailsCallbackMeth              = NULLVAL;

static jobject      f_ModemLineStatusCallbackObj                    = 0;
static NAT_METHOD     f_ModemLineStatusCallbackMeth              = NULLVAL;
#endif /* FEATURE_CALLER_ID_SUPPORT */

static STATUS SerialiseCnrInfo(NatEnv *env, jobject jCnrInfoObj,
    CNR_INFO *cnr_info);

static STATUS SerialiseBlockMenuItemList(NatEnv *env, jobjectArray jObjBlockMenuItem,
    APP_MENU_BLOCK_CONFIG *block_config, jint jSize);

static STATUS DeSerialiseCustomService(_in_ NatEnv *env,_out_ STORAGE_CUSTOM_SERVICE *custom_serv,
    _in_ jobject jCustomService);

static STATUS SerialiseCustomService(_in_ NatEnv *env, _in_ STORAGE_CUSTOM_SERVICE *custom_serv,
    jobject jCustomService);

static STATUS GetLocatorFromServIdentifier(_in_ NatEnv *env, _in_ USHORT serv_identifier,
    _in_ UBYTE type_of_identifier, _out_ jobject jLocator);

static STATUS DeSerialiseMediaServerSettings(_in_ NatEnv *env,_out_ MEDIASERVER_SETTINGS *media_server_settings,
    _in_ jobject jMediaServerSettings);

static STATUS SerialiseMediaServerSettings(_in_ NatEnv *env, _in_ MEDIASERVER_SETTINGS *media_server_settings,
    _out_ jobject jMediaServerSettings);

static STATUS DeSerialiseRecommendationSettings(_in_ NatEnv *env,_out_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings,
    _in_ STORAGE_EULA_SETTINGS *eula_settings, _in_ jobject jRecommendationSettings);

static STATUS SerialiseRecommendationSettings(_in_ NatEnv *env, _in_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings,
    _in_ STORAGE_EULA_SETTINGS *eula_settings, _out_ jobject jRecommendationSettings);

static STATUS SerialiseDefaultPrimeTimeConfig(_in_ NatEnv *env,_in_ PRIMETIME_CONFIGURATION *ptconfig,_out_ jobject jPrimeTimeInfo);

static STATUS DeSerialiseEulaSettings(_in_ NatEnv *env,_out_ STORAGE_EULA_SETTINGS *eula_settings,
    _in_ jobject jEulaSettings);

static STATUS SerialiseEulaSettings(_in_ NatEnv *env, _in_ STORAGE_EULA_SETTINGS *eula_settings,
    _out_ jobject jEulaSettings);


#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
static jobject f_teletextStatusListenerCallbackObj = 0;
static NAT_METHOD f_teletextStatusListenerCallbackMeth = NULLVAL;
#endif

#ifdef FEATURE_VFD_FRONTPANEL
static jobject   VFDTransitionStateListenerCallbackObj  = 0     ;
static NAT_METHOD VFDTransitionStateListenerCallbackMeth = NULLVAL  ;
#endif

static jobject   LEDTransitionStateListenerCallbackObj  = 0     ;
static NAT_METHOD LEDTransitionStateListenerCallbackMeth = NULLVAL  ;

static STATUS
    SerialiseThirdPartySWInfo(_in_ NatEnv* env, _in_ THIRD_PARTY_SW_INFO* tp_sw_info, _out_ jobject jtps_info);
#ifdef FEATURE_PROMO_EX_SUPPORT
static STATUS SerialiseEPGPromoInfo(NatEnv* env, EPG_PROMO_INFO* epg_promo , jobject jEPGPromo);
#endif /*FEATURE_PROMO_EX_SUPPORT*/

static STATUS SerializeItvExitTimerInfo(_in_ NatEnv *env, _in_ TIMER_ITVEXIT_DATA *itv_exit_timer_info, _out_ jobject jObjItvExitTimerInfo);


static jobject   	f_UserMonitoringCallbackObj  					= 0;
static NAT_METHOD     f_UserMonitoringCallbackMeth 				    = NULLVAL;


/* Global Variables */
static NatEnv         *f_ITVEPGStatusEnvironmentGP        = NULL;
static jobject      f_ITVEPGStatusCallbackObj           = 0;
static NAT_METHOD     f_ITVEPGStatusCallbackMethITVLoad  = NULLVAL;

static jobject      f_StandbyCallbackObj                = 0;
static NAT_METHOD     f_StandbyCallbackMeth              = NULLVAL;

static jobject      f_EnhancedStandbyCallbackObj        = 0;
static NAT_METHOD     f_EnhancedStandbyCallbackMeth      = NULLVAL;

#ifdef FEATURE_AUTO_STANDBY
static jobject      f_AutoStandbyCallbackObj                = 0;
static NAT_METHOD     f_AutoStandbyCallbackMeth              = NULLVAL;
#endif /*FEATURE_AUTO_STANDBY*/

static jobject      f_MultiKeyPressedCallbackObj        = 0;
static NAT_METHOD     f_MultiKeyPressedCallbackMeth      = NULLVAL;

static jobject      f_DeviceStatusCallbackObj               = 0;
static NAT_METHOD     f_DeviceStatusCallbackMeth             = NULLVAL;

static jobject      f_RCUBatteryStatusCallbackObj                   = 0;
static NAT_METHOD     f_RCUBatteryStatusCallbackMeth                 = NULLVAL;

static jobject      f_SoftwareDownloadCallbackObj           = 0;
static NAT_METHOD     f_SoftwareDownloadCallbackMeth         = NULLVAL;

#ifdef FEATURE_SI_MONITORING
static jobject      f_SIMonitoringCallbackObj           	= 0;
static NAT_METHOD     f_SIMonitoringCallbackMeth         	= NULLVAL;
#endif /* FEATURE_SI_MONITORING */

#ifdef FEATURE_XTV_TWO_STEP_INIT
static jobject 		f_StateChangeCallbackObj                = 0;
static NAT_METHOD     f_StateChangeCallbackMeth				= NULLVAL;
#endif /* FEATURE_XTV_TWO_STEP_INIT */

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
static jobject      f_UPNPStatusCallbackObj           	= 0;
static NAT_METHOD     f_UPNPStatusCallbackMeth         	= NULLVAL;
#endif

static UBYTE    f_itv_url[MAX_URL_LENGTH];

static NatEnv         *f_LaunchConfirmationEnvironmentGP = NULL;
static jobject      f_LaunchConfirmationCallbackObj     = 0;
static NAT_METHOD     f_LaunchConfirmationCallbackMeth   = NULLVAL;
static jobject f_PmmNotificationCallbackObj = 0;
static NAT_METHOD f_PmmNotificationCallbackMethod = NULLVAL;

#ifdef FEATURE_HDSUPPORT
static jobject      f_HDMIEventCallbackObj                      = 0;
static NAT_METHOD     f_HDMIEventCallbackMeth                    = NULLVAL;

static jobject      f_OutputResolutionEventCallbackObj          = 0;
static NAT_METHOD     f_OutputResolutionEventCallbackMeth        = NULLVAL;

static jobject      f_HDCPEventCallbackObj                      = 0;
static NAT_METHOD     f_HDCPEventCallbackMeth                    = NULLVAL;
#endif /* FEATURE_HDSUPPORT */

#ifdef FEATURE_PROMO_EX_SUPPORT
static jobject 		f_PromoUpdateCallbackObj = 0;
static NAT_METHOD     f_PromoUpdateCallbackMeth = NULLVAL;
#endif /* FEATURE_PROMO_EX_SUPPORT */

static jobject 		f_TimerExpiryCallbackObj                = 0;
static NAT_METHOD     f_TimerExpiryCallbackMeth				= NULLVAL;

static jobject f_TimeUpdateCallbackObj = 0;
static NAT_METHOD f_TimeUpdateCallbackMeth = NULLVAL;

/* Subscription expiration callback members */
static jobject   f_AppMenuConfigStateCallbackObj = 0;
static NAT_METHOD f_AppMenuConfigStateCallbackMeth = NULL;

/* Passive standby suspend callback members */
static jobject   f_PassiveStandbyStateCallbackObj = 0;
static NAT_METHOD f_PassiveStandbyStateCallbackMeth = NULL;

#ifdef FEATURE_PERIODIC_REBOOT
static jobject      f_PeriodicRebootStatusCallbackObj           = 0;
static NAT_METHOD     f_PeriodicRebootStatusCallbackMeth         = NULLVAL;
#endif

#ifdef FEATURE_AMS
static void DeserialiseAMSLogData(_in_ NatEnv* env, _in_ jobject jAmsLogDataObj,
                            _out_ AMS_DATA_BUCKET *ams_data);
#endif /* FEATURE_AMS */
static NatEnv *gEnv = NULL;
#ifdef FEATURE_HDSUPPORT
/* static functions */
static STATUS
    NotifyJava_HDMIEvent(_in_ ULONG listener_type, _in_ ULONG event)
    {
        STATUS      status              = STATUS_CONTINUE;
        jobject     finalCallbackObj    = 0;
        NAT_METHOD    finalCallbackMeth  = NULLVAL;

        switch(listener_type)
        {
        case LISTENR_TYPE_HDMI:
            {
                finalCallbackObj  = f_HDMIEventCallbackObj;
                finalCallbackMeth = f_HDMIEventCallbackMeth;

                status = OK;
            }
            break;
       case LISTENR_TYPE_HDCP:
            {
                finalCallbackObj  = f_HDCPEventCallbackObj;
                finalCallbackMeth = f_HDCPEventCallbackMeth;

                status = OK;
            }
            break;

        case LISTENR_TYPE_OUTPUT_RESOLUTION:
            {
                finalCallbackObj  = f_OutputResolutionEventCallbackObj;
                finalCallbackMeth = f_OutputResolutionEventCallbackMeth;

                status = OK;
            }
            break;
        }

        if(finalCallbackMeth != NULLVAL)
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                           finalCallbackMeth,
                                           finalCallbackObj,
                                           0,    /* refs mask */
                                           3,
                                           (jint)listener_type,
                                           (jint)event,
                                           (jint)event);
        }

        return status;
    }
#endif /* FEATURE_HDSUPPORT */

static STATUS
    NotifyJava_UserMonitoringHandler(_in_ UBYTE status)
    {

        /* make sure there are listeners */
        if ( f_UserMonitoringCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                           f_UserMonitoringCallbackMeth,
                                           f_UserMonitoringCallbackObj,
                                           0,    /* refs mask */
                                           1,
                                           status);
        }
        return OK;
    }
static STATUS
    NotifyJava_LoadITVStart(_in_ UBYTE* url)
    {
        jstring     itv_resource_url_str    = 0;


        /* make sure there are listeners */
        if ( f_ITVEPGStatusCallbackMethITVLoad != NULLVAL )
        {
            /* make it in UNICODE string */

            itv_resource_url_str = JavaStringFromCByteArray(f_ITVEPGStatusEnvironmentGP, url);

            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(f_ITVEPGStatusEnvironmentGP,
                                                             f_ITVEPGStatusCallbackMethITVLoad,
                                                             f_ITVEPGStatusCallbackObj,
                                                             0x01,     /* refs mask */
                                                             1,
                                                             itv_resource_url_str);
        }
        return OK;
    }

static STATUS
    NotifyJava_StandbyHandler(_in_ UBYTE stand_by_mode)
    {


        /* make sure there are listeners */
        if ( f_StandbyCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                           f_StandbyCallbackMeth,
                                           f_StandbyCallbackObj,
                                           0,    /* refs mask */
                                           1,
                                           (jint)stand_by_mode);
        }

        return OK;
    }

static STATUS
    NotifyJava_EnhancedStandbyHandler(_in_ UBYTE stand_by_mode, _in_ ULONG key_code,_in_ ULONG time_stamp,_in_ UBYTE key_type,_in_ UBYTE key_source,_in_ BOOLEAN is_released)
    {

        /* make sure there are listeners */
        if ( f_EnhancedStandbyCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_EnhancedStandbyCallbackMeth,
                                          f_EnhancedStandbyCallbackObj,
                                          0,    /* refs mask */
                                          6,
                                          (jint)stand_by_mode,
                                          (jint)key_code,
                                          (jint)time_stamp,
                                          (jint)key_type,
                                          (jint)key_source,
                                          (jboolean)is_released);
        }

        return OK;
    }

#ifdef FEATURE_AUTO_STANDBY
static STATUS
    NotifyJava_AutoStandbyHandler(_in_ UBYTE auto_stand_by_action)
    {

        /* make sure there are listeners */
        if ( f_AutoStandbyCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_AutoStandbyCallbackMeth,
                                          f_AutoStandbyCallbackObj,
                                          0,   /* refs mask */
                                          1,
                                          auto_stand_by_action);
        }

        return OK;
    }
#endif /*FEATURE_AUTO_STANDBY*/

static STATUS
    NotifyJava_MultiKeyPressedHandler(_in_ ULONG key_comb)
    {

        /* make sure there are listeners */
        if ( f_MultiKeyPressedCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                         f_MultiKeyPressedCallbackMeth,
                                         f_MultiKeyPressedCallbackObj,
                                         0,   /* refs mask */
                                         1,
                                         key_comb);
        }

        return OK;
    }

#ifdef FEATURE_XTV_TWO_STEP_INIT
static STATUS
	NotifyJava_System_StateChangedHandler(_in_ LONG state)
	{

        if(f_StateChangeCallbackMeth != NULLVAL)
		{
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_StateChangeCallbackMeth,
                                          f_StateChangeCallbackObj,
                                          0,    /* refs mask */
                                          1,
                                          (jint)state);
		}
		 return OK;
	}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

static STATUS
    NotifyJava_DeviceStatusHandler(_in_ UBYTE device_type,
                                    _in_ UBYTE device_id,
                                    _in_ UBYTE status_mode,
                                    _out_ ULONG current_status)
    {

        /* make sure there are listeners */
        if ( f_DeviceStatusCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                           f_DeviceStatusCallbackMeth,
                                           f_DeviceStatusCallbackObj,
                                           0,    /* refs mask */
                                           4,
                                           device_type,
                                           device_id,
                                           status_mode,
                                           current_status);
        }

        return OK;
    }

#ifdef FEATURE_RCU_LOW_BATTERY

static STATUS
    NotifyJava_BatteryStatusHandler(_in_ BOOLEAN battery_mode)
    {

        /* make sure there are listeners */
        if ( f_RCUBatteryStatusCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_RCUBatteryStatusCallbackMeth,
                                          f_RCUBatteryStatusCallbackObj,
                                          0,    /* refs mask */
                                          1,
                                          battery_mode);
        }

        return OK;
    }

#endif

static STATUS
    NotifyJava_LaunchConfirmation(UBYTE* url)
    {
        jstring     itv_resource_url_str    = 0;

        /* make sure there are listeners */
        if ( f_LaunchConfirmationCallbackMeth != NULL )
        {
            /* make it in UNICODE string */
            itv_resource_url_str = JavaStringFromCByteArray(f_ITVEPGStatusEnvironmentGP, url);

            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv, f_LaunchConfirmationCallbackMeth,
                                                                         f_LaunchConfirmationCallbackObj,
                                                                         0x01,   /* refs mask */
                                                                         1,   /* num params */
                                                                         itv_resource_url_str);
        }
        return OK;

    }

#ifdef FEATURE_CALLER_ID_SUPPORT
static STATUS
    NotifyJava_CallerIDDetailsHandler(void)
    {

        /* make sure there are listeners */
        if ( f_CallerIDDetailsCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_0PARAM(gEnv,
                                         f_CallerIDDetailsCallbackMeth,
                                         f_CallerIDDetailsCallbackObj
                                         );
        }

        return OK;
    }

static STATUS
    NotifyJava_ModemLineStatusHandler(void)
    {

        /* make sure there are listeners */
        if ( f_ModemLineStatusCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_0PARAM(gEnv,
                                           f_ModemLineStatusCallbackMeth,
                                           f_ModemLineStatusCallbackObj
                                           );
        }

        return OK;
    }

NATEXPORT void NATCALL NATSYSTEM_natSetCallerIDDetailsCallback(NatEnv* env, jclass thisClass, jobject jObjcallerIDDetailsHandler)
    {
        NAT_CLASSREF clsp = NULL;
        i16 firstMethodIndx = 0;
        if ((env == NULL) || (jObjcallerIDDetailsHandler == 0))
        {
                ENGAPISystemRegisterCallerIDDetailsNotificationHandler(NULL);
        if(f_CallerIDDetailsCallbackObj != 0)
        {
                NAT_CLEAR_PERSIST_OBJECT(env, f_CallerIDDetailsCallbackObj);
        }
                f_CallerIDDetailsCallbackObj                = 0;
                f_CallerIDDetailsCallbackMeth              = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjcallerIDDetailsHandler);
			if(clsp != NULLVAL)
			{
	            f_CallerIDDetailsCallbackObj            = jObjcallerIDDetailsHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_CallerIDDetailsCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyCallerIDDetailsChanged", "()V");
	            f_CallerIDDetailsCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_CallerIDDetailsCallbackObj);
	            gEnv= env;
	            ENGAPISystemRegisterCallerIDDetailsNotificationHandler(NotifyJava_CallerIDDetailsHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetCallerIDDetailsCallback: Failed to set the call back"));
			}
        }
    }

NATEXPORT void NATCALL NATSYSTEM_natSetModemLineStatusCallback(NatEnv* env, jclass thisClass, jobject jObjModemLineStatusHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;
        if ((env == NULL) || (jObjModemLineStatusHandler == 0))
        {
	        ENGAPISystemRegisterModemLineStatusNotificationHandler(NULL);
	        if(f_ModemLineStatusCallbackObj != 0)
	        {
	            NAT_CLEAR_PERSIST_OBJECT(env, f_ModemLineStatusCallbackObj);
	        }
            f_ModemLineStatusCallbackObj = 0;
            f_ModemLineStatusCallbackMeth = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjModemLineStatusHandler);
			if(clsp != NULLVAL)
			{
	            f_ModemLineStatusCallbackObj = jObjModemLineStatusHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_ModemLineStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyModemLineStatusChanged", "()V");
	            f_ModemLineStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_ModemLineStatusCallbackObj);
	            gEnv= env;
	            ENGAPISystemRegisterModemLineStatusNotificationHandler(NotifyJava_ModemLineStatusHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetModemLineStatusCallback: Failed to set the call back"));
			}
        }
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetCallerIDDetailsInfo(NatEnv* env, jclass thisClass, jobject jCallerIDDetailsInfoObject)
{
		jint                    ret                 = JNI_ERROR         ;
		SYSTEM_CALLER_ID_DETAILS *caller_id_details = NULL;


        if((env != NULL) && (jCallerIDDetailsInfoObject != 0))
        {
            ENGAPISystemGetCallerIDDetails(&caller_id_details);
            SerialiseCallerIDDetails(env, caller_id_details, jCallerIDDetailsInfoObject);

            ret = JNI_OK;
        }
        return ret;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetModemLineStatusInfo(NatEnv* env, jclass thisClass, jobject jModemLineStatusInfoObject)
{
        jint                    ret                 = JNI_ERROR         ;
     SYSTEM_MODEM_LINE_STATUS_CHANGE *modem_line_status_info = NULL;

        if((env != NULL) && (jModemLineStatusInfoObject != 0))
        {
            ENGAPISystemGetModemLineStatusInfo(&modem_line_status_info);
            SerialiseModemLineStatusInfo(env, modem_line_status_info, (JNI_MODEM_LINE_STATUS_CHANGE_REF) NAT_GET_OBJREF(env, jModemLineStatusInfoObject));
            ret = JNI_OK;
        }
        return ret;
}
#endif /* FEATURE_CALLER_ID_SUPPORT */

static STATUS
    NotifyJava_SoftwareDownloadHandler(void)
    {

        /* make sure there are listeners */
        if ( f_SoftwareDownloadCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_0PARAM(gEnv,
                                          f_SoftwareDownloadCallbackMeth,
                                          f_SoftwareDownloadCallbackObj
                                          );
        }

        return OK;
    }

static STATUS NotifyJava_TimeUpdateHandler(_in_ USHORT type)
{
    if ( f_TimeUpdateCallbackMeth != NULL )
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, f_TimeUpdateCallbackMeth, f_TimeUpdateCallbackObj, 0, 1, (jint)type);
    }

    return OK;
}

static void NotifyJava_AppMenuConfigState(BOOLEAN blocked, int expiry_time)
{
    if (f_AppMenuConfigStateCallbackMeth != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                 f_AppMenuConfigStateCallbackMeth,
                                 f_AppMenuConfigStateCallbackObj,
                                 0,
                                 2,
                                 (jboolean)blocked,
                                 (jint)expiry_time);
    }
}

static void NotifyJava_PassiveStandbyState(OPERATING_MODES mode)
{
    if (f_PassiveStandbyStateCallbackMeth != NULL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                 f_PassiveStandbyStateCallbackMeth,
                                 f_PassiveStandbyStateCallbackObj,
                                 0,
                                 1,
                                 (jint)mode);
    }
}

/*Call back method definition for the software download listener*/
NATEXPORT void NATCALL NATSYSTEM_natSetSoftwareDownloadCallback(NatEnv* env, jclass thisClass, jobject jObjSoftwareDownloadHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jObjSoftwareDownloadHandler == 0))
        {
            ENGAPISystemRegisterSoftwareDownloadHandler(NULL);
            if(f_SoftwareDownloadCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_SoftwareDownloadCallbackObj);
            }
            f_SoftwareDownloadCallbackObj   = 0;
            f_SoftwareDownloadCallbackMeth  = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjSoftwareDownloadHandler);
			if(clsp != NULLVAL)
			{
	            f_SoftwareDownloadCallbackObj   = jObjSoftwareDownloadHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_SoftwareDownloadCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyDownloadSoftware", "()V");
	            f_SoftwareDownloadCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_SoftwareDownloadCallbackObj);
	            gEnv = env;
	            ENGAPISystemRegisterSoftwareDownloadHandler(NotifyJava_SoftwareDownloadHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetSoftwareDownloadCallback: Failed to set call back"));
			}
        }
    }

#ifdef FEATURE_SI_MONITORING

static STATUS
    NotifyJava_SIMonitoringHandler(_in_ UBYTE status)
    {

        /* make sure there are listeners */
        if ( f_SIMonitoringCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_SIMonitoringCallbackMeth,
                                          f_SIMonitoringCallbackObj,
                                          0,    /* refs mask */
                                          1,
                                          status);
        }

        return OK;
    }

NATEXPORT void NATCALL NATSYSTEM_natSetSiMonitoringCallback(NatEnv* env, jclass thisClass, jobject jObjSiMonitoringHandler)
	{
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;
		if( (env == NULL ) || (jObjSiMonitoringHandler == 0))
		{
			ENGAPISIMonitoringRegisterHandler(NULL);
			if( f_SIMonitoringCallbackObj != 0)
			{
                NAT_CLEAR_PERSIST_OBJECT(env, f_SIMonitoringCallbackObj);
			}
			f_SIMonitoringCallbackObj				= 0;
            f_SIMonitoringCallbackMeth              = NULLVAL;
		}
		else
		{
            clsp = NAT_GET_OBJCLASSREF(env, jObjSiMonitoringHandler);
			if(clsp != NULLVAL)
			{
				f_SIMonitoringCallbackObj			= jObjSiMonitoringHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_SIMonitoringCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "siMonitoringNotification", "(B)V");
	            f_SIMonitoringCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_SIMonitoringCallbackObj);
	            gEnv = env;
				ENGAPISIMonitoringRegisterHandler(NotifyJava_SIMonitoringHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetSiMonitoringCallback: Failed to set call back"));
			}
		}

	}

NATEXPORT void NATCALL NATSYSTEM_natEnableSiMonitoring(NatEnv* env, jclass thisClass, jboolean enable)
{
	ENGAPISIMonitoringSetMode((BOOLEAN)enable);
}

#endif /* FEATURE_SI_MONITORING */

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
static STATUS NotifyJava_UPNPStatusHandler(_in_ UBYTE status)
{

    /* make sure there are listeners */
    if ( f_UPNPStatusCallbackMeth != NULLVAL )
    {
        /* Call the callback method of the object registered earlier */
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                      f_UPNPStatusCallbackMeth,
                                      f_UPNPStatusCallbackObj,
                                      0,    /* refs mask */
                                      1,
                                      status);
    }

    return OK;
}

NATEXPORT void NATCALL NATSYSTEM_natSetUPNPStatusCallback(NatEnv* env, jclass thisClass,
    jobject jObjUPNPStatusHandler)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;

    if( (env == NULL ) || (jObjUPNPStatusHandler == 0))
    {
        ENGAPIUPNPClientRegisterStatusHandler(NULL);
        if(f_UPNPStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_UPNPStatusCallbackObj);
        }
        f_UPNPStatusCallbackObj = 0;
        f_UPNPStatusCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjUPNPStatusHandler);
        if(clsp != NULLVAL)
        {
            f_UPNPStatusCallbackObj = jObjUPNPStatusHandler;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif
            f_UPNPStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyUpnpStatus", "(I)V");
            f_UPNPStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_UPNPStatusCallbackObj);
            gEnv = env;
            ENGAPIUPNPClientRegisterStatusHandler(NotifyJava_UPNPStatusHandler);
        }
        else
        {
            EPGE_DBG(("NATSYSTEM_natSetUPNPStatusCallback: Failed to set call back"));
        }
    }
}
#endif

#ifdef FEATURE_PERIODIC_REBOOT

static STATUS
    NotifyJava_PeriodicRebootHandler(ULONG reboot_period)
    {
        /* make sure there are listeners */
        if ( f_PeriodicRebootStatusCallbackMeth != NULLVAL )
        {
            /* Call the callback method of the object registered earlier */
             CALL_VOID_METHOD_NPARAMS(gEnv,
                                 f_PeriodicRebootStatusCallbackMeth,
                                 f_PeriodicRebootStatusCallbackObj,
                                 0,
                                 1,
                                 (jint)reboot_period);
        }

        return OK;
    }

/*Call back method definition for the Periodic reboot   listener*/
NATEXPORT void NATCALL NATSYSTEM_natSetPeriodicRebootCallback(NatEnv* env, jclass thisClass, jobject jObjPeriodicRebootHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jObjPeriodicRebootHandler == 0))
        {
            ENGAPIPeriodicRebootRegisterStatusHandler(NULL);
            if(f_PeriodicRebootStatusCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_PeriodicRebootStatusCallbackObj);
            }
            f_PeriodicRebootStatusCallbackObj   = 0;
            f_PeriodicRebootStatusCallbackMeth  = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjPeriodicRebootHandler);
            if(clsp != NULLVAL)
            {
                f_PeriodicRebootStatusCallbackObj   = jObjPeriodicRebootHandler;
#ifndef FEATURE_STANDARD_JNI
                firstMethodIndx = clsp->first_method_index;
#endif
                f_PeriodicRebootStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "periodicRebootNotification", "(I)V");
                f_PeriodicRebootStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_PeriodicRebootStatusCallbackObj);
                gEnv = env;
                ENGAPIPeriodicRebootRegisterStatusHandler(NotifyJava_PeriodicRebootHandler);
            }
            else
            {
                EPGE_DBG(("NATSYSTEM_natSetPeriodicRebootCallback: Failed to set call back"));
            }
        }
    }

NATEXPORT void NATCALL NATSYSTEM_natSetPeriodicRebootControlStatus(_in_ NatEnv* env, jclass thisClass, _in_ jint jRebootControlStatus)
{
    ENGAPISetPeriodicRebootControlStatus(jRebootControlStatus);
}
#endif

/* Called by platform code on shutdown */
void     com_nds_core_epg_system_shutdown( void )
    {
         f_ITVEPGStatusCallbackObj              = 0;
         f_ITVEPGStatusCallbackMethITVLoad      = NULLVAL;
         f_ITVEPGStatusEnvironmentGP            = NULL;

         f_StandbyCallbackObj                   = 0;
         f_StandbyCallbackMeth                  = NULLVAL;


#ifdef FEATURE_AUTO_STANDBY
         f_AutoStandbyCallbackObj                   = 0;
         f_AutoStandbyCallbackMeth                  = NULLVAL;

         ENGAPIAutoStandbyRegisterAutoStandbyHandler(NULL);
#endif /*FEATURE_AUTO_STANDBY*/

         f_MultiKeyPressedCallbackObj           = 0;
         f_MultiKeyPressedCallbackMeth          = NULLVAL;


     f_RCUBatteryStatusCallbackObj               = 0;
     f_RCUBatteryStatusCallbackMeth                  = NULLVAL;


#ifdef FEATURE_CALLER_ID_SUPPORT
        f_CallerIDDetailsCallbackObj            = 0;
        f_CallerIDDetailsCallbackMeth           = NULLVAL;


        f_ModemLineStatusCallbackObj            = 0;
        f_ModemLineStatusCallbackMeth           = NULLVAL;

        ENGAPISystemRegisterCallerIDDetailsNotificationHandler(NULL);
        ENGAPISystemRegisterModemLineStatusNotificationHandler(NULL);
#endif /* FEATURE_CALLER_ID_SUPPORT */

#ifdef FEATURE_HDSUPPORT
         f_HDMIEventCallbackObj                 = 0;
         f_HDMIEventCallbackMeth                = NULLVAL;


         f_OutputResolutionEventCallbackObj     = 0;
         f_OutputResolutionEventCallbackMeth    = NULLVAL;


         f_HDCPEventCallbackObj                 = 0;
         f_HDCPEventCallbackMeth                = NULLVAL;


     ENGAPISystemRegisterHDMIEventHandler(NULL);
#endif /* FEATURE_HDSUPPORT */

         f_SoftwareDownloadCallbackObj          = 0;
         f_SoftwareDownloadCallbackMeth         = NULLVAL;


        f_LaunchConfirmationEnvironmentGP = NULL;
        f_LaunchConfirmationCallbackMeth = NULLVAL;
        f_LaunchConfirmationCallbackObj = 0;
        ENGAPISystemRegisterLaunchConfirmationHandler(NULL);

#ifdef FEATURE_SI_MONITORING
		 f_SIMonitoringCallbackObj				= 0;
 	 	 f_SIMonitoringCallbackMeth			 	= NULLVAL;
#endif
#if !((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
      ENGAPISystemRegisterItvLoadStartHandler(NULL);
#endif 
         ENGAPISystemRegisterStandbyHandler(NULL);

         ENGAPISystemRegisterMultiKeyHandler(NULL);

         ENGAPISystemRegisterDeviceStatusHandler(NULL);
#ifdef FEATURE_RCU_LOW_BATTERY
         ENGAPISystemRegisterRCUBatteryStatusHandler(NULL);
#endif /* FEATURE_RCU_LOW_BATTERY */

         ENGAPISystemRegisterSoftwareDownloadHandler(NULL);

#ifdef FEATURE_HOUSEKEEPING
        com_nds_core_epg_system_housekeeping_shutdown();
#endif

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
        f_teletextStatusListenerCallbackObj = 0;
        f_teletextStatusListenerCallbackMeth = NULLVAL;


        ENGAPISystemRegisterTeletextNotificationHandler(NULL);
#endif
#ifdef FEATURE_SI_MONITORING
		 ENGAPISIMonitoringRegisterHandler(NULL);
#endif /* FEATURE_SI_MONITORING */

        f_PmmNotificationCallbackObj = 0;
        f_PmmNotificationCallbackMethod = NULLVAL;

        ENGAPIPMMRegisterPmmNotificationHandler(NULL);

#ifdef FEATURE_XTV_TWO_STEP_INIT
	f_StateChangeCallbackObj = 0;
	f_StateChangeCallbackMeth = NULLVAL;

	ENGAPISystemRegisterStateChangeHandler(NULL);
#endif /* FEATURE_XTV_TWO_STEP_INIT */

#ifdef FEATURE_PROMO_EX_SUPPORT
    f_PromoUpdateCallbackObj = 0;
    f_PromoUpdateCallbackMeth = NULLVAL;

    ENGAPIPromoInfoRegisterCallbackHandler(NULL);
#endif /* FEATURE_PROMO_EX_SUPPORT */


    f_TimerExpiryCallbackObj = 0;
    f_TimerExpiryCallbackMeth = NULLVAL;
    ENGAPIPinManRegisterLegacyCallback(NULL);
    f_TimeUpdateCallbackObj = 0;
    f_TimeUpdateCallbackMeth = NULLVAL;
    ENGAPISystemRegisterTimeUpdateHandler(NULL);

    f_AppMenuConfigStateCallbackObj = 0;
    f_AppMenuConfigStateCallbackMeth = NULLVAL;
    ENGAPISystemRegisterAppMenuConfigStateHandler(NULL);

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
    f_UPNPStatusCallbackObj  = 0;
    f_UPNPStatusCallbackMeth = NULLVAL;
    ENGAPIUPNPClientRegisterStatusHandler(NULL);
#endif

#ifdef FEATURE_PERIODIC_REBOOT
        f_PeriodicRebootStatusCallbackObj          = 0;
        f_PeriodicRebootStatusCallbackMeth         = NULLVAL;
        ENGAPIPeriodicRebootRegisterStatusHandler(NULL);
#endif

    gEnv = NULL;
    }

/* Get the last tuned OTHER or BROADCASTER network channel number*/
NATEXPORT jint NATCALL NATSYSTEM_natGetLastTunedChannel(NatEnv* env, jclass thisClass, jint jLastTunedChnType)
    {
        jint        jRet        = JNI_ERROR ;
        STATUS      status      = ERROR     ;
        USHORT      channel_num = 0;

        switch(jLastTunedChnType)
        {
            case LAST_TUNED_CHANNEL_TYPE_ALL:
                status = ENGAPIStorageGetLastTunedChannel(&channel_num);
                break;

            case LAST_TUNED_CHANNEL_TYPE_BROADCASTER:
                status = ENGAPIStorageGetLastTunedBroadcasterNetworkChannel(&channel_num);
                break;

        }

        if (status == OK)
        {
            jRet = channel_num;
        }

        return jRet;
    }

/* Set the last tuned OTHER or BROADCASTER network channel number*/
NATEXPORT jint NATCALL NATSYSTEM_natSetLastTunedChannel(NatEnv* env, jclass thisClass, jint jLastTunedChnType, jint jChannelNum)
    {
        jint        jRet        = JNI_ERROR             ;
        STATUS      status      = ERROR                 ;
        USHORT      channel_num = (USHORT)jChannelNum   ;

        switch(jLastTunedChnType)
        {
            case LAST_TUNED_CHANNEL_TYPE_ALL:
                status = ENGAPIStorageSetLastTunedChannel(channel_num);
                break;

            case LAST_TUNED_CHANNEL_TYPE_BROADCASTER:
                status = ENGAPIStorageSetLastTunedBroadcasterNetworkChannel(channel_num);
                break;
        }

        if (status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

/* Enquire the status of the STB Operating mode.    */
NATEXPORT jint NATCALL NATSYSTEM_natGetSTBOperatingMode(_in_ NatEnv* env, jclass thisClass )
    {
        OPERATING_MODES stbMode = NORMAL_MODE;

        ENGAPISystemGetSTBOpertingMode(&stbMode);

        return (jint)stbMode;
    }

 #ifdef FEATURE_PASSIVE_STANDBY
NATEXPORT jbyte NATCALL NATSYSTEM_natGetSTBStartUpCause(_in_ NatEnv * env, jclass thisClass)
{
	WAKEUP_CAUSES cause = WAKEUP_CAUSE_POWER_ON;

	ENGAPISystemGetSTBStartupCause(&cause);

	return (jbyte)cause;
}

#endif
/*
    This method is used to determine whether there has been transition
    to interactive after the EPG startup or not.
*/
NATEXPORT jboolean NATCALL NATSYSTEM_natHasITVTransitionOccured(_in_ NatEnv* env, jclass thisClass)
    {
        return ENGAPIAppStateHasTransitionOccured();
    }

NATEXPORT void NATCALL NATSYSTEM_natResetSTB(_in_ NatEnv* env, jclass thisClass)
    {
        ENGAPISystemResetSTB();
    }

/* Returns the spending Limit as a String*/
NATEXPORT jstring NATCALL NATSYSTEM_natGetSpendingLimitString(_in_ NatEnv* env, jclass thisClass )
    {
        jstring         jstringLimit                        = 0;
        UBYTE           limit_string[EPGE_MAX_PRICE_STRING_LENGTH+1]= {0};

        if (OK == ENGAPIStorageGetSpendingLimitString(limit_string))
        {
            jstringLimit = JavaStringFromCByteArray (env, (UBYTE *)limit_string);
        }
        return jstringLimit;
    }

NATEXPORT jstring NATCALL NATSYSTEM_natCompressZlib(_in_ NatEnv* env, jclass thisClass, jstring source)
    {
        jstring        jdest               = 0;
		
#ifdef FEATURE_ZLIB_COMPRESSION_SUPPORT

        jint           jRet                = JNI_ERROR;
        STATUS         status              = ERROR;
        UBYTE          *source_data        = NULL;
        UBYTE          *dest_data          = NULL;
        ULONG          dest_length         = 0;
        ULONG          source_length       = 0; 
        
        source_length = (USHORT)NAT_GET_STRING_LEN(env, source);
        dest_length   = source_length; 
        
        if(source != 0)
        {
            source_data = (UBYTE *)APIMalloc(source_length+1);
            dest_data = (UBYTE *)APIMalloc(source_length+1);
            
            if ((source_data != NULL) && (dest_data != NULL))
            {
                memset(source_data, 0, source_length+1);
                memset(dest_data, 0, source_length+1);
                
                JavaStringToCUBYTEArray(env, source, source_data, source_length);
                
                status = NATIVE_compress(dest_data, &dest_length, source_data, source_length+1);
                EPGE_DBG(("NATSYSTEM_natCompressZlib:NATIVE_compress return status is %d dest_length is %d",status,dest_length));
                
                if(status == OK)
                {   
                   jdest = JavaStringFromCByteArray (env, (UBYTE *)dest_data);
                }
                APIFree(source_data);
                APIFree(dest_data);

            }
                
        }
        if(jdest == 0)
        {
            EPGE_DBG(("compressed data  is null"));
        }
        else
        {
            EPGE_DBG(("compressed data  is available"));
        }
#endif

        return jdest;
    }


/* Sets the Spending Limit from a string */
NATEXPORT jint NATCALL NATSYSTEM_natSetSpendingLimitString(_in_ NatEnv* env, jclass thisClass , _in_ jstring jLimitString)
    {
        jint    jStatus                                     = JNI_ERROR;
        STATUS  status                                      = ERROR;
        UBYTE   spending_limit[EPGE_MAX_PRICE_STRING_LENGTH+1]   = {0};

        if (jLimitString != 0)
        {
            JavaStringToCUBYTEArray(env, jLimitString, spending_limit, EPGE_MAX_PRICE_STRING_LENGTH);
            status = ENGAPIStorageSetSpendingLimitString(spending_limit);
        }
        if(status == OK)
        {
            jStatus = JNI_OK;
        }

        return jStatus;
    }

/* Enables or disables the Video Plane */
NATEXPORT void NATCALL NATSYSTEM_natChangeVideoState(_in_ NatEnv* env, jclass thisClass , _in_ jboolean state)
    {
        if ( state == 0 )
        {
            ENGAPISystemEnableVideoPlane(FALSE);
        } else {
            ENGAPISystemEnableVideoPlane(TRUE);
        }
    }

/* Moves the video output window to the given location */
NATEXPORT jboolean NATCALL NATSYSTEM_natMoveVideoOutputWindow(_in_ NatEnv* env, jclass thisClass , _in_ jint x, _in_ jint y, _in_ jint w, _in_ jint h, _in_ jint steps )
    {
        jboolean rc = NAT_FALSE;
        STATUS status = ERROR;
        BOOLEAN input_window_enabled = FALSE;
        BOOLEAN output_window_enabled = FALSE;

        ENGAPISystemGetIOVideoWindowsEnableStatus(&input_window_enabled, &output_window_enabled);
        status = ENGAPISystemMoveOutputVideoWindow((USHORT)x, (USHORT)y, (USHORT)w, (USHORT)h, (USHORT)steps);
        if (status == OK)
        {
            status = ENGAPISystemEnableIOVideoWindows(input_window_enabled,TRUE);
        }

        if (status == OK)
        {
            rc = NAT_TRUE;
        }

        return rc;
    }

/* Sets the video input window to the given coordinates */
NATEXPORT jboolean NATCALL NATSYSTEM_natSetVideoInputWindow(_in_ NatEnv* env, jclass thisClass , _in_ jint x, _in_ jint y, _in_ jint w, _in_ jint h )
    {
        jboolean rc = (jboolean)0;
        STATUS status = ERROR;
        BOOLEAN input_window_enabled = FALSE;
        BOOLEAN output_window_enabled = FALSE;

        ENGAPISystemGetIOVideoWindowsEnableStatus(&input_window_enabled, &output_window_enabled);
        status = ENGAPISystemSetInputVideoWindow( (USHORT)x, (USHORT)y, (USHORT)w, (USHORT)h );
        if ( status == OK )
        {
            status = ENGAPISystemEnableIOVideoWindows(TRUE, output_window_enabled);
        }

        if ( status == OK )
        {
            rc = (jboolean)1;
        }

        return rc;
    }

/* Sets the video output window to the given co-oridnates */
NATEXPORT jboolean NATCALL NATSYSTEM_natSetVideoOutputWindow(_in_ NatEnv* env, jclass thisClass , _in_ jint x, _in_ jint y, _in_ jint w, _in_ jint h)
    {
        jboolean rc = (jboolean)FALSE;
        STATUS status = ERROR;
        BOOLEAN input_window_enabled = FALSE;
        BOOLEAN output_window_enabled = FALSE;

        ENGAPISystemGetIOVideoWindowsEnableStatus(&input_window_enabled, &output_window_enabled);
        status = ENGAPISystemSetOutputVideoWindow( (USHORT)x, (USHORT)y, (USHORT)w, (USHORT)h );
        if ( status == OK )
        {
            status = ENGAPISystemEnableIOVideoWindows(input_window_enabled,TRUE);
        }

        if ( status == OK )
        {
            rc = (jboolean)TRUE;
        }

        return rc;
    }

/* Set the STB operating mode */
NATEXPORT jint NATCALL NATSYSTEM_natSetSTBOperatingMode(_in_ NatEnv* env, jclass thisClass , _in_ jint jOperatingMode)
    {
        STATUS  status  =   ERROR;
        jint    retval  =   JNI_ERROR;

        status = ENGAPISystemSetSTBOperatingMode((OPERATING_MODES) jOperatingMode);

        if(status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetLastITVExitKey(_in_ NatEnv* env, jclass thisClass)
    {
        jint jRet = JNI_ERROR;

        jRet = ENGAPIAppStateGetLastITVExitEvent();

        return jRet;
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetITVExitReasonCode(_in_ NatEnv* env, jclass thisClass)
    {
        jint jRet = JNI_ERROR;

        jRet = (jint)ENGAPIAppStateGetITVExitReasonCode();

        return jRet;
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetLastITVExitStatusCode(_in_ NatEnv* env, jclass thisClass)
    {
        jint jRet = JNI_ERROR;

        jRet = (jint)ENGAPIAppStateGetLastITVExitStatusCode();

        return jRet;
    }


NATEXPORT jint NATCALL NATSYSTEM_natGetITVExitKeyCode(_in_ NatEnv* env, jclass thisClass)
    {
        jint jRet = JNI_ERROR;
        STATUS status = ERROR;
        ULONG key_code = 0;

        status = ENGAPIAppStateGetITVExitKeyCode(&key_code);

        if(status == OK)
        {
            jRet = key_code;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetMultiKeyCombination(_in_ NatEnv* env, jclass thisClass)
{
    return (jint)ENGAPIAppStateGetMultiKeyCombination();
}

NATEXPORT jint NATCALL NATSYSTEM_natGetITVExitConflictInfo(NatEnv* env, jclass thisClass , jobject jConfInfoObject)
    {
        jint                jRet                = JNI_ERROR;
        XSTATUS             xstatus             = ERROR;
        JNI_CONFLICT_INFO_REF jni_conflict_info  = NULLVAL;
        CONFLICT_INFO       conflict_info       = {0};

        xstatus = ENGAPIXtvRcmGetConflictCacheForITVExit(&conflict_info);

        if(xstatus == OK)
        {
            jni_conflict_info = (JNI_CONFLICT_INFO_REF)NAT_GET_OBJREF(env, jConfInfoObject);
            if(jni_conflict_info != NULLVAL)
            {
                NAT_SET_INT(env, jni_conflict_info, conflictIdentifier, conflict_info.conflict_handle);
                NAT_SET_INT(env, jni_conflict_info, conflictType, conflict_info.conflict_type);
                NAT_SET_INT(env, jni_conflict_info, conflictReason, conflict_info.conflict_reason);
            }
            jRet = JNI_OK;
        }

        return jRet;
    }

/* This function fills in the DeviceStatusInfo java object with the device status information */
NATEXPORT jint NATCALL NATSYSTEM_natGetITVExitDeviceStatusInfo(NatEnv* env, jclass thisClass , jobject jDeviceStatusInfoObject)
    {
        jint                   jRet                     = JNI_ERROR;
        STATUS                 status                   = ERROR;
        JNI_DEVICE_STATUS_INFO_REF jni_device_status_info  = NULLVAL;
        DEVICE_STATUS_INFO     device_status_info       = {0};

        EPGE_DBG(("NATSYSTEM_natGetITVExitDeviceStatusInfo"));

        if (ENGAPIAppStateGetITVExitReasonCode() == ITV_EXIT_REASON_THERMAL_STATE_CHANGE)
        {
            status = ENGAPIAppStateGetDeviceCacheForITVExit(&device_status_info);

            if (status == OK)
            {
                jni_device_status_info = (JNI_DEVICE_STATUS_INFO_REF)NAT_GET_OBJREF(env, jDeviceStatusInfoObject);
                if (jni_device_status_info != NULLVAL)
                {
                    NAT_SET_INT(env, jni_device_status_info, deviceType, (jint)device_status_info.device_type);
                    NAT_SET_INT(env, jni_device_status_info, deviceID, (jint)device_status_info.device_id);
                    NAT_SET_INT(env, jni_device_status_info, statusMode, (jint)device_status_info.status_mode);
                    NAT_SET_INT(env, jni_device_status_info, currentStatus, (jint)device_status_info.current_status);

                    EPGE_DBG(("NATSYSTEM_natGetITVExitDeviceStatusInfo: jDeviceType = %d, \
                        jDeviceID = %d, jStatusMode=%d, jCurrentStatus = %d" ,\
                        device_status_info.device_type,\
                        device_status_info.device_id,\
                        device_status_info.status_mode,\
                        device_status_info.current_status));

                    jRet = JNI_OK;
                }
            }
        }

        return jRet;
    }

NATEXPORT jboolean NATCALL NATSYSTEM_natIsITVExitByError(_in_ NatEnv* env, jclass thisClass)
    {
        jboolean jErrorCode = (jboolean)FALSE;;

        jErrorCode = ENGAPIIsITVExitByError();

        return jErrorCode;
    }

/* callback setting function for the ITV/EPG status change */
NATEXPORT void NATCALL NATSYSTEM_natSetITVEPGStatusCallback(_in_ NatEnv* env, jclass thisClass, _in_ jobject jCallbackObject)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jCallbackObject == 0))
        {
#if !((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
            ENGAPISystemRegisterItvLoadStartHandler(NULL);
#endif
            if(f_ITVEPGStatusCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_ITVEPGStatusCallbackObj);
            }
            f_ITVEPGStatusCallbackMethITVLoad    = NULLVAL;
            f_ITVEPGStatusEnvironmentGP          = NULL;
            f_ITVEPGStatusCallbackObj            = 0;
        }
        else
        {
            clsp 	                                 = NAT_GET_OBJCLASSREF(env, jCallbackObject);
			if(clsp != NULLVAL)
			{
	            f_ITVEPGStatusEnvironmentGP             = env;
	            f_ITVEPGStatusCallbackObj               = jCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_ITVEPGStatusCallbackMethITVLoad = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyAppURL", "(Ljava/lang/String;)V");
	            f_ITVEPGStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_ITVEPGStatusCallbackObj);
#if !((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
	            ENGAPISystemRegisterItvLoadStartHandler(NotifyJava_LoadITVStart);
#endif
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetITVEPGStatusCallback: Failed to set call back"));
			}
        }
    }

/*
    Send an event to VM to request ITV approval Called by JEPG, and return to java occurs immediately
    An event is necessary since the event handler will ultimately kill the EPG, thus making
    returning from the Java function impossible (Access Violation).
*/
NATEXPORT jint NATCALL NATSYSTEM_natStartITV(_in_ NatEnv* env, jclass thisClass, jstring url_path, jint jEngineType)
    {
        jint        jRet = JNI_ERROR;
        STATUS status = ERROR;
        ITVURL_PAYLOAD url_payload = {0};
        USHORT   url_length     = (USHORT)NAT_GET_STRING_LEN(env, url_path);

        EPGE_DBG(("NATSYSTEM_natStartITV: Requesting for ITV launch"));

        if(url_path != 0)
        {
            JavaStringToCUBYTEArray(env, url_path, f_itv_url, url_length);
            if (APPMGRIsEngineAvailableForURL(f_itv_url, jEngineType) == TRUE)
            {
                url_payload.url = f_itv_url;
                url_payload.url_length = url_length;
                url_payload.engine_type = (UBYTE)jEngineType;
                status = OK;
            }

            EPGE_DBG(("NATSYSTEM_natStartITV() is called with URL: [%s]",f_itv_url));

        }
        else
        {
            /* J-EPG has called with a NULL URL. ITV should be launched with a URL cached in Engine.*/
            url_payload.url = (UBYTE*)DUMMY_URL;
            url_payload.url_length  = 0; /* DUMMY_URL is an empty string. */
            url_payload.engine_type = (UBYTE)jEngineType;
            status = OK;
            EPGE_DBG(("Interactive application is launched with URL cached in Engine"));
        }

        if (status == OK)
        {
        	status = APPMGRPostSelfEvent(APPMGR_EV_APPLICATION_ITV_START, (void *)&url_payload, sizeof(url_payload));
        }

        jRet = (status==OK)? JNI_OK : JNI_ERROR;
        return jRet;
    }

NATEXPORT void NATCALL NATSYSTEM_natSetStandbyHandlerCallback(NatEnv* env, jclass thisClass, jobject jobjStandbyCallBack)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jobjStandbyCallBack == 0))
        {
            ENGAPISystemRegisterStandbyHandler(NULL);
            if(f_StandbyCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_StandbyCallbackObj);
            }
            f_StandbyCallbackObj                = 0;
            f_StandbyCallbackMeth             = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jobjStandbyCallBack);
			if(clsp != NULLVAL)
			{
	            f_StandbyCallbackObj            = jobjStandbyCallBack;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_StandbyCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "StandbyEvent", "(I)V");
	            f_StandbyCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_StandbyCallbackObj);
	            gEnv = env;
	            ENGAPISystemRegisterStandbyHandler(NotifyJava_StandbyHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetStandbyHandlerCallback: "));
			}
        }
    }

NATEXPORT void NATCALL NATSYSTEM_natSetEnhancedStandbyHandlerCallback(NatEnv* env, jclass thisClass, jobject jobjEnhancedStandbyCallBack)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jobjEnhancedStandbyCallBack == 0))
        {
            ENGAPISystemRegisterEnhancedStandbyHandler(NULL);
            if(f_EnhancedStandbyCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_EnhancedStandbyCallbackObj);
            }
            f_EnhancedStandbyCallbackObj   = 0;
            f_EnhancedStandbyCallbackMeth  = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jobjEnhancedStandbyCallBack);
			if(clsp != NULLVAL)
			{
	            f_EnhancedStandbyCallbackObj   = jobjEnhancedStandbyCallBack;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_EnhancedStandbyCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "EnhancedStandbyEvent", "(IIIIII)V");
	            f_EnhancedStandbyCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_EnhancedStandbyCallbackObj);
	            gEnv = env;
	            ENGAPISystemRegisterEnhancedStandbyHandler(NotifyJava_EnhancedStandbyHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetEnhancedStandbyHandlerCallback: Failed to set Call back"));
			}
        }
    }

#ifdef FEATURE_AUTO_STANDBY
NATEXPORT void NATCALL NATSYSTEM_natSetAutoStandbyHandlerCallback(NatEnv* env, jclass thisClass, jobject jobjAutoStandbyCallBack)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jobjAutoStandbyCallBack == 0))
        {
            ENGAPIAutoStandbyRegisterAutoStandbyHandler(NULL);
            if(f_AutoStandbyCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_AutoStandbyCallbackObj);
            }
            f_AutoStandbyCallbackObj                = 0;
            f_AutoStandbyCallbackMeth             = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jobjAutoStandbyCallBack);
			if(clsp != NULLVAL)
			{
	            f_AutoStandbyCallbackObj            = jobjAutoStandbyCallBack;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_AutoStandbyCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "AutoStandbyEvent", "(I)V");
	            f_AutoStandbyCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_AutoStandbyCallbackObj);
	            gEnv = env;
	            ENGAPIAutoStandbyRegisterAutoStandbyHandler(NotifyJava_AutoStandbyHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetAutoStandbyHandlerCallback: Failed to set call back"));
			}
        }
    }

NATEXPORT jint NATCALL NATSYSTEM_natIsCurrentTimeInAutoStandbyPeriod(NatEnv* env, jclass thisClass)
	{
		jint        jRet 	= JNI_ERROR;
		STATUS 	    status 	= ERROR;
		BOOLEAN     in_range= FALSE;

		status = ENGAPISYSTEMIsCurrentTimeInAutoStandbyOperatingPeriod(&in_range);

		if ((status == OK) && (TRUE == in_range))
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

#endif /*FEATURE_AUTO_STANDBY*/

NATEXPORT void NATCALL NATSYSTEM_natSetMultiKeyListenerCallback(NatEnv* env, jclass thisClass, jobject jObjMultiKeyPressedHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jObjMultiKeyPressedHandler == 0))
        {
            ENGAPISystemRegisterMultiKeyHandler(NULL);
            if(f_MultiKeyPressedCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_MultiKeyPressedCallbackObj);
            }
            f_MultiKeyPressedCallbackObj                = 0;
            f_MultiKeyPressedCallbackMeth             = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjMultiKeyPressedHandler);
			if(clsp != NULLVAL)
			{
	            f_MultiKeyPressedCallbackObj            = jObjMultiKeyPressedHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_MultiKeyPressedCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyMultiKeyPressed", "(I)V");
	            f_MultiKeyPressedCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_MultiKeyPressedCallbackObj);
	            gEnv = env;
	            ENGAPISystemRegisterMultiKeyHandler(NotifyJava_MultiKeyPressedHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetMultiKeyListenerCallback: Failed to set call back"));
			}
        }
    }
NATEXPORT void NATCALL NATSYSTEM_natEnableSevenSegmentDisplay(NatEnv* env, jclass thisClass, jboolean alignment)
    {
        ENGAPILedDisplayControllerInit((BOOLEAN)alignment);
    }

NATEXPORT void NATCALL NATSYSTEM_natSetChannelNumber(NatEnv* env, jclass thisClass,jobject jObjServiceLocator)
    {
        STATUS                  status                  = ERROR;
        LOCATOR                 service_locator         = {0};

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);
        if(status == OK)
        {
            ENGAPILedDisplayControllerDisplayChannelNumber(&service_locator);
        }
    }

NATEXPORT void NATCALL NATSYSTEM_natSetChannelNumberFromPseudoChannel(NatEnv* env, jclass thisClass, jint jPseudoChannelNumber)
    {
        ENGAPILedDisplayControllerDisplayPseudoChannel((USHORT)jPseudoChannelNumber);
    }

NATEXPORT void NATCALL NATSYSTEM_natDisplayCurrentTime(NatEnv* env, jclass thisClass)
    {
        ENGAPILedDisplayControllerDisplayTime();
    }
NATEXPORT void NATCALL NATSYSTEM_natSetLedAlphaNumericString(NatEnv* env, jclass thisClass, jstring jAlphaNumeric)
    {
        UBYTE   alphanumeric[SEVEN_SEGMENT_NUM_DIGITS+1]    = {0};

        if (jAlphaNumeric != 0)
        {
            JavaStringToCUBYTEArray(env, jAlphaNumeric, alphanumeric, SEVEN_SEGMENT_NUM_DIGITS);
            ENGAPILedDisplayControllerSetAlphanumeric(alphanumeric);
        }

    }
NATEXPORT void NATCALL NATSYSTEM_natDisplayAlphaNumericString(NatEnv* env, jclass thisClass, jstring jAlphanumericString)
    {
        UBYTE alphanumericString[SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE + 1] = {0};

        if (jAlphanumericString != 0)
        {
            JavaStringToCUBYTEArray(env, jAlphanumericString, alphanumericString,SEVEN_SEGMENT_MAX_ALPHANUMERIC_SIZE);
            ENGAPILedDisplayControllerAlphaNumericString(alphanumericString);
        }
        }

NATEXPORT void NATCALL NATSYSTEM_natSetTransitionState(NatEnv* env, jclass thisClass,jshort transitionState, jint timeOutTime)
    {
        ENGAPILedDisplayControllerSetTransition((ULONG)timeOutTime,transitionState);
    }

NATEXPORT void NATCALL NATSYSTEM_natDisplayBlank(NatEnv* env, jclass thisClass)
    {
        ENGAPILedDisplayControllerDisplayBlank();
    }
/************************************************************************/
/*  Mask to make distinguishion between different DD constant in Java        */
/************************************************************************/
#define DOLBY_DIGITAL_OPERATIONAL_MODE_SUPPORT_MASK             0x0010

NATEXPORT jboolean NATCALL NATSYSTEM_natIsDolbyDigitalDecoderPresent(NatEnv* env, jclass thisClass)
    {
        BOOLEAN  isDolbyDigitalDecoderPresent = FALSE;
        jboolean retVal = JNI_FALSE;

        ENGAPIStorageGetDolbySupportInfo(&isDolbyDigitalDecoderPresent, NULL, NULL,NULL);

        if(isDolbyDigitalDecoderPresent == TRUE)
        {
            retVal = JNI_TRUE;
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetAudioDeviceSupport(NatEnv* env, jclass thisClass, jbyte audioDeviceType)
    {
        DIGITAL_AUDIO_OUTPUT_FORMAT  audio_device_support = DIGITAL_AUDIO_FORMAT_NO_SUPPORT;

    if(audioDeviceType == DIGITAL_AUDIO_DEVICE_IEC958)
    {
            ENGAPIStorageGetDolbySupportInfo(NULL, &audio_device_support, NULL,NULL);
    }
    else if(audioDeviceType == DIGITAL_AUDIO_DEVICE_HDMI)
    {
        ENGAPIStorageGetDolbySupportInfo(NULL,NULL, &audio_device_support,NULL);
    }

        return (jint)audio_device_support;
    }

/* Formats the Disk */
NATEXPORT jint NATCALL NATSYSTEM_natFormatDisk(_in_ NatEnv* env, jclass thisClass, _in_ jint jDiskPartionType)
    {
        jint        jRet        = JNI_ERROR;
        XSTATUS     status      = XSTATUS_ERROR;

        status = ENGAPIXtvControlFormatDisk((XTV_DISK_PARTITION_TYPE)jDiskPartionType);
        if(status == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetDolbyDigitalOperationalModeSupport(NatEnv* env, jclass thisClass)
    {
        OPMODE_SUPPORT opmode_support = OPMODE_SWITCHABLE_NONE;

        ENGAPIStorageGetDolbySupportInfo(NULL,NULL,NULL, &opmode_support);

        return (DOLBY_DIGITAL_OPERATIONAL_MODE_SUPPORT_MASK | (jint)opmode_support);
    }

NATEXPORT jint NATCALL NATSYSTEM_natSetFrontPanelIndicator(NatEnv* env, jclass thisClass , jbyte jFrontPanelIndicatorType,
                                        jboolean jOnOff)
    {
        jint    retval = JNI_ERROR;
        STATUS  status = ERROR;

        status = ENGAPISystemSetFrontPanelIndicator((UBYTE)jFrontPanelIndicatorType,
                                                    (BOOLEAN)jOnOff);
        if(status == OK)
        {
            retval = JNI_OK;
        }
        return retval;
    }

/*Gets the event details which was selected from interactive application*/
NATEXPORT jint NATCALL NATSYSTEM_natGetInteractiveBookingLocator(NatEnv* env, jclass thisClass,jobject jobjEventlocator)
    {
        LOCATOR event_loc = {0};
        STATUS status = ERROR;
        jint retval = JNI_ERROR;
        status = ENGAPISystemGetInteractiveBookingLocator(&event_loc);
        if(status == OK)
        {
            retval = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jobjEventlocator, &event_loc);
            /*clear the Locator*/
            ENGAPISystemClearLocator();
        }
        return  retval;
    }

/*Gets the event details which was notified to remind/autotune by Engine while interactive is running*/
NATEXPORT jint NATCALL NATSYSTEM_natGetNotifiedReminderEventLocator(NatEnv* env, jclass thisClass,jobject jobjEventlocator)
    {
        LOCATOR xtv_event_loc = {0};
        STATUS status = ERROR;
        jint retval = JNI_ERROR;

        status = ENGAPIAppStateGetReminderLocator(&xtv_event_loc);
        if(status == OK)
        {
            retval = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jobjEventlocator, &xtv_event_loc);
        }

        return  retval;
    }

NATEXPORT void NATCALL NATSYSTEM_natSetUserMonitoringCallback(NatEnv* env, jclass thisClass, jobject jObjUserMonitoringHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if((env == 0)||(jObjUserMonitoringHandler == 0))
        {
            ENGAPIUserMonitoringRegisterCallbackHandler(NULL);
		    if(f_UserMonitoringCallbackObj != 0)
       	    {
                NAT_CLEAR_PERSIST_OBJECT(env, f_UserMonitoringCallbackObj);
		    }
            f_UserMonitoringCallbackObj  					= 0;
            f_UserMonitoringCallbackMeth                    = NULLVAL;
            EPGE_DBG(("NATSYSTEM_natSetUserMonitoringCallback:handler is deregistered"));
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjUserMonitoringHandler);
			if(clsp != NULLVAL)
			{
	            f_UserMonitoringCallbackObj	= jObjUserMonitoringHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_UserMonitoringCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "userMonitoringNotification", "(B)V");
	            f_UserMonitoringCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_UserMonitoringCallbackObj);
	            gEnv = env;
	            ENGAPIUserMonitoringRegisterCallbackHandler(NotifyJava_UserMonitoringHandler);
	            EPGE_DBG(("NATSYSTEM_natSetUserMonitoringCallback:handler is registered"));
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetUserMonitoringCallback: Failed to set call back"));
			}
        }
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetUserMonitoringOperatingMode(NatEnv* env, jclass thisClass)
    {
        STATUS status = ERROR;
        jint retval   = JNI_ERROR;
        USHORT	mode  = 0;

        status = ENGAPIUserMonitoringGetOperatingMode(&mode);

        if(status == OK)
        {
            retval = (USHORT)mode;
            EPGE_DBG(("NATSYSTEM_natGetUserMonitoringOperatingMode:Succeed"));
        }
        else
        {
            EPGE_DBG(("NATSYSTEM_natGetUserMonitoringOperatingMode:Failed"));
        }
        return retval;
    }

NATEXPORT jboolean NATCALL NATSYSTEM_natSetUserMonitoringOperatingMode(NatEnv* env, jclass thisClass, jint jOperatingMode)
    {
        STATUS status = ERROR;
        jboolean retval = JNI_FALSE;

        status = ENGAPIUserMonitoringSetOperatingMode((UBYTE)jOperatingMode);

        if(status == OK)
        {
            retval =  JNI_TRUE;
            EPGE_DBG(("NATSYSTEM_natSetUserMonitoringOperatingMode:succeed"));
        }
        else
        {
            EPGE_DBG(("NATSYSTEM_natSetUserMonitoringOperatingMode:failed"));
        }
        return retval;
    }

#ifdef FEATURE_HDSUPPORT
NATEXPORT jint NATCALL NATSYSTEM_natSetHDHandlerCallback(NatEnv* env, jclass thisClass, jint jListenerType, jobject jListenerObj)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        switch(jListenerType)
        {
        case LISTENR_TYPE_HDMI:
            {
                if ((env == NULL) || (jListenerObj == 0))
                {
                    if(f_OutputResolutionEventCallbackObj == 0 && f_HDCPEventCallbackObj == 0)
                    {
                        ENGAPISystemRegisterHDMIEventHandler(NULL);
                    }
                    if (f_HDMIEventCallbackObj != 0)
                    {
                        NAT_CLEAR_PERSIST_OBJECT(env, f_HDMIEventCallbackObj);
                    }
                    f_HDMIEventCallbackObj              = 0;
                    f_HDMIEventCallbackMeth             = NULLVAL;
                }
                else
                {
                    clsp = NAT_GET_OBJCLASSREF(env, jListenerObj);
					if(clsp != NULLVAL)
					{
	                    f_HDMIEventCallbackObj          = jListenerObj;
#ifndef FEATURE_STANDARD_JNI
	                    firstMethodIndx = clsp->first_method_index;
#endif
	                    f_HDMIEventCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "HDEvent", "(III)V");
	                    f_HDMIEventCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_HDMIEventCallbackObj);
	                    gEnv = env;
	                    ENGAPISystemRegisterHDMIEventHandler(NotifyJava_HDMIEvent);
					}
					else
					{
						EPGE_DBG(("NATSYSTEM_natSetHDHandlerCallback: Failed to set HDMI call back"));
					}
                }
            }
            break;
        case LISTENR_TYPE_HDCP:
            {
                if ((env == NULL) || (jListenerObj == 0))
                {
                    if(f_HDMIEventCallbackObj == 0  && f_OutputResolutionEventCallbackObj == 0)
                    {
                        ENGAPISystemRegisterHDMIEventHandler(NULL);
                    }
                    if(f_HDCPEventCallbackObj != 0)
                    {
                        NAT_CLEAR_PERSIST_OBJECT(env, f_HDCPEventCallbackObj);
                    }
                    f_HDCPEventCallbackObj              = 0;
                    f_HDCPEventCallbackMeth             = NULLVAL;
                }
                else
                {
                    clsp = NAT_GET_OBJCLASSREF(env, jListenerObj);
					if(clsp != NULLVAL)
					{
	                    f_HDCPEventCallbackObj          = jListenerObj;
#ifndef FEATURE_STANDARD_JNI
	                    firstMethodIndx = clsp->first_method_index;
#endif
	                    f_HDCPEventCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "HDEvent", "(III)V");
	                    f_HDCPEventCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_HDCPEventCallbackObj);
	                    gEnv = env;
	                    ENGAPISystemRegisterHDMIEventHandler(NotifyJava_HDMIEvent);
					}
					else
					{
						EPGE_DBG(("NATSYSTEM_natSetHDHandlerCallback: Failed to set HDCP call back"));
					}
                }
            }
            break;
        case LISTENR_TYPE_OUTPUT_RESOLUTION:
            {
                if ((env == NULL) || (jListenerObj == 0))
                {
                    if(f_HDMIEventCallbackObj == 0 && f_HDCPEventCallbackObj == 0)
                    {
                        ENGAPISystemRegisterHDMIEventHandler(NULL);
                    }

                    if (f_OutputResolutionEventCallbackObj != 0)
                    {
                        NAT_CLEAR_PERSIST_OBJECT(env, f_OutputResolutionEventCallbackObj);
                    }

                    f_OutputResolutionEventCallbackObj     = 0;
                    f_OutputResolutionEventCallbackMeth    = NULLVAL;
                }
                else
                {
                    clsp = NAT_GET_OBJCLASSREF(env, jListenerObj);
					if(clsp != NULLVAL)
					{
	                    f_OutputResolutionEventCallbackObj        = jListenerObj;
#ifndef FEATURE_STANDARD_JNI
	                    firstMethodIndx = clsp->first_method_index;
#endif
	                    f_OutputResolutionEventCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "HDEvent", "(III)V");
	                    f_OutputResolutionEventCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_OutputResolutionEventCallbackObj);
	                    gEnv = env;
	                    ENGAPISystemRegisterHDMIEventHandler(NotifyJava_HDMIEvent);
					}
					else
					{
						EPGE_DBG(("NATSYSTEM_natSetHDHandlerCallback: Failed to set LISTENR_TYPE_OUTPUT_RESOLUTION call back"));
					}
                }
            }
            break;
        }
        return JNI_OK;
    }
#endif /* FEATURE_HDSUPPORT */

static STATUS SerializeKeyEventId(NatEnv* env, jobject jKeyEventId, ULONG *key_id)
{
    STATUS          status      = ERROR;
    NAT_INT_OBJREF   jni_key_id  = NULLVAL;


    if (jKeyEventId != 0)
    {
        jni_key_id = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jKeyEventId);
    }

    if((jni_key_id != NULLVAL) && (key_id != NULL))
    {
        NAT_SET_INT(env, jni_key_id, value, *key_id);
        status              = OK;
    }

    return status;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetITVExitKeyBuffer(NatEnv* env, jclass thisClass,
                                jint jNumKeys,
                                jobjectArray jKeyArray)
{
    USHORT      evt_idx               = 0;
    STATUS      status              = ERROR;
    jint        retValue            = JNI_ERROR;
    ULONG*      event_list          = NULL;
    USHORT      size                = 0;

    if (jKeyArray != 0)
    {
       status = ENGAPISYSTEMGetITVExitKeyBuffer(&event_list, &size);
    }
    if(status == OK)
    {
        size = ((jNumKeys < size) ? (USHORT)jNumKeys : size);
        for (evt_idx  = 0; evt_idx  < size; evt_idx++)
        {
            status = SerializeKeyEventId(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jKeyArray, evt_idx),
                                        (event_list+evt_idx));
            if(status != OK)
            {
                break;
            }

        }

        if (status == OK)
        {
            retValue = size;
        }

        ENGAPISYSTEMClearITVExitKeyBuffer();
    }

    return retValue;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetITVExitKeyBufferSize(NatEnv* env, jclass thisClass)
{
    jint    retValue    = JNI_ERROR;
    USHORT  status      = ERROR;
    USHORT  size        = 0;
    status = ENGAPISYSTEMGetITVExitKeyBufferSize(&size);
    if (status == OK)
    {
        retValue = size;
    }
    return retValue;
}

/* Get the previously watched service locator detail from JEPG */
NATEXPORT void NATCALL NATSYSTEM_natSetPrevViewedService(NatEnv* env, jclass thisClass,jobject jObjServiceLocator)
    {
        STATUS                  status                  = ERROR;
        LOCATOR                 service_locator         = {0};

        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &service_locator);
        if(status == OK)
        {
            ENGAPIAppStateSetLastEPGServiceViewed(&service_locator);
        }
    }

/*Call back method definatoin for the Device status change listener*/
NATEXPORT void NATCALL NATSYSTEM_natSetDeviceStatusListenerCallback(NatEnv* env, jclass thisClass, jobject jObjDeviceStatusHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jObjDeviceStatusHandler == 0))
        {
            ENGAPISystemRegisterDeviceStatusHandler(NULL);
            if(f_DeviceStatusCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_DeviceStatusCallbackObj);
            }
            f_DeviceStatusCallbackObj   = 0;
            f_DeviceStatusCallbackMeth  = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjDeviceStatusHandler);
			if(clsp != NULLVAL)
			{
	            f_DeviceStatusCallbackObj   = jObjDeviceStatusHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_DeviceStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyDeviceStatusChanged", "(IIII)V");
	            f_DeviceStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_DeviceStatusCallbackObj);
	            gEnv = env;
	            ENGAPISystemRegisterDeviceStatusHandler(NotifyJava_DeviceStatusHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetDeviceStatusListenerCallback: Failed to Set call back"));
			}
        }
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetDeviceStatus(NatEnv* env, jclass thisClass,
                                jint device_type,
                                jint device_id,
                                jint status_mode)
{
    jint    retValue        = JNI_ERROR;
    USHORT  status          = ERROR;
    ULONG   current_status  = 0;

    status = ENGAPISystemGetDeviceStatus ((UBYTE)device_type, (UBYTE)device_id, (UBYTE)status_mode, &current_status);
    if (status == OK)
    {
        retValue = current_status;
    }
    return retValue;
}


/* makes a beep sound */
NATEXPORT jint NATCALL NATSYSTEM_natBleep(NatEnv* env, jclass thisClass, jint jDuration)
    {
        jint                    retVal = JNI_ERROR;
        STATUS                  status = ERROR;

        status = ENGAPISystemBleep((UBYTE)jDuration);
        if(status == OK)
        {
            retVal = JNI_OK;
        }
        return retVal;
    }

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER

NATEXPORT jint NATCALL NATSYSTEM_natEnableDisplayTeletext(NatEnv* env, jclass thisClass, jboolean jTeletextMode)
{
    jint jRet = JNI_ERROR;

    if( ENGAPISYSTEMEnableDisplayTeletext((BOOLEAN)jTeletextMode) == OK )
    {
        jRet = JNI_OK;
    }

    return jRet;
}


NATEXPORT jint NATCALL NATSYSTEM_natSetTeletextTransparencyLevel(NatEnv* env, jclass thisClass, jint jTransparencyLevel)
{
    jint jRet = JNI_ERROR;

    if( ENGAPISYSTEMSetTeletextTransparencyLevel((UBYTE)jTransparencyLevel) == OK )
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natSendTeletextKey(NatEnv* env, jclass thisClass, jint jKeyToSend)
{
    jint                jRet = JNI_ERROR;

    if( ENGAPISYSTEMSendTeletextKey((ULONG)jKeyToSend) == OK )
    {
        jRet = JNI_OK;
    }

    return jRet;
}
#endif /* FEATURE_TELETEXT_MAGAZINE_DECODER */

NATEXPORT jint NATCALL NATSYSTEM_natSetDigitalMuteStatus(NatEnv* env, jclass thisClass, jboolean jMuteStatus)
{
    STATUS status = ERROR;
    jint jstatus = JNI_ERROR;

    BOOLEAN mute_status = jMuteStatus;

    status = ENGAPISYSTEMSetDigitalMuteStatus(mute_status);

    if(status == OK)
    {
        jstatus = JNI_OK;
    }

    return jstatus;
}

NATEXPORT jboolean NATCALL NATSYSTEM_natGetDigitalMuteStatus(NatEnv* env, jclass thisClass)
{
    STATUS status = ERROR;
    jboolean jMuteStatus = JNI_FALSE;

    BOOLEAN mute_status;

    status = ENGAPISYSTEMGetDigitalMuteStatus(&mute_status);

    if(status == OK && mute_status == TRUE)
    {
        jMuteStatus = JNI_TRUE;
    }
    return jMuteStatus;
}


NATEXPORT jint NATCALL NATSYSTEM_natGetDeviceTemperature(NatEnv* env, jclass thisClass,
                                jint device_type,
                                jint device_id)
{
    jint    retValue        = 0;
    USHORT  status          = ERROR;
    ULONG   current_temperature = 0;

    status = ENGAPISystemGetDeviceTemperature ((UBYTE)device_type, (UBYTE)device_id, &current_temperature);
    if (status == OK)
    {
        retValue = current_temperature;
    }
    return retValue;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetDiskFailureReason(NatEnv* env, jclass thisClass )
{
    jint           retValue        = JNI_ERROR;
    USHORT  status          = ERROR;
    USHORT  failure_reason = 0;

    status = ENGAPISystemGetInternalDiskFailureReason (&failure_reason);
    if (OK == status)
    {
        retValue = failure_reason;
    }
    return retValue;
}

/* reset the STB and update the box with primary or secondary software*/
NATEXPORT jint NATCALL NATSYSTEM_natInitiateSoftwareDownload(NatEnv* env, jclass thisClass, jint download_type)
    {
        STATUS                  status = OK;

        status = ENGAPISystemInitiateSoftwareDownload((USHORT)download_type);

        return status;
}

#ifdef FEATURE_RCU_LOW_BATTERY
NATEXPORT jint NATCALL NATSYSTEM_natSnoozeLowBatteryStatusReminder(NatEnv* env, jclass thisClass)

{
    jint                jRet = JNI_ERROR;

    if( ENGAPISystemSnoozeLowBatteryStatusReminder() == OK )
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jbyte NATCALL NATSYSTEM_natGetCurrentRCUBatteryStatus(NatEnv* env, jclass thisClass )
{
    jbyte jCurrentRCUBatteryStatus = 0;

    ENGAPISystemGetCurrentRCUBatteryStatus(&jCurrentRCUBatteryStatus);

    return jCurrentRCUBatteryStatus;
}

NATEXPORT void NATCALL NATSYSTEM_natSetRCUBatteryStatusCallBack(NatEnv* env, jclass thisClass, jobject jObjBatteryStatusHandler)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;

    if ((env == NULL) || (jObjBatteryStatusHandler == 0))
    {
        ENGAPISystemRegisterRCUBatteryStatusHandler(NULL);
        if(f_RCUBatteryStatusCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_RCUBatteryStatusCallbackObj);
        }
        f_RCUBatteryStatusCallbackMeth = NULLVAL;
        f_RCUBatteryStatusCallbackObj   = 0;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjBatteryStatusHandler);
		if(clsp != NULLVAL)
		{
	        f_RCUBatteryStatusCallbackObj         = jObjBatteryStatusHandler;
#ifndef FEATURE_STANDARD_JNI
	        firstMethodIndx = clsp->first_method_index;
#endif
	        f_RCUBatteryStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyBatteryStatusChanged", "(I)V");
	        f_RCUBatteryStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_RCUBatteryStatusCallbackObj);
	        gEnv = env;
	        ENGAPISystemRegisterRCUBatteryStatusHandler(NotifyJava_BatteryStatusHandler);
		}
		else
		{
			EPGE_DBG(("NATSYSTEM_natSetRCUBatteryStatusCallBack: Failed to set Call back"));
		}
    }
}

#endif /* FEATURE_RCU_LOW_BATTERY */

NATEXPORT jboolean NATCALL NATSYSTEM_natIsITVUrlTriggerPending(NatEnv* env, jclass thisClass)
{
    jboolean jIsUrlTriggerPending = (jboolean)FALSE;

    jIsUrlTriggerPending = ENGAPISystemIsITVUrlTriggerPending();

    return jIsUrlTriggerPending;
}

NATEXPORT jboolean NATCALL NATSYSTEM_natIsResetEMMReceived(NatEnv* env, jclass thisClass)
{
    jboolean jIsResetEMMReceived = (jboolean)FALSE;

    jIsResetEMMReceived = ENGAPISystemIsResetEMMReceived();

    return jIsResetEMMReceived;
}

/* Set the Default Hour Glass Native call from com.nds.core.epg.system.DisplayControlImpl */
NATEXPORT jint NATCALL NATSYSTEM_natSetDefaultHourGlass(NatEnv* env, jobject obj, jint jResourceID, jint jxPos, jint jyPos, jint jwaitTimeBeforeShow)
{

    jint    retValue                = JNI_ERROR;
    ULONG   ulBitmapSize            = 0;
    UBYTE   *pubHourGlassBitmap     = NULL;
    RESOURCE_PARAMS resourceParams = {0};
    IMAGE_RESOURCE_DATA imageData = {0};

#ifdef FEATURE_GIRGIT_1_0

    /* resource.type value is taken from the AppEngine Respool.h file.
       HourGlass will required ResourceIDType ID_IMAGES.*/
    resourceParams.resourceSchemaID = ID_IMAGES;
    resourceParams.resourcePoolID  = RESOURCE_POOL_ID_GIRGIT_1_0;

#elif defined FEATURE_RESOURCE_POOL
    /* To Do: A new API setDefaultHourGlass() which takes resourcepoolID and type also, need to be introduced */
     resourceParams.resourceSchemaID = RESOURCE_SCHEMA_GIRGIT_IMAGE;
     resourceParams.resourcePoolID = 0; /*This function will work with new resource pool only if resource is present in default 0th RP */
#endif


    resourceParams.resourceID = (ULONG)jResourceID;
    NATRPUTIL_natReadImageResourceData(&resourceParams , &imageData);
    ulBitmapSize       = imageData.size;
    pubHourGlassBitmap = imageData.data;

    if(pubHourGlassBitmap != NULL)
    {
        if ( ulBitmapSize > 0 )
        {
            retValue = APPMGRConfigureHourGlass(pubHourGlassBitmap, ulBitmapSize, (UBYTE)jwaitTimeBeforeShow, (USHORT)jxPos, (USHORT)jyPos, TRUE, TRUE);
        }

#ifdef FEATURE_GIRGIT_1_0
        /* Free the Resource data ONLY when its allocated from the Heap */
        if(jResourceID == FULL_RES_DATA_ID)
        {
            APIFree((void *)pubHourGlassBitmap);
        }
#endif
    }

    return retValue;
}

NATEXPORT jint NATCALL NATSYSTEM_natStoreAudioMuteStatus(NatEnv* env, jclass thisClass)
{
    jint        jRet = JNI_ERROR;

    if (ENGAPISystemStoreAudioMuteStatus() == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natRestoreAudioMuteStatus(NatEnv* env, jclass thisClass)
{
    jint        jRet = JNI_ERROR;

    if (ENGAPISystemReStoreAudioMuteStatus() == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

NATEXPORT jstring NATCALL NATSYSTEM_natGetSoftwareVersionOnAir(NatEnv* env, jclass thisClass)
{
    jstring         jstringLimit                                = 0;
    UBYTE           version_string[VERSION_ID_STRING_LENGTH]    = {0};

    if (OK == ENGAPISystemGetSoftwareVersionOnAir(version_string))
    {
        jstringLimit = JavaStringFromCByteArray (env, (UBYTE *)version_string);
    }
    return jstringLimit;
}

NATEXPORT jintArray NATCALL NATSYSTEM_natGetFrontEndTypes( NatEnv *env, jclass thisClass)
{
    jintArray jFrontEndTypeArray = 0;
    CLIENT_PROFILE client_profile = {0} ;

    if (env != NULL)
    {
        if ( OK == ENGAPISystemGetClientProfileData(&client_profile))
        {
            jFrontEndTypeArray = JavaIntArrayFromCLongArray (env, (ULONG *)client_profile.frontend_types,
                                                client_profile.num_frontend_types);
        }
    }
    return jFrontEndTypeArray;
}


/* Serialise and get the client profile data */
NATEXPORT jint NATCALL NATSYSTEM_natGetClientProfile(NatEnv * env, jclass thisClass, jobject jClientProfileObj)
{
    jint                    jRet                = JNI_ERROR;
    JNI_CLIENT_PROFILE_REF jniClientProfile   = NULLVAL;
    STATUS                  status              = ERROR;
    CLIENT_PROFILE          client_profile      = {0};
    USHORT                  user_id             = 0;

    if (jClientProfileObj)
    {
        jniClientProfile = (JNI_CLIENT_PROFILE_REF) NAT_GET_OBJREF(env, jClientProfileObj);
        if ( jniClientProfile != NULL)
        {
            /* Get the client specific values */
            status = ENGAPISystemGetClientProfileData(&client_profile) ;
            if (status == OK)
            {
                /* Populate the client profile object */
                NAT_SET_INT(env, jniClientProfile, invalidChannelNo, client_profile.invalid_channel_no);
                NAT_SET_INT(env, jniClientProfile, maxBlockedServices, client_profile.max_blocked_services);
                NAT_SET_INT(env, jniClientProfile, maxFavServices, client_profile.max_fav_services);
                NAT_SET_INT(env, jniClientProfile, maxOtherNWStoredServices, client_profile.max_other_nw_stored_service);
                NAT_SET_INT(env, jniClientProfile, maxOtherNWScannedServices, client_profile.max_other_nw_scanned_service);
                NAT_SET_INT(env, jniClientProfile, minDeviceCapacity, client_profile.min_device_capacity);
                NAT_SET_INT(env, jniClientProfile, maxNumUserTuners, client_profile.max_num_user_tuners);
                NAT_SET_INT(env, jniClientProfile, hddDegradedModeSupported, client_profile.is_hdd_degraded_mode_supported);
                NAT_SET_INT(env, jniClientProfile, maxParentalRating, client_profile.max_parental_rating);
                NAT_SET_INT(env, jniClientProfile, whiteListUpdateEnabled, client_profile.white_list_update_enabled);
                NAT_SET_INT(env, jniClientProfile, nearestDCASearchEnabled, client_profile.nearest_dca_search_enabled);
                NAT_SET_INT(env, jniClientProfile, nonCertifiedDeviceAllowedForPVR, client_profile.non_certified_device_allowed_for_pvr);
                NAT_SET_INT(env, jniClientProfile, maxNumUsers, client_profile.max_num_users);
                NAT_SET_INT(env, jniClientProfile, maxEPGSrvListInfoCount, client_profile.epg_srv_list_count);
                NAT_SET_INT(env, jniClientProfile, maxNumOfPasswordRetries, client_profile.max_num_password_retries);
                NAT_SET_INT(env, jniClientProfile, frontPanelType, client_profile.front_panel_type);
                NAT_SET_INT(env,jniClientProfile, appStoreTimeOutValue, client_profile.appstore_time_out);
                NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser0, 0);
                NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser1, 0);
                NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser2, 0);
                NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser3, 0);
                NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser4, 0);
                NAT_SET_INT(env,jniClientProfile, maxSuppressedServices, client_profile.max_suppressed_services);
                NAT_SET_INT(env,jniClientProfile, terrestrialScanPreference, client_profile.ter_network_preference);
                NAT_SET_INT(env,jniClientProfile, maxWishListSize, client_profile.max_wishlist_size);
                NAT_SET_INT(env,jniClientProfile,maxBissWordLength,client_profile.max_biss_word_length);
                NAT_SET_INT(env,jniClientProfile,maxUserEditableBissEntries,client_profile.max_user_editable_biss_entries);
#ifdef FEATURE_SKIPPED_SERVICE
                NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser0, 0);
                NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser1, 0);
                NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser2, 0);
                NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser3, 0);
                NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser4, 0);
#endif /* FEATURE_SKIPPED_SERVICE */
                NAT_SET_INT(env,jniClientProfile, restartLatency, client_profile.restart_latency);

                for(user_id = 0; user_id < EPGE_NV_MAX_NUM_USERS; user_id++)
                {
                    switch(user_id)
                    {
                        case 0:
                              NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser0, client_profile.max_profile_services[user_id]);
#ifdef FEATURE_SKIPPED_SERVICE
                              NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser0, client_profile.max_skipped_services[user_id]);
#endif /* FEATURE_SKIPPED_SERVICE */
                            break;

                        case 1:
                              NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser1, client_profile.max_profile_services[user_id]);
#ifdef FEATURE_SKIPPED_SERVICE
                              NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser1, client_profile.max_skipped_services[user_id]);
#endif /* FEATURE_SKIPPED_SERVICE */
                            break;

                        case 2:
                              NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser2,  client_profile.max_profile_services[user_id]);
#ifdef FEATURE_SKIPPED_SERVICE
                              NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser2, client_profile.max_skipped_services[user_id]);
#endif /* FEATURE_SKIPPED_SERVICE */
                            break;

                        case 3:
                              NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser3, client_profile.max_profile_services[user_id]);
#ifdef FEATURE_SKIPPED_SERVICE
                              NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser3, client_profile.max_skipped_services[user_id]);
#endif /* FEATURE_SKIPPED_SERVICE */
                            break;

                        case 4:
                              NAT_SET_INT(env,jniClientProfile, maxProfileServicesUser4, client_profile.max_profile_services[user_id]);
#ifdef FEATURE_SKIPPED_SERVICE
                              NAT_SET_INT(env,jniClientProfile, maxSkippedServicesUser4, client_profile.max_skipped_services[user_id]);
#endif /* FEATURE_SKIPPED_SERVICE */
                            break;

                        default:
                            EPGE_ERROR_DBG(("NATSYSTEM_natGetClientProfile: Unsupported user id"));
                            break;
                    }
                }
                NAT_SET_INT(env,jniClientProfile,defaultLnbMode,client_profile.lnb_mode);
                NAT_SET_INT(env,jniClientProfile, maxSATCRDevicesSupported,client_profile.max_satcr_devices_supported);
                NAT_SET_INT(env,jniClientProfile, superLNBEnabled,client_profile.super_lnb_enabled);

                jRet = JNI_OK;
             }
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetStorageDevicecapacityforPVR(NatEnv * env,
        jclass thisClass, jint jBusType, jint jDeviceCapacity, jint jFunctionality)
{
    jint jRet = 0;
    STATUS status = ERROR;
    USHORT capacity = 0;

    status = ENGAPISystemGetStorageDeviceCapacityForPVR((USHORT)jBusType, (STORAGE_DEVICE_CAPACITY)jDeviceCapacity,
		        (PVR_FUNCTIONALITY_TYPE)jFunctionality, &capacity);

    if (status == OK)
    {
        jRet = capacity;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetNetworkInformationListSize(NatEnv *env, jclass thisClass, jint jType)
{
    STATUS status = ERROR;
    CLIENT_NETWORK_INFO_LIST network ;

    if(env != NULL)
    {
        memset(&network, 0, sizeof(CLIENT_NETWORK_INFO_LIST));
       status = ENGAPISystemGetClientNetworkInfoList(&network, (NETWORK_TYPE_MASK) jType);
    }

    return (OK == status)? network.size: JNI_ERROR;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetNetworkInformationList( NatEnv* env, jclass thisClass, jint jType,jobjectArray jInfoObj)
{
    STATUS status = ERROR;
	USHORT idx = 0;
	jobject jInfObject ;
    CLIENT_NETWORK_INFO_LIST network ;

    if ((env != NULL) && (jInfoObj != 0))
    {
        memset(&network, 0, sizeof(CLIENT_NETWORK_INFO_LIST));
		if( OK == ENGAPISystemGetClientNetworkInfoList(&network, (NETWORK_TYPE_MASK)jType))
		{
			for(idx = 0; idx < network.size ; idx++)
			{
				jInfObject = NAT_GET_OBJECTARRAY_ELEMENT(env, jInfoObj, idx);

				if(jInfObject != 0)
				{
					status = SerialiseNetworkConfig(env, &network.info[idx], jInfObject);
				}
			}
		}
    }

    return  (OK == status )? JNI_OK : JNI_ERROR;;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetMaxSatCrDevices(NatEnv* env, jclass thisClass)
{
	return (jint)NUM_SATCRS_CONNECTED;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetWhiteListedDeviceListSize(NatEnv* env, jclass thisClass,jobject jDeviceFilter)
{
    UBYTE list_size = 0;
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
    STATUS  status = ERROR;
    ENG_DEVICE_FILTER device_filter = {0};
    DEVICE_INFORMATION device_info = {0};

    if ((env != NULL) && (jDeviceFilter != 0))
    {
        status = NATPLUGGABLEDEVICE_DeSerializeDeviceFilter(env, jDeviceFilter,
                                                            &device_filter);
        if (status == OK)
        {
            status = ENGAPIXtvDeviceValidationGetWhiteList(device_filter, &device_info);
             if (status == OK)
             {
                list_size = device_info.list_size;
             }
        }
    }
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
    return (jint)list_size;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetLnbConfigArray(NatEnv* env, jclass thisClass,jobjectArray jlnbArrayObj)
{
    STATUS      status       = ERROR         ;
    jint count = 0;
    jint listSize = 0;
    LNB_CONFIG_EX *lnb_config = NULL;
    jobject lnb_object = 0;
   lnb_config = ENGAPISystemGetDefaultLNBListinfo(&listSize);
   if((lnb_config != NULL) &&   (jlnbArrayObj != 0 ) && listSize >0)
    {
        for ( count = 0; count < listSize; count++ )
        {
            lnb_object = NAT_GET_OBJECTARRAY_ELEMENT(env, jlnbArrayObj, count);
            status = SerialiseLNBConfig(env, &lnb_config[count], lnb_object);
        }
    }
    return listSize;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetSupportedSATCRDevicesId(NatEnv* env, jclass thisClass,jintArray jSATCRDevicesArrayObj)
{
    jint        jRet         = JNI_ERROR     ;
    jint *satcr_device_list = NULL;
    /* DEVICE_NONE is the max element in LNB_DEVICE type, so used it for array size*/
    ULONG dev_id_list[DEVICE_NONE] = {0};
    UBYTE max_num_devices = 0;
    UBYTE count = 0;


     if (jSATCRDevicesArrayObj != 0)
     {
        max_num_devices = NAT_GET_ARRAY_LEN(env, jSATCRDevicesArrayObj);
        satcr_device_list = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jSATCRDevicesArrayObj);


        if((satcr_device_list != NULL) && (max_num_devices != 0))
        {
            ENGAPISystemGetSupportedSATCRDevices(dev_id_list);

            for(count = 0; count < max_num_devices; count++)
            {
                satcr_device_list[count] = dev_id_list[count];
                jRet = JNI_OK;
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jSATCRDevicesArrayObj, satcr_device_list);
        }
     }
return jRet;
}



NATEXPORT jint NATCALL NATSYSTEM_natGetWhiteListedDeviceList( NatEnv* env, jclass thisClass, jobject jDeviceFilter,jobjectArray jBusObj)
{
    jint jRet = JNI_ERROR;
#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
    STATUS status = ERROR;
    ENG_DEVICE_FILTER device_filter = {0};
    DEVICE_INFORMATION device_info = {0};

    if ((env != NULL) && (jBusObj != 0) && (jDeviceFilter != 0))
    {
        status = NATPLUGGABLEDEVICE_DeSerializeDeviceFilter(env, jDeviceFilter,
                                                            &device_filter);
        if (status == OK)
        {
            status = ENGAPIXtvDeviceValidationGetWhiteList(device_filter, &device_info);
        }
        if(status == OK)
        {
            switch(device_filter.bus_type)
             {
                case ENG_BUS_TYPE_USB:
                     SerialiseUSBWhiteList (env, jBusObj,&device_info);
                     break;
                case ENG_BUS_TYPE_ESATA:
                    SerialiseESATAWhiteList (env, jBusObj,&device_info);
                    break;
                default:
                    status = ERROR;
                break;
             }
        }
    }
    if(OK == status)
    {
        jRet = JNI_OK;
    }
#endif /* EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING */
    return  jRet;
}

#ifdef EPGE_PLUGGABLE_DEVICE_VALIDATION_HANDLING
static void SerialiseUSBWhiteList ( NatEnv* env, jobjectArray jBusObj,
                                   DEVICE_INFORMATION *device_info)
{
    JNI_USB_BUS_INFORMATION_OBJREF jni_usb_bus_Info  = NULLVAL;
    /*jobject *jBusObject = NULL;*/
    jint count = 0;
    jint size = 0;
    jobject bus_object = 0;

    if(jBusObj != 0)
    {
        /*jBusObject = JARRAY_OBJREF_DATA(env, jBusObj);*/
        size = NAT_GET_ARRAY_LEN(env,jBusObj);

        if(size < device_info->list_size)
        {
             device_info->list_size = size;
        }

        for ( count = 0; (count < device_info->list_size); count++ )
        {
            bus_object = NAT_GET_OBJECTARRAY_ELEMENT(env, jBusObj, count);
            if(bus_object != 0)
            {
            jni_usb_bus_Info = (JNI_USB_BUS_INFORMATION_OBJREF)NAT_GET_OBJREF(env, bus_object);
            if (jni_usb_bus_Info !=  NULLVAL)
            {
                NAT_SET_INT(env, jni_usb_bus_Info, vendorId, (jint)device_info->info_list.usb_device_info[count].vendor_id);
                NAT_SET_INT(env, jni_usb_bus_Info, productId, (jint)device_info->info_list.usb_device_info[count].product_id);
            }
            }
        }
    }
}

static void SerialiseESATAWhiteList (NatEnv* env, jobjectArray jBusObj,
                                    DEVICE_INFORMATION *device_info)
{
    JNI_ESATA_BUS_INFORMATION_OBJREF jni_esata_bus_info = NULLVAL;
    JNI_ESATA_BUS_INFORMATION jni_esata_bus_info_local = {0};
    /*jobject *jBusObject = NULL;*/
    jint count = 0;
    jint size = 0;
    jobject bus_object = 0;
    jstring jTempModelNumber = 0;
    jstring jTempDeviceName  = 0;

    /*jBusObject = JARRAY_OBJREF_DATA(env, jBusObj);*/
    if(jBusObj != 0)
    {
        size = NAT_GET_ARRAY_LEN(env,jBusObj);

        if(size < device_info->list_size)
        {
             device_info->list_size = size;
        }

        for (count = 0; (count < device_info->list_size); count++)
        {
            bus_object = NAT_GET_OBJECTARRAY_ELEMENT(env, jBusObj, count);
            if(bus_object != 0)
            {
                jni_esata_bus_info_local.modelNumber = JavaStringFromCDataArray
                    (env, (UBYTE*)device_info->info_list.esata_device_info[count].model_number,
                    ENG_MAX_LENGTH_ESATA_MODEL_NUMBER);
                jTempModelNumber = NAT_SET_PERSIST_OBJECT(env, jni_esata_bus_info_local.modelNumber);

                jni_esata_bus_info_local.deviceName= JavaStringFromCDataArray
                    (env, (UBYTE*)device_info->info_list.esata_device_info[count].device_name,
                    ENG_MAX_LENGTH_ESATA_DEVICE_NAME);
                jTempDeviceName = NAT_SET_PERSIST_OBJECT(env, jni_esata_bus_info_local.deviceName);

                jni_esata_bus_info_local.firmwareRevision= JavaStringFromCDataArray
                    (env, (UBYTE*)device_info->info_list.esata_device_info[count].firmware_revision,
                    ENG_MAX_LENGTH_ESATA_FIRMWARE_REVISION_NUMBER);

                jni_esata_bus_info = (JNI_ESATA_BUS_INFORMATION_OBJREF)NAT_GET_OBJREF(env, bus_object);
                if(jni_esata_bus_info != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_esata_bus_info, modelNumber, "Ljava/lang/String;", jni_esata_bus_info_local.modelNumber);
                    NAT_SET_OBJECT(env, jni_esata_bus_info, deviceName, "Ljava/lang/String;", jni_esata_bus_info_local.deviceName);
                    NAT_SET_OBJECT(env, jni_esata_bus_info, firmwareRevision, "Ljava/lang/String;", jni_esata_bus_info_local.firmwareRevision);
                }
                NAT_CLEAR_PERSIST_OBJECT(env, jTempModelNumber);
                NAT_CLEAR_PERSIST_OBJECT(env, jTempDeviceName);
            }
         }
     }
}
#endif

#ifdef FEATURE_CALLER_ID_SUPPORT
/* Converts a SYSTEM_CALLER_ID_DETAILS structure to a JNI_CALLER_ID_DEATAILS structure */
static STATUS
    SerialiseCallerIDDetails(_in_ NatEnv * env, _in_ SYSTEM_CALLER_ID_DETAILS* caller_id_details,
                          _in_ jobject jCallerIDDetailsInfoObject)
    {
        STATUS              status              = ERROR;
        jint message_time = 0;
        JNI_CALLER_ID_DEATAILS_REF jniCaller_Details = NULLVAL;
        jbyteArray caller_name = 0;
        jbyteArray caller_number = 0;
        jbyteArray jTempCallerName = 0;

        jniCaller_Details = (JNI_CALLER_ID_DEATAILS_REF) NAT_GET_OBJREF(env, jCallerIDDetailsInfoObject);

        if ((caller_id_details != NULL) && (jniCaller_Details != NULLVAL))
        {
            NAT_SET_INT(env, jniCaller_Details, sessionTag,  (jint)caller_id_details->session_tag);

            status = APINdsTimeToAnsiTimeType(&(caller_id_details->message_time), (ULONG*)&(message_time));
            NAT_SET_INT(env, jniCaller_Details, mesageTime, message_time);

            caller_name = JavaByteArrayFromCDataArray (env, (UBYTE*)caller_id_details->name, MAX_CALLER_ID_NAME_SIZE);
            jTempCallerName = NAT_SET_PERSIST_OBJECT(env, caller_name);

            caller_number = JavaByteArrayFromCDataArray (env, (UBYTE*)caller_id_details->number, TELEPHONE_NUMBER_SIZE);

            jniCaller_Details = (JNI_CALLER_ID_DEATAILS_REF) NAT_GET_OBJREF(env, jCallerIDDetailsInfoObject);
            if(jniCaller_Details != NULLVAL)
            {
                NAT_SET_OBJECT(env, jniCaller_Details, name, "[B", caller_name);
                NAT_SET_OBJECT(env, jniCaller_Details, number, "[B", caller_number);

                NAT_SET_INT(env, jniCaller_Details, flags, (jint)caller_id_details->flags);
            }
            NAT_CLEAR_PERSIST_OBJECT(env, jTempCallerName);
        }
        return status;
}

/* Converts a SYSTEM_CALLER_ID_DETAILS structure to a JNI_CALLER_ID_DEATAILS structure */
static STATUS
    SerialiseModemLineStatusInfo(_in_ NatEnv * env, _in_ SYSTEM_MODEM_LINE_STATUS_CHANGE* modem_line_status_info,
                          _out_ JNI_MODEM_LINE_STATUS_CHANGE_REF jni_modem_line_status_info)
    {
        STATUS              status              = ERROR;

        if ((modem_line_status_info != NULL) && (jni_modem_line_status_info != NULLVAL))
        {

        NAT_SET_INT(env, jni_modem_line_status_info, lineStatus, (jint)modem_line_status_info->line_status);
        NAT_SET_INT(env, jni_modem_line_status_info, sessionTag, (jint)modem_line_status_info->session_tag);

        status = OK;
        }
        return status;
}
#endif /* FEATURE_CALLER_ID_SUPPORT */


#ifdef FEATURE_VM_NATIVE_PROFILING

NATEXPORT void NATCALL NATSYSTEM_natEnableNativeMethodProfiling(NatEnv* env, jclass thisClass , jboolean jEnable)
{
    /* Set enable profile data to VM (Defined in mchai.c) */
    EnableNativeCallProfiling(jEnable);
    return;
}

#endif /* FEATURE_VM_NATIVE_PROFILING */


NATEXPORT jint NATCALL NATSYSTEM_natGetThirdPartySWInfo(NatEnv* env, jclass thisClass, jint jtps_id, jobject jtps_info)
{
       STATUS              status              = ERROR;
	jint   			    jRet   	   = JNI_ERROR;
	THIRD_PARTY_SW_INFO  tp_sw_info  = {0};

	if(jtps_info)
	{
		status = ENGAPISystemGetThirdPartySWInfo((ULONG)jtps_id, &tp_sw_info);
	}

	if(status == OK)
	{
		status = SerialiseThirdPartySWInfo(env, &tp_sw_info, jtps_info);
	}

	if(status == OK)
	{
		jRet = JNI_OK;
	}
	return jRet;
}

static STATUS
    SerialiseThirdPartySWInfo(NatEnv* env, THIRD_PARTY_SW_INFO* tp_sw_info, jobject jtps_info)
    {
        STATUS                 status                 = ERROR ;
        JNI_TP_SW_INFO_REF jni_tp_sw_info         = NULLVAL;

        jni_tp_sw_info = (JNI_TP_SW_INFO_REF) NAT_GET_OBJREF(env, jtps_info);

        if(jni_tp_sw_info != NULLVAL)
        {
            NAT_SET_INT(env, jni_tp_sw_info, softwareVersion, (jint)tp_sw_info->software_version);
            NAT_SET_INT(env, jni_tp_sw_info, softwareReleaseDate, (jint)tp_sw_info->software_release_date);
            status = OK;
        }
        return status;
    }

NATEXPORT jint NATCALL NATSYSTEM_natInitiateThirdPartySWDownload(NatEnv* env, jclass thisClass, jint jtps_id, jint jdevice_id)
{
       STATUS              status              = ERROR;
	jint   			jRet   	   = JNI_ERROR;

	status = ENGAPISystemInitiateThirdPartySWDownload((ULONG)jtps_id, (ULONG)jdevice_id);

	if(status == OK)
	{
		jRet = JNI_OK;
	}
	return jRet;
}

NATEXPORT jboolean NATCALL NATSYSTEM_natIsThirdPartySWDownloadRequired(NatEnv* env, jclass thisClass, jint jtps_id, jint jcurrent_version)
{
	return ENGAPISystemIsThirdPartySWDownloadRequired((ULONG)jtps_id, (ULONG)jcurrent_version);
}

NATEXPORT jboolean NATCALL NATSYSTEM_natGetStandbyDisplay(NatEnv* env, jclass thisClass)
{
    return ENGAPIFrontPanel_IsDisplayEnabled();
}

NATEXPORT jint NATCALL NATSYSTEM_natSetStandbyDisplay(NatEnv* env, jclass thisClass, jboolean enable)
{
    jint jStatus = JNI_ERROR;
    if (OK == ENGAPIFrontPanel_EnableDisplay((BOOLEAN)enable))
    {
        jStatus = JNI_OK;
    }
    return jStatus;
}
NATEXPORT void NATCALL NATSYSTEM_natSetFrontPanelAlignmentType (NatEnv* env, jclass thisClass, jint jfrontPanelType,jint jalignment)
{
	STATUS	status	= ERROR;

	status = ENGAPIFrontPanel_SetAlignment((USHORT) jfrontPanelType,(UBYTE)jalignment);
}

NATEXPORT jint NATCALL NATSYSTEM_natFrontPanelDisplayAlphaNumericString(NatEnv* env, jclass thisClass,jint jfrontPanelType,jstring jdisplayString)
{
	STATUS			status	= ERROR;
	jint   			jRet	= JNI_ERROR;

    USHORT		len     =	0;
    jchar		*chars  =	NULL;



		if(jdisplayString != 0)
		{
			chars  =	NAT_GET_STRING_CHARS(env, jdisplayString);
			if(chars != NULL)
			{
				len     =	(USHORT)NAT_GET_STRING_LEN(env, jdisplayString);
				status = ENGAPIFrontPanel_DisplayAlphaNumericString((USHORT) jfrontPanelType,(USHORT*)chars, len);

				if(status == OK)
				{
					jRet = JNI_OK;
				}
				NAT_RELEASE_STRING_CHARS(env, jdisplayString, chars);
			}
		}

	return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetFrontPanelDisplayIndicator (NatEnv* env, jclass thisClass, jint jfrontPanelType,jbyte jfrontPanelIndicatorType, jboolean jonOff )
{
	STATUS			status	= ERROR;
	jint   			jRet	= JNI_ERROR;

	status = ENGAPIFrontPanel_SetFrontPanelIndicator((USHORT)jfrontPanelType,
							(UBYTE)jfrontPanelIndicatorType,(BOOLEAN) jonOff);
	if(status == OK)
	{
		jRet = JNI_OK;
	}
	return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetFrontPanelTransitionState(NatEnv* env, jclass thisClass, jint jfrontPanelType,jint jtransitionState,
			jint jtimeOutTime)
{
	STATUS			status	= ERROR;
	jint   			jRet	= JNI_ERROR;

	status = ENGAPIFrontPanel_SetFrontPanelTransitionState((USHORT)jfrontPanelType,
									(LONG)jtimeOutTime,(USHORT)jtransitionState);
	if(status == OK)
	{
		jRet = JNI_OK;
	}
	return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetFrontPanelAlphanumericTimeoutString(NatEnv* env, jclass thisClass, jint jfrontPanelType,jstring jalphanumericString)
{
	STATUS			status	= ERROR;
	jint   			jRet	= JNI_ERROR;

    USHORT		len     =	0;
    jchar		*chars  =	NULL;

	if(jalphanumericString != 0)
	{
		chars  =	NAT_GET_STRING_CHARS(env, jalphanumericString);
		if(chars != NULL)
		{
			len     =	(USHORT)NAT_GET_STRING_LEN(env, jalphanumericString);
			status = ENGAPIFrontPanel_SetAlhaNumericTimeoutString((USHORT) jfrontPanelType,(USHORT*)chars,len);

			if(status == OK)
			{
				jRet = JNI_OK;
			}
			NAT_RELEASE_STRING_CHARS(env, jalphanumericString, chars);
		}
	}
	return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natFrontPanelDisplayCurrentTime(NatEnv* env, jclass thisClass, jint jfrontPanelType, jint jtimeFormat)
{
	STATUS			status	= ERROR;
	jint   			jRet	= JNI_ERROR;

	status = ENGAPIFrontPanel_DisplayCurrentTime((USHORT) jfrontPanelType,(TIME_FORMAT)jtimeFormat);

	if(status == OK)
	{
		jRet = JNI_OK;
	}
	return jRet;
}

NATEXPORT void NATCALL NATSYSTEM_natFrontPanelDisplayBlank(NatEnv* env, jclass thisClass, jint jfrontPanelType)
{
	STATUS	status	= ERROR;

	status = ENGAPIFrontPanel_DisplayBlank( (USHORT) jfrontPanelType);
}

NATEXPORT jint NATCALL NATSYSTEM_natFrontPanelDisplayItems (NatEnv* env, jclass thisClass,
                        jint jfrontPanelType,  jobjectArray jObjItemList, jint size)
{
    JNI_FP_DISPLAY_ITEM_INFO_REF jItemInfoPtr   = NULLVAL;
    DISPLAY_ITEM_INFO       itemInfo[NAT_MAX_DISPLAY_ITEMS] = {{0,{{0}}},};
    USHORT                              str_len                 = 0;
    /*jobject                     *jObjItem       = NULL;*/
    jint                        count           =0;
    jchar                   *chars          = NULL;
    STATUS                  status          = ERROR;
    jobject obj_item = 0;
    jint item_type = 0;
    jobject display_info = 0;

    if ((jObjItemList != 0) && (size !=0))
    {
        if (size > NAT_MAX_DISPLAY_ITEMS)
        {
            size = NAT_MAX_DISPLAY_ITEMS;
        }

        /*jObjItem = JARRAY_OBJREF_DATA(env, jObjItemList);*/
        for(count=0; count<size; count++)
        {
            obj_item = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjItemList, count);

            if (obj_item != 0)
            {
                jItemInfoPtr = (JNI_FP_DISPLAY_ITEM_INFO_REF)NAT_GET_OBJREF(env, obj_item);
                /* If item type is text then fill the text info details */
                item_type = NAT_GET_INT(env, jItemInfoPtr, itemType);
                display_info = NAT_GET_OBJECT(env, jItemInfoPtr, displayInfo, "Ljava/lang/Object;");

                if(FP_DISPLAY_ITEM_TYPE_TEXT == item_type)
                {
                    itemInfo[count].type = FP_DISPLAY_ITEM_TYPE_TEXT;
                    chars  =    NAT_GET_STRING_CHARS(env, (jstring)display_info);
                    if(chars != NULL)
                    {
                        str_len = NAT_GET_STRING_LEN(env, (jstring)display_info);
                        itemInfo[count].info.text_info.text = (USHORT*)chars;
                        itemInfo[count].info.text_info.length = str_len;
                        itemInfo[count].alignment = NAT_GET_INT(env, jItemInfoPtr, itemAlignment);
                        NAT_RELEASE_STRING_CHARS(env, (jstring)display_info, chars);
                    }
                }
                /* If item type is time then fill the time info details */
                else if(FP_DISPLAY_ITEM_TYPE_TIME == item_type)
                {
                    itemInfo[count].type = FP_DISPLAY_ITEM_TYPE_TIME;
                    itemInfo[count].info.time_format = (jint)display_info;
                    itemInfo[count].alignment = NAT_GET_INT(env, jItemInfoPtr, itemAlignment);
                }
            }
        }
        /* Call native API to display the items */
        status = ENGAPIFrontPanel_DisplayItems ((USHORT) jfrontPanelType, itemInfo, size);
    }
    return status;
}

#ifdef FEATURE_VFD_FRONTPANEL
static void
    NotifyJava_VFDFrontPanelTransitionState(UBYTE from_state, UBYTE to_state)
{

    if ( VFDTransitionStateListenerCallbackMeth != NULLVAL )
    {
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                      VFDTransitionStateListenerCallbackMeth,
                                      VFDTransitionStateListenerCallbackObj,
                                      0,
                                      2,
                                      (jbyte)from_state,
                                      (jbyte)to_state);
    }
}
#endif

static void
    NotifyJava_LEDFrontPanelTransitionState(UBYTE from_state, UBYTE to_state)
{

    if ( LEDTransitionStateListenerCallbackMeth != NULLVAL )
	{
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                       LEDTransitionStateListenerCallbackMeth,
                                       LEDTransitionStateListenerCallbackObj,
                                       0,
                                       2,
                                       (jbyte)from_state,
                                       (jbyte)to_state);
	}
}

NATEXPORT void NATCALL NATSYSTEM_natSetFrontPanelTransitionStateListenerCallback(NatEnv* env, jclass thisClass,jint frontPanelType,jobject jObjCallbackObject)
{
    i16 firstMethodIndx = 0;
#ifdef FEATURE_VFD_FRONTPANEL
	if(frontPanelType == VFD_FRONT_PANEL)
	{
		if (jObjCallbackObject == 0)
		{
			if(VFDTransitionStateListenerCallbackObj != 0)
			{
                NAT_CLEAR_PERSIST_OBJECT(env, VFDTransitionStateListenerCallbackObj);
			}
            VFDTransitionStateListenerCallbackMeth = NULLVAL;
			VFDTransitionStateListenerCallbackObj  = 0;
			ENGAPIVfdDisplayTransitionStateListenerHandler(NULL);
		}
		else
		{
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
			if(clsp != NULLVAL)
			{
				VFDTransitionStateListenerCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            VFDTransitionStateListenerCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyTransitionStateChangeNotification", "(BB)V"); // TODO: to confirm the callback function name
	            VFDTransitionStateListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, VFDTransitionStateListenerCallbackObj);
	            gEnv= env;
				ENGAPIVfdDisplayTransitionStateListenerHandler(NotifyJava_VFDFrontPanelTransitionState);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetFrontPanelTransitionStateListenerCallback: Failed to set VFD_FRONT_PANEL Call back"));
			}
		}
	}
	else
#endif /* FEATURE_VFD_FRONTPANEL */
        if(frontPanelType == LED_FRONT_PANEL)
	{
		if (jObjCallbackObject == 0)
		{
			if(LEDTransitionStateListenerCallbackObj != 0)
			{
                NAT_CLEAR_PERSIST_OBJECT(env, LEDTransitionStateListenerCallbackObj);
			}
            LEDTransitionStateListenerCallbackMeth = NULLVAL;
			LEDTransitionStateListenerCallbackObj  = 0;
			ENGAPILedDisplayTransitionStateListenerHandler(NULL);
		}
		else
		{
            NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
			if(clsp != NULLVAL)
			{
				LEDTransitionStateListenerCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            LEDTransitionStateListenerCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyTransitionStateChangeNotification", "(BB)V"); // TODO: to confirm the callback function name
	            LEDTransitionStateListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, LEDTransitionStateListenerCallbackObj);
	            gEnv= env;
				ENGAPILedDisplayTransitionStateListenerHandler(NotifyJava_LEDFrontPanelTransitionState);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetFrontPanelTransitionStateListenerCallback: Failed to set LED_FRONT_PANEL Callback"));
			}
		}
	}
}

NATEXPORT jboolean NATCALL NATSYSTEM_natVerifySecondaryPassword(NatEnv* env,
                jclass thisClass,jint jSecondaryPinId,jbyteArray jPassword)
{
    jboolean ret = NAT_FALSE;
    BOOLEAN status = FALSE;
    UBYTE password_len = 0;
    UBYTE *password_data = NULL;

    if((env != NULL) && (jPassword != 0))
    {
        password_len  = (UBYTE)NAT_GET_ARRAY_LEN(env, jPassword);
        password_data = (UBYTE *)NAT_GET_BYTEARRAY_ELEMENTS(env, jPassword);

        if(password_data != NULL)
        {
        status = ENGAPISystemVerifySecondaryPassword(
            (PIN_CONTROL_ITEM_ID)jSecondaryPinId,password_data, password_len);

        if(status == TRUE)
                ret = NAT_TRUE;
            NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPassword, password_data);
    }
        else
        {
            ret = NAT_FALSE;
        }
    }

    return ret;
}

NATEXPORT jboolean NATCALL NATSYSTEM_natIsDefaultSecondaryPassword(NatEnv* env,
                jclass thisClass,jint jSecondaryPinId)
{
    jboolean ret = NAT_FALSE;
    BOOLEAN status = FALSE;

    status = ENGAPISystemIsDefaultSecondaryPassword(
                    (PIN_CONTROL_ITEM_ID)jSecondaryPinId);
    if(status == TRUE)
        ret = NAT_TRUE;

    return ret;
}

#ifdef FEATURE_TELETEXT_MAGAZINE_DECODER
static STATUS NotifyJava_TeletextStatusListenerHandler(USHORT teletext_status)
{

    /* make sure there are listeners */
    if (f_teletextStatusListenerCallbackMeth != NULLVAL)
    {
        /* Call the callback method of the object registered earlier */
        CALL_VOID_METHOD_NPARAMS(gEnv,
                                      f_teletextStatusListenerCallbackMeth,
                                      f_teletextStatusListenerCallbackObj,
                                      0,    /* refs mask */
                                      1,
                                      teletext_status);
    }
    return OK;
}

NATEXPORT void NATCALL NATSYSTEM_natSetTeletextStatusListenerCallback(NatEnv* env,
    jclass thisClass, jobject jObjCallbackObject)
{
    i16 firstMethodIndx = 0;
    if (jObjCallbackObject == 0)
    {
        if(f_teletextStatusListenerCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_teletextStatusListenerCallbackObj);
        }
        f_teletextStatusListenerCallbackMeth = NULLVAL;
        f_teletextStatusListenerCallbackObj  = 0;
        ENGAPISystemRegisterTeletextNotificationHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jObjCallbackObject);
		if(clsp != NULLVAL)
		{
	        f_teletextStatusListenerCallbackObj = jObjCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	        firstMethodIndx = clsp->first_method_index;
#endif
	        f_teletextStatusListenerCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyTeletextStatus", "(I)V");
	        f_teletextStatusListenerCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_teletextStatusListenerCallbackObj);
	        gEnv = env;
	        ENGAPISystemRegisterTeletextNotificationHandler(NotifyJava_TeletextStatusListenerHandler);
		}
		else
		{
			EPGE_DBG(("NATSYSTEM_natSetTeletextStatusListenerCallback: Failed to set the call back"));
		}
    }
}
#endif

NATEXPORT void NATCALL NATSYSTEM_natSetAppLaunchConfirmationCallback(NatEnv* env,
                jclass thisClass, jobject jCallbackObject)
    {
        NAT_CLASSREF clsp       = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jCallbackObject == 0))
        {
            ENGAPISystemRegisterLaunchConfirmationHandler(NULL);
            f_LaunchConfirmationCallbackMeth    = NULL;
            f_LaunchConfirmationCallbackObj     = 0;
            f_LaunchConfirmationEnvironmentGP   = NULL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jCallbackObject);
			if(clsp != NULLVAL)
			{
	            f_LaunchConfirmationCallbackObj     = jCallbackObject;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_LaunchConfirmationCallbackMeth    = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyAppURL", "(Ljava/lang/String;)V");
	            f_LaunchConfirmationEnvironmentGP   = env;
	            ENGAPISystemRegisterLaunchConfirmationHandler(NotifyJava_LaunchConfirmation);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetAppLaunchConfirmationCallback: Failed to set the call back"));
			}
        }
    }


NATEXPORT jstring NATCALL NATSYSTEM_natGetCachedTriggerUrl(NatEnv* env, jclass thisClass)
{
	jstring jCachedURL = 0;
    UBYTE *itv_url = NULL;
    USHORT url_length = 0;

	url_length = ENGAPIgetCachedTriggerUrlLength();
	if (url_length != 0)
	{
	    itv_url = (UBYTE*)PDalloc(url_length+1);
	    if (itv_url != NULL)
	    {
	        memset(itv_url, 0, url_length+1);
	        ENGAPIgetCachedTriggerUrl(itv_url);
			jCachedURL = allocateJavaStringFromDVBString(env,itv_url);
	        PDfree((void*)itv_url);
	    }
	    else
	    {
	        EPGE_ERROR_DBG(("NATSYSTEM_natGetCachedTriggerUrl. Failed to allocate memory for %d bytes", url_length));
	    }
	}
	return jCachedURL;
}


NATEXPORT void NATCALL NATSYSTEM_natStopAppLaunch(NatEnv* env, jclass thisClass)
    {
        ENGAPISystemSetAppLaunchConfirmationStatus(FALSE);
    }

static STATUS NotifyJava_PmmNotification(void)
{

    if (f_PmmNotificationCallbackMethod != NULLVAL)
    {
        CALL_VOID_METHOD_0PARAM(gEnv,
                                      f_PmmNotificationCallbackMethod,
                                      f_PmmNotificationCallbackObj
                                      );
    }

    return OK;
}

NATEXPORT void NATCALL NATSYSTEM_natSetPmmListenerCallback(NatEnv* env, jclass thisClass, jclass listener)
{
    i16 firstMethodIndx = 0;
    if (listener == 0)
    {
        if (f_PmmNotificationCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_PmmNotificationCallbackObj);
        }
        f_PmmNotificationCallbackObj = 0;
        f_PmmNotificationCallbackMethod = NULLVAL;
        ENGAPIPMMRegisterPmmNotificationHandler(NULL);
    }
    else
    {
        NAT_CLASSREF clsp = NULLVAL;
        clsp = NAT_GET_OBJCLASSREF(env, listener);
		if(clsp != NULLVAL)
		{
	        f_PmmNotificationCallbackObj = listener;
#ifndef FEATURE_STANDARD_JNI
	        firstMethodIndx = clsp->first_method_index;
#endif
	        f_PmmNotificationCallbackMethod = NAT_GET_METHOD(env, clsp, firstMethodIndx, "pmmNotification", "()V");
	        f_PmmNotificationCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_PmmNotificationCallbackObj);
	        gEnv = env;
	        ENGAPIPMMRegisterPmmNotificationHandler(NotifyJava_PmmNotification);
		}
		else
		{
			EPGE_DBG(("NATSYSTEM_natSetPmmListenerCallback: Failed to set the call back"));
		}
    }
}

NATEXPORT jint NATCALL NATSYSTEM_natSetPmmListenerReturnValue(NatEnv* env, jclass thisClass, jbyte jState)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;

    status = ENGAPIPMMSetState(jState);
    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
NATEXPORT void NATCALL NATSYSTEM_natSetSystemStateChangeListenerCallback(NatEnv* env, jclass thisClass, jobject jObjStateChangeHandler)
    {
        NAT_CLASSREF clsp = NULLVAL;
        i16 firstMethodIndx = 0;

        if ((env == NULL) || (jObjStateChangeHandler == 0))
        {
            ENGAPISystemRegisterStateChangeHandler(NULL);
            if(f_StateChangeCallbackObj != 0)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, f_StateChangeCallbackObj);
            }
			f_StateChangeCallbackObj    	= 0;
    	    f_StateChangeCallbackMeth   = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jObjStateChangeHandler);
			if(clsp != NULLVAL)
			{
	            f_StateChangeCallbackObj            = jObjStateChangeHandler;
#ifndef FEATURE_STANDARD_JNI
	            firstMethodIndx = clsp->first_method_index;
#endif
	            f_StateChangeCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyStateChange", "(I)V");
	            f_StateChangeCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_StateChangeCallbackObj);
	            gEnv= env;
	            ENGAPISystemRegisterStateChangeHandler(NotifyJava_System_StateChangedHandler);
			}
			else
			{
				EPGE_DBG(("NATSYSTEM_natSetSystemStateChangeListenerCallback : Failed to set the call back"));
			}
        }
    }

NATEXPORT jint NATCALL NATSYSTEM_natGetSystemState(NatEnv* env, jclass thisClass)
{
	LONG			state			= 0;

	ENGAPISystemGetState(&state);

	return (jint) state;
}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

NATEXPORT jint NATCALL NATSYSTEM_natGetFrontEndConfiguration( NatEnv *env, jclass thisClass, jobject jFrontEndConfigObject )
{
    FRONTEND_CONFIGURATION front_end_config = {{0}};
    STATUS status = ERROR;

    if( ( env != NULL ) && ( jFrontEndConfigObject != 0 ) )
    {   /*DeSerialise the object to get the front end type*/
        if (OK == DeSerialiseFrontEndConfiguration(env, jFrontEndConfigObject, &front_end_config))
        {
            if( OK == ENGAPISystemGetFrontEndConfiguration( &front_end_config ) )
            {
                status = SerialiseFrontEndConfiguration( env, jFrontEndConfigObject, &front_end_config ) ;
            }
        }
    }
    return  (status == OK ) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetFrontEndConfiguration( NatEnv *env, jclass thisClass, jobject jFrontEndConfigObject )
{
    jint jRet = JNI_ERROR ;
    FRONTEND_CONFIGURATION front_end_config = {{0}} ;
    FRONTEND_CONFIG_STATUS config_status = FRONTEND_CONFIG_STATUS_NONE;

    if (( env != NULL ) && ( jFrontEndConfigObject != 0 ))
    {
        if (OK == DeSerialiseFrontEndConfiguration( env, jFrontEndConfigObject, &front_end_config ))
        {
            if (OK == ENGAPISystemSetFrontEndConfiguration( &front_end_config, &config_status))
            {
                jRet = JNI_OK ;
            }/* If  config_status is FRONTEND_CONFIG_STATUS_NONE that mean there is NVRAM read errors else it's validation errors*/
            else if ( config_status  != FRONTEND_CONFIG_STATUS_NONE )
            {
                jRet =(jint) config_status;
            }
        }
    }
    return jRet ;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetTransientDisplayFormat(NatEnv* env, jclass thisClass, jint jDisplayFormat)
{
    STATUS  status      = ERROR;
    jint    retValue    = JNI_ERROR;

    status = ENGAPISYSTEMSetTransientDisplayFormat((UBYTE)jDisplayFormat);
    if (OK == status)
    {
        retValue = JNI_OK;
    }
    return retValue;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetTransientDisplayFormat(NatEnv* env, jclass thisClass)
{
    jint    retValue    = JNI_ERROR;
    STATUS  status      = ERROR;
    UBYTE   transient_display_format = 0;

    status = ENGAPISYSTEMGetTransientDisplayFormat(&transient_display_format);
    if (OK == status)
    {
        retValue = (jint)transient_display_format;
    }
    return retValue;
}

NATEXPORT void NATCALL NATSYSTEM_natRequestSystemStatus(NatEnv* env, jclass thisClass, jint jSystemStatusMask)
{
    if(env != NULL)
    {
        ENGAPISystemRequestSystemStatus((ULONG)jSystemStatusMask);
    }
}
#ifdef FEATURE_PLUGGABLE_DEVICE

NATEXPORT jint  NATCALL NATSYSTEM_natGetDeviceType(_in_ NatEnv* env, _in_ jclass thisClass)
	{
		STATUS		status       	= ERROR;
        jint		jDeviceType		= JNI_ERROR;

		if(env != NULL)
		{
			status = ENGAPIPluggableDeviceGetITVExitDeviceType((ENG_DEVICE_TYPE*)&jDeviceType);
		}

		return  ((status == OK) ? jDeviceType : JNI_ERROR);
	}

NATEXPORT jint  NATCALL NATSYSTEM_natGetStorageDevice(_in_ NatEnv* env, _in_ jclass thisClass, _in_out_ jobject jStorageDeviceObj)
	{
		STATUS					status		= ERROR;
		ENG_PLUGGABLE_DEVICE	plug_device = {0};

		if(env != NULL)
		{
			status = ENGAPIPluggableDeviceGetITVExitDeviceInfo(&plug_device);

			if(status == OK)
			{
				status = NATPLUGGABLEDEVICE_SerializeStorageDevice(env,&plug_device,jStorageDeviceObj);
			}
		}

		return ((status == OK) ? JNI_OK : JNI_ERROR);
	}

NATEXPORT jint  NATCALL NATSYSTEM_natGetWifiDevice(_in_ NatEnv* env, _in_ jclass thisClass, _in_out_ jobject jObjWifiDevice)
{
    STATUS status = ERROR;
    ENG_PLUGGABLE_DEVICE plug_device = {0};

    if(env != NULL)
    {
        status = ENGAPIPluggableDeviceGetITVExitDeviceInfo(&plug_device);

        if(status == OK)
        {
            status = NATPLUGGABLEDEVICE_SerializeWifiDeviceCapabilities(env,&plug_device,jObjWifiDevice);
        }
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint  NATCALL NATSYSTEM_natGetDevice(_in_ NatEnv* env, _in_ jclass thisClass, _in_out_ jobject jDeviceObj)
	{
		STATUS					status		= ERROR;
		ENG_PLUGGABLE_DEVICE	plug_device = {0};

		if(env != NULL)
		{
			status = ENGAPIPluggableDeviceGetITVExitDeviceInfo(&plug_device);

			if(status == OK)
			{
				status = NATPLUGGABLEDEVICE_SerializeDevice(env,&plug_device,jDeviceObj);
			}
		}

		return ((status == OK) ? JNI_OK : JNI_ERROR);
	}

#endif /* FEATURE_PLUGGABLE_DEVICE */

#ifdef FEATURE_PROMO_EX_SUPPORT

static void NotifyJava_PromoUpdateHandler(_in_ PROMO_UPDATE_EVENT_MASK state, USHORT poster_index,
    USHORT list_type)
{
    if (f_PromoUpdateCallbackMeth != NULL)
    {
		CALL_VOID_METHOD_NPARAMS(gEnv,
									f_PromoUpdateCallbackMeth,
									f_PromoUpdateCallbackObj,
									0,
									3,
									(jint)state,
                                    (jint)(poster_index - 1), /*For EPG index starts from 0 */
                                    (jbyte)list_type);
    }
}

NATEXPORT void NATCALL NATSYSTEM_natSetPromoUpdateListenerCallback(_in_ NatEnv* env, _in_ jclass thisClass, _in_ jobject jPromoUpdateListener)
{
    NAT_CLASSREF clsp = NULLVAL;
    i16 firstMethodIndx = 0;

    if (jPromoUpdateListener == 0)
    {
        ENGAPIPromoInfoRegisterCallbackHandler(NULL);
        if (f_PromoUpdateCallbackObj  != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_PromoUpdateCallbackObj);
        }
        f_PromoUpdateCallbackObj = 0;
        f_PromoUpdateCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jPromoUpdateListener);
		if(clsp != NULLVAL)
		{
	        f_PromoUpdateCallbackObj             = jPromoUpdateListener;
#ifndef FEATURE_STANDARD_JNI
	        firstMethodIndx = clsp->first_method_index;
#endif
	        f_PromoUpdateCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyChange", "(IIB)V"); // TODO: confirm cb function
	        f_PromoUpdateCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_PromoUpdateCallbackObj);
	        gEnv = env;
	        ENGAPIPromoInfoRegisterCallbackHandler(NotifyJava_PromoUpdateHandler);
		}
		else
		{
			EPGE_DBG(("NATSYSTEM_natSetPromoUpdateListenerCallback: Failed to set the call back"));
		}
    }
}

NATEXPORT jstring NATCALL NATSYSTEM_natGetIPortalURL(_in_ NatEnv* env, _in_ jclass thisClass)
{
    jstring jRet = 0;
    STATUS status = ERROR;
    UBYTE *url = NULL;

    url = (UBYTE *)APIMalloc(EPGE_MAX_PROMO_URL_LEN_STORED+1);

    if (url != NULL)
    {
        memset(url, 0, EPGE_MAX_PROMO_URL_LEN_STORED+1);
        status = ENGAPIPromoInfoGetIPortalURL(url, EPGE_MAX_PROMO_URL_LEN_STORED);
        if (status == OK)
        {
            jRet = JavaStringFromCByteArray(env, url);
        }
        APIFree(url);
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetEPGPromoListSize(_in_ NatEnv* env, _in_ jclass thisClass,
        jbyte jListType)
{
    STATUS status = ERROR;
    ULONG list_size = 0;
    jint retValue = 0;

    status = ENGAPIPromoInfoGetEPGPromoListSize(jListType, &list_size);
    if (status == OK)
    {
          retValue = (jint)list_size;
    }
    return retValue;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetEPGPromoAtIndex(_in_ NatEnv* env, _in_ jclass thisClass,
    _in_ jint jPromoIndex, _in_ jbyte jListType, jobject jEPGPromo)
{
    STATUS      status    = ERROR;
    EPG_PROMO_INFO    epg_promo  = {{0,},};

    if (jEPGPromo)
    {
       status = ENGAPIGetEPGPromoInfo(jPromoIndex, jListType, &epg_promo);
    }

    if (status == OK)
    {
        status = SerialiseEPGPromoInfo(env, &epg_promo, jEPGPromo);
    }

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

static STATUS SerialiseEPGPromoInfo(NatEnv* env, EPG_PROMO_INFO *epg_promo , jobject jEPGPromo)
{
    STATUS status = ERROR;
    JNI_EPGPROMO_INFO_REF jni_epgpromo_info = NULLVAL;
    jstring  jEpgPromoPortalURL = 0;
    jstring  jEpgPromoPosterPath = 0;

    jni_epgpromo_info = (JNI_EPGPROMO_INFO_REF)NAT_GET_OBJREF(env, jEPGPromo);
    if(jni_epgpromo_info != NULLVAL)
    {
        jEpgPromoPortalURL = JavaStringFromCByteArray(env,epg_promo->portal_url);
        jni_epgpromo_info = (JNI_EPGPROMO_INFO_REF)NAT_GET_OBJREF(env, jEPGPromo);
        if(jni_epgpromo_info != NULLVAL)
        {
        NAT_SET_OBJECT(env,jni_epgpromo_info,epgPromoPortalURL,"Ljava/lang/String;", jEpgPromoPortalURL);
        }
        jEpgPromoPosterPath = JavaStringFromCByteArray(env,epg_promo->poster_path);
        jni_epgpromo_info = (JNI_EPGPROMO_INFO_REF)NAT_GET_OBJREF(env, jEPGPromo);
        if(jni_epgpromo_info != NULLVAL)
        {
        NAT_SET_OBJECT(env,jni_epgpromo_info,epgPromoPosterPath,"Ljava/lang/String;", jEpgPromoPosterPath);
        }
        NAT_SET_INT(env,jni_epgpromo_info,epgPromoIndex,(jint)epg_promo->index);
        NAT_SET_INT(env,jni_epgpromo_info,epgPromoPosterError,(jint)epg_promo->poster_error);
        NAT_SET_BYTE(env,jni_epgpromo_info,epgPromoType,(jbyte)epg_promo->type);
        status = OK;
    }

    return status;
}

NATEXPORT jstring NATCALL NATSYSTEM_natGetServicePromoURL(_in_ NatEnv* env, _in_ jclass thisClass,
    jobject jObjServiceLocator)
{
    jstring jRet = 0;
    STATUS status = ERROR;
    UBYTE *url = NULL;
    LOCATOR serv_loc = {0};

    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjServiceLocator, &serv_loc);
    if (OK == status)
    {
        url = (UBYTE *)APIMalloc(EPGE_MAX_PROMO_URL_LEN_STORED+1);

        if (url)
        {
            memset(url, 0, EPGE_MAX_PROMO_URL_LEN_STORED + 1);
            status = ENGAPIPromoInfoGetServicePromoURL(&serv_loc.loc.srv_ref, url, EPGE_MAX_PROMO_URL_LEN_STORED);
            if (OK == status)
            {
                jRet = JavaStringFromCByteArray(env, url);
            }
            APIFree(url);
        }
    }
    return jRet;
}

#endif /*FEATURE_PROMO_EX_SUPPORT*/
static void
	NotifyJava_System_PINBlockStatusChangedHandler(_in_ USHORT remaining_time)
	{

        if(f_TimerExpiryCallbackMeth != NULLVAL)
		{
            CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_TimerExpiryCallbackMeth,
                                          f_TimerExpiryCallbackObj,
                                          0,    /* refs mask */
                                          1,
                                          (jint)remaining_time);
		}
	}

NATEXPORT void NATCALL NATSYSTEM_natStartPinEntryBlockTimer(NatEnv * env, jclass thisClass, jint jTimeInterval)
{
    STATUS status = ERROR;

    if(env != NULL)
    {
       status = ENGAPIPinManStartCardPinLegacyTimer();
    }
}

NATEXPORT void NATCALL NATSYSTEM_natSetPinEntryBlockStatusEventCallback(NatEnv * env, jclass thisClass, jobject jObjTimerExpiryHandler)
{
    NAT_CLASSREF  clsp       = NULLVAL;
	i16 firstMethodIndx = 0;

    if ((env == NULL) || (jObjTimerExpiryHandler == 0))
    {
        ENGAPIPinManRegisterLegacyCallback(NULL);
        if(f_TimerExpiryCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT((NatEnv *)env, f_TimerExpiryCallbackObj);
        }
    	f_TimerExpiryCallbackObj = 0;
    	f_TimerExpiryCallbackMeth = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjTimerExpiryHandler);
		if(clsp != NULLVAL)
		{
	        f_TimerExpiryCallbackObj = jObjTimerExpiryHandler;
#ifndef FEATURE_STANDARD_JNI
			firstMethodIndx = clsp->first_method_index;
#endif
	        f_TimerExpiryCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "PinEntryBlockStatusEvent", "(I)V");
	        f_TimerExpiryCallbackObj = NAT_SET_PERSIST_OBJECT((NatEnv *)env, f_TimerExpiryCallbackObj);
	        ENGAPIPinManRegisterLegacyCallback(NotifyJava_System_PINBlockStatusChangedHandler);
		}
		else
		{
			EPGE_DBG(("NATSYSTEM_natSetPinEntryBlockStatusEventCallback : Failed to set Call back"));
		}
    }
}

NATEXPORT jint NATCALL NATSYSTEM_natGetNoOfVideoOutputGroups(_in_ NatEnv* env, jclass thisClass)
{
	STATUS status = ERROR;
	AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;

	status = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

	return ((status == OK) ? video_output_groups.num_video_out_groups : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSYSTEM_natGetVideoOutputGroups(_in_ NatEnv* env, jclass thisClass, _in_out_ jobjectArray jArrOutputGroups,_in_ jint length)
{
    STATUS status = ERROR;
    AVAILABLE_VIDEO_OUTPUT_GROUPS video_output_groups;
    JNI_VIDEO_OUTPUT_GROUP_REF jvideo_output_group=NULLVAL;
    int i =0;
    PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings;
    jobject outputgroups_element = 0;

    if(env != NULL)
    {
        status = ENGAPISystemAPIGetVideoOutputGroups(&video_output_groups);

        if(status == OK)
        {
            if(jArrOutputGroups != 0)
            {

                for(i = 0; (i<length) && (i<video_output_groups.num_video_out_groups); i++)
                {
                    outputgroups_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jArrOutputGroups, i);
                    if(outputgroups_element != 0)
                    {
                    status = ENGAPIStorageGetVideoOutputGroupSettings(video_output_groups.video_out_group[i].video_out_group_type,
                        &video_output_group_settings);

                        jvideo_output_group = (JNI_VIDEO_OUTPUT_GROUP_REF)NAT_GET_OBJREF(env, outputgroups_element);
                        if (status == OK && jvideo_output_group != NULLVAL)
                        {
                            NAT_SET_INT(env, jvideo_output_group, groupId, video_output_groups.video_out_group[i].video_out_group_id);
                            NAT_SET_INT(env, jvideo_output_group, groupType, video_output_groups.video_out_group[i].video_out_group_type);
                            NAT_SET_INT(env, jvideo_output_group, portsConnected, video_output_groups.video_out_group[i].ports_connected);
                            NAT_SET_INT(env, jvideo_output_group, aspectRatio, video_output_group_settings.aspect_ratio);
                            NAT_SET_INT(env, jvideo_output_group, displayFormat, video_output_group_settings.display_format);
                            NAT_SET_INT(env, jvideo_output_group, transientAspectRatio, JNI_ERROR);
                            NAT_SET_INT(env, jvideo_output_group, transientDisplayFormat, JNI_ERROR);
                            NAT_SET_INT(env, jvideo_output_group, transientSettingType, JNI_ERROR);
                        }
                        else
                        {
                            status = ERROR;
                            break;
                        }
                    }
                    else
                    {
                        break;
                    }
                }

            }

        }
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);

}

#ifdef FEATURE_HDSUPPORT
NATEXPORT jint NATCALL NATSYSTEM_natSetActiveOutputPorts(_in_ NatEnv* env, jclass thisClass, jint joutputPorts)
{
    STATUS status = ERROR;

    status = ENGAPIStorageSetActiveVideoOutputPorts((USHORT)joutputPorts);

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSYSTEM_natGetActiveOutputPorts(_in_ NatEnv* env, jclass thisClass)
{
	STATUS status = ERROR;
	USHORT video_port_mask;

	status = ENGAPIStorageGetActiveVideoOutputPorts(&video_port_mask);

	return ((status == OK) ? (jint)video_port_mask : JNI_ERROR);
}
#endif

NATEXPORT jint NATCALL NATSYSTEM_natSetPreferredAspectRatioDisplayFormat(_in_ NatEnv* env, jclass thisClass, _in_ jint jgroupId,_in_ jint jaspect_ratio, _in_ jint jdisplay_format)
{
	STATUS status = ERROR;

	status = ENGAPISystemSetAspectRatioDisplayFormat((UBYTE)jgroupId,(UBYTE)jaspect_ratio,jdisplay_format);

	return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSYSTEM_natSetTransientAspectRatioDisplayFormat(_in_ NatEnv* env, jclass thisClass, _in_ jint jgroupId,_in_ jint jaspect_ratio, _in_ jint jdisplay_format,_in_ jint jsetting_type)
{
	STATUS status = ERROR;

	status = ENGAPISystemSetTransientAspectRatioDisplayFormat((UBYTE)jgroupId,(UBYTE)jaspect_ratio,jdisplay_format,jsetting_type);

	return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSYSTEM_natGetCurrentAspectRatio(_in_ NatEnv* env, jclass thisClass, _in_ jint jgroupId)
{
	STATUS status = ERROR;
	jint jaspect_ratio =JNI_ERROR;
	UBYTE aspectRatio;
	DisplayFormatType displayFormat;

	status = ENGAPISystemGetCurrentAspectRatioDisplayFormat((UBYTE)jgroupId,&aspectRatio,&displayFormat);

	jaspect_ratio = (jint)aspectRatio;

	return ((status == OK) ? jaspect_ratio : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSYSTEM_natGetCurrentDisplayFormat(_in_ NatEnv* env, jclass thisClass, _in_ jint jgroupId)
{
	STATUS status = ERROR;
	jint jdisplay_format=JNI_ERROR;
	UBYTE aspectRatio;
	DisplayFormatType displayFormat;

	status = ENGAPISystemGetCurrentAspectRatioDisplayFormat((UBYTE)jgroupId,&aspectRatio,&displayFormat);
	jdisplay_format = (jint)displayFormat;

	return ((status == OK) ? jdisplay_format : JNI_ERROR);
}

NATEXPORT jint NATCALL NATSYSTEM_natStoreVideoOutputGroupSettings(_in_ NatEnv* env, jclass thisClass,jobject jVideoOuputGroup)
{
	STATUS status = ERROR;
    JNI_VIDEO_OUTPUT_GROUP_REF jvideo_output_group = NULLVAL;
	PERSISTENT_VIDEO_OUTPUT_GROUP_SETTINGS video_output_group_settings;

    jvideo_output_group = (JNI_VIDEO_OUTPUT_GROUP_REF)NAT_GET_OBJREF(env, jVideoOuputGroup);

    if(jvideo_output_group != NULLVAL)
	{

        video_output_group_settings.aspect_ratio = (USHORT)NAT_GET_INT(env, jvideo_output_group, aspectRatio);
        video_output_group_settings.display_format = (DisplayFormatType)NAT_GET_INT(env, jvideo_output_group, displayFormat);
        status = ENGAPIStorageSetVideoOutputGroupSettings((UBYTE)NAT_GET_INT(env, jvideo_output_group, groupType),video_output_group_settings);
	}

	return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT void NATCALL NATSYSTEM_natSetFullScreenOSDState(NatEnv* env,
                                                            jclass thisClass,
                                                            jboolean jState)
{
    if (env != NULL)
    {
        ENGAPISystemSetFullScreenOSDState((BOOLEAN)jState);
    }
}

#ifdef FEATURE_STEREOSCOPIC_3D_SUPPORT

NATEXPORT jint NATCALL NATSYSTEM_natGetOutputRenderingMode(_in_ NatEnv* env, jclass thisClass)
{
		STATUS status = ERROR;
        OUTPUT_RENDERING_MODE joutput_rendering_mode = OUTPUT_RENDERING_MODE_NORMAL_2D_TV;

        status = ENGAPISystemGetOutputRenderingMode(&joutput_rendering_mode);

        return (jint)joutput_rendering_mode;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetOutputRenderingMode(_in_ NatEnv* env, jclass thisClass, jint jOutputRenderingMode)
{
        STATUS status = ERROR;

        status = ENGAPISystemSetOutputRenderingMode((OUTPUT_RENDERING_MODE)jOutputRenderingMode);

        return ((status == OK) ? JNI_OK : JNI_ERROR);
}

#endif /* FEATURE_STEREOSCOPIC_3D_SUPPORT */

NATEXPORT jint NATCALL NATSYSTEM_natSetSystemConfig(NatEnv* env,
                                                            jclass thisClass,
                                                            jint configType,
                                                            jobject dataObj)
{
    STATUS status = ERROR;
    UBYTE suffix_string[MAX_DLD_URL_SUFFIX_LEN] = {0};
    void *data = NULL;

    if ((env != NULL) && (dataObj != 0))
    {
        switch (configType)
        {
            case SYSTEM_CONFIG_TYPE_CDN_URL_SUFFIX:
                {
                    JavaStringToCUBYTEArray(env, dataObj, suffix_string, MAX_DLD_URL_SUFFIX_LEN);
                    data = (void *) suffix_string;
                }
                break;

            default:
                break;
        }
        status = ENGAPISystemSetSystemConfiguration(configType, data);
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT void NATCALL NATSYSTEM_natSetTimeUpdateCallback(
    NatEnv *env, jclass thisClass, jobject jCalbkObjt)
{
    if (jCalbkObjt == 0)
    {
        ENGAPISystemRegisterTimeUpdateHandler(NULL);
        if(f_TimeUpdateCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT((NatEnv *)env, f_TimeUpdateCallbackObj);
        }
        f_TimeUpdateCallbackMeth = NULL;
        f_TimeUpdateCallbackObj = 0;
    }
    else
    {
        i16 firstMethodIndx = 0;
        NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jCalbkObjt);
		if(clsp != NULLVAL)
		{
	        f_TimeUpdateCallbackObj = jCalbkObjt;
#ifndef FEATURE_STANDARD_JNI
	        firstMethodIndx = clsp->first_method_index;
#endif
	        f_TimeUpdateCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyTimeUpdate", "(I)V");
	        f_TimeUpdateCallbackObj = NAT_SET_PERSIST_OBJECT((NatEnv *)env, f_TimeUpdateCallbackObj);
	        ENGAPISystemRegisterTimeUpdateHandler(NotifyJava_TimeUpdateHandler);
		}
		else
		{
			EPGE_DBG(("NATSYSTEM_natSetTimeUpdateCallback: Failed to set the call back"));
		}
    }
}

NATEXPORT jboolean NATCALL NATSYSTEM_natIsTimeAvailable(NatEnv *env,
    jclass thisClass, jint type)
{
    BOOLEAN is_time_available = FALSE;

    is_time_available = ENGAPISystemIsTimeAvailable((USHORT)type);

    return ((is_time_available == TRUE) ? JNI_TRUE : JNI_FALSE);
}

NATEXPORT jint NATCALL NATSYSTEM_natGetClientMaxNumStoredONS(
    _in_ NatEnv* env, _in_ jclass thisClass, _in_ jint jDeliveryType)
{
    return ENGAPISystemGetClientMaxNumStoredONS((ULONG)jDeliveryType);
}

#ifdef FEATURE_AMS
NATEXPORT jint NATCALL NATSYSTEM_natSetAMSData(_in_ NatEnv* env,
    _in_ jclass thisClass, _in_ jobject jAmsLogDataObj)
{
    jint   jRet = JNI_ERROR;
    STATUS status = OK;
    AMS_DATA_BUCKET ams_data = {{0}};

    if (jAmsLogDataObj != 0)
    {
        DeserialiseAMSLogData(env, jAmsLogDataObj, &ams_data);
        status = ENGAPIAMSDataMakePayloadAndLog(&ams_data);
    }

    if (status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natInitiateAMSImmediateCallback(_in_ NatEnv* env, _in_ jclass thisClass)
{
    ENGAPIAMSImmediateCallBack();
    return JNI_OK;
}

static void DeserialiseAMSLogData(_in_ NatEnv* env, _in_ jobject jAmsLogDataObj,
    _out_ AMS_DATA_BUCKET *ams_data)
{
    JNI_AMS_LOG_DATA_OBJREF jams_log_data = NULLVAL;
    jbyteArray jTempArray              = 0;
    jbyte*     jbyte_array             = NULL;
    UBYTE      count                   = 0;

    jams_log_data = (JNI_AMS_LOG_DATA_OBJREF)NAT_GET_OBJREF(env, jAmsLogDataObj);

    if  (jams_log_data != NULL)
    {

        ams_data->ams_log_info.data_type = NAT_GET_INT(env, jams_log_data, dataType);
        ams_data->ams_log_info.action_id = NAT_GET_INT(env, jams_log_data, actionId);
        ams_data->data_set.epg_data.length = NAT_GET_INT(env, jams_log_data, arraySize);

        jTempArray = NAT_GET_OBJECT(env, jams_log_data, privateData, NAT_SIG_JBYTE_ARR);
        if (0 != jTempArray)
        {
            jbyte_array = (jbyte*)NAT_GET_BYTEARRAY_ELEMENTS(env, jTempArray);
            if (jbyte_array != NULL)
            {
                for (; count < ams_data->data_set.epg_data.length; count++)
                {
                    ams_data->data_set.epg_data.private_data[count] = *(jbyte_array + count);
                }
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jTempArray, jbyte_array);
            }
        }

    }
}
#endif /* FEATURE_AMS */

NATEXPORT jint NATCALL NATSYSTEM_natGetClientEnhancedKeyConfig(NatEnv * env, jclass thisClass, jobject jKeyConfigObj)
{
    jint jRet = JNI_ERROR;
    APPMGR_ENHANCE_KEY_CONFIG key_config = {0,0,0,0};
    JNI_ENHANCED_KEY_CONFIG_OBJREF jKeyConfig  = NULLVAL;

    /*Get client specific default key configuration*/
    jKeyConfig = (JNI_ENHANCED_KEY_CONFIG_OBJREF) NAT_GET_OBJREF(env, jKeyConfigObj);

    if (jKeyConfig != NULLVAL)
    {
        key_config.key_code = NAT_GET_INT(env, jKeyConfig, keyCode);
        if (OK == ENGAPISystemGetClientDefaultKeyConfig((void *)&key_config))
        {
           if (OK == SerialiseKeyConfig(env, &key_config,jKeyConfigObj))
           {
               jRet = JNI_OK;
           }
        }
    }

    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetClientPersonalBitInfoByFeature(NatEnv * env,
    jclass thisClass, jobject jPersonalBitInfoObj)
{
    jint jni_ret = JNI_ERROR;

    JNI_PERSONAL_BIT_INFO_OBJREF jni_bit_info = NULLVAL;
    FEATURE_PERSONAL_BIT_INFO bit_info = {0, 0, 0, 0};

    jni_bit_info = (JNI_PERSONAL_BIT_INFO_OBJREF)NAT_GET_OBJREF(env, jPersonalBitInfoObj);

    bit_info.feature_id = NAT_GET_INT(env, jni_bit_info, featureId);

    if (OK == ENGAPISystemGetPersonalBitInfoForFeature (&bit_info))
    {
        NAT_SET_INT(env, jni_bit_info, regionId, (jint)bit_info.region_id);
        NAT_SET_INT(env, jni_bit_info, startBitPosition, (jint)bit_info.start_bit_position);
        NAT_SET_INT(env, jni_bit_info, endBitPosition, (jint)bit_info.end_bit_position);

        jni_ret = JNI_OK;
    }

    return jni_ret;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetClientCnrInfo(NatEnv * env,
    jclass thisClass, jobject jCnrInfoObj)
{
    jint jni_ret = JNI_ERROR;
    CNR_INFO cnr_info = {0, 0, 0, 0};

    if (OK == ENGAPISystemGetClientCnrInfo (&cnr_info))
    {
        if (OK == SerialiseCnrInfo(env, jCnrInfoObj, &cnr_info))
        {
            jni_ret = JNI_OK;
        }
    }
    return jni_ret;
}

static STATUS SerialiseCnrInfo(NatEnv *env, jobject jCnrInfoObj,
    CNR_INFO *cnr_info)
{
    STATUS status = ERROR;
    JNI_CNR_INFO_OBJREF jni_cnr_info = NULLVAL;
    jni_cnr_info = (JNI_CNR_INFO_OBJREF)NAT_GET_OBJREF(env, jCnrInfoObj);

    if (NULL != jni_cnr_info)
    {
        NAT_SET_INT(env, jni_cnr_info, cnrThresholdValue, (jint)cnr_info->cnr_threshold_value);
        NAT_SET_INT(env, jni_cnr_info, cnrMonitorTimeoutValue, (jint)cnr_info->cnr_monitor_timeout_value);
        NAT_SET_INT(env, jni_cnr_info, cnrMaxValue, (jint)cnr_info->cnr_max_value);
        NAT_SET_INT(env, jni_cnr_info, cnrMinValue, (jint)cnr_info->cnr_min_value);
        status = OK;
    }
    return status;
}


#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
NATEXPORT void NATCALL NATSYSTEM_natGetRemoteActionSourceAndType(NatEnv *env,
    jclass thisClass, jobject jObjSource, jobject jObjActionType)
{
    NAT_INT_OBJREF jni_source = NULLVAL;
    NAT_INT_OBJREF jni_type = NULLVAL;
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};

    if ((NULL != env) && (0 != jObjSource) && (0 != jObjActionType))
    {
        jni_source = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjSource);
        jni_type = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjActionType);

        if ((NULLVAL != jni_source) && (NULLVAL != jni_type))
        {
            if (OK == ENGAPIREMOTEACTIONGetRemoteActionData(&remote_action_payload))
            {
                NAT_SET_INT(env, jni_source, value, (jint)remote_action_payload.source);
                NAT_SET_INT(env, jni_type, value, (jint)remote_action_payload.action_type);
            }
        }
    }
}
#endif /* FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT */

/* Gets the PPC info which was notified when interactive application was exited*/
NATEXPORT jint NATCALL NATSYSTEM_natGetPPCInfo(NatEnv* env, jclass thisClass,jobject jobjPPCInfo)
{
    STREAM_PPC_INFO ppc_info = {0};
    JNI_PPC_INFO_OBJREF jppc_info = NULLVAL;
    STATUS status = ERROR;

    jppc_info = (JNI_PPC_INFO_OBJREF)NAT_GET_OBJREF(env, jobjPPCInfo);

    if(NULLVAL != jppc_info)
    {
        status = ENGAPIAppStateGetPPCInfo(&ppc_info);
        if (status == OK)
        {
            NAT_SET_INT(env, jppc_info, programId, ppc_info.program_id);
            NAT_SET_INT(env, jppc_info, ppcState, ppc_info.ppc_state);
        }
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}


/* this method checks if a request is made to launch an html app on NF browser. If so, check if NF is enabled
   for the user. If enabled, this method returns true, else returns false.
   For java apps, this method always returns true.
   For html apps to be launched on legacy brower also the method always returns true.
   If engineType is not specified in input params, default brower to be used is determined based on project config */
NATEXPORT jboolean NATCALL NATSYSTEM_natIsAppLaunchAllowed(NatEnv *env , jclass thisClass, jstring jURL, jint engineType)
 {
    UBYTE *itv_url = NULL;
    jboolean is_allowed = FALSE;
    USHORT   url_length     = 0;

    if(jURL != 0)
    {
        url_length = (USHORT)NAT_GET_STRING_LEN(env, jURL);

        itv_url = (UBYTE*)PDalloc(url_length+1);
        if (itv_url != NULL)
        {
            memset(itv_url, 0, url_length+1);
            JavaStringToCUBYTEArray(env, jURL, itv_url, url_length);
        }
        else
        {
            EPGE_ERROR_DBG(("NATSYSTEM_natIsAppLaunchAllowed. Failed to allocate memory for %d bytes", url_length));
        }
    }
    else
    {
        url_length = ENGAPIgetCachedTriggerUrlLength();
        if (url_length != 0)
        {
            itv_url = (UBYTE*)PDalloc(url_length+1);
            if (itv_url != NULL)
            {
                memset(itv_url, 0, url_length+1);
                ENGAPIgetCachedTriggerUrl(itv_url);
            }
            else
            {
                EPGE_ERROR_DBG(("NATSYSTEM_natIsAppLaunchAllowed. Failed to allocate memory for %d bytes", url_length));
            }
        }
    }

    if (itv_url != NULL)
    {
        is_allowed = APPMGRIsAppLaunchAllowed(itv_url, engineType);
        PDfree((void*)itv_url);
    }

    EPGE_DBG(("NATSYSTEM_natIsAppLaunchAllowed - is_allowed = %d", is_allowed));

    return is_allowed;
 }

NATEXPORT jint NATCALL NATSYSTEM_natGetEngineType(NatEnv *env , jclass thisClass, jstring jURL)
 {
    UBYTE *itv_url = NULL;
    USHORT   url_length     = 0;
    jint engineType = APPMGR_ENGINE_TYPE_NONE;
    APPMGR_CONTENT_TYPE contentType = APPMGR_CONTENT_TYPE_UNKNOWN;

    if(jURL != 0)
    {
        url_length = (USHORT)NAT_GET_STRING_LEN(env, jURL);

        itv_url = (UBYTE*)PDalloc(url_length+1);
        if (itv_url != NULL)
        {
            memset(itv_url, 0, (url_length+1));
            JavaStringToCUBYTEArray(env, jURL, itv_url, url_length);
        }
        else
        {
            EPGE_ERROR_DBG(("NATSYSTEM_natIsAppLaunchAllowed. Failed to allocate memory for %d bytes", url_length));
        }
    }
    else
    {
        url_length = ENGAPIgetCachedTriggerUrlLength();
        if (url_length != 0)
        {
            itv_url = (UBYTE*)PDalloc(url_length+1);
            if (itv_url != NULL)
            {
                memset(itv_url, 0, (url_length+1));
                ENGAPIgetCachedTriggerUrl(itv_url);
            }
            else
            {
                EPGE_ERROR_DBG(("NATSYSTEM_natIsAppLaunchAllowed. Failed to allocate memory for %d bytes", url_length));
            }
        }
    }

    if (itv_url != NULL)
    {
        EPGE_DBG(("NATSYSTEM_natGetEngineType - url = %s", itv_url));

        if(APPMGRIsAppLaunchAllowed(itv_url, APPMGR_ENGINE_TYPE_NONE) &&
           OK == APPMGRDetermineContentType (itv_url, NULL, &contentType))
        {
            EPGE_DBG(("NATSYSTEM_natGetEngineType - url can be used for launched, determining engine type..."));
            if(contentType == APPMGR_CONTENT_TYPE_HTML
               && APPMGRIsEngineAvailableForURL(itv_url, APPMGRGetConfiguredHTMLAppEngine()))
            {
                engineType = APPMGRGetConfiguredHTMLAppEngine();
            }
            else
            {
                engineType = APPMGR_ENGINE_TYPE_LEGACY;
            }
        }
        PDfree((void*)itv_url);
    }
    EPGE_DBG(("NATSYSTEM_natGetEngineType - engineType = %d", engineType));

    return engineType;
 }

NATEXPORT jint NATCALL NATSYSTEM_natGetBlockMenuItemListSize(NatEnv* env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    APP_MENU_BLOCK_CONFIG block_config = {0};

    if (OK == ENGAPIStorageGetAppMenuConfigInfo(&block_config))
    {
        jRet = (jint) block_config.block_menu_item_count;
    }
    return jRet;
}

NATEXPORT void NATCALL NATSYSTEM_natGetAppMenuBlockState(NatEnv* env, jclass thisClass, jobject jObjBlockState)
{
    NAT_BOOLEAN_OBJREF jni_bool = NULLVAL;
    BOOLEAN block_state = FALSE;

    if (0 != jObjBlockState)
    {
        ENGAPISystemGetAppMenuBlockState(&block_state);
        jni_bool = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, jObjBlockState);
        if (jni_bool != NULLVAL)
        {
            NAT_SET_BOOLEAN(env, jni_bool, value, ((block_state == TRUE) ? NAT_TRUE : NAT_FALSE));
        }
    }
}

NATEXPORT jint NATCALL NATSYSTEM_natSetAppMenuBlockState(NatEnv* env, jclass thisClass, jbyte jBlockState)
{
    jint jRet = JNI_ERROR;

    if (OK == ENGAPISystemSetAppMenuBlockState(jBlockState))
    {
        jRet = JNI_OK;
    }
    return jRet;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetBlockMenuItemList(NatEnv* env,
    jclass thisClass, jobjectArray jObjBlockMenuItem, jint jSize)
{
    STATUS status = ERROR;
    APP_MENU_BLOCK_CONFIG block_config = {0};

    if (jObjBlockMenuItem)
    {
        status = ENGAPIStorageGetAppMenuConfigInfo(&block_config);

        if (OK == status)
        {
            status = SerialiseBlockMenuItemList(env, jObjBlockMenuItem, &block_config, jSize);
        }
    }

    return status;
}

NATEXPORT void NATCALL NATSYSTEM_natSetAppMenuConfigStateCallback(NatEnv* env, jclass thisClass, jobject jObjStateChangeHandler)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    if ((env == NULL) || (jObjStateChangeHandler == 0))
    {
        ENGAPISystemRegisterAppMenuConfigStateHandler(NULL);
        if (f_AppMenuConfigStateCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_AppMenuConfigStateCallbackObj);
            f_AppMenuConfigStateCallbackObj = 0;
        }
        f_AppMenuConfigStateCallbackMeth = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjStateChangeHandler);
        if(clsp != NULLVAL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif

            f_AppMenuConfigStateCallbackObj = jObjStateChangeHandler;
            f_AppMenuConfigStateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifyConfigState", "(ZI)V");
            f_AppMenuConfigStateCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_AppMenuConfigStateCallbackObj);
            ENGAPISystemRegisterAppMenuConfigStateHandler(NotifyJava_AppMenuConfigState);
        }
    }
}

NATEXPORT void NATCALL NATSYSTEM_natSetPassiveStandbyStateCallback(NatEnv* env,
    jclass thisClass, jobject jObjPassiveStandbyHandler)
{
    NAT_CLASSREF clsp = NULLVAL;
    int meth_index = 0;

    if((env == NULL) || (jObjPassiveStandbyHandler == 0))
    {
        ENGAPIPMMRegisterPSSNotificationHandler(NULL);
        if(f_PassiveStandbyStateCallbackObj != 0)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_PassiveStandbyStateCallbackObj);
            f_PassiveStandbyStateCallbackObj = 0;
        }
        f_PassiveStandbyStateCallbackMeth = NULL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jObjPassiveStandbyHandler);
        if(clsp != NULLVAL)
        {
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif

            f_PassiveStandbyStateCallbackObj = jObjPassiveStandbyHandler;
            f_PassiveStandbyStateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifyOperatingMode", "(I)V");
            f_PassiveStandbyStateCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_PassiveStandbyStateCallbackObj);
            ENGAPIPMMRegisterPSSNotificationHandler(NotifyJava_PassiveStandbyState);
        }
    }
}
/* Resets the cumulative spending balance. */
NATEXPORT jint NATCALL NATSYSTEM_natResetCumulativeSpendingBalance(_in_ NatEnv* env, jclass thisClass)
{
    jint jStatus = JNI_ERROR;

    if (ENGAPIStorageResetCSB() == OK)
    {
       jStatus = JNI_OK;
    }

    return jStatus;
}

#ifdef FEATURE_OPEN_RG_SUPPORTED
NATEXPORT jint NATCALL NATSYSTEM_natEnableResidentialGateway(_in_ NatEnv* env, jclass thisClass,_in_ jboolean jEnable)
{
    jint   jRet   = JNI_ERROR;
    if (OK == ENGAPISystemEnableResidentialGateway((BOOLEAN)jEnable))
    {
        jRet = JNI_OK;
    }
    return jRet;
}
#endif /* FEATURE_OPEN_RG_SUPPORTED */

static STATUS SerialiseFrontEndConfiguration( NatEnv *env, jobject jFrontEndConfigObject,
                                                                FRONTEND_CONFIGURATION *front_end_config )
{
    STATUS status = ERROR ;
    JNI_FRONTEND_CONFIGURATION_OBJREF jFrontEndConfigObjectPtr  = NULLVAL;

    jFrontEndConfigObjectPtr =  ( JNI_FRONTEND_CONFIGURATION_OBJREF ) NAT_GET_OBJREF( env, jFrontEndConfigObject ) ;

    if( jFrontEndConfigObjectPtr != NULLVAL )
    {
        NAT_SET_INT(env, jFrontEndConfigObjectPtr, frontEndType,  front_end_config->tuner_info.frontend_type);
        NAT_SET_INT(env, jFrontEndConfigObjectPtr, maxSR,  front_end_config->num_recordings);
        NAT_SET_INT(env, jFrontEndConfigObjectPtr, numOfActiveTuners, front_end_config->num_active_tuners);
        NAT_SET_INT(env, jFrontEndConfigObjectPtr, numOfPassiveTuners, front_end_config->num_passive_tuners);
        status = OK ;
    }
    return status;
}

static STATUS DeSerialiseFrontEndConfiguration( NatEnv *env,
            jobject jFrontEndConfigObject, FRONTEND_CONFIGURATION *front_end_config )
{
    STATUS status = ERROR ;
    JNI_FRONTEND_CONFIGURATION_OBJREF jFrontEndConfigObjectPtr  = NULLVAL;

    jFrontEndConfigObjectPtr = ( JNI_FRONTEND_CONFIGURATION_OBJREF )NAT_GET_OBJREF( env, jFrontEndConfigObject );

    if( jFrontEndConfigObjectPtr != NULLVAL )
    {
        front_end_config->tuner_info.frontend_type = NAT_GET_INT( env, jFrontEndConfigObjectPtr, frontEndType ) ;
        front_end_config->num_recordings = NAT_GET_INT( env, jFrontEndConfigObjectPtr, maxSR ) ;
        front_end_config->num_active_tuners = NAT_GET_INT( env, jFrontEndConfigObjectPtr, numOfActiveTuners );
        front_end_config->num_passive_tuners = NAT_GET_INT( env, jFrontEndConfigObjectPtr, numOfPassiveTuners );
        status = OK ;
    }
    return status ;
}

static STATUS SerialiseBlockMenuItemList(NatEnv *env, jobjectArray jObjBlockMenuItem,
    APP_MENU_BLOCK_CONFIG *block_config, jint jSize)
{
    STATUS status = ERROR;
    UBYTE idx = 0;
    JNI_APP_MENU_BLOCK_ITEM_REF jni_app_menu_block_item = NULLVAL;

    for (idx = 0; (idx < jSize) && (idx < block_config->block_menu_item_count); idx++)
    {
        jni_app_menu_block_item = (JNI_APP_MENU_BLOCK_ITEM_REF)NAT_GET_OBJREF(env,
            NAT_GET_OBJECTARRAY_ELEMENT(env, jObjBlockMenuItem, idx));
        if (NULLVAL != jni_app_menu_block_item)
        {
            NAT_SET_LONG(env,jni_app_menu_block_item,menuID,block_config->block_menu_item_id[idx]);
            status = OK;
        }
    }

    return status;
}

#ifdef FEATURE_XTV_TWO_STEP_INIT
NATEXPORT jint NATCALL NATSYSTEM_natEnablePVRMode(NatEnv* env, jclass thisClass, jboolean boxMode)
{
    STATUS status = ERROR;

    status = ENGAPISystemEnableMode((BOOLEAN)boxMode);

    return (status == OK) ? JNI_OK : JNI_ERROR;
}
#endif

NATEXPORT jint NATSYSTEM_natGetDisplayTimeFormat(NatEnv* env, jclass thisClass)
{
    return ENGAPISystemGetDisplayTimeFormat();
}

NATEXPORT jint NATSYSTEM_natSetCustomService(NatEnv* env, jclass thisClass, jobject jCustomService)
{
    STATUS status = ERROR;
    STORAGE_CUSTOM_SERVICE custom_serv = {0};

    if (0 != jCustomService)
    {
        status = DeSerialiseCustomService(env, &custom_serv, jCustomService);
        if (OK == status)
        {
            status = ENGAPIStorageSetCustomService(&custom_serv);
        }
    }

    return (OK == status)? JNI_OK : JNI_ERROR ;
}

NATEXPORT jint NATSYSTEM_natGetCustomService(NatEnv* env, jclass thisClass,jobject jCustomService, jint jPurpose)
{
    STATUS status = ERROR;
    STORAGE_CUSTOM_SERVICE custom_serv = {0};

    if (0 != jCustomService)
    {
        status = ENGAPIStorageGetCustomService((UBYTE)jPurpose,&custom_serv);
        if (OK == status)
        {
            status = SerialiseCustomService(env,&custom_serv,jCustomService);
        }
    }
    return (OK == status)? JNI_OK : JNI_ERROR ;
}

NATEXPORT jint NATSYSTEM_natGetLocator(NatEnv* env, jclass thisClass, jint jServIdentifier, jint jType, jobject jLocator)
{
    STATUS status = ERROR;

    status = GetLocatorFromServIdentifier(env, (USHORT)jServIdentifier, (UBYTE)jType, jLocator);

    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natSetBoxPurchaseMode(NatEnv* env, jclass thisClass, jint jBoxPurchaseMode)
{
    STATUS status = ERROR;

    status = ENGAPIStorageSetBoxPurchaseMode((UBYTE) jBoxPurchaseMode);

    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natGetBoxPurchaseMode(NatEnv* env, jclass thisClass)
{
    STATUS status = ERROR;
    UBYTE purchase_mode = 0;

    status = ENGAPIStorageGetBoxPurchaseMode(&purchase_mode);
    return (jint)(OK == status)? purchase_mode : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natGetClientBouquetOffsetForHybrid(NatEnv* env, jclass thisClass)
{
    return (jint)ENGAPISystemGetBouquetOffsetForHybrid();
}

static STATUS GetLocatorFromServIdentifier(_in_ NatEnv *env, _in_ USHORT serv_identifier,
    _in_ UBYTE type_of_identifier, _out_ jobject jLocator)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};

    if (type_of_identifier == IDENTIFIER_TYPE_SERVICE_ID)
    {
        /*Treat the service identifer as Service ID and form the locator*/
        locator.loc.srv_ref.service_id = serv_identifier;
        locator.loc.srv_ref.transport_stream_id = DEFAULT_NIT_OTHER_TS_ID;
        locator.loc.srv_ref.original_network_id = CLIENT_NIT_OTHER_NETWORK_ID;
        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        status = OK;
    }
    else if (type_of_identifier == IDENTIFIER_TYPE_PSEUDO_CH_NUM)
    {
        /*Treat the service identifer as LCN and get the locator*/
        status = DVBSIM_GetServiceLocatorFromActualChannelNumber(serv_identifier,
            &locator,FALSE);
    }

    if (OK == status)
    {
        status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jLocator, &locator);
    }
    return status;
}

static STATUS SerialiseCustomService(_in_ NatEnv *env, _in_ STORAGE_CUSTOM_SERVICE *custom_serv,
    _out_ jobject jCustomService)
{
    STATUS status = ERROR;
    JNI_CUSTOM_SERVICE_REF jni_custom_serv = NULLVAL;

    if (jCustomService != 0)
    {
        jni_custom_serv = (JNI_CUSTOM_SERVICE_REF)NAT_GET_OBJREF(env,jCustomService);
        if (NULLVAL != jni_custom_serv)
        {
            NAT_SET_INT(env, jni_custom_serv, jPurpose, custom_serv->purpose);
            NAT_SET_INT(env, jni_custom_serv, jType, custom_serv->id_type);
            if (custom_serv->id_type == IDENTIFIER_TYPE_SERVICE_ID)
            {
                NAT_SET_INT(env,jni_custom_serv, jServiceIdentifier,custom_serv->service_identifier.service_id);
            }
            else if (custom_serv->id_type == IDENTIFIER_TYPE_PSEUDO_CH_NUM)
            {
                NAT_SET_INT(env,jni_custom_serv, jServiceIdentifier,custom_serv->service_identifier.pseudo_ch_num);
            }

            status = OK;
        }
    }
    return status;
}

static STATUS DeSerialiseCustomService(_in_ NatEnv *env,_out_ STORAGE_CUSTOM_SERVICE *custom_serv,
    _in_ jobject jCustomService)
{
    STATUS status = ERROR;
    JNI_CUSTOM_SERVICE_REF jni_custom_serv = NULLVAL;

    jni_custom_serv = (JNI_CUSTOM_SERVICE_REF)NAT_GET_OBJREF(env,jCustomService);
    if ((0 != jni_custom_serv) && (NULL != custom_serv))
    {
        custom_serv->purpose = (UBYTE)NAT_GET_INT(env, jni_custom_serv,jPurpose);
        custom_serv->id_type = (UBYTE)NAT_GET_INT(env, jni_custom_serv,jType);
        if (custom_serv->id_type == IDENTIFIER_TYPE_SERVICE_ID)
        {
             custom_serv->service_identifier.service_id = NAT_GET_INT(env,jni_custom_serv,jServiceIdentifier);
        }
        else if (custom_serv->id_type == IDENTIFIER_TYPE_PSEUDO_CH_NUM)
        {
            custom_serv->service_identifier.pseudo_ch_num = NAT_GET_INT(env,jni_custom_serv,jServiceIdentifier);
        }
        status = OK;
    }
    return status;
}

NATEXPORT jint NATSYSTEM_natSetMediaServerSettings(_in_ NatEnv* env, jclass thisClass,_in_ jobject jMediaServerSettings)
{
    STATUS status = ERROR;
    MEDIASERVER_SETTINGS media_server_settings = {0};

    if (0 != jMediaServerSettings)
    {
        status = DeSerialiseMediaServerSettings(env, &media_server_settings, jMediaServerSettings);
        if (OK == status)
        {

#ifdef FEATURE_MRDVR_SRS_CLIENT
            status = ENGAPIStorageSetUpnpBookingServerSettings(&media_server_settings,TRUE);
#else /* FEATURE_MRDVR_SRS_CLIENT */
            status = ENGAPIStorageSetMediaServerSettings(&media_server_settings);
#endif /* FEATURE_MRDVR_SRS_CLIENT */

        }
    }

    return (OK == status)? JNI_OK : JNI_ERROR ;
}

NATEXPORT jint NATSYSTEM_natGetMediaServerSettings(_in_ NatEnv* env, jclass thisClass,_out_ jobject jMediaServerSettings)
{
    STATUS status = ERROR;
    MEDIASERVER_SETTINGS media_server_settings = {0};

    if (0 != jMediaServerSettings)
    {

#ifdef FEATURE_MRDVR_SRS_CLIENT
        status = ENGAPIStorageGetUpnpBookingServerSettings(&media_server_settings);
#else /* FEATURE_MRDVR_SRS_CLIENT */
        status = ENGAPIStorageGetMediaServerSettings(&media_server_settings);
#endif /* FEATURE_MRDVR_SRS_CLIENT */

        if (OK == status)
        {
            status = SerialiseMediaServerSettings(env,&media_server_settings,jMediaServerSettings);
        }
    }
    return (OK == status)? JNI_OK : JNI_ERROR ;
}

NATEXPORT jint NATSYSTEM_natSetRecommendationSettings(_in_ NatEnv* env, jclass thisClass,_in_ jobject jRecommendationSettings)
{
    STATUS status = ERROR;
    STORAGE_RECOMMENDATION_SETTINGS recommendation_settings = {0};
    STORAGE_EULA_SETTINGS eula_settings = {0};

    if (0 != jRecommendationSettings)
    {
        status = DeSerialiseRecommendationSettings(env,
                    &recommendation_settings, &eula_settings,jRecommendationSettings);
        if (OK == status)
        {
            status = ENGAPIStorageSetRecommendationSettings(&recommendation_settings);
            /*
             *  Return status is not considered because we need to store recommendation settings only if EULA settings is defined
             */
            (void)ENGAPIStorageSetEULASettings(&eula_settings);
        }
    }

    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natGetRecommendationSettings(_in_ NatEnv* env, jclass thisClass,_out_ jobject jRecommendationSettings)
{
    STATUS status = ERROR;
    STORAGE_RECOMMENDATION_SETTINGS recommendation_settings = {0};
    STORAGE_EULA_SETTINGS eula_settings = {0};

    if (0 != jRecommendationSettings)
    {
        status = ENGAPIStorageGetRecommendationSettings(&recommendation_settings);
        if (OK == status)
        {
            eula_settings.eula_type = EULA_TYPE_RECOMMENDATION;
            /*
             *  Return status is not considered because we need to return recommendation settings even if EULA settings not defined
             */
            (void)ENGAPIStorageGetEULASettings(&eula_settings);
        }

        if (OK == status)
        {
            status = SerialiseRecommendationSettings(env,
                        &recommendation_settings,&eula_settings,jRecommendationSettings);
        }
    }
    return (OK == status)? JNI_OK : JNI_ERROR ;
}

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
NATEXPORT jint NATCALL NATSYSTEM_natConnectToMediaGateway(_in_ NatEnv* env, jclass thisClass)
{
    jint        jRet        = JNI_ERROR;
    STATUS     status      = ERROR;

    if(ENGAPISystemConnectToMediaGateway() == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}
#endif

#if (defined(FEATURE_MEDIA_EXTENDER) || defined(FEATURE_MEDIA_GATEWAY_CLIENT))
NATEXPORT jint NATCALL NATSYSTEM_natGetUPNPStatus(_in_ NatEnv* env, _in_ jclass thisClass)
{
    ULONG upnp_status = UPNP_STATUS_UNDEF;

    ENGAPIUPNPClientGetUPNPStatus(&upnp_status);

    return (jint)upnp_status;
}
#endif

static STATUS DeSerialiseMediaServerSettings(_in_ NatEnv *env,_out_ MEDIASERVER_SETTINGS *media_server_settings,
    _in_ jobject jMediaServerSettings)
{
    STATUS status = ERROR;
    JNI_MEDIASERVER_SETTINGS_REF jni_mediaserver_settings = NULLVAL;
    jstring temp_object=0;

    jni_mediaserver_settings = (JNI_MEDIASERVER_SETTINGS_REF)NAT_GET_OBJREF(env,jMediaServerSettings);
    if (0 != jni_mediaserver_settings)
    {
        media_server_settings->device_type = (UBYTE)NAT_GET_INT(env, jni_mediaserver_settings,type);
        temp_object = NAT_GET_OBJECT(env, jni_mediaserver_settings, udn, "Ljava/lang/String;");

        /* create c ubyte array from the java string */
        if (0 != temp_object)
        {
            JavaStringToCUBYTEArray(env, temp_object, media_server_settings->device_udn, EPGE_NV_MAX_UDN_SIZE) ;
        }
        temp_object = NAT_GET_OBJECT(env, jni_mediaserver_settings, friendlyName, "Ljava/lang/String;");

        /* create c ubyte array from the java string */
        if (0 != temp_object)
        {
            JavaStringToUTF8ByteArray(env, temp_object, media_server_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);
        }
        status = OK;
    }
    return status;
}


static STATUS SerialiseMediaServerSettings(_in_ NatEnv *env, _in_ MEDIASERVER_SETTINGS *media_server_settings,
    _out_ jobject jMediaServerSettings)
{
    STATUS status = ERROR;
    jstring jTempStr = 0;
    JNI_MEDIASERVER_SETTINGS_REF jni_mediaserver_settings = NULLVAL;


    if (jMediaServerSettings != 0)
    {

        jni_mediaserver_settings = (JNI_MEDIASERVER_SETTINGS_REF)NAT_GET_OBJREF(env,jMediaServerSettings);
        NAT_SET_INT(env, jni_mediaserver_settings, type, media_server_settings->device_type);

        jTempStr = JavaStringFromCByteArray(env,media_server_settings->device_udn);
        jni_mediaserver_settings = (JNI_MEDIASERVER_SETTINGS_REF)NAT_GET_OBJREF(env, jMediaServerSettings);
        NAT_SET_OBJECT(env, jni_mediaserver_settings, udn, "Ljava/lang/String;", jTempStr);


        jTempStr = JavaStringFromUTF8ByteArray(env,media_server_settings->friendly_name);
        jni_mediaserver_settings = (JNI_MEDIASERVER_SETTINGS_REF)NAT_GET_OBJREF(env, jMediaServerSettings);
        NAT_SET_OBJECT(env, jni_mediaserver_settings, friendlyName, "Ljava/lang/String;", jTempStr);

        status = OK;

    }

    return status;
}

static STATUS DeSerialiseRecommendationSettings(_in_ NatEnv *env,_out_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings,
    _in_ STORAGE_EULA_SETTINGS *eula_settings, _in_ jobject jRecommendationSettings)
{
    STATUS status = ERROR;
    JNI_RECOMMENDATION_SETTINGS_REF jni_recommendation_settings = NULLVAL;

    jni_recommendation_settings = (JNI_RECOMMENDATION_SETTINGS_REF)NAT_GET_OBJREF(env,jRecommendationSettings);
    if (0 != jni_recommendation_settings)
    {
        recommendation_settings->enabled_status = (UBYTE)NAT_GET_INT(env, jni_recommendation_settings,enabledStatus);
        eula_settings->eula_status = (UBYTE)NAT_GET_INT(env, jni_recommendation_settings,licenseStatus);
        status = OK;
    }
    return status;
}


static STATUS SerialiseRecommendationSettings(_in_ NatEnv *env, _in_ STORAGE_RECOMMENDATION_SETTINGS *recommendation_settings,
    _in_ STORAGE_EULA_SETTINGS *eula_settings, _out_ jobject jRecommendationSettings)
{
    STATUS status = ERROR;
    JNI_RECOMMENDATION_SETTINGS_REF jni_recommendation_settings = NULLVAL;

    if (jRecommendationSettings != 0)
    {
        jni_recommendation_settings = (JNI_RECOMMENDATION_SETTINGS_REF)NAT_GET_OBJREF(env,jRecommendationSettings);
        NAT_SET_INT(env, jni_recommendation_settings, enabledStatus, recommendation_settings->enabled_status);
        NAT_SET_INT(env, jni_recommendation_settings, licenseStatus, eula_settings->eula_status);
        status = OK;
    }
    return status;
}

static STATUS SerialiseDefaultPrimeTimeConfig(_in_ NatEnv *env, _in_ PRIMETIME_CONFIGURATION *ptconfig,_out_ jobject jPrimeTimeConfig)
{
    STATUS status = ERROR;
    JNI_PRIME_TIME_CONFIG_REF jni_pt_settings = NULLVAL;
    jintArray jTempArray = 0;

    if (jPrimeTimeConfig != 0)
    {
        jni_pt_settings = (JNI_PRIME_TIME_CONFIG_REF)NAT_GET_OBJREF(env,jPrimeTimeConfig);
        if (jni_pt_settings != NULLVAL)
        {
            jTempArray = JavaIntArrayFromCShortArray(env, ptconfig->prime_channels, EPGE_MAX_NUM_PRIMETIME_COLLECTION_SIGNUP);
            NAT_SET_OBJECT(env, jni_pt_settings, channelNumber, NAT_SIG_JINT_ARR, jTempArray);

            NAT_SET_INT(env, jni_pt_settings, startTime, ptconfig->start_time);
            NAT_SET_INT(env, jni_pt_settings, duration, ptconfig->duration);
            status = OK;
        }
    }
    return status;
}


NATEXPORT jint NATCALL NATSYSTEM_natEnableAudioSync(NatEnv* env, jclass thisClass, jboolean enable)
{
    STATUS status = ERROR;

    status = ENGAPISystemEnableAudioSync((BOOLEAN)enable);

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATSYSTEM_natSetStartupServEnableStatus(NatEnv* env, jclass thisClass, jint enableStatus)
{
    STATUS status = ERROR;

    status = ENGAPIStorageSetStartupServEnableStatus((UBYTE)enableStatus);

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetStartupServEnableStatus(NatEnv* env, jclass thisClass)
{
    STATUS status = ERROR;
    UBYTE enable_status = 0;

    status = ENGAPIStorageGetStartupServEnableStatus(&enable_status);

    return (status == OK) ? (jint)enable_status : JNI_ERROR;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetSourceConnFrontEndType(NatEnv *env, jclass thisClass , jint jSourceConnType)
{
    STATUS              status                  = ERROR;
    ULONG               front_end_source        = INVALID_FRONTEND;

    if(env != NULL)
    {
        status = ENGAPISystemGetDefaultFETypeBySourceConnectionType((ULONG)jSourceConnType,&front_end_source);
    }

    EPGE_DBG(("NATSYSTEM_natGetSourceConnFrontEndType - front_end_source = %d and status = %d ", front_end_source,status));

    return front_end_source;
}

#ifdef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
NATEXPORT jint NATCALL NATSYSTEM_natResetSourceConnFrontEndType(NatEnv *env, jclass thisClass , jint jSourceConnType)
{
    jint                jRet    = JNI_ERROR;
    STATUS              status  = ERROR;

    if(env != NULL)
    {
        status = ENGAPISystemResetFETypeBySourceConnectionType((ULONG)jSourceConnType);
    }

    if(status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}
#endif /* FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST */

NATEXPORT jint NATCALL NATSYSTEM_natEnablePrimeTimeFeature(_in_ NatEnv *env,
                                _in_ jclass thisClass , _in_ jboolean enable)
{
    STATUS status = ERROR;

    status = ENGAPISystemEnablePrimeTimeFeature((BOOLEAN)enable);

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natGetDefaultPrimeTimeConfig(_in_ NatEnv* env, jclass thisClass,_out_ jobject jPrimeTimeConfig)
{
    STATUS status = ERROR;
    PRIMETIME_CONFIGURATION ptconfig = {0};

    if (0 != jPrimeTimeConfig)
    {
        status = ENGAPISystemGetDefaultPrimeTimeConfig(&ptconfig);
        if (OK == status)
        {
            status = SerialiseDefaultPrimeTimeConfig(env,&ptconfig,jPrimeTimeConfig);
        }
    }
    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jboolean NATCALL NATSYSTEM_natIsPrimeTimeFeatureEnabled(_in_ NatEnv *env, jclass thisClass )
{
    jboolean isEnabled    =   NAT_FALSE;

    isEnabled =   (jboolean) ENGAPISystemIsPrimeTimeFeatureEnabled();
    return isEnabled;
}


NATEXPORT jint NATCALL NATSYSTEM_natEnablePIPAutoLaunch(_in_ NatEnv *env,
                                _in_ jclass thisClass , _in_ jboolean enable)
{
    STATUS status = ERROR;

    status = ENGAPIStorageSetPIPAutoLaunchStatus((UBYTE)enable);

    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT jboolean NATCALL NATSYSTEM_natIsPIPAutoLaunchEnabled(_in_ NatEnv *env, jclass thisClass )
{
    STATUS status = ERROR;
    jboolean isEnabled    =   NAT_FALSE;
    BOOLEAN enable_status = FALSE;

    status = ENGAPIStorageGetPIPAutoLaunchStatus((UBYTE*)&enable_status);

    if (OK == status)
    {
        isEnabled =   (jboolean) enable_status;
    }
    return isEnabled;
}


NATEXPORT jint NATCALL NATSYSTEM_natGetBootUpOSDResolution(_in_ NatEnv *env, jclass thisClass )
{
        return ENGAPISystemGetBootUpOSDResolution();
}

static STATUS SerializeItvExitTimerInfo(_in_ NatEnv *env, _in_ TIMER_ITVEXIT_DATA *itv_exit_timer_info, _out_ jobject jObjItvExitTimerInfo)
{
    STATUS status = ERROR;
    JNI_TIMER_ITVEXIT_DATA_OBJREF jni_timer_itv_exit_data = NULLVAL;
    jlong timerId = {0};

    if ( (jObjItvExitTimerInfo != 0) && ( env != NULL) )
    {
        jni_timer_itv_exit_data = (JNI_TIMER_ITVEXIT_DATA_OBJREF)NAT_GET_OBJREF(env, jObjItvExitTimerInfo);
        NAT_SET_LONG_VAL(timerId, 0, itv_exit_timer_info->timer_id);
        NAT_SET_LONG(env, jni_timer_itv_exit_data, timer_id, timerId);
        status = OK;
    }
    return status;
}

NATEXPORT jint NATCALL NATSYSTEM_natGetItvExitTimerInfo(_in_ NatEnv *env, _in_ jclass thisClass,  _in_out_ jobject jObjItvExitTimerInfo)
{
    STATUS status = ERROR;
    TIMER_ITVEXIT_DATA itv_exit_timer_info = {0};

    if ( (jObjItvExitTimerInfo != 0) && ( env != NULL) )
    {
        status = ENGAPIAppbaseGetItvExitTimerInfo(&itv_exit_timer_info);
        if(status == OK)
        {
            status = SerializeItvExitTimerInfo(env, &itv_exit_timer_info, jObjItvExitTimerInfo);
        }
    }
    return status;
}

NATEXPORT jint NATCALL NATSYSTEM_natDeleteSTBCache(NatEnv *env, jclass thisClass , jint jfeatureMask)
{
    STATUS status = ERROR;
    status = ENGAPISystemDeleteSTBCache((ULONG)jfeatureMask);
    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natSetEulaSettings(_in_ NatEnv* env, jclass thisClass,_in_ jobject jEulaSettings)
{
    STATUS status = ERROR;
    STORAGE_EULA_SETTINGS eula_settings = {0};

    if (0 != jEulaSettings)
    {
        status = DeSerialiseEulaSettings(env, &eula_settings, jEulaSettings);
        if (OK == status)
        {
            status = ENGAPIStorageSetEULASettings(&eula_settings);
        }
    }
    return (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATSYSTEM_natGetEulaSettings(_in_ NatEnv* env, jclass thisClass,_out_ jobject jEulaSettings)
{
    STATUS status = ERROR;
    STORAGE_EULA_SETTINGS eula_settings = {0};

    if (0 != jEulaSettings)
    {
        status = DeSerialiseEulaSettings(env, &eula_settings, jEulaSettings);
        if (OK == status)
        {
            status = ENGAPIStorageGetEULASettings(&eula_settings);
        }
        if (OK == status)
        {
            status = SerialiseEulaSettings(env,&eula_settings,jEulaSettings);
        }
    }
    return (OK == status)? JNI_OK : JNI_ERROR;
}

#ifdef FEATURE_TIME_BASED_BLOCK
NATEXPORT jint NATSYSTEM_natGetTimeBasedMasterLockState(_in_ NatEnv* env, jclass thisClass)
{
    return ENGAPITimeBasedBlockGetCurrentState();
}
#endif
static STATUS DeSerialiseEulaSettings(_in_ NatEnv *env,_out_ STORAGE_EULA_SETTINGS *eula_settings,
    _in_ jobject jEulaSettings)
{
    STATUS status = ERROR;
    JNI_EULA_SETTINGS_REF jni_eula_settings = NULLVAL;

    jni_eula_settings = (JNI_EULA_SETTINGS_REF)NAT_GET_OBJREF(env,jEulaSettings);
    if (0 != jni_eula_settings)
    {
        eula_settings->eula_type = (UBYTE)NAT_GET_INT(env, jni_eula_settings,eulaType);
        eula_settings->eula_status = (UBYTE)NAT_GET_INT(env, jni_eula_settings,eulaStatus);
        status = OK;
    }
    return status;
}

static STATUS SerialiseEulaSettings(_in_ NatEnv *env, _in_ STORAGE_EULA_SETTINGS *eula_settings,
    _out_ jobject jEulaSettings)
{
    STATUS status = ERROR;
    JNI_EULA_SETTINGS_REF jni_eula_settings = NULLVAL;

    if (jEulaSettings != 0)
    {
        jni_eula_settings = (JNI_EULA_SETTINGS_REF)NAT_GET_OBJREF(env,jEulaSettings);
        NAT_SET_INT(env, jni_eula_settings, eulaType, eula_settings->eula_type);
        NAT_SET_INT(env, jni_eula_settings, eulaStatus, eula_settings->eula_status);
        status = OK;
    }
    return status;
}

