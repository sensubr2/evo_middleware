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
*  Task/Module Name    :  Native part of Persistent Store Module              *
*  File Name           :  NatPersistentStore.c                                *
*  Author              :  Raghu G                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with various EPG module           *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.48  $$Author:   pramodk  $$Date:   Jul 17 2007 20:18:54  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "stdio.h"
#include "stdlib.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "appmgr.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CASM specific headers */
#include "apicagen.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "favourites.h"
#include "profile.h"
#include "onsim.h"
#include "cablescan.h"
#include "blocked.h"
#include "autofav.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "wishlist.h"
#include "biss.h"

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /* FEATURE_AUTO_STANDBY */
#include "timebasedblock.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "applog.h"

/* VMEngine Native includes */
#include "natsi.h"
#include "natlocator.h"
#include "natservicequery.h"
#include "nattransportstream.h"
#include "natpersistentstore.h"
#include "natutil.h"
#include "natbiss.h"
#include "jni.h"
#include "blocked.h"
#include "xtvsim.h"
#include "xtvcontrol.h"
#include "hd/nathd.h"
#include "com_nds.h"
#include "nds_comm.h"

#define EPGE_DBG(params)

/* Static methods */
#define	SLOT_NOT_UPDATED	0
#define	SLOT_UPDATED		1
/* HD */
#ifdef FEATURE_HDSUPPORT
#define RESOLUTION_MASK		0xF0
#define REFRESH_RATE_MASK	0x0F
#endif /* FEATURE_HDSUPPORT */

#define GET_IP_PARAMETERS (0)
#define SET_IP_PARAMETERS (1)

#define AUTO_STANDBY_TIME_STRING_LENGTH	(4)
#define TIME_STRING_LENGTH	(4)
#define MINUTES_PER_HALFHOUR (30L)

#define GET_LNB_CONNNECTION_CONFIG (0)
#define SET_LNB_CONNNECTION_CONFIG (1)
#define IS_SINGLE_IF_SUPPORTED (EPGE_NV_IP_CONFIG == 1)

static NatEnv * gEnv = NULL;


static jobject f_viewing_time_info_callback_obj = 0;
static NAT_METHOD f_viewing_time_info_callback_meth = NULLVAL;
static void NotifyJava_UserManagerViewingTimeInfo(_in_ USHORT status);

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
static STATUS SerialiseUpnpDeviceSettings(_in_ NatEnv *env,
    _in_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings,
    _in_out_ jobject jObjUpnpSettings);

static STATUS DeSerialiseUpnpDeviceSettings(_in_ NatEnv *env,
    _in_ jobject jObjUpnpSettings,
    _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings);
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

static STATUS DeSerialiseLNBConnectionConfig(_in_ NatEnv *env,
    _out_ STORAGE_LNB_CONNECTION_CONFIG_INFO *connection_config,
    _in_ jobject jObjLNBConnectionConfig);

static STATUS SerialiseLNBConnectionConfig(_in_ NatEnv *env,
    _in_ STORAGE_LNB_CONNECTION_CONFIG_INFO *connection_config,
    _out_ jobject jObjLNBConnectionConfig);

static STATUS DeserialiseSDOSDSafeArea(_in_ NatEnv* env, _in_ jobject jSDOSDSafeAreaObj,
    _out_ STORAGE_SD_OSD_SAFE_AREA *osd_area);

static STATUS SerialiseSDOSDSafeArea(_in_ NatEnv *env, _out_ jobject jSDOSDSafeAreaObj,
    _in_ const STORAGE_SD_OSD_SAFE_AREA *osd_area);

static STATUS SerializeViewingTimeInfo(_in_ NatEnv *env, _in_ const VIEWING_TIME_INFO *viewing_time_info,
    _out_ jobject jViewingTimeInfo);

static STATUS DeSerializeViewingTimeInfo(_in_ NatEnv *env, _out_ VIEWING_TIME_INFO *viewing_time_info,
    _in_ jobject jViewingTimeInfo);

#ifdef FEATURE_EPG_ADS
static void SerialiseAdConfig (_in_ NatEnv *env, _in_ const STORAGE_EPG_ADS_CONFIG* epgAdsConfig,
    _out_ jobject  jAdConfigObj);
static STATUS DeSerialiseAdConfig(_in_ NatEnv *env, _out_ STORAGE_EPG_ADS_CONFIG* adConfig, _in_ jobject  jAdConfigObj);
#endif

#ifdef FEATURE_TIME_BASED_BLOCK
/* Serialisation functions */
static STATUS SerializeTimeBasedBockConfig(_in_ NatEnv *env , _in_ const STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,
    _in_ jobject jObjTimeBasedBlockConfig);

static STATUS DeSerializeTimeBasedBockConfig(_in_ NatEnv *env, _in_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,
    _out_ jobject jObjTimeBasedBlockConfig);
#endif/*FEATURE_TIME_BASED_BLOCK*/

static STATUS SerialiseHouseholdInfo(_in_ NatEnv *env, _out_ jobject jHouseHoldObj, _in_ STORAGE_HOUSEHOLD_INFO *hh_info);

#ifdef FEATURE_PERIODIC_REBOOT
static STATUS SerialisePeriodicRebootInfo(_in_ NatEnv *env, _out_ jobject jPeriodicRebootObj, _in_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info);
#endif

/* Converts a  PERSISTENT_AUDIO_CONTROL structure to JNI_AUDIO_CONTROL type */

static STATUS
    SerialiseAudioControl (_in_ NatEnv*env, _in_ const PERSISTENT_AUDIO_CONTROL* audioControl, _in_ jobject jAudioControlObject)
    {
        STATUS  status  =   ERROR;
        USHORT  idx   =   0;
        UBYTE   length  =   0;
        UBYTE   lang[LANG_CODE_STR_LEN+1] = {0};
        JNI_AUDIO_CONTROL_REF jAudioControlObjectPtr = NULLVAL;
        jstring jtempPrefLang = 0;
        jobjectArray tempPrefAudioLang = 0;

	    jAudioControlObjectPtr =  (JNI_AUDIO_CONTROL_REF)NAT_GET_OBJREF(env, jAudioControlObject);
        if ((audioControl != NULL) && (jAudioControlObjectPtr != NULLVAL))
        {
            NAT_SET_INT(env, jAudioControlObjectPtr, muteEnabled, (jint) audioControl->muteEnabled);
            NAT_SET_INT(env, jAudioControlObjectPtr, volume, (jint) audioControl->volumeLevel);
            NAT_SET_INT(env, jAudioControlObjectPtr, defaultDelay, (jint) audioControl->defaultDelay);
            NAT_SET_INT(env, jAudioControlObjectPtr, defaultVolume, (jint) audioControl->defaultVolumeLevel);
            NAT_SET_INT(env, jAudioControlObjectPtr, audioRouting, (jint) (jint)audioControl->audioRouting);
            NAT_SET_INT(env, jAudioControlObjectPtr, audioDeviceType, (jint)audioControl->audioDeviceType);		
            NAT_SET_INT(env, jAudioControlObjectPtr, inputAudioPreference, (jint)audioControl->inputAudioPreference);

            tempPrefAudioLang = NAT_GET_OBJECT(env, jAudioControlObjectPtr, prefAudioLang, "[Ljava/lang/String;");
            /* Getting output object array size */
           length = (UBYTE)NAT_GET_ARRAY_LEN(env, tempPrefAudioLang);

            /* Copy all event data in output object array */
            for (idx = 0; (idx < length) && (idx < MAX_AUDIO_PREF_LANG) ; idx++)
            {
                lang[0] =   audioControl->prefAudioLang[idx].lang[0];
                lang[1] =   audioControl->prefAudioLang[idx].lang[1];
                lang[2] =   audioControl->prefAudioLang[idx].lang[2];
                lang[3] =   '\0';

                jtempPrefLang = JavaStringFromCByteArray(env, (UBYTE *) lang);
                jAudioControlObjectPtr = (JNI_AUDIO_CONTROL_REF) NAT_GET_OBJREF(env, jAudioControlObject);
                NAT_SET_OBJECTARRAY_ELEMENT(env, tempPrefAudioLang, idx, jtempPrefLang);
            }
            status = OK;
        }
        return status;
    }

/* Converts a JNI_AUDIO_CONTROL structure to PERSISTENT_AUDIO_CONTROL type */

static STATUS
    DeSerialiseAudioControl (_in_ NatEnv *env, _in_ const JNI_AUDIO_CONTROL_REF jAudioControlObject, _out_ PERSISTENT_AUDIO_CONTROL* audioControl)
    {
        STATUS status = ERROR;
        USHORT  idx   =   0;
        UBYTE   length  =   0;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};
        jobjectArray tempPrefAudioLang = 0;

        if ((audioControl != NULL) && (jAudioControlObject != NULLVAL))
        {
            audioControl->commitMask = (UBYTE)NAT_GET_INT(env, jAudioControlObject, commitMask);
            audioControl->muteEnabled = (UBYTE)NAT_GET_INT(env, jAudioControlObject, muteEnabled);
            audioControl->volumeLevel = (USHORT)NAT_GET_INT(env, jAudioControlObject, volume);
            audioControl->defaultDelay = (USHORT)NAT_GET_INT(env, jAudioControlObject, defaultDelay);
            audioControl->defaultVolumeLevel = (USHORT)NAT_GET_INT(env, jAudioControlObject, defaultVolume);
            audioControl->audioRouting        =  (UBYTE)NAT_GET_INT(env, jAudioControlObject, audioRouting);
            audioControl->audioDeviceType = (DIGITAL_AUDIO_DEVICE)NAT_GET_INT(env, jAudioControlObject, audioDeviceType);
            audioControl->inputAudioPreference = (UBYTE)NAT_GET_INT(env, jAudioControlObject, inputAudioPreference);

            tempPrefAudioLang = (jobjectArray)NAT_GET_OBJECT(env, jAudioControlObject, prefAudioLang, "[Lcom/nds/lang/Object;");
            /* Getting output object array size */
            length = (UBYTE)NAT_GET_ARRAY_LEN(env, tempPrefAudioLang);
            /* Copy all event data in output object array */
            for (idx = 0; (idx < length) && (idx < MAX_AUDIO_PREF_LANG) ; idx++)
            {
                /* create c ubyte array from the java string */
            JavaStringToCUBYTEArray(env,NAT_GET_OBJECTARRAY_ELEMENT(env, tempPrefAudioLang, idx), (UBYTE *) lang, LANG_CODE_STR_LEN) ;

                    /* populate the audioControl Persistent store structure */
                    if (lang != NULL)
                    {
                        audioControl->prefAudioLang[idx].lang[0]  =   lang[0];
                        audioControl->prefAudioLang[idx].lang[1]  =   lang[1];
                        audioControl->prefAudioLang[idx].lang[2]  =   lang[2];
                        status = OK;
                    }
                }

        }
        return status;
    }

static STATUS
    DeSerialiseLNBConnectionConfig(_in_ NatEnv *env, _out_ STORAGE_LNB_CONNECTION_CONFIG_INFO *connection_config,_in_ jobject jObjLNBConnectionConfig)
    {
        STATUS status = ERROR;
        JNI_LNB_CONNECTION_CONFIG_REF jni_lnb_connection_config = NULLVAL;

        jni_lnb_connection_config = (JNI_LNB_CONNECTION_CONFIG_REF)NAT_GET_OBJREF(env, jObjLNBConnectionConfig);
        if (NULLVAL != jni_lnb_connection_config)
        {
            connection_config->connection_type = (USHORT)NAT_GET_INT(env, jni_lnb_connection_config, lnbConnectionType);
            connection_config->are_tuners_looped = (UBYTE)NAT_GET_BOOLEAN(env,jni_lnb_connection_config,areTunersLoopedThrough);
            status = OK;
        }
        return status;
    }

static STATUS
    SerialiseLNBConnectionConfig(_in_ NatEnv * env,_in_ STORAGE_LNB_CONNECTION_CONFIG_INFO * connection_config,_out_ jobject jObjLNBConnectionConfig)
    {
        STATUS status = ERROR;
        JNI_LNB_CONNECTION_CONFIG_REF jni_lnb_connection_config = NULLVAL;

        jni_lnb_connection_config = (JNI_LNB_CONNECTION_CONFIG_REF)NAT_GET_OBJREF(env,jObjLNBConnectionConfig);
        if (NULLVAL != jni_lnb_connection_config)
        {
            NAT_SET_INT(env, jni_lnb_connection_config, lnbConnectionType,(jint)(connection_config->connection_type));
            NAT_SET_BOOLEAN(env,jni_lnb_connection_config,areTunersLoopedThrough,(jboolean)(connection_config->are_tuners_looped));
            status = OK;
        }
        return status;
    }

#ifdef FEATURE_AUTO_STANDBY
/* Converts a PERSISTENT_AUTO_STANDBY_CONTROL structure to JNI_AUTO_STANDBY_CONTROL type */

static STATUS
    SerialiseAutoStandbyControl (_in_ NatEnv *env, _in_ const PERSISTENT_AUTO_STANDBY_CONTROL* autoStandbyControl, _in_ jobject jAutoStandbyControlObject)
    {
    STATUS  status  =   ERROR;
    UBYTE   startTimeString[AUTO_STANDBY_TIME_STRING_LENGTH + 1] = {0};
    UBYTE   endTimeString[AUTO_STANDBY_TIME_STRING_LENGTH + 1] = {0};
    JNI_AUTO_STANDBY_CONTROL_REF jni_Auto_Standby_Control = NULLVAL;
    jstring   jTempEndTime = 0;
    jstring   jTempStartTime = 0;

    jni_Auto_Standby_Control=(JNI_AUTO_STANDBY_CONTROL_REF) NAT_GET_OBJREF(env, jAutoStandbyControlObject);

    if ((autoStandbyControl != NULL) && (jni_Auto_Standby_Control != NULLVAL))
    {
        sprintf((char *)startTimeString, "%04d", autoStandbyControl->operatingStartTime);
        sprintf((char *)endTimeString, "%04d", autoStandbyControl->operatingEndTime);

            NAT_SET_INT(env, jni_Auto_Standby_Control, autoStandbyMode, (jint) autoStandbyControl->autoStandbyMode);
            NAT_SET_INT(env, jni_Auto_Standby_Control, inactivePeriod, (jint) autoStandbyControl->inactivePeriod);
            NAT_SET_INT(env, jni_Auto_Standby_Control, warningPeriod, (jint) autoStandbyControl->warningPeriod);

            jTempEndTime = JavaStringFromCByteArray(env, (UBYTE *) endTimeString);
            jni_Auto_Standby_Control=(JNI_AUTO_STANDBY_CONTROL_REF) NAT_GET_OBJREF(env, jAutoStandbyControlObject);
            if (NULLVAL != jni_Auto_Standby_Control)
            {
                NAT_SET_OBJECT(env, jni_Auto_Standby_Control, operatingEndTime, "Ljava/lang/String;", jTempEndTime);
            }
            jTempStartTime = JavaStringFromCByteArray(env, (UBYTE *) startTimeString);
            jni_Auto_Standby_Control=(JNI_AUTO_STANDBY_CONTROL_REF) NAT_GET_OBJREF(env, jAutoStandbyControlObject);
            if (NULLVAL != jni_Auto_Standby_Control)
            {
                NAT_SET_OBJECT(env, jni_Auto_Standby_Control, operatingStartTime, "Ljava/lang/String;", jTempStartTime);
            }
        status = OK;
    }

    return status;

    }

/* Converts a JNI_AUTO_STANDBY_CONTROL structure to PERSISTENT_AUTO_STANDBY_CONTROL type */

static STATUS
    DeSerialiseAutoStandbyControl (_in_ NatEnv *env, _in_ const JNI_AUTO_STANDBY_CONTROL_REF jAutoStandbyControlObject, _out_ PERSISTENT_AUTO_STANDBY_CONTROL* autoStandbyControl)
    {
	STATUS	status = ERROR;
	UBYTE	startTimeString[AUTO_STANDBY_TIME_STRING_LENGTH + 1] = {0};
	UBYTE	endTimeString[AUTO_STANDBY_TIME_STRING_LENGTH + 1] = {0};
	ULONG	startTime = 0;
	ULONG	endTime = 0;

    if ((autoStandbyControl != NULL) && (jAutoStandbyControlObject != NULLVAL))
	{
	JavaStringToCUBYTEArray(env,
                        NAT_GET_OBJECT(env, jAutoStandbyControlObject, operatingStartTime, "Ljava/lang/String;"),
						(UBYTE *) startTimeString,
						AUTO_STANDBY_TIME_STRING_LENGTH + 1) ;
	JavaStringToCUBYTEArray(env,
                        NAT_GET_OBJECT(env, jAutoStandbyControlObject, operatingEndTime, "Ljava/lang/String;"),
						(UBYTE *) endTimeString,
						AUTO_STANDBY_TIME_STRING_LENGTH + 1) ;

		ENGAPIAppbaseAtoi(startTimeString, &startTime);
		ENGAPIAppbaseAtoi(endTimeString, &endTime);

		autoStandbyControl->autoStandbyMode			=
                (UBYTE)NAT_GET_INT(env, jAutoStandbyControlObject, autoStandbyMode);
		autoStandbyControl->inactivePeriod			=
                (USHORT)NAT_GET_INT(env, jAutoStandbyControlObject, inactivePeriod);
		autoStandbyControl->warningPeriod			=
                (UBYTE) NAT_GET_INT(env, jAutoStandbyControlObject, warningPeriod);
		autoStandbyControl->operatingEndTime			=
				(USHORT) endTime;
		autoStandbyControl->operatingStartTime		=
				(USHORT) startTime;

		status = OK;
	}
	return status;
    }


#endif /*FEATURE_AUTO_STANDBY*/

/* Converts a PERSISTENT_LOCALE_CONTROL structure to JNI_LOCALE_CONTROL type */

static STATUS
    SerialiseLocaleControl (_in_ NatEnv *env, _in_ const PERSISTENT_LOCALE_CONTROL* localeControl, _in_ jobject jLocaleControlObject)
    {
        STATUS  status  =   ERROR;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};
        JNI_LOCALE_CONTROL_REF jniLocal_Control = NULLVAL;
        jstring jTempBoxLang = 0;

        jniLocal_Control =( JNI_LOCALE_CONTROL_REF) NAT_GET_OBJREF(env,jLocaleControlObject);

        if ((localeControl != NULL) && (jniLocal_Control != NULLVAL))
        {
            lang[0] =   localeControl->boxLanguage.lang[0];
            lang[1] =   localeControl->boxLanguage.lang[1];
            lang[2] =   localeControl->boxLanguage.lang[2];
            lang[3] = '\0';

            jTempBoxLang = JavaStringFromCByteArray (env, (UBYTE*) lang);
            jniLocal_Control =( JNI_LOCALE_CONTROL_REF) NAT_GET_OBJREF(env,jLocaleControlObject);
            if (NULLVAL != jniLocal_Control)
            {
                NAT_SET_OBJECT(env, jniLocal_Control, boxLanguage, "Ljava/lang/String;", jTempBoxLang);
                NAT_SET_INT(env, jniLocal_Control, timeZoneOffset,(jint) localeControl->timeZoneOffset);
                NAT_SET_INT(env, jniLocal_Control, regionID, (jint) localeControl->regionID);
            }
            status = OK;
        }
        return status;

    }

/* Converts a JNI_LOCALE_CONTROL structure to PERSISTENT_LOCALE_CONTROL type */

static STATUS
    DeSerialiseLocaleControl (_in_ NatEnv *env, _in_ const JNI_LOCALE_CONTROL_REF jLocaleControlObject, _out_ PERSISTENT_LOCALE_CONTROL* localeControl)
    {
        STATUS  status  =   ERROR;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};

        if (localeControl != NULL)
        {

            localeControl->timeZoneOffset   =   (SHORT)NAT_GET_INT(env, jLocaleControlObject, timeZoneOffset);
            localeControl->regionID         =   (USHORT)NAT_GET_INT(env, jLocaleControlObject, regionID);

             JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jLocaleControlObject, boxLanguage, "Ljava/lang/String;"), (UBYTE *) lang, LANG_CODE_STR_LEN) ;

            if (lang != NULL)
            {
                localeControl->boxLanguage.lang[0]  =   lang[0];
                localeControl->boxLanguage.lang[1]  =   lang[1];
                localeControl->boxLanguage.lang[2]  =   lang[2];
                status = OK;
            }
        }
        return status;
    }

#ifdef FEATURE_PSTN_CALLBACK
/* Converts a PERSISTENT_MODEM_CONTROL structure to JNI_MODEM_CONTROL type */

static STATUS
    SerialiseModemControl (_in_ NatEnv *env, _in_ const PERSISTENT_MODEM_CONTROL* modemControl, _in_ jobject jModemControlObject)
    {
        STATUS  status      =   ERROR;
        JNI_MODEM_CONTROL_REF jni_modem_control    = NULLVAL;
        jbyteArray jTempPrefix = 0;
        jbyteArray jTempPhoneNumber = 0;

        jni_modem_control = (JNI_MODEM_CONTROL_REF) NAT_GET_OBJREF(env,jModemControlObject);

        if ((modemControl != NULL) && (jni_modem_control != NULLVAL))
        {
            NAT_SET_INT(env, jni_modem_control, waitTime, (jint)modemControl->waitTime);
            NAT_SET_INT(env, jni_modem_control, detectTime, (jint)modemControl->detectTime);
            NAT_SET_INT(env, jni_modem_control, lossTime,  (jint)modemControl->lossTime);
            if(modemControl->modemSupported)
            {
                NAT_SET_INT(env, jni_modem_control, modemSupported, (jint)1);
            }
            NAT_SET_INT(env, jni_modem_control, dialToneMode, (jint)modemControl->dialToneMode);

            jTempPrefix = JavaByteArrayFromCDataArray (env, (UBYTE*)modemControl->prefix, MAX_PREFIX_LEN);
            jni_modem_control = (JNI_MODEM_CONTROL_REF) NAT_GET_OBJREF(env,jModemControlObject);
            if (NULLVAL != jni_modem_control)
            {
                NAT_SET_OBJECT(env, jni_modem_control, prefix, "[B", jTempPrefix);
            }
            jTempPhoneNumber = JavaByteArrayFromCDataArray (env, (UBYTE*)modemControl->telephoneNumber,(TELEPHONE_NUMBER_SIZE));
            jni_modem_control = (JNI_MODEM_CONTROL_REF) NAT_GET_OBJREF(env,jModemControlObject);
            if (NULLVAL != jni_modem_control)
            {
                NAT_SET_OBJECT(env, jni_modem_control, phoneNumber, "[B", jTempPhoneNumber);
            }
            status = OK;
        }
        return status;

    }

/* Converts a JNI_MODEM_CONTROL structure to PERSISTENT_MODEM_CONTROL type */

static STATUS
    DeSerialiseModemControl (_in_ NatEnv *env, _in_ const JNI_MODEM_CONTROL_REF jModemControlObject, _out_ PERSISTENT_MODEM_CONTROL* modemControl)
    {
        STATUS  status      =   ERROR;

        if (modemControl != NULL)
        {
            modemControl->waitTime      =   (UBYTE) NAT_GET_INT(env, jModemControlObject, waitTime);
            modemControl->detectTime    =   (UBYTE)NAT_GET_INT(env, jModemControlObject, detectTime);
            modemControl->lossTime      =   (UBYTE)NAT_GET_INT(env, jModemControlObject, lossTime);
            if(NAT_GET_INT(env, jModemControlObject, modemSupported) == 1)
            {
                modemControl->modemSupported = NAT_TRUE;
            }
            else
            {
                modemControl->modemSupported = NAT_FALSE;
            }

            modemControl->dialToneMode  =   (USHORT)NAT_GET_INT(env, jModemControlObject, dialToneMode);

            JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jModemControlObject, prefix, "[B"), (UBYTE*)modemControl->prefix, MAX_PREFIX_LEN) ;
            JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jModemControlObject, phoneNumber, "[B"), (UBYTE*)modemControl->telephoneNumber, (TELEPHONE_NUMBER_SIZE));
			status = OK;
        }
        return status;
    }
#endif /* FEATURE_PSTN_CALLBACK */

/* Converts a PERSISTENT_OSD_CONTROL structure to JNI_OSD_CONTROL type */

static STATUS
    SerialiseOSDControl (_in_ NatEnv *env, _in_ const PERSISTENT_OSD_CONTROL* osdControl, _in_ jobject jOSDControlObject)
    {
        STATUS  status  =   ERROR;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};
        JNI_OSD_CONTROL_REF jniOSDControl = NULLVAL;
        jobjectArray tempdisplayPrefLang = 0;
    	jstring jtempPrefLang = 0;
		UBYTE length = 0;
		UBYTE count = 0;
        jstring jTempDispLang = 0;
        jstring jTempCaLang = 0;
        jstring jTempCustomLang = 0;

        jniOSDControl=(JNI_OSD_CONTROL_REF) NAT_GET_OBJREF(env,jOSDControlObject);

        if ((osdControl != NULL) && (jniOSDControl != NULLVAL))
        {
            NAT_SET_INT(env, jniOSDControl, channelBannerTimeSecs, osdControl->channelBannerTimeSecs);
            NAT_SET_INT(env, jniOSDControl, eventReminderNotificationTime, osdControl->eventReminderNotificationTimeSecs);
            NAT_SET_INT(env, jniOSDControl, onScreenLanguages, osdControl->onScreenLanguages);

            SerialiseSDOSDSafeArea(env, NAT_GET_OBJECT(env, jniOSDControl, recArea, "Ljava/awt/Rectangle;"), &(osdControl->osd_area));            
            tempdisplayPrefLang = NAT_GET_OBJECT(env, jniOSDControl, preferredDisplayLanguage, "[Ljava/lang/String;");
            length = (UBYTE)NAT_GET_ARRAY_LEN(env, tempdisplayPrefLang);

            for (count = 0; (count < length) && (count < EPGE_NV_MAX_EPG_PREF_LANG) ; count++)
		{
			 lang[0] =	 osdControl->preferredDisplayLanguage[count].lang[0];
			 lang[1] =	 osdControl->preferredDisplayLanguage[count].lang[1];
			 lang[2] =	 osdControl->preferredDisplayLanguage[count].lang[2];
			 lang[3] =	 '\0';

			 jtempPrefLang = JavaStringFromCByteArray(env, (UBYTE *) lang);
			 jniOSDControl = (JNI_OSD_CONTROL_REF) NAT_GET_OBJREF(env, jOSDControlObject);
			 NAT_SET_OBJECTARRAY_ELEMENT(env, tempdisplayPrefLang, count, jtempPrefLang);
		}

            lang[0] =   osdControl->displayLanguage.lang[0];
            lang[1] =   osdControl->displayLanguage.lang[1];
            lang[2] =   osdControl->displayLanguage.lang[2];
            lang[3] = '\0';

            jTempDispLang = JavaStringFromCByteArray (env, (UBYTE*) lang);
            jniOSDControl=(JNI_OSD_CONTROL_REF) NAT_GET_OBJREF(env,jOSDControlObject);
            if (NULLVAL != jniOSDControl)
            {
                NAT_SET_OBJECT(env, jniOSDControl, displayLanguage, "Ljava/lang/String;", jTempDispLang);
            }
            lang[0] =   osdControl->caLanguage.lang[0];
            lang[1] =   osdControl->caLanguage.lang[1];
            lang[2] =   osdControl->caLanguage.lang[2];
            lang[3] = '\0';

            jTempCaLang = JavaStringFromCByteArray (env, (UBYTE*) lang);
            jniOSDControl=(JNI_OSD_CONTROL_REF) NAT_GET_OBJREF(env,jOSDControlObject);
            if (NULLVAL != jniOSDControl)
            {
                NAT_SET_OBJECT(env, jniOSDControl, caLanguage, "Ljava/lang/String;", jTempCaLang);
            }

            if (osdControl->customOSDLanguage.lang[0] != 0)
            {
                lang[0] =   osdControl->customOSDLanguage.lang[0];
                lang[1] =   osdControl->customOSDLanguage.lang[1];
                lang[2] =   osdControl->customOSDLanguage.lang[2];
                lang[3] = '\0';

                jTempCustomLang = JavaStringFromCByteArray (env, (UBYTE*) lang);
                jniOSDControl=(JNI_OSD_CONTROL_REF) NAT_GET_OBJREF(env,jOSDControlObject);
                if (NULLVAL != jniOSDControl)
                {
                    NAT_SET_OBJECT(env, jniOSDControl, customOSDLanguage, "Ljava/lang/String;", jTempCustomLang);
                }
            }
            status = OK;
        }
        return status;
    }

/* Converts a JNI_OSD_CONTROL structure to type PERSISTENT_OSD_CONTROL */

static STATUS
    DeSerialiseOSDControl (_in_ NatEnv *env, _in_ const jobject jOSDControlObject, _out_ PERSISTENT_OSD_CONTROL* osdControl)
    {
        STATUS  status  =   ERROR;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};
        JNI_OSD_CONTROL_REF jniOSDControl = NULLVAL;
        jstring tempDisplayLanguage = 0;
        jstring tempCaLanguage = 0;
        USHORT	count   =   0;
        UBYTE   length  =   0;
        jobjectArray tempPrefdisplayLang = 0;
        jstring customOSDLang = 0;

        if (osdControl != NULL)
        {
            jniOSDControl = (JNI_OSD_CONTROL_REF) NAT_GET_OBJREF(env,jOSDControlObject);
            if (jniOSDControl != NULLVAL)
            {
                osdControl->commitMask = (UBYTE)NAT_GET_INT(env, jniOSDControl, commitMask);
                osdControl->channelBannerTimeSecs = (USHORT)NAT_GET_INT(env, jniOSDControl, channelBannerTimeSecs);
                osdControl->eventReminderNotificationTimeSecs = (USHORT)NAT_GET_INT(env, jniOSDControl, eventReminderNotificationTime);                
                tempPrefdisplayLang = NAT_GET_OBJECT(env, jniOSDControl, preferredDisplayLanguage, "[Lcom/nds/lang/Object;");
			   /* Getting output object array size */
			   length = (UBYTE)NAT_GET_ARRAY_LEN(env, tempPrefdisplayLang);
			   /* Copy all event data in output object array */
			   for (count = 0; (count < length) && (count < EPGE_NV_MAX_EPG_PREF_LANG) ; count++)
			   {
				   /* create c ubyte array from the java string */
				   JavaStringToCUBYTEArray(env,NAT_GET_OBJECTARRAY_ELEMENT(env, tempPrefdisplayLang, count), (UBYTE *) lang, LANG_CODE_STR_LEN) ;

				   /* populate the audioControl Persistent store structure */
				   if (lang != NULL)
				   {
					   osdControl->preferredDisplayLanguage[count].lang[0] =	lang[0];
					   osdControl->preferredDisplayLanguage[count].lang[1] =	lang[1];
					   osdControl->preferredDisplayLanguage[count].lang[2] =	lang[2];
					   status = OK;
				   }
				}

                tempDisplayLanguage = NAT_GET_OBJECT(env, jniOSDControl, displayLanguage, "Ljava/lang/String;");
                if(tempDisplayLanguage != 0)
                {
                    JavaStringToCUBYTEArray(env, tempDisplayLanguage , (UBYTE *) lang, LANG_CODE_STR_LEN) ;
                    if (lang != NULL)
                    {
                        osdControl->displayLanguage.lang[0] =   lang[0];
                        osdControl->displayLanguage.lang[1] =   lang[1];
                        osdControl->displayLanguage.lang[2] =   lang[2];
                        status = OK;
                    }
                }

                tempCaLanguage = NAT_GET_OBJECT(env, jniOSDControl, caLanguage, "Ljava/lang/String;");
                if(tempCaLanguage)
                {
                    JavaStringToCUBYTEArray(env, tempCaLanguage, (UBYTE *) lang, LANG_CODE_STR_LEN) ;
                    if (lang != NULL)
                    {
                        osdControl->caLanguage.lang[0] = lang[0];
                        osdControl->caLanguage.lang[1] = lang[1];
                        osdControl->caLanguage.lang[2] = lang[2];
                    }
                }

                customOSDLang = NAT_GET_OBJECT(env, jniOSDControl, customOSDLanguage, "Ljava/lang/String;");
                if (customOSDLang)
                {
                    JavaStringToCUBYTEArray(env, customOSDLang, (UBYTE *)lang, LANG_CODE_STR_LEN) ;
                    if (lang != NULL)
                    {
                        osdControl->customOSDLanguage.lang[0] = lang[0];
                        osdControl->customOSDLanguage.lang[1] = lang[1];
                        osdControl->customOSDLanguage.lang[2] = lang[2];
                    }
                }
                status |= DeserialiseSDOSDSafeArea(env, NAT_GET_OBJECT(env, jniOSDControl,
                                    recArea, "Ljava/awt/Rectangle;"), &(osdControl->osd_area));
            }
        }
        return status;
    }

/* Converts a APPMGR_SCREENSAVER_SETTINGS structure to JNI_SCREENSAVER_SETTINGS structure. */

static STATUS SerialiseScreenSaverSettings (_in_ NatEnv *env, _in_ const APPMGR_SCREENSAVER_SETTINGS* screensaver_settings,
                _out_ JNI_SCREENSAVER_SETTINGS_REF jni_ss_settings)
{
    STATUS status = ERROR;

    if (jni_ss_settings != NULLVAL && screensaver_settings != NULL)
    {
        NAT_SET_INT(env, jni_ss_settings, isEnabled, screensaver_settings->is_enabled);
        NAT_SET_INT(env, jni_ss_settings, timeoutDuration, screensaver_settings->time_out);
        NAT_SET_INT(env, jni_ss_settings, screenSaverType, screensaver_settings->screensaver_type);

        status = OK;
    }
    return status;

}

/* Converts a JNI_SCREENSAVER_SETTINGS structure to APPMGR_SCREENSAVER_SETTINGS structure.*/

static STATUS DeSerialiseScreenSaverSettings (_in_ NatEnv *env, _in_ const JNI_SCREENSAVER_SETTINGS_REF jni_ss_settings,
                _out_ APPMGR_SCREENSAVER_SETTINGS* screensaver_settings)
{
    STATUS status = ERROR;

    if (jni_ss_settings != NULLVAL && screensaver_settings != NULL)
    {
        screensaver_settings->is_enabled = (UBYTE)NAT_GET_INT(env, jni_ss_settings, isEnabled);
        screensaver_settings->time_out = (UBYTE)NAT_GET_INT(env, jni_ss_settings, timeoutDuration);
        screensaver_settings->screensaver_type = (UBYTE)NAT_GET_INT(env, jni_ss_settings, screenSaverType);
        screensaver_settings->commit_mask = (UBYTE)NAT_GET_INT(env, jni_ss_settings, commitMask);

        status = OK;
    }

    return status;
}

/* Converts a PERSISTENT_VIDEO_CONTROL structure to JNI_VIDEO_CONTROL type */

static STATUS
    SerialiseVideoControl (_in_ NatEnv *env, _in_ const PERSISTENT_VIDEO_CONTROL* videoControl, _in_ jobject jobjVideoControlObject)
    {
        STATUS  status  =   ERROR;
        USHORT  idx   =   0;
        UBYTE   length  =   0;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};

        JNI_VIDEO_CONTROL_REF jVideoControlObject = NULLVAL;
        jstring jtempLang = 0;
        jobjectArray tempSubtitleLang = 0;

        jVideoControlObject = (JNI_VIDEO_CONTROL_REF)NAT_GET_OBJREF(env,jobjVideoControlObject);
        if ((videoControl != NULL) && (jVideoControlObject != NULLVAL))
        {
            NAT_SET_INT(env, jVideoControlObject, subtitleOnSameInputEnable, (jint) videoControl->subtitleOnSameInputEnable);
            NAT_SET_INT(env, jVideoControlObject, urgentMailEnable, (jint) videoControl->urgentMailEnable);
            NAT_SET_INT(env, jVideoControlObject, compositeVideoSupported, (jint) videoControl->compositeVideoSupported);
            NAT_SET_INT(env, jVideoControlObject, autoTuneBookedProgram, (jint) videoControl->autoTuneBookedProgram);
            NAT_SET_INT(env, jVideoControlObject, compositeVideoChannelMode, (jint) videoControl->compositeVideoChannelMode);
            NAT_SET_INT(env, jVideoControlObject, compositeVideoChannelNumber, (jint) videoControl->compositeVideoChannelNumber);
            NAT_SET_INT(env, jVideoControlObject, tvType, (jint) videoControl->tv_type);
            tempSubtitleLang = NAT_GET_OBJECT(env, jVideoControlObject, subtitleLang, "[Ljava/lang/String;");
            /* Getting output object array size */
            length = (UBYTE)NAT_GET_ARRAY_LEN(env, tempSubtitleLang);

            /* Copy all event data in output object array */
            for (idx = 0; (idx < length); idx++)
            {
                lang[0] =   videoControl->subtitleLang[idx].lang[0];
                lang[1] =   videoControl->subtitleLang[idx].lang[1];
                lang[2] =   videoControl->subtitleLang[idx].lang[2];
                lang[3] =   '\0';

                if(lang[0] != 0)
                {
                    jtempLang = JavaStringFromCByteArray(env, (UBYTE *) lang);
                }
                jVideoControlObject = (JNI_VIDEO_CONTROL_REF)NAT_GET_OBJREF(env,jobjVideoControlObject);
                NAT_SET_OBJECTARRAY_ELEMENT(env, tempSubtitleLang, idx, jtempLang);
                status = OK;
            }

           NAT_SET_INT(env, jVideoControlObject, videoStandardType,  (jint) videoControl->videoStandardType);
        }
        return status;
    }

/* Converts a JNI_VIDEO_CONTROL structure to PERSISTENT_VIDEO_CONTROL type */

static STATUS
    DeSerialiseVideoControl (_in_ NatEnv *env, _in_ const JNI_VIDEO_CONTROL_REF jVideoControlObject, _out_ PERSISTENT_VIDEO_CONTROL* videoControl)
    {
        STATUS  status  =   ERROR;
        USHORT  idx   =   0;
        UBYTE   length  =   0;
        UBYTE   lang[LANG_CODE_STR_LEN + 1] =   {0};
        jobjectArray tempSubtitleLang = 0;

        if ((videoControl != NULL) && (jVideoControlObject != NULLVAL))
        {
            videoControl->commitMask
                =   (USHORT) NAT_GET_INT(env, jVideoControlObject, commitMask);
            videoControl->subtitleOnSameInputEnable
                =   (UBYTE)NAT_GET_INT(env, jVideoControlObject, subtitleOnSameInputEnable);
            videoControl->urgentMailEnable
                =   (UBYTE)NAT_GET_INT(env, jVideoControlObject, urgentMailEnable);
            videoControl->compositeVideoSupported
                =   (UBYTE) NAT_GET_INT(env, jVideoControlObject, compositeVideoSupported);
            videoControl->autoTuneBookedProgram
                =   (UBYTE) NAT_GET_INT(env, jVideoControlObject, autoTuneBookedProgram);
            videoControl->compositeVideoChannelMode
                =  (CHANNEL_MODE) NAT_GET_INT(env, jVideoControlObject, compositeVideoChannelMode);
            videoControl->compositeVideoChannelNumber
                =   (UBYTE) NAT_GET_INT(env, jVideoControlObject, compositeVideoChannelNumber);

            tempSubtitleLang = NAT_GET_OBJECT(env, jVideoControlObject, subtitleLang, "[Ljava/lang/String;");
            /* Getting output object array size */
            length = (UBYTE)NAT_GET_ARRAY_LEN(env, tempSubtitleLang);
            /* Copy all event data in output object array */
            for (idx = 0; (idx < length) && (idx < MAX_AUDIO_PREF_LANG) ; idx++)
            {
                /* create c ubyte array from the java string */
            	JavaStringToCUBYTEArray(env, NAT_GET_OBJECTARRAY_ELEMENT(env, tempSubtitleLang, idx), (UBYTE *) lang, LANG_CODE_STR_LEN) ;
                    /* populate the audioControl Persistent store structure */
                    if (lang != NULL)
                    {
                        videoControl->subtitleLang[idx].lang[0]  =   lang[0];
                        videoControl->subtitleLang[idx].lang[1]  =   lang[1];
                        videoControl->subtitleLang[idx].lang[2]  =   lang[2];
                        status = OK;
                    }
                }
            videoControl->videoStandardType
                =  (VIDEO_STANDARDS) NAT_GET_INT(env, jVideoControlObject, videoStandardType);
			videoControl->tv_type
                =    (UBYTE)    NAT_GET_INT(env, jVideoControlObject, tvType);
        }
        return status;
    }

/* Converts a PERSISTENT_VIDEOGUARD_CONTROL structure to JNI_VIDEOGUARD_CONTROL type */
static STATUS
    SerialiseVideoGuardControl (_in_ NatEnv *env, _in_ const PERSISTENT_VIDEOGUARD_CONTROL* videoGuardControl, _in_ jobject jobjVideoGuardControlObject)
    {
        STATUS  status      =   ERROR;
        JNI_VIDEOGUARD_CONTROL_REF jVideoGuardControlObject = NULLVAL;
        jobjectArray jSpendingLimit = 0;
        JNI_SPENDING_LIMIT_REF jni_spending_limit  =   0;
        UBYTE  idx   =   0;
        jstring  jtempspendingLimit;

        jVideoGuardControlObject = (JNI_VIDEOGUARD_CONTROL_REF)NAT_GET_OBJREF(env,jobjVideoGuardControlObject);
		jSpendingLimit = NAT_GET_OBJECT(env, jVideoGuardControlObject, spendingLmt, "[Lcom/nds/epg/system/SpendingLimit;");

        if (videoGuardControl && jSpendingLimit)
        {
            /* Serialise SpendingLimit Object */
            for(idx= 0;idx <MAX_SPENDING_LIMIT_TYPE;idx++)
            {
                jtempspendingLimit = JavaStringFromCByteArray (env, (UBYTE *)videoGuardControl->spendingLimit[idx].spendingLimitstring);
                jVideoGuardControlObject = (JNI_VIDEOGUARD_CONTROL_REF)NAT_GET_OBJREF(env,jobjVideoGuardControlObject);
                jni_spending_limit = (JNI_SPENDING_LIMIT_REF) NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jSpendingLimit, idx));
                if(jni_spending_limit != NULLVAL)
                {
                    NAT_SET_OBJECT(env, jni_spending_limit, SpendingLimit, "Ljava/lang/String;", jtempspendingLimit);
                    NAT_SET_INT(env, jni_spending_limit, mantissa, (jint) videoGuardControl->spendingLimit[idx].spendingLimitMantissa);
                    NAT_SET_INT(env, jni_spending_limit, exponent, (jint) videoGuardControl->spendingLimit[idx].spendingLimitExponent);
                }
            }

            if (jVideoGuardControlObject != NULL)
            {
                /* Populate rest of the attributes */
	            NAT_SET_INT(env, jVideoGuardControlObject, parentalRating, videoGuardControl->parentalRating);
	            NAT_SET_INT(env, jVideoGuardControlObject, passwordStatus, videoGuardControl->passwordStatus);
#ifdef FEATURE_TIME_BASED_BLOCK
                status = SerializeTimeBasedBockConfig(env, &videoGuardControl->time_based_block_config, NAT_GET_OBJECT(env,
                    jVideoGuardControlObject, timeBasedBlockConfig, "[Lcom/nds/epg/system/TimeBasedBlockConfig;"));
#else
            status = OK;
#endif
            }
        }
        return status;
    }

/* Converts a JNI_VIDEOGUARD_CONTROL structure to PERSISTENT_VIDEOGUARD_CONTROL type */

static STATUS DeSerialiseVideoGuardControl (_in_ NatEnv *env, _in_ const JNI_VIDEOGUARD_CONTROL_REF jVideoGuardControlObject,
    _out_ PERSISTENT_VIDEOGUARD_CONTROL* videoGuardControl)
    {
        STATUS  status      =   ERROR;

        jobjectArray jSpendingLimit = 0;

        JNI_SPENDING_LIMIT_REF jni_spending_limit  =   0;
        UBYTE  idx   =   0;

        jSpendingLimit = NAT_GET_OBJECT(env, jVideoGuardControlObject, spendingLmt, "[Lcom/nds/epg/system/SpendingLimit;");
        if (videoGuardControl && jSpendingLimit)
        {
            /* Serialise SpendingLimit Object */
            for(idx= 0;idx <MAX_SPENDING_LIMIT_TYPE;idx++)
            {
                jni_spending_limit =  (JNI_SPENDING_LIMIT_REF) NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jSpendingLimit, idx));
                if (jni_spending_limit != NULL)
                {
                    JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_spending_limit, SpendingLimit, "Ljava/lang/String;"),
                    videoGuardControl->spendingLimit[idx].spendingLimitstring, EPGE_MAX_PRICE_STRING_LENGTH);
                    videoGuardControl->spendingLimit[idx].spendingLimitMantissa  =   (ULONG)NAT_GET_INT(env, jni_spending_limit, mantissa);
                    videoGuardControl->spendingLimit[idx].spendingLimitExponent  =   (BYTE)NAT_GET_INT(env, jni_spending_limit, exponent);
                }
            }

            /* Populate rest of the attributes */
            videoGuardControl->commitMask		=   (UBYTE)NAT_GET_INT(env, jVideoGuardControlObject, commitMask);
            videoGuardControl->parentalRating  	=   (UBYTE)NAT_GET_INT(env, jVideoGuardControlObject, parentalRating);
            videoGuardControl->passwordStatus  	=   (UBYTE)NAT_GET_INT(env, jVideoGuardControlObject, passwordStatus);
#ifdef FEATURE_TIME_BASED_BLOCK
            status = DeSerializeTimeBasedBockConfig( env, &videoGuardControl->time_based_block_config, NAT_GET_OBJECT(env,
                jVideoGuardControlObject,timeBasedBlockConfig, "Lcom/nds/epg/system/TimeBasedBlockConfig;"));
#else
            status = OK;
#endif
        }
        return status;
    }

#ifdef FEATURE_TIME_BASED_BLOCK
static STATUS SerializeTimeBasedBockConfig(_in_ NatEnv *env , _in_ const STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,
    _in_ jobject jObjTimeBasedBlockConfig)
{
    STATUS status = ERROR;
    JNI_TIME_BASED_BLOCK_CONFIG_REF jni_time_based_block_config = NULLVAL;

    if (0 != jObjTimeBasedBlockConfig)
    {
        jni_time_based_block_config =
            (JNI_TIME_BASED_BLOCK_CONFIG_REF)NAT_GET_OBJREF(env,jObjTimeBasedBlockConfig);
        if (NULLVAL != jni_time_based_block_config)
        {
             NAT_SET_INT(env, jni_time_based_block_config, enabled, (ULONG)time_based_block_config->enabled);
             NAT_SET_INT(env, jni_time_based_block_config, blockMode, (ULONG)time_based_block_config->block_mode);
             NAT_SET_INT(env, jni_time_based_block_config, recurrenceMode, (ULONG)time_based_block_config->recurrence_mode);
             NAT_SET_INT(env, jni_time_based_block_config, repeatDays, (ULONG)time_based_block_config->repeat_days);
             NAT_SET_INT(env, jni_time_based_block_config, startTime, time_based_block_config->start_time);
             NAT_SET_INT(env, jni_time_based_block_config, endTime, time_based_block_config->end_time);
             status = OK;
         }
    }
    return status;
}

static STATUS DeSerializeTimeBasedBockConfig(_in_ NatEnv *env, _in_ STORAGE_TIME_BASED_BLOCK_CONFIG *time_based_block_config,
    _out_ jobject jObjTimeBasedBlockConfig)
{
    STATUS status = ERROR;
    JNI_TIME_BASED_BLOCK_CONFIG_REF jni_time_based_block_config = NULLVAL;

    if (0 != jObjTimeBasedBlockConfig)
    {
        jni_time_based_block_config =
            (JNI_TIME_BASED_BLOCK_CONFIG_REF)NAT_GET_OBJREF(env, jObjTimeBasedBlockConfig);

        if (NULLVAL != jni_time_based_block_config)
        {
            time_based_block_config->enabled            = (UBYTE)NAT_GET_INT(env, jni_time_based_block_config, enabled);
            time_based_block_config->block_mode     = (UBYTE)NAT_GET_INT(env, jni_time_based_block_config, blockMode);
            time_based_block_config->recurrence_mode= (UBYTE)NAT_GET_INT(env, jni_time_based_block_config, recurrenceMode);
            time_based_block_config->repeat_days= (UBYTE)NAT_GET_INT(env, jni_time_based_block_config, repeatDays);
            time_based_block_config->start_time     = (ULONG)NAT_GET_INT(env, jni_time_based_block_config, startTime);
            time_based_block_config->end_time       = (ULONG)NAT_GET_INT(env, jni_time_based_block_config, endTime);
            status = OK;
        }
    }
    return status;
}
#endif
/* converts a USER structure to JNI_USER*/
static STATUS SerialiseUser(void *env, const USER* user, jobject jUserObj)
{
    STATUS  status  =   ERROR;
    jstring jTempString = 0;
    JNI_USER_REF   jni_user = NULLVAL;

    if(user != NULL && jUserObj!= 0)
    {
        /* copy only the user name as the user id is constant */
        jTempString  = JavaStringFromCByteArray(env, (UBYTE *) user->userName);
        jni_user = (JNI_USER_REF) NAT_GET_OBJREF(env, jUserObj);
        if(jni_user != NULLVAL )
        {
            NAT_SET_OBJECT(env,jni_user,userName,"Ljava/lang/String;",jTempString);
            NAT_SET_INT(env,jni_user,userID,user->userID);
            NAT_SET_INT(env,jni_user,surfMode,user->surf_mode);
            NAT_SET_INT(env,jni_user,commitMask,user->commit_mask);
            NAT_SET_INT(env,jni_user,parentalRating,user->parental_rating);

            status = SerializeViewingTimeInfo(env, &user->viewing_time_info, NAT_GET_OBJECT(env,
                jni_user, viewingTimeInfo, "Lcom/nds/epg/user/ViewingTimeInformation;"));
        }
    }
    return status;
}


/* converts a JNI_USER structure to USER */
static STATUS DeSerialiseUser(NatEnv  *env, USER* user, JNI_USER_REF jUserObj)
{
    STATUS status  = ERROR;

    if( user != NULL && jUserObj != NULLVAL)
    {
        JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env, jUserObj, userName, "Ljava/lang/String;"),
            (UBYTE *) user->userName, EPGE_NV_MAX_USER_NAME, ENGAPIXTVEIMGetDefaultVODAssetEncodingType()) ;
        user->userID  =   (USHORT)NAT_GET_INT(env, jUserObj, userID);
        user->surf_mode = (ULONG)NAT_GET_INT(env, jUserObj, surfMode);
        user->commit_mask = (ULONG)NAT_GET_INT(env,jUserObj,commitMask);
        user->parental_rating= (USHORT)NAT_GET_INT(env,jUserObj,parentalRating);

       status = DeSerializeViewingTimeInfo(env, &user->viewing_time_info, NAT_GET_OBJECT(env,
            jUserObj, viewingTimeInfo, "Lcom/nds/epg/user/ViewingTimeInformation;"));
    }
    return status;
}

#ifdef FEATURE_WISHLIST
/* Converts a WISH_LIST structure to JNI_WISH_LIST type */
static STATUS SerialiseWishList(_in_ NatEnv *env, _in_ jobjectArray jObjWishListItem,
                    _in_ WISH_LIST_ITEM *wish_list_item, _in_ jint jSize)
{
    STATUS status = ERROR;
    USHORT idx = 0;
    JNI_WISH_LIST_ITEM_REF jni_wish_list_item = NULLVAL;
    LOCATOR loc = {0};

    for (idx = 0; idx < jSize; idx++)
    {
        jni_wish_list_item = (JNI_WISH_LIST_ITEM_REF)NAT_GET_OBJREF(env,
            NAT_GET_OBJECTARRAY_ELEMENT(env, jObjWishListItem, idx));

        if (jni_wish_list_item != NULLVAL)
        {
            if (wish_list_item[idx].content_identifier[0] != '\0')
            {
                 status = APPBASE_GetLocatorFromCU(
                    wish_list_item[idx].content_identifier,
                        &loc);
                if (OK == status)
                {
                    NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                        NAT_GET_OBJECT(env, jni_wish_list_item, locator,
                            "Lcom/nds/epg/appbase/Locator;"),
                        &loc);
                }
                else
                {
                    break;
                }
            }
            else
            {
                status = ERROR;
                break;
            }
        }
        else
        {
            status = ERROR;
            break;
        }
    }
    return status;
}
#endif /* FEATURE_WISHLIST */

/* Converts a PERSISTENT_XTV_DISK_CONTROL structure to JNI_XTV_DISK_CONTROL type */
static STATUS
    SerialiseXTVDiskControl (_in_ NatEnv *env, _in_ const PERSISTENT_XTV_DISK_CONTROL* xtvDiskControl, _in_ jobject  jXtvDiskControl)
    {
        XSTATUS     xStatus         =   XSTATUS_ERROR;
        JNI_XTV_DISK_CONTROL_REF jni_xtvDiskControl = NULLVAL;

        jni_xtvDiskControl = (JNI_XTV_DISK_CONTROL_REF) NAT_GET_OBJREF(env,jXtvDiskControl);
        if(jni_xtvDiskControl != NULLVAL)
        {
            NAT_SET_INT(env, jni_xtvDiskControl, diskDelMode, (jint)xtvDiskControl->diskDelMode);
            NAT_SET_INT(env, jni_xtvDiskControl, diskEventConflictNotifyTime, (jint)xtvDiskControl->diskEventConflictNotifyTime);

            xStatus = OK;
        }
        return xStatus;

    }

/* Converts a JNI_XTV_DISK_CONTROL structure to PERSISTENT_XTV_DISK_CONTROL type */
static XSTATUS
    DeSerialiseXTVDiskControl (_in_ NatEnv *env, _in_ const JNI_XTV_DISK_CONTROL_REF jXtvDiskControl, _out_ PERSISTENT_XTV_DISK_CONTROL* xtvDiskControl)
    {
        XSTATUS     xStatus         =   XSTATUS_ERROR;

        if ((xtvDiskControl != NULL)&& (jXtvDiskControl != NULLVAL))
        {
            xtvDiskControl->commitMask                       = (UBYTE)NAT_GET_INT(env, jXtvDiskControl, commitMask);
            xtvDiskControl->diskDelMode                       = (UBYTE)NAT_GET_INT(env, jXtvDiskControl, diskDelMode);
            xtvDiskControl->diskEventConflictNotifyTime = (USHORT)NAT_GET_INT(env, jXtvDiskControl, diskEventConflictNotifyTime);
            xStatus = OK;
        }
        return xStatus;
    }

/* Converts a PERSISTENT_PLAYBACK_CONTROL structure to JNI_PLAYBACK_CONTROL type */
static STATUS
    SerialisePlaybackControl (_in_ NatEnv *env, _in_ const PERSISTENT_PLAYBACK_CONTROL* playback_control, _out_ jobject  jPlaybackControl)
    {
        STATUS status = ERROR;
        JNI_PLAYBACK_CONTROL_REF jni_playbackControl = NULLVAL;

        jni_playbackControl = (JNI_PLAYBACK_CONTROL_REF) NAT_GET_OBJREF(env,jPlaybackControl);
        if(jni_playbackControl != NULLVAL)
        {
            NAT_SET_INT(env, jni_playbackControl, jumpOffsetDuration, (jint)playback_control->jump_offset_duration);
            NAT_SET_INT(env, jni_playbackControl, trickplayBannerTimeout, (jint)playback_control->trickplay_banner_timeout);
            status = OK;
        }
        return status;

    }

/* Converts a JNI_PLAYBACK_CONTROL structure to PERSISTENT_PLAYBACK_CONTROL type */
static XSTATUS
    DeSerialisePlaybackControl (_in_ NatEnv *env, _in_ const JNI_PLAYBACK_CONTROL_REF jPlaybackControl, _out_ PERSISTENT_PLAYBACK_CONTROL* playback_control)
    {
        STATUS status = ERROR;

        playback_control->commitMask                          = (UBYTE)NAT_GET_INT(env, jPlaybackControl, commitMask);
        playback_control->jump_offset_duration              = (USHORT)NAT_GET_INT(env, jPlaybackControl, jumpOffsetDuration);
        playback_control->trickplay_banner_timeout         = (USHORT)NAT_GET_INT(env, jPlaybackControl, trickplayBannerTimeout);

        status = OK;

        return status;
    }

/* Converts a PERSISTENT_XTV_CONTROL structure to JNI_XTV_CONTROL type */
static STATUS
    SerialiseXTVControl (_in_ NatEnv *env, _in_ const PERSISTENT_XTV_CONTROL* xtv_control, _in_ jobject jobjXtvControlObj)
    {
        STATUS		status						=   ERROR;
        USHORT      idx						=   0;
        USHORT      length						=   0;
        UBYTE       lang[LANG_CODE_STR_LEN+1]   =   {0};

        JNI_XTV_CONTROL_REF jXtvControl            =   NULLVAL;
        jstring		jtemp_ISO639Lang			=	0;
        jobjectArray tempPvrAudioLang = 0;
		jobjectArray pvrSubtitleLang = 0;
        jXtvControl = (JNI_XTV_CONTROL_REF) NAT_GET_OBJREF(env,jobjXtvControlObj);

        if(jXtvControl != NULLVAL)
        {
            NAT_SET_INT(env, jXtvControl, rbDuration, (jint)xtv_control->rbDuration);
            NAT_SET_INT(env, jXtvControl, rbStartTime, (jint)xtv_control->rbStartTime);
            NAT_SET_INT(env, jXtvControl, ledMode, (jint)xtv_control->ledMode);
            NAT_SET_INT(env, jXtvControl, pvrAvgBitRate, (jint)xtv_control->pvrAvgBitRate);
            NAT_SET_INT(env, jXtvControl, pvrCcEnabled, (jint)xtv_control->pvrCcEnabled);
            NAT_SET_INT(env, jXtvControl, numTuners, (jint)xtv_control->numTuners);
            NAT_SET_INT(env, jXtvControl, pvrAllowedLatency, (jint)xtv_control->pvrAllowedLatency);
            NAT_SET_INT(env, jXtvControl, pvrStartRecordGuardTime, (jint)xtv_control->pvrStartRecordGuardTime);
            NAT_SET_INT(env, jXtvControl, pvrEndRecordGuardTime, (jint)xtv_control->pvrEndRecordGuardTime);

            length = xtv_control->audioLangsLength;
            length = (USHORT)length/LANG_CODE_STR_LEN;
            tempPvrAudioLang = NAT_GET_OBJECT(env, jXtvControl, pvrAudioLang, "[Ljava/lang/String;");

            /* Copy all event data in output object array  */
            for (idx = 0; (idx < length && idx < XLANGUAGES_MAX_LEN); idx++)
            {
                if (((xtv_control->pvrAudioLangs)[idx].lang[0]) != 0)
                {
                    lang[0] =   xtv_control->pvrAudioLangs[idx].lang[0];
                    lang[1] =   xtv_control->pvrAudioLangs[idx].lang[1];
                    lang[2] =   xtv_control->pvrAudioLangs[idx].lang[2];
                    lang[3] =   '\0';

                    if(NAT_GET_OBJECTARRAY_ELEMENT(env, tempPvrAudioLang, idx)!= 0)
                    {
                        jtemp_ISO639Lang = JavaStringFromCByteArray(env, (UBYTE *) lang);
                        jXtvControl = (JNI_XTV_CONTROL_REF)NAT_GET_OBJREF(env,jobjXtvControlObj);
                        if (jXtvControl != NULL)
                        {
    	                    NAT_SET_OBJECTARRAY_ELEMENT(env, tempPvrAudioLang, idx, jtemp_ISO639Lang);
                        }
                    }
                 }
             }


           length = xtv_control->subtiltleLangsLength;
           length = (USHORT)length/LANG_CODE_STR_LEN;
            if (jXtvControl != NULL)
            {
                /* Getting pointer of output object array */
        	    pvrSubtitleLang = NAT_GET_OBJECT(env, jXtvControl, pvrSubtitleLang, "[Ljava/lang/String;");
            }

            /* Copy all event data in output object array */
            for (idx = 0; (idx < length && idx < XLANGUAGES_MAX_LEN); idx++)
            {
               if ((xtv_control->pvrSubtitleLangs[idx].lang[0]) != 0)
               {
                    lang[0] =   xtv_control->pvrSubtitleLangs[idx].lang[0];
                    lang[1] =   xtv_control->pvrSubtitleLangs[idx].lang[1];
                    lang[2] =   xtv_control->pvrSubtitleLangs[idx].lang[2];
                    lang[3] =   '\0';

                    if( NAT_GET_OBJECTARRAY_ELEMENT(env, pvrSubtitleLang, idx)!= 0 )
                    {
                        jtemp_ISO639Lang = JavaStringFromCByteArray(env, (UBYTE *) lang);
                        jXtvControl = (JNI_XTV_CONTROL_REF) NAT_GET_OBJREF(env,jobjXtvControlObj);
                        if (jXtvControl != NULL)
                        {
    	                    NAT_SET_OBJECTARRAY_ELEMENT(env, pvrSubtitleLang, idx, jtemp_ISO639Lang);
                        }
                    }
                }
             }
            status = OK;
         }
         return status;
    }

/* Reads from the JNI_XTV_CONTROL structure and stores the values in XTVControl */
static STATUS
    DeSerialiseXTVControl (_in_ NatEnv *env, _in_ const JNI_XTV_CONTROL_REF jXtvControl, _out_ PERSISTENT_XTV_CONTROL* xtv_control)
    {
        STATUS		status						=   ERROR;
        USHORT      idx						=   0;
        UBYTE       lang[LANG_CODE_STR_LEN+1]   =   {0};
	    jobjectArray tempPvrAudioLang = 0;
        jobjectArray tempPvrSubtitleLang =   0;
        jobject audiolangarr_element = 0;
        jobject subtitlelangarr_element = 0;

         if(jXtvControl != NULLVAL)
        {
            xtv_control->commitMask = (USHORT)NAT_GET_INT(env, jXtvControl, commitMask);
            xtv_control->rbDuration= (LONG)NAT_GET_INT(env, jXtvControl, rbDuration);
            xtv_control->rbStartTime=(USHORT)NAT_GET_INT(env, jXtvControl, rbStartTime);
            xtv_control->ledMode= (USHORT)NAT_GET_INT(env, jXtvControl, ledMode);
            xtv_control->pvrAvgBitRate= (ULONG)NAT_GET_INT(env, jXtvControl, pvrAvgBitRate);
            xtv_control->pvrCcEnabled= (BOOLEAN)NAT_GET_INT(env, jXtvControl, pvrCcEnabled);
            xtv_control->numTuners= (ULONG)NAT_GET_INT(env, jXtvControl, numTuners);
            xtv_control->pvrAllowedLatency= (ULONG)NAT_GET_INT(env, jXtvControl, pvrAllowedLatency);
            xtv_control->pvrStartRecordGuardTime= (ULONG)NAT_GET_INT(env, jXtvControl, pvrStartRecordGuardTime);
            xtv_control->pvrEndRecordGuardTime= (ULONG)NAT_GET_INT(env, jXtvControl, pvrEndRecordGuardTime);

            tempPvrAudioLang = NAT_GET_OBJECT(env, jXtvControl, pvrAudioLang, "[Ljava/lang/String;");

            /* Getting output object array size */
            xtv_control->audioLangsLength = (USHORT)NAT_GET_ARRAY_LEN(env, tempPvrAudioLang);
            /* Copy all event data in output object array*/
          	for (idx = 0; (idx < xtv_control->audioLangsLength) && (idx < XLANGUAGES_MAX_LEN); idx++)
            {
                audiolangarr_element = NAT_GET_OBJECTARRAY_ELEMENT(env, tempPvrAudioLang, idx);
                if(audiolangarr_element != 0)
                {
                     /* create c ubyte array from the java string */
                	    JavaStringToCUBYTEArray(env,audiolangarr_element, (UBYTE *) lang, LANG_CODE_STR_LEN) ;

                    /* populate the audioControl Persistent store structure*/
                    if (lang != NULL)
                    {
                        xtv_control->pvrAudioLangs[idx].lang[0]    =   lang[0];
                        xtv_control->pvrAudioLangs[idx].lang[1]    =   lang[1];
                        xtv_control->pvrAudioLangs[idx].lang[2]    =   lang[2];

                    }
                }
                 else
                 {
                    break;
                 }
            }

            tempPvrSubtitleLang = NAT_GET_OBJECT(env, jXtvControl, pvrSubtitleLang, "[Ljava/lang/String;");

            /* Getting output object array size */
            xtv_control->subtiltleLangsLength = (USHORT)NAT_GET_ARRAY_LEN(env, tempPvrSubtitleLang);

            /* Copy all event data in output object array   */
            for (idx = 0; (idx < xtv_control->subtiltleLangsLength) && (idx < XLANGUAGES_MAX_LEN); idx++)
            {

                subtitlelangarr_element = NAT_GET_OBJECTARRAY_ELEMENT(env, tempPvrSubtitleLang, idx);

                if(subtitlelangarr_element != 0)
                {
                /* create c ubyte array from the java string */
            	    JavaStringToCUBYTEArray(env, subtitlelangarr_element, (UBYTE *) lang, LANG_CODE_STR_LEN) ;
                    /* populate the audioControl Persistent store structure  */
                    if (lang != NULL)
                    {
                        xtv_control->pvrSubtitleLangs[idx].lang[0]    =   lang[0];
                        xtv_control->pvrSubtitleLangs[idx].lang[1]    =   lang[1];
                        xtv_control->pvrSubtitleLangs[idx].lang[2]    =   lang[2];
                    }
                }
                else
                {
                    break;
                }
             }
            status = OK;
         }
         return status;
    }

#ifdef FEATURE_IP_PDL
static STATUS SerialiseOCTServerInfoDetails(NatEnv *env,
    const OCT_SERVER_INFO *server_information, jobject jOCTServerInfo)
{
    STATUS status = ERROR;
    JNI_OCT_SERVER_INFORMATION_REF jni_oct_server_information = NULLVAL;
    jstring jTempServerName = 0;
    jstring jTempPortName =0;
    jstring jLocalServerName = 0;

    if (jOCTServerInfo != 0)
    {
        jTempServerName = JavaStringFromCByteArray (env, (UBYTE *)server_information->serverName);
        jLocalServerName = NAT_SET_PERSIST_OBJECT(env,jTempServerName);

        jTempPortName = JavaStringFromCByteArray (env, (UBYTE *)server_information->portNumber);

        jni_oct_server_information = (JNI_OCT_SERVER_INFORMATION_REF)NAT_GET_OBJREF(env, jOCTServerInfo);
        if (jni_oct_server_information != NULL)
        {
            NAT_SET_OBJECT(env, jni_oct_server_information, serverName, "Ljava/lang/String;", jTempServerName);
            NAT_SET_OBJECT(env, jni_oct_server_information, portNumber, "Ljava/lang/String;", jTempPortName);
            status = OK;
        }
        NAT_CLEAR_PERSIST_OBJECT(env,jLocalServerName);
    }
    return status;
}
#endif

static STATUS
    NATPERSISTENTSTORE_DeSerialiseFavLocator (NatEnv *env, jint jSize, jobjectArray jni_fav_list_locator,
		FAV_SERVICE		*fav_service_array)
	{
		STATUS				status				= OK;
        USHORT				idx				= 0;
        JNI_FAVLIST_LOCATOR_REF obj_fav_locator    = NULLVAL;

		for(idx = 0; idx < jSize; idx++)
		{
            obj_fav_locator = (JNI_FAVLIST_LOCATOR_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jni_fav_list_locator, idx));
            if (obj_fav_locator != NULLVAL)
			{
                fav_service_array[idx].chanNum    = (USHORT)NAT_GET_INT(env, obj_fav_locator, channelNum);
                fav_service_array[idx].userID     = (UBYTE)NAT_GET_INT(env, obj_fav_locator, userID);
			}
			else
			{
				status = ERROR;
				break;
			}
		}
		return status;
	}

static STATUS NATPERSISTENTSTORE_SerialiseFavLocator(NatEnv *env, jint jSize, jobjectArray jni_fav_list_locator,
		FAV_SERVICE			*fav_service_array)
	{
		STATUS				status				= OK;
		USHORT				idx				= 0;
        JNI_FAVLIST_LOCATOR_REF obj_fav_locator    = NULLVAL;

		for(idx = 0; (idx < jSize); idx++)
		{
            obj_fav_locator = (JNI_FAVLIST_LOCATOR_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jni_fav_list_locator, idx));
            if (obj_fav_locator != NULLVAL)
			{
                NAT_SET_INT(env, obj_fav_locator, channelNum, fav_service_array[idx].chanNum);
                NAT_SET_INT(env, obj_fav_locator, userID, (USHORT)fav_service_array[idx].userID);
				status = OK;
			}
			else
			{
				status = ERROR;
				break;
			}
		}
		return status;
	}

#ifdef FEATURE_HDSUPPORT
/************** HD *******************/
static STATUS
    DeSerializeHDControl(_in_ NatEnv *env, _in_ jobject jHDControl, _out_ PERSISTENT_HD_CONTROL *hd_control)
    {
        STATUS status = ERROR;
        JNI_HD_CONTROL_REF jni_hd_control = NULLVAL;

        if((jHDControl !=0) && (hd_control != NULL))
        {
            jni_hd_control = (JNI_HD_CONTROL_REF)NAT_GET_OBJREF(env, jHDControl);
            if(jni_hd_control != NULLVAL)
            {
                hd_control->screen_horizontal_offset = (USHORT)NAT_GET_INT(env, jni_hd_control, screenHorizontalOffset);
                hd_control->screen_vertical_offset   = (USHORT)NAT_GET_INT(env, jni_hd_control, screenVerticalOffset);
                status = OK;
            }
        }

        return status;
    }

static STATUS
    SerializeHDControl(_in_ NatEnv *env, _in_ jobject jHDControl, _in_ PERSISTENT_HD_CONTROL *hd_control)
    {
        STATUS status = ERROR;
        JNI_HD_CONTROL_REF jni_hd_control = NULLVAL;


        if((jHDControl != 0) && (hd_control != NULL))
        {
            jni_hd_control = (JNI_HD_CONTROL_REF)NAT_GET_OBJREF(env, jHDControl);
            if(jni_hd_control != NULLVAL)
            {
               NAT_SET_INT(env, jni_hd_control, screenHorizontalOffset, hd_control->screen_horizontal_offset);
               NAT_SET_INT(env, jni_hd_control, screenVerticalOffset, hd_control->screen_vertical_offset);



               status = OK;
            }
        }

        return status;
    }

static STATUS
    DeSerializeHDPort(_in_ NatEnv *env, _in_ jobject jHDPort, _out_ PERSISTENT_HD_PORT *hd_port)
    {

        jobjectArray jPrefRes           = 0;
        JNI_HD_PORT_REF jni_hd_port        = NULLVAL;
        JNI_VIDEO_MODE_EXT_REF jniRes             = NULLVAL;
	  STATUS      			status              = ERROR;
	  USHORT      			length              = 0;
        USHORT      			idx               = 0;

        if ((jHDPort !=0) && (hd_port != NULL))
        {
            jni_hd_port = (JNI_HD_PORT_REF)NAT_GET_OBJREF(env, jHDPort);
            if(jni_hd_port != NULLVAL)
            {
                jPrefRes = NAT_GET_OBJECT(env, jni_hd_port, prefVideoMode, "[Lcom/nds/core/epg/system/hd/HDResInfoImpl;");
                length = NAT_GET_ARRAY_LEN(env, jPrefRes);
                if((jPrefRes != 0 ) && (hd_port->pref_res != NULL))
                {
                    status  = OK;
                    for (idx = 0; idx < length; idx++)
                    {

                        jniRes = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jPrefRes, idx));
                        if(jniRes != NULLVAL)
                        {
                            hd_port->pref_res[idx] =(UBYTE)((NAT_GET_INT(env, jniRes, refreshRate)) |
                                ((NAT_GET_INT(env, jniRes, resolution))<< BIT_TO_SHIFT));
                        }
                        else
                        {
                            status = ERROR;
                            break;
                        }
                    }
                }


                jniRes = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_hd_port, activeVideoMode, "Lcom/nds/core/epg/system/hd/HDResInfoImpl;"));
                if(jniRes != NULLVAL && status == OK)
                {
#ifdef FEATURE_AUTO_EDID_SUPPORT
                   hd_port->active_video_mode = (UBYTE)(NAT_GET_INT(env, jniRes, resolution));
                   if(hd_port->active_video_mode != 0xFE)
#endif
                   hd_port->active_video_mode = (UBYTE)((NAT_GET_INT(env, jniRes, refreshRate))|((NAT_GET_INT(env, jniRes, resolution))<< BIT_TO_SHIFT));
                }

                if (status == OK)
                {
                    hd_port->aspect_ratio   = (UBYTE)NAT_GET_INT(env, jni_hd_port, aspectRatio);
                    hd_port->port_type      = (UBYTE)NAT_GET_INT(env, jni_hd_port, portType);
                    hd_port->enabled        = (UBYTE)NAT_GET_INT(env, jni_hd_port, enable);
                    hd_port->commit_mask    = (UBYTE)NAT_GET_INT(env, jni_hd_port, commitMask);
                }
            }
        }

        return status;
    }

static STATUS
    SerializeHDPort(_in_ NatEnv *env, _in_ jobject jHDPort, _out_ PERSISTENT_HD_PORT *hd_port)
{

  	jobjectArray jPrefRes           = 0;

	JNI_HD_PORT_REF jni_hd_port        = NULLVAL;
	JNI_VIDEO_MODE_EXT_REF jniRes             = NULLVAL;
    STATUS              status = ERROR;
    USHORT              idx = 0;
    USHORT              length = 0;

    if ((jHDPort != 0) && (hd_port != NULL))
    {
       	jni_hd_port = (JNI_HD_PORT_REF)NAT_GET_OBJREF(env, jHDPort);
        if(jni_hd_port != NULLVAL)
        {

            jPrefRes = NAT_GET_OBJECT(env, jni_hd_port, prefVideoMode, "[Lcom/nds/core/epg/system/hd/HDResInfoImpl;");
            length = NAT_GET_ARRAY_LEN(env, jPrefRes);

            if(jPrefRes != 0 && (hd_port->pref_res != NULL))
            {
                status = OK;
                for (idx = 0; idx < length; idx++)
                {

                        jniRes = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jPrefRes, idx));
                        if(jniRes != NULLVAL)
                    {

                            NAT_SET_INT(env, jniRes, resolution, ((((jint)(hd_port->pref_res[idx])) & RESOLUTION_MASK)>> BIT_TO_SHIFT));
                            NAT_SET_INT(env, jniRes, refreshRate, ((jint)(hd_port->pref_res[idx]) & REFRESH_RATE_MASK));
                    }
                    else
                    {
                        status = ERROR;
                        break;
                    }
                }
            }
            }

            jniRes = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_hd_port, activeVideoMode, "Lcom/nds/core/epg/system/hd/HDResInfoImpl;"));
            if((jniRes != NULLVAL) && (status == OK))
            {
#ifdef FEATURE_AUTO_EDID_SUPPORT
                if(hd_port->active_video_mode == 0xFE)
                {
                    NAT_SET_INT(env, jniRes, resolution, hd_port->active_video_mode);
                    NAT_SET_INT(env, jniRes, refreshRate, hd_port->active_video_mode);
                }
                else
#endif
                {
                    NAT_SET_INT(env, jniRes, resolution, ((((jint)hd_port->active_video_mode) & RESOLUTION_MASK) >> BIT_TO_SHIFT));
                    NAT_SET_INT(env, jniRes, refreshRate, (((jint)hd_port->active_video_mode) & REFRESH_RATE_MASK));
                }
            }

            if (status == OK)
            {
                NAT_SET_INT(env, jni_hd_port, aspectRatio, hd_port->aspect_ratio);
                NAT_SET_INT(env, jni_hd_port, portType, hd_port->port_type);
                NAT_SET_INT(env, jni_hd_port, enable, hd_port->enabled);

        }
    }
    return status;
}
#endif /* FEATURE_HDSUPPORT */

/* SATCR related functions */

static STATUS
    SerialiseUserbandConfig(NatEnv * env, _in_ jobject jObjuserbandConfig, _in_ USERBAND_CONFIG * userband)
	{
		STATUS				status			= ERROR ;
        JNI_USERBAND_CONFIG_REF jni_userband   = NULLVAL;

		if((jObjuserbandConfig != 0) && (userband != NULL))
		{
            jni_userband = (JNI_USERBAND_CONFIG_REF)NAT_GET_OBJREF(env, jObjuserbandConfig);

            if(jni_userband != NULLVAL)
			{
                NAT_SET_INT(env, jni_userband, userFrequency, userband->frequency);
                NAT_SET_INT(env, jni_userband, userbandNumber, userband->userbandnumber);
				status = OK;
			}
		}

		return status;
	}


static STATUS
    SerialisePinControl(NatEnv * env, _in_ jobject jObjparentalConfig, _in_ PIN_CONTROL * pincontrol)
	{
		STATUS				status			= ERROR ;
        JNI_PIN_CONTROL_REF jni_pincontrol = NULLVAL  ;

		if((jObjparentalConfig != 0) && (pincontrol != NULL))
		{
            jni_pincontrol = (JNI_PIN_CONTROL_REF)NAT_GET_OBJREF(env, jObjparentalConfig);

            if(jni_pincontrol != NULLVAL)
			{
                NAT_SET_INT(env, jni_pincontrol, defaultTriesLeft, pincontrol->default_tries_left);
                NAT_SET_INT(env, jni_pincontrol, defaultTimeLeft, pincontrol->default_time_left);
                NAT_SET_INT(env, jni_pincontrol, triesLeft, pincontrol->triesleft);
                NAT_SET_INT(env, jni_pincontrol, timeLeft, pincontrol->timeleft);

				status = OK;
			}
		}

		return status;
	}

static STATUS
    DeSerialiseUserbandConfig (NatEnv *env, _in_ jobject jObjuserbandConfig, _out_ USERBAND_CONFIG *userband_list)
	{
		STATUS				status			= ERROR ;
        JNI_USERBAND_CONFIG_REF jni_userband   = NULLVAL;

		if((jObjuserbandConfig != 0) && (userband_list != NULL))
		{
            jni_userband = (JNI_USERBAND_CONFIG_REF)NAT_GET_OBJREF(env, jObjuserbandConfig);
            if(jni_userband != NULLVAL)
			{
                userband_list->frequency        = NAT_GET_INT(env, jni_userband, userFrequency);
                userband_list->userbandnumber   = NAT_GET_INT(env, jni_userband, userbandNumber);

				status = OK;
			}
		}

		return status;

	}


static STATUS
    DeSerialisePinControl (NatEnv *env, _in_ jobject jObjparentalConfig, _out_ PIN_CONTROL *pincontrol)
	{
		STATUS				status			= ERROR ;
        JNI_PIN_CONTROL_REF jni_pincontrol = NULLVAL;

		if((jObjparentalConfig != 0) && (pincontrol != NULL))
		{
            jni_pincontrol = (JNI_PIN_CONTROL_REF)NAT_GET_OBJREF(env, jObjparentalConfig);
            if(jni_pincontrol != NULLVAL)
			{
                pincontrol->default_tries_left = (UBYTE)NAT_GET_INT(env, jni_pincontrol, defaultTriesLeft);
                pincontrol->default_time_left  = (UBYTE)NAT_GET_INT(env, jni_pincontrol, defaultTimeLeft);

                pincontrol->triesleft   = (UBYTE)NAT_GET_INT(env, jni_pincontrol, triesLeft);
                pincontrol->timeleft    = (UBYTE)NAT_GET_INT(env, jni_pincontrol, timeLeft);
                pincontrol->commit      = (UBYTE)NAT_GET_BYTE(env, jni_pincontrol, commitMask);
                status = OK;
			}
		}

		return status;

	}

static XSTATUS
    DeSerialiseJavaUserbandConfigList(NatEnv *env, jobjectArray jObjArrayUserbandList, jint jStartIdx,
		jint jNumUserband, SATCR_CONFIG *userband_list)
    {
        XSTATUS 					xstatus 				= XSTATUS_ERROR ;
        USHORT						idx					= 0 			;
        JNI_USERBAND_CONFIG_REF jni_userband           = NULLVAL;
        jobject userbandlist_element = 0;

        if(jObjArrayUserbandList != 0)
        {
            xstatus = XSTATUS_OK;
            for(idx = 0; idx < jNumUserband; idx++)
            {
                userbandlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayUserbandList, idx);
                if(userbandlist_element != 0)
                {
                    jni_userband = (JNI_USERBAND_CONFIG_REF)NAT_GET_OBJREF(env, userbandlist_element);
                    if(jni_userband != NULLVAL)
                    {
                        userband_list->frequency[idx]      = NAT_GET_INT(env, jni_userband, userFrequency);
                        userband_list->userbandnumber[idx] = (USHORT)NAT_GET_INT(env, jni_userband, userbandNumber);
					}
					else
					{
						xstatus = XSTATUS_ERROR;
						break;
					}
				}
                else
                {
                    break;
                }
            }
        }
        return xstatus;
    }

static XSTATUS
    SerialiseJavaUserbandConfigObjArray(NatEnv *env, jobjectArray jObjArrayUserbandList, jint jStartIdx,
		jint jNumUserband,	SATCR_CONFIG *userband_list)
{
    XSTATUS 				xstatus 				= XSTATUS_ERROR ;
    USHORT					idx					= 0 			;
    JNI_USERBAND_CONFIG_REF jni_userband           = NULLVAL;
    jobject userbandlist_element = 0;

    if(jObjArrayUserbandList != 0)
    {
        xstatus = XSTATUS_OK;
        for(idx = 0; idx < jNumUserband; idx++)
        {
            userbandlist_element = NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArrayUserbandList, idx);
            if(userbandlist_element != 0)
            {
                jni_userband = (JNI_USERBAND_CONFIG_REF)NAT_GET_OBJREF(env, userbandlist_element);
                if(jni_userband != NULLVAL)
                {
                    NAT_SET_INT(env, jni_userband, userFrequency, userband_list->frequency[idx]);
                    NAT_SET_INT(env, jni_userband, userbandNumber, userband_list->userbandnumber[idx]);
                }
            }
            else
            {
                break;
            }
        }
		}
		return xstatus;
	}

/* IP Configuration */

#ifdef FEATURE_IP_SUPPORT
/* Converts a PERSISTENT_IPCONFIG_CONTROL structure to JNI_IPCONFIG_CONTROL type */
static STATUS
    SerialiseIPConfigControl (_in_ NatEnv *env, _in_ const PERSISTENT_IPCONFIG_CONTROL* ip_config_control, _out_ jobject jIPConfigObject)
    {
        STATUS  status                  =   ERROR;
        UBYTE   length                  =   0;
        JNI_IPCONFIG_CONTROL_REF   j_ip_config_control  = NULLVAL;
        jbyteArray      jTempObject = 0;

        if (ip_config_control != NULL)
        {
            j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);

            /* Device Type */
            if (NULLVAL != j_ip_config_control)
            {
                NAT_SET_INT(env, j_ip_config_control, devType, (jint)ip_config_control->device_type);
            }

            /* IP Source */

            if (NULLVAL != j_ip_config_control)
            {
                NAT_SET_INT(env, j_ip_config_control, source, (jint)ip_config_control->source);
            }

            /* Serialize other parameters only in case of USER mode i.e. static IP */
            if (ip_config_control->source == IP_SOURCE_USER)
            {
                /* IP Version */

                if (NULLVAL != j_ip_config_control)
                {
                    NAT_SET_INT(env, j_ip_config_control, ipVersion, (jint)ip_config_control->version);
                }

                if (ip_config_control->version == IP_VERSION_IPV4)
                {
                    length = MAX_IPV4_ADDR_LEN;
                }
                else if (ip_config_control->version == IP_VERSION_IPV6)
                {
                    length = MAX_IPV6_ADDR_LEN;
                }

                if (length != 0)
                {
                    /* IP Address */
                    /* IP Address */
                    jTempObject = JavaByteArrayFromCDataArray(env, (UBYTE*)ip_config_control->ip_address, length);
                    j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);
                    if (NULLVAL != j_ip_config_control)
                    {
                        NAT_SET_OBJECT(env, j_ip_config_control, address, "[B", jTempObject);
                    }
                    jTempObject = 0;

                     /* Subnet Mask */
                    jTempObject = JavaByteArrayFromCDataArray(env, (UBYTE*)ip_config_control->subnet, length);
                    j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);
                    if (NULLVAL != j_ip_config_control)
                    {
                        NAT_SET_OBJECT(env, j_ip_config_control, subnet, "[B", jTempObject);
                    }
                    jTempObject = 0;

                    /* Default Gateway */
                    jTempObject = JavaByteArrayFromCDataArray(env, (UBYTE*)ip_config_control->gateway, length);
                    j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);
                    if (NULLVAL != j_ip_config_control)
                    {
                        NAT_SET_OBJECT(env, j_ip_config_control, gateway, "[B", jTempObject);
                    }
                    jTempObject = 0;

                    /* DNS Server - Primary */
                    jTempObject = JavaByteArrayFromCDataArray(env, (UBYTE*)ip_config_control->pri_dns, length);
                    j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);
                    if (NULLVAL != j_ip_config_control)
                    {
                        NAT_SET_OBJECT(env, j_ip_config_control, priDNS, "[B", jTempObject);
                    }
                    jTempObject = 0;

                    /* DNS Server - Secondary */
                    jTempObject = JavaByteArrayFromCDataArray(env, (UBYTE*)ip_config_control->sec_dns, length);
                    j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);
                    if (NULLVAL != j_ip_config_control)
                    {
                        NAT_SET_OBJECT(env, j_ip_config_control, secDNS, "[B", jTempObject);
                    }

                    /* In case of USER, change staus after serialization */
                    status = OK;
                }
            }
            else
            {
                /* In case of DHCP, serialization of other parameters are not required */
                status = OK;
            }
        }
        return status;
    }

/* Converts a JNI_IPCONFIG_CONTROL structure to PERSISTENT_IPCONFIG_CONTROL type */
static STATUS
    DeSerialiseIPConfigControl (_in_ NatEnv *env, _in_ const JNI_IPCONFIG_CONTROL_REF jIPConfigControlObject, _out_ PERSISTENT_IPCONFIG_CONTROL* ip_config_control)
    {
        STATUS  status                  =   ERROR;
        UBYTE   length                  =   0;

        if (ip_config_control != NULL)
        {
            /* Device Type */
            ip_config_control->device_type = (UBYTE)NAT_GET_INT(env, jIPConfigControlObject, devType);

            /* IP Source */
            ip_config_control->source = (UBYTE)NAT_GET_INT(env, jIPConfigControlObject, source);

            /* Serialize other parameters only in case of USER mode i.e. static IP */
            if (ip_config_control->source == IP_SOURCE_USER)
            {
                /* IP Version */
                ip_config_control->version = (UBYTE)NAT_GET_INT(env, jIPConfigControlObject, ipVersion);

                if (ip_config_control->version == IP_VERSION_IPV4)
                {
                    length = MAX_IPV4_ADDR_LEN;
                }
                else if (ip_config_control->version == IP_VERSION_IPV6)
                {
                    length = MAX_IPV6_ADDR_LEN;
                }

                if (length != 0)
                {
                   /* IP Address */
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jIPConfigControlObject, address, "[B"),
                        ip_config_control->ip_address, length);

                    /* Subnet Mask */
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jIPConfigControlObject, subnet, "[B"),
                        ip_config_control->subnet, length);

                    /* Default Gateway */
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jIPConfigControlObject, gateway, "[B"),
                        ip_config_control->gateway, length);

                    /* DNS Server - Primary */
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jIPConfigControlObject, priDNS, "[B"),
                        ip_config_control->pri_dns, length);

                    /* DNS Server - Secondary */
                    JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jIPConfigControlObject, secDNS, "[B"),
                        ip_config_control->sec_dns, length);

                    /* In case of USER, change staus after serialization */
                    status = OK;
                }
            }
            else
            {
                /* In case of DHCP, de-serialization of other parameters are not required */
                status = OK;
            }
        }
        return status;
    }

/* Converts a particular IP parameter and updates structure to JNI_IPCONFIG_CONTROL type */
static STATUS
    SerialiseIPParameter(_in_ NatEnv *env, _in_ UBYTE* address, _in_ IP_VERSION ip_version,
        _in_ IP_PARAMETER ip_parameter, _out_ jobject jIPConfigObject)
    {
        STATUS          status          =   ERROR;
        jbyteArray      jAddress        =   0;
        UBYTE           length          =   0;
        JNI_IPCONFIG_CONTROL_REF   j_ip_config_control  =  NULL;

        j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);

        if (j_ip_config_control != NULLVAL)
        {
            if (ip_version == IP_VERSION_IPV4)
            {
                length = MAX_IPV4_ADDR_LEN;
            }
            else if (ip_version == IP_VERSION_IPV6)
            {
                length = MAX_IPV6_ADDR_LEN;
            }

            if (length != 0)
            {
                /* Create a Byte Array from C Data Array and update the
                   corresponding parameter in the IPConfigControl object */
                jAddress  = JavaByteArrayFromCDataArray(env, address, length);
                j_ip_config_control = (JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigObject);

                if (j_ip_config_control != NULLVAL)
                {
                    switch (ip_parameter)
                    {
                        case IP_PARAMETER_ADDRESS:
                        {
                            NAT_SET_OBJECT(env, j_ip_config_control, address, "[B", jAddress);
                            break;
                        }

                        case IP_PARAMETER_SUBNET_MASK:
                        {
                            NAT_SET_OBJECT(env, j_ip_config_control, subnet, "[B", jAddress);
                            break;
                        }

                        case IP_PARAMETER_DEFAULT_GATEWAY:
                        {
                            NAT_SET_OBJECT(env, j_ip_config_control, gateway, "[B", jAddress);
                            break;
                        }

                        case IP_PARAMETER_PRI_DNS_SERVER:
                        {
                            NAT_SET_OBJECT(env, j_ip_config_control, priDNS, "[B", jAddress);
                            break;
                        }

                        case IP_PARAMETER_SEC_DNS_SERVER:
                        {
                            NAT_SET_OBJECT(env, j_ip_config_control, secDNS, "[B", jAddress);
                            break;
                        }

                        default:
                            break;
                     }
                }
                status = OK;
            }
        }

        return status;
    }

/* Convert the CORE IP status to Java PersistentStoreException values */
static jint
    CovertIPStatusToJNIStatus(ULONG nvram_op, STATUS status)
    {
        jint    retval  =   JNI_ERROR;

        switch (status)
        {
            case OK:
            {
                retval = JNI_OK;
                break;
            }

            case ERR_INTERFACE_NOT_OPEN:
            {
                retval = JNI_IP_OPERATION_FAILED_INTERFACE_NOT_OPEN;
                break;
            }

            case FEATURE_NOT_SUPPORTED_FOR_INTERFACE:
            {
                retval = JNI_IP_OPERATION_FAILED_FEATURE_NOT_SUPPORTED_FOR_INTERFACE;
                break;
            }

            case ERR_NO_NETWORK_PARAMETERS:
            {
                retval = JNI_IP_OPERATION_FAILED_NO_NETWORK_PARAMETERS;
                break;
            }
	     case ERR_INVALID_IP_ADDRESS:
            {
                retval = JNI_IP_OPERATION_FAILED_INVALID_IP_ADDRESS;
                break;
            }
	     case ERR_INVALID_SUBNET_MASK:
            {
                retval = JNI_IP_OPERATION_FAILED_INVALID_SUBNET_MASK;
                break;
            }
	     case ERR_INVALID_GATEWAY:
            {
                retval = JNI_IP_OPERATION_FAILED_INVALID_GATEWAY;
                break;
            }

            default:
            {
                retval = (nvram_op == GET_IP_PARAMETERS)?(JNI_NVRAM_GET_FAILED):(JNI_NVRAM_SET_FAILED);
                break;
            }
        }
        return retval;

    }
#endif /* FEATURE_IP_SUPPORT */

static STATUS
    SerialiseTransportStream (NatEnv *env, jobject jObjTransportStream,
        TRANSPORT_STREAM* transport_stream)
    {
        STATUS                  status                 = ERROR;
        SATELLITE_DELIVERY      *satalite_delivery     = NULL;
        CABLE_DELIVERY          *cable_delivery        = NULL;
        IP_DELIVERY             *ip_delivery           = NULL;
        TERRESTRIAL_DELIVERY    *terrestrial_delivery  = NULL;
        T2_TERRESTRIAL_DELIVERY *terrestrial2_delivery = NULL;
        JNI_TRANSPORT_STREAM_REF    jni_transport_stream   = NULLVAL;
        jstring jtempTransportStreamName = 0;
        jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, jObjTransportStream);
        if((transport_stream != NULL) && (jni_transport_stream != NULLVAL))
        {
            jtempTransportStreamName = JavaStringFromCByteArray(env, (UBYTE *) transport_stream->ts_name);
            jni_transport_stream = (JNI_TRANSPORT_STREAM_REF)NAT_GET_OBJREF(env, jObjTransportStream);
            if (jni_transport_stream != NULL)
            {
                NAT_SET_OBJECT(env, jni_transport_stream, transportStreamName, "Ljava/lang/String;", jtempTransportStreamName);

                switch ((transport_stream->ts_delivery_descriptor).tag)
                {
                    case SATELLITE_DELIVERY_TAG:
                        /*jni_transport_stream->jTransportStreamType = JNI_SATELLITE_TRANSPONDER;*/
                        NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_SATELLITE_TRANSPONDER);
                        satalite_delivery = &(transport_stream->ts_delivery_descriptor.network.satellite);
                        /*status = SerialiseSatelliteDelivery (env, jni_transport_stream->jDeliveryDescriptor,
                                                            satalite_delivery);*/
                        status = SerialiseSatelliteDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                         satalite_delivery);
                        break;

                    case CABLE_DELIVERY_TAG:
                        NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_CABLE_TRANSPONDER);
                        cable_delivery = &(transport_stream->ts_delivery_descriptor.network.cable);
                        /*status = SerialiseCableDelivery (env, jni_transport_stream->jDeliveryDescriptor,
                                                        cable_delivery);*/
                        status = SerialiseCableDelivery (env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                                         cable_delivery);
                        break;

                    case IP_DELIVERY_TAG:
                        NAT_SET_INT(env, jni_transport_stream, transportStreamType, JNI_IP_TRANSPONDER);
                        ip_delivery = &(transport_stream->ts_delivery_descriptor.network.ip);
                        status = SerialiseIPDeliveryFromTSObj (env, jObjTransportStream, ip_delivery);
                        break;

                    case TERRESTRIAL_DELIVERY_TAG:
                        NAT_SET_INT(env,jni_transport_stream, transportStreamType, JNI_TERRESTRIAL_TRANSPONDER);
                        terrestrial_delivery = &(transport_stream->ts_delivery_descriptor.network.terrestrial);
                        status = SerialiseTerrestrialDelivery(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                            terrestrial_delivery);
                        break;

                    case T2_TERRESTRIAL_DELIVERY_TAG:
                        NAT_SET_INT(env,jni_transport_stream, transportStreamType, JNI_TERRESTRIAL2_TRANSPONDER);
                        terrestrial2_delivery = &(transport_stream->ts_delivery_descriptor.network.t2_terrestrial);
                        status = SerialiseTerrestrial2Delivery(env, NAT_GET_OBJECT(env, jni_transport_stream, deliveryDesc, "Lcom/nds/epg/system/transportstream/DeliveryDescriptor;"),
                            terrestrial2_delivery);
                        break;

                    default:
                        break;
                }
            }
        }
        return status;
    }

#ifdef FEATURE_GIRGIT_1_0
static STATUS
    SerializeThemeInfo (NatEnv *env, jobject jThemeInfo, NVRAM_THEME_INFO* theme_info)
	{
        STATUS          status          = ERROR;
        JNI_THEME_INFO_REF jni_theme_info = NULLVAL;

        if((jThemeInfo != 0) && (theme_info != NULL))
        {
            jni_theme_info = (JNI_THEME_INFO_REF)NAT_GET_OBJREF(env, jThemeInfo);
            if(jni_theme_info != NULLVAL)
            {
               NAT_SET_INT(env, jni_theme_info, currentThemeID, theme_info->theme_id);
               status = OK;
            }
        }
        return status;
	}

static STATUS
    DeSerializeThemeInfo(_in_ NatEnv *env, _in_ jobject jThemeInfo, _out_ NVRAM_THEME_INFO* theme_info)
    {
        STATUS          status          = ERROR;
        JNI_THEME_INFO_REF jni_theme_info = NULLVAL;

        if((jThemeInfo !=0) && (theme_info != NULL))
        {
            jni_theme_info = (JNI_THEME_INFO_REF)NAT_GET_OBJREF(env, jThemeInfo);
            if(jni_theme_info != NULLVAL)
            {
                theme_info->theme_id = NAT_GET_INT(env, jni_theme_info, currentThemeID);
                status = OK;
            }
        }
        return status;
    }
#endif

#ifdef FEATURE_PASSIVE_STANDBY
static STATUS SerializePassiveStandbyControl(_in_ NatEnv *env, _in_ jobject jPassiveStandbyObject,
    _in_ PERSISTENT_PSB_CONTROL *psb_control)
{
    STATUS status = ERROR;
     JNI_PSB_CONTROL_REF jni_psb_control = NULLVAL;

    if (jPassiveStandbyObject != 0)
    {
        jni_psb_control = (JNI_PSB_CONTROL_REF)NAT_GET_OBJREF(env, jPassiveStandbyObject);

        if (psb_control != NULLVAL && jni_psb_control != NULL)
        {
            NAT_SET_INT(env, jni_psb_control, passiveStandbyEnabled, psb_control->psb_enabled);
            NAT_SET_INT(env, jni_psb_control, duration, psb_control->active_to_passive_stdby_dur);
            status = OK;
        }
    }
    return status;
}

static STATUS DeSerializePassiveStandbyControl(_in_ NatEnv *env, _in_ jobject jPassiveStandbyObject,
    _out_ PERSISTENT_PSB_CONTROL *psb_control)
{
    STATUS status = ERROR;
     JNI_PSB_CONTROL_REF jni_psb_control = NULLVAL;

    if(jPassiveStandbyObject !=0)
    {
        jni_psb_control = (JNI_PSB_CONTROL_REF)NAT_GET_OBJREF(env, jPassiveStandbyObject);

        if(jni_psb_control != NULLVAL)
        {
            psb_control->psb_enabled = (UBYTE)NAT_GET_INT(env, jni_psb_control, passiveStandbyEnabled);
            psb_control->active_to_passive_stdby_dur = (ULONG)NAT_GET_INT(env, jni_psb_control, duration);
            status = OK;
        }
    }
    return status;
}
#endif /*FEATURE_PASSIVE_STANDBY*/

#ifdef FEATURE_AUTO_FAVOURITES

static STATUS DeSerialiseAutoFavSvcSuppressionList(NatEnv *env, jint jSize,
            jobjectArray jObjSvcSuppList, SERVICE_REF *suppressed_svc_list)
{
    STATUS status = ERROR;
    USHORT count = 0;
    LOCATOR loc = {0};

        for(count = 0; count < jSize; count++)
        {
    	status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjSvcSuppList, count), &loc);
            if (status == OK)
            {
                suppressed_svc_list[count] = loc.loc.srv_ref;
            }
            else
            {
                status = ERROR;
                break;
            }
        }
    return status;
}

static STATUS SerialiseAutoFavSvcSuppressionList(NatEnv *env,  jobjectArray jObjSvcSuppList,
                    AUTO_FAVOURITE_SUPPRESSED_SERVICES *autofav_suppressed_svcs)
{
    STATUS status = OK;
    USHORT count = 0;
    LOCATOR loc = {0};

        for (count = 0; (count < autofav_suppressed_svcs->size) && (status == OK); count++)
        {
            loc.loc.srv_ref = autofav_suppressed_svcs->svc_list[count];
            loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;

    status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jObjSvcSuppList, count), &loc);
        }
    return status;
}

static STATUS DeSerialiseAutoFavGenreSuppressionList(NatEnv *env, jobject jObjGenreSuppressionList,
                    AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres)
{
    STATUS status = OK;
    USHORT count = 0;
    DVB_SERVICE_GENRE_INFO svc_genre_info = {{0},0,0};

    status = NATSI_DeSerialiseDVBServiceCategoryImplObj(env, jObjGenreSuppressionList,
        &svc_genre_info);

    if (status == OK)
    {
        for(count = 0; count < svc_genre_info.genre_list_size; count++)
        {
            autofav_suppressed_genres->genre_list[count] = svc_genre_info.genre_list[count];
        }
        autofav_suppressed_genres->size = svc_genre_info.genre_list_size;
    }

    return status;
}

static STATUS SerialiseAutoFavGenreSuppressionList(NatEnv *env, jobject jObjGenreSuppressionList,
                    AUTO_FAVOURITE_SUPPRESSED_GENRES *autofav_suppressed_genres)
{
    STATUS status = OK;
    USHORT count = 0;
    DVB_SERVICE_GENRE_INFO svc_genre_info = {{0},0,0};

    svc_genre_info.genre_list_size = autofav_suppressed_genres->size;
    for(count = 0; count < autofav_suppressed_genres->size; count++)
    {
        svc_genre_info.genre_list[count] = autofav_suppressed_genres->genre_list[count];
    }

    status = NATSI_SerialiseDVBServiceCategoryImplObj(env, jObjGenreSuppressionList, &svc_genre_info);

    return status;
}

#endif /* FEATURE_AUTO_FAVOURITES */

static STATUS SerialiseMediaControl (_in_ NatEnv *env, PERSISTENT_MEDIA_CONTROL *media_control,
                _in_ jobject jObjMediaControl)
{
    STATUS status = ERROR;
    JNI_MEDIA_CONTROL_REF jni_media_control = NULLVAL;

    jni_media_control = (JNI_MEDIA_CONTROL_REF) NAT_GET_OBJREF(env, jObjMediaControl);
    if (jni_media_control != NULLVAL && media_control != NULL)
    {
        NAT_SET_BYTE(env, jni_media_control, delay, media_control->slideshow_delay);
        status = OK;
    }

    return status;
}

static STATUS DeSerialiseMediaControl(_in_ NatEnv *env, _in_ jobject jObjMediaControl,
                _out_ PERSISTENT_MEDIA_CONTROL *media_control)
{
    STATUS status = ERROR;
    JNI_MEDIA_CONTROL_REF jni_media_control = NULLVAL;

    jni_media_control = (JNI_MEDIA_CONTROL_REF) NAT_GET_OBJREF(env, jObjMediaControl);
    if (jni_media_control != NULLVAL && media_control != NULL)
    {
        media_control->commit_mask = (USHORT)NAT_GET_INT(env, jni_media_control, commitMask);
        media_control->slideshow_delay = (UBYTE)NAT_GET_BYTE(env, jni_media_control, delay);
        status = OK;
    }

    return status;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
static STATUS SerialiseUpnpDeviceSettings(_in_ NatEnv *env,
    _in_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings,
    _in_out_ jobject jObjUpnpSettings)
{
    STATUS status = ERROR;
    JNI_UPNP_DEVICE_SETTINGS_REF jni_upnp_settings = NULLVAL;
    jstring jfriendlyName = 0;

    jfriendlyName = JavaStringFromCByteArray(env, (UBYTE *)upnp_settings->friendly_name);
    jni_upnp_settings = (JNI_UPNP_DEVICE_SETTINGS_REF)NAT_GET_OBJREF(env, jObjUpnpSettings);
    if ((NULLVAL != jni_upnp_settings) && (NULL != upnp_settings))
    {
        NAT_SET_INT(env, jni_upnp_settings, enabledServices, upnp_settings->enabled_services);
        NAT_SET_BOOLEAN(env, jni_upnp_settings, isFriendlyNameSetByUser, upnp_settings->is_user_set_friendly_name);
        NAT_SET_OBJECT(env, jni_upnp_settings, friendlyName, "Ljava/lang/String;", jfriendlyName);

        status = OK;
    }

    return status;
}

static STATUS DeSerialiseUpnpDeviceSettings(_in_ NatEnv *env,
    _in_ jobject jObjUpnpSettings,
    _out_ STORAGE_UPNP_DEVICE_SETTINGS *upnp_settings)
{
    STATUS status = ERROR;
    JNI_UPNP_DEVICE_SETTINGS_REF jni_upnp_settings = NULLVAL;

    jni_upnp_settings = (JNI_UPNP_DEVICE_SETTINGS_REF)NAT_GET_OBJREF(env, jObjUpnpSettings);
    if ((NULLVAL != jni_upnp_settings) && (NULL != upnp_settings))
    {
        upnp_settings->commit_mask = (USHORT)NAT_GET_INT(env, jni_upnp_settings, commitMask);
        upnp_settings->enabled_services = (ULONG)NAT_GET_INT(env, jni_upnp_settings, enabledServices);

        JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env, jni_upnp_settings, friendlyName, "Ljava/lang/String;"),
            (UBYTE *)upnp_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE, CHARSET_ANSI);

        status = OK;
    }

    return status;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_BLUETOOTH
static STATUS SerialiseBluetoothAdapterPersistence(_in_ NatEnv *env,
    _in_ STORAGE_BT_ADAPTER_DEVICE_SETTINGS *device_settings,
    _in_out_ jobject jObjBluetoothAdapterPersistence)
{
    STATUS status = ERROR;
    JNI_BLUETOOTH_ADAPTER_PERSISTENCE_REF jni_bluetooth_adapter_persistence = NULLVAL;
    jstring jAddress = 0;
    jstring jfriendlyName = 0;

    jAddress = JavaStringFromCByteArray(env, (UBYTE *)device_settings->address);
    jfriendlyName = JavaStringFromCByteArray(env, (UBYTE *)device_settings->friendly_name);
    jni_bluetooth_adapter_persistence = (JNI_BLUETOOTH_ADAPTER_PERSISTENCE_REF)NAT_GET_OBJREF(env, jObjBluetoothAdapterPersistence);
    if ((NULLVAL != jni_bluetooth_adapter_persistence) && (NULL != device_settings))
    {
        NAT_SET_OBJECT(env, jni_bluetooth_adapter_persistence, address, "Ljava/lang/String;", jAddress);
        NAT_SET_OBJECT(env, jni_bluetooth_adapter_persistence, friendlyName, "Ljava/lang/String;", jfriendlyName);

        status = OK;
    }

    return status;
}

static STATUS DeSerialiseBluetoothAdapterPersistence(_in_ NatEnv *env,
    _in_ jobject jObjBluetoothAdapterPersistence,
    _out_ STORAGE_BT_ADAPTER_DEVICE_SETTINGS *device_settings)
{
    STATUS status = ERROR;
    JNI_BLUETOOTH_ADAPTER_PERSISTENCE_REF jni_bluetooth_adapter_persistence = NULLVAL;

    jni_bluetooth_adapter_persistence = (JNI_BLUETOOTH_ADAPTER_PERSISTENCE_REF)NAT_GET_OBJREF(env, jObjBluetoothAdapterPersistence);
    if ((NULLVAL != jObjBluetoothAdapterPersistence) && (NULL != device_settings))
    {
        device_settings->commit_mask = (USHORT)NAT_GET_INT(env, jni_bluetooth_adapter_persistence, commitMask);

        JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_adapter_persistence, address, "Ljava/lang/String;"),
            (UBYTE *)device_settings->address, EPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH, CHARSET_ANSI);
        JavaStringToDVBCUBYTEArray(env, NAT_GET_OBJECT(env, jni_bluetooth_adapter_persistence, friendlyName, "Ljava/lang/String;"),
            (UBYTE *)device_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE, CHARSET_ANSI);

        status = OK;
    }

    return status;
}
#endif /* FEATURE_BLUETOOTH */


#ifdef FEATURE_MRDVR_SRS_CLIENT
static STATUS SerialiseUpnpBookingServerSettings(_in_ NatEnv *env,
    _in_ STORAGE_UPNP_BOOKING_SERVER_SETTINGS *booking_server_settings,
    _in_out_ jobject jObjBookingServerSettings)
{
    STATUS status = ERROR;
    JNI_UPNP_BOOKING_SERVER_SETTINGS_REF jni_booking_server_settings = NULLVAL;
    jstring jfriendlyName = 0;
    jstring judn = 0;

    jfriendlyName = JavaStringFromCByteArray(env, (UBYTE *)booking_server_settings->friendly_name);
    judn = JavaStringFromCByteArray(env, (UBYTE *)booking_server_settings->udn);

    jni_booking_server_settings = (JNI_UPNP_BOOKING_SERVER_SETTINGS_REF)NAT_GET_OBJREF(env, jObjBookingServerSettings);
    if ((NULLVAL != jni_booking_server_settings) && (NULL != booking_server_settings))
    {
        NAT_SET_OBJECT(env, jni_booking_server_settings, udn, "Ljava/lang/String;", judn);
        NAT_SET_OBJECT(env, jni_booking_server_settings, friendlyName, "Ljava/lang/String;", jfriendlyName);

        status = OK;
    }

    return status;
}

static STATUS DeSerialiseUpnpBookingServerSettings(_in_ NatEnv *env,
    _in_ jobject jObjBookingServerSettings,
    _out_ STORAGE_UPNP_BOOKING_SERVER_SETTINGS *booking_server_settings)
{
    STATUS status = ERROR;
    JNI_UPNP_BOOKING_SERVER_SETTINGS_REF jni_booking_server_settings = NULLVAL;

    jni_booking_server_settings = (JNI_UPNP_BOOKING_SERVER_SETTINGS_REF)NAT_GET_OBJREF(env, jObjBookingServerSettings);
    if ((NULLVAL != jni_booking_server_settings) && (NULL != booking_server_settings))
    {
        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_booking_server_settings, udn, "Ljava/lang/String;"),
            (UBYTE *)booking_server_settings->udn, EPGE_NV_MAX_UDN_SIZE);

        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_booking_server_settings, friendlyName, "Ljava/lang/String;"),
            (UBYTE *)booking_server_settings->friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

        status = OK;
    }
    return status;
}
#endif /* FEATURE_MRDVR_SRS_CLIENT */

#ifdef FEATURE_EPG_ADS
static void
    SerialiseAdConfig (_in_ NatEnv *env, _in_ const STORAGE_EPG_ADS_CONFIG* epgAdsConfig, _out_ jobject  jAdConfigObj)
    {
        JNI_EPG_ADS_CONFIG_REF  jni_epg_ads_config = NULLVAL;

        jni_epg_ads_config = (JNI_EPG_ADS_CONFIG_REF) NAT_GET_OBJREF(env,jAdConfigObj);
        if (jni_epg_ads_config != NULLVAL)
        {
            NAT_SET_BOOLEAN(env, jni_epg_ads_config, acquisitionRequired, (jboolean)epgAdsConfig->acquisition_req);
	      NAT_SET_INT(env, jni_epg_ads_config, adDuration, epgAdsConfig->ad_duration);
        }
    }

static STATUS DeSerialiseAdConfig(_in_ NatEnv *env, _out_ STORAGE_EPG_ADS_CONFIG* adConfig, _in_ jobject  jAdConfigObj)
{
    STATUS status = ERROR;
    JNI_EPG_ADS_CONFIG_REF  jni_ad_config = NULLVAL;

    jni_ad_config = (JNI_EPG_ADS_CONFIG_REF)NAT_GET_OBJREF(env, jAdConfigObj);
    if (NULLVAL != jni_ad_config)
    {
        adConfig->acquisition_req = (UBYTE)NAT_GET_BOOLEAN(env, jni_ad_config, acquisitionRequired);
        adConfig->ad_duration = (UBYTE)NAT_GET_INT(env, jni_ad_config, adDuration);
        adConfig->commit_mask = (USHORT)NAT_GET_INT(env, jni_ad_config, commitMask);
        status = OK;
    }
    return status;
}
#endif


#ifdef FEATURE_BISS
static STATUS DeSerializeBISSConfigList(NatEnv* env, BISS_CONFIG_LIST *biss_config_list,
    jobjectArray jBissConfigList)
{
    STATUS status = ERROR;
    USHORT biss_index = 0;
    jobject jObjBissConfig = 0;
    JNI_BISS_CONFIG_IMPL_REF jni_biss_config = NULLVAL;

    for (biss_index = 0; (biss_index < biss_config_list->list_size); biss_index++)
    {
        jObjBissConfig = NAT_GET_OBJECTARRAY_ELEMENT(env, jBissConfigList, biss_index);
        if (0 != jObjBissConfig)
        {
            jni_biss_config = (JNI_BISS_CONFIG_IMPL_REF)NAT_GET_OBJREF(env,jObjBissConfig);
            if (jni_biss_config != NULLVAL)
            {
                status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                    NAT_GET_OBJECT(env,jni_biss_config,jLocator,"Lcom/nds/epg/videoguard/biss/BISSConfig;"),
                    &(biss_config_list->biss_config[biss_index].locator));

                if(status != OK)
                {
                    break;
                }

                JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_biss_config, jBissWord, "[B"),
                    biss_config_list->biss_config[biss_index].biss_word, EPGE_NV_MAX_BISS_WORD_LENGTH);
                biss_config_list->biss_config[biss_index].biss_key_type = NAT_GET_INT(env,jni_biss_config,jBissKeyType);
            }
        }
    }
    return status;
}
#endif /*FEATURE_BISS*/

/********************** Native Functions **************************************/
/* Sets the setup status of the EPG to completed mode */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetupDone(_in_ NatEnv *env, jclass thisClass , _in_ jboolean setupupdate)
    {
        jint    jRet    = JNI_ERROR;
        STATUS  status  = ERROR;

        status = ENGAPIStorageSetupDone(setupupdate);

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;

    }
/* Gets the setup status of the EPG */
NATEXPORT jboolean NATCALL NATPERSISTENTSTORE_natIsSetupDone(_in_ NatEnv *env, jclass thisClass )
    {
        jboolean isSetupDone    =   NAT_TRUE;
        /*Disabling NVRAM setup in case of Android Droid build*/
#ifndef ENABLE_ANDROID_DROID_SETUP

        isSetupDone =   (jboolean) ENGAPIStorageIsSetupDone();
#endif //ENABLE_ANDROID_DROID_SETUP
        return isSetupDone;
    }

NATEXPORT jintArray NATCALL NATPERSISTENTSTORE_natGetSwitchModes(NatEnv *env, jclass thisClass)
{
    jintArray jSwitchModeArray = 0;
    USHORT mode[EPGE_NV_MAX_PORT] = {0};

    if (env != NULL)
    {
		if (OK == ENGAPIStorageGetSwitchModes(mode))
        {
            jSwitchModeArray = JavaIntArrayFromCShortArray(env, (USHORT *)mode,
                                                EPGE_NV_MAX_PORT);
        }
    }
    return jSwitchModeArray;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSwitchModes(
		    NatEnv *env, jclass thisClass, jintArray jSwitchModeArray)
{
    UBYTE count = 0;
    USHORT length = 0;
    STATUS status = ERROR;
    jint* jSwitchMode = NULL;
    USHORT mode[EPGE_NV_MAX_PORT] = {0};

    if ((env != NULL) && (jSwitchModeArray != 0))
    {
        length = NAT_GET_ARRAY_LEN(env,jSwitchModeArray);
        	jSwitchMode = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jSwitchModeArray);

        if (jSwitchMode != NULL)
        {
			for (count=0; ((count<length) && (count < EPGE_NV_MAX_PORT)); count++)
			{
				mode[count] = jSwitchMode[count];
			}
			status = ENGAPIStorageSetSwitchModes(mode);

			NAT_RELEASE_INTARRAY_ELEMENTS(env, jSwitchModeArray, jSwitchMode);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* Reset nvram settings wrt input items  */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natResetSettings(_in_ NatEnv *env, jclass thisClass,
    jintArray jNvramItemArray)
{
    jint    jRet    =   JNI_ERROR;
    STATUS  status  =   ERROR;
    USHORT  itemCount = 0;
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
    NVRAM_RESET_SETTINGS resetSettings[E_NV_MAX_ITEM] = {{0}};
#else
    NVRAM_RESET_SETTINGS resetSettings[NV_MAX_ITEM] = {{0}};
#endif

    if (jNvramItemArray)
    {
            USHORT  length    = NAT_GET_ARRAY_LEN(env, jNvramItemArray);
            jint*  jNvramItems       = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jNvramItemArray);

            if(jNvramItems != NULL)
            {

        for (itemCount=0; itemCount < length; itemCount++)
        {
#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
            /*Need to find proper solution*/
            if (TLV_NV_ALL_ITEM == jNvramItems[itemCount])
            {
                jNvramItems[itemCount] = E_NV_ALL_USER_SETTINGS;
            }
            resetSettings[itemCount].reset_item_id = jNvramItems[itemCount];
            resetSettings[itemCount].field_reset_mask = E_NV_ALL_FIELD_MASK;
#else
            if (NV_ALL_ITEM == jNvramItems[itemCount])
            {
                jNvramItems[itemCount] = E_NV_ALL_USER_SETTINGS;
            }
            resetSettings[itemCount].reset_item_id = jNvramItems[itemCount];
            resetSettings[itemCount].field_reset_mask = E_NV_ALL_FIELD_MASK;
#endif
        }

        status = ENGAPIStorageResetSettings (resetSettings);
            	        NAT_RELEASE_INTARRAY_ELEMENTS(env, jNvramItemArray, jNvramItems);

    	        }
    }

    if (status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

/* Audio Settings */

/* Get Audio Control settings from Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetAudioControl(NatEnv *env, jclass thisClass ,jobject jAudioControlObject)
    {
        STATUS  status  =   ERROR;
        PERSISTENT_AUDIO_CONTROL    audioControl = {{{{0}}}};
       JNI_AUDIO_CONTROL_REF jAudioControlObjectPtr = NULLVAL;

        if (jAudioControlObject)
        {
             jAudioControlObjectPtr =  (JNI_AUDIO_CONTROL_REF) NAT_GET_OBJREF(env,jAudioControlObject);
              audioControl.audioDeviceType =(DIGITAL_AUDIO_DEVICE) NAT_GET_INT(env, jAudioControlObjectPtr, audioDeviceType);

            /* Get Audio Settings */
            status = ENGAPIStorageGetAudioControl (&audioControl);


            /* Serialise Audio Control Object */
            if (status == OK)
            {
				status = SerialiseAudioControl (env,
												(const PERSISTENT_AUDIO_CONTROL*) &audioControl,
												jAudioControlObject);
            }
        }

        return (jint)status;
    }

/* Set the Audio Control setting in to Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetAudioControl(NatEnv *env, jclass thisClass ,jobject jAudioControlObject)
    {
        STATUS    status     =    ERROR;
        PERSISTENT_AUDIO_CONTROL    audioControl = {{{{0}}}};

        if (jAudioControlObject)
        {
            /* Deserialise the object */
            status = DeSerialiseAudioControl (env,
                (const JNI_AUDIO_CONTROL_REF) NAT_GET_OBJREF(env,jAudioControlObject),
                (PERSISTENT_AUDIO_CONTROL*) &audioControl);

            if (status == OK)
            {
                /* Store to Persistent Store */
                status = ENGAPIStorageSetAudioControl (&audioControl);

            }
        }

        return (jint)status;
    }

#ifdef FEATURE_AUTO_STANDBY

/* Get Auto standby settings from NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetAutoStandbyControl(NatEnv *env, jclass thisClass ,jobject jAutoStandbyObject)
    {
        STATUS  status  =   ERROR;
        PERSISTENT_AUTO_STANDBY_CONTROL    autoStandbyControl = {0};

        if (jAutoStandbyObject)
        {
            /* Get Auto standby Settings */
            status = ENGAPIStorageGetAutoStandbyControl(&autoStandbyControl);

            /* Serialise Auto standby Control Object */
            if (status == OK)
            {
				status = SerialiseAutoStandbyControl (env,
													(const PERSISTENT_AUTO_STANDBY_CONTROL*) &autoStandbyControl,
                									jAutoStandbyObject);
            }
        }
        return (jint)status;
    }

/* Store Auto standby settings to Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetAutoStandbyControl(NatEnv *env, jclass thisClass ,jobject jAutoStandbyObject)
    {
        STATUS status = ERROR;
        jint jRet = JNI_ERROR;
        PERSISTENT_AUTO_STANDBY_CONTROL autoStandbyControl = {0};

        if (jAutoStandbyObject)
        {
            /* Deserialise the object */
            status = DeSerialiseAutoStandbyControl(env,
                (const JNI_AUTO_STANDBY_CONTROL_REF) NAT_GET_OBJREF(env,jAutoStandbyObject),
                (PERSISTENT_AUTO_STANDBY_CONTROL*) &autoStandbyControl);

            if (status == OK)
            {
                /* Check for validity of the auto standby settings */
                status = ENGAPIAutoStandbySetAutoStandbyControl(&autoStandbyControl);
            }
        }

        jRet = (status == OK)? JNI_OK : ((status == ERROR) ? JNI_ERROR : (jint)status);

        return jRet;
    }

#endif /*FEATURE_AUTO_STANDBY*/

/* Locale settings */

/* Get Locale Control from NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetLocaleControl(NatEnv *env, jclass thisClass ,jobject jLocaleControlObject)
    {
        STATUS                      status          =   ERROR;
        PERSISTENT_LOCALE_CONTROL   localeControl   =   {0};

        if (jLocaleControlObject)
        {
            /* Get Locale Settings */
            status = ENGAPIStorageGetLocaleControl (&localeControl);

            if (status == OK)
            {
                localeControl.timeZoneOffset /= MINUTES_PER_HALFHOUR; /* convert minutes into halfhrs */

                /* Serialise the local control object */
                status = SerialiseLocaleControl (env,
                                                (const PERSISTENT_LOCALE_CONTROL*) &localeControl,
                                                jLocaleControlObject);
            }
        }
        return (jint)status;
    }

/* Set Locale Control to NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetLocaleControl(NatEnv *env, jclass thisClass , jobject jLocaleControlObject)
    {
        STATUS                      status          =   ERROR;
        PERSISTENT_LOCALE_CONTROL   localeControl   =   {0};

        if (jLocaleControlObject)
        {
            /* DeSerialise the local control object */
            status = DeSerialiseLocaleControl (env,
                (const JNI_LOCALE_CONTROL_REF) NAT_GET_OBJREF(env,jLocaleControlObject),
                (PERSISTENT_LOCALE_CONTROL*) &localeControl);

            if (status == OK)
            {
                localeControl.timeZoneOffset *= MINUTES_PER_HALFHOUR; /* convert halfhours into minutes */
                /* Store to the Persistent store */
                status = ENGAPIStorageSetLocaleControl (&localeControl);
            }
        }
        return (jint)status;
    }

#ifdef FEATURE_PSTN_CALLBACK
/* Modem settings */

/* Get Modem Control from Core NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetModemControl(NatEnv *env, jclass thisClass ,jobject jModemControlObject)
    {
        STATUS                      status          =   ERROR;
        PERSISTENT_MODEM_CONTROL    modemControl ={FALSE,0}          ;

        if (jModemControlObject)
        {
            /* Get modem settings */
            status = ENGAPIStorageGetModemControl(&modemControl);

            if (status == OK)
            {
                /* Serialise modem settings */
                status = SerialiseModemControl (env,
                    (const PERSISTENT_MODEM_CONTROL*) &modemControl,
                                                                    jModemControlObject);
            }
        }
        return (jint) status;
    }

/* Set Modem Control to Core NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetModemControl(NatEnv *env, jclass thisClass ,jobject jModemControlObject)
    {
        STATUS                      status          =   ERROR           ;
        PERSISTENT_MODEM_CONTROL    modemControl    =   {FALSE, 0}      ;

        if (jModemControlObject)
        {
            /* DeSerialise modem settings */
            status = DeSerialiseModemControl (env,
                (const JNI_MODEM_CONTROL_REF) NAT_GET_OBJREF(env,jModemControlObject),
                (PERSISTENT_MODEM_CONTROL*) &modemControl);

            if (status == OK)
            {
                /* Set modem settings */
                status = ENGAPIStorageSetModemControl(&modemControl);
            }
        }
        return (jint) status;
    }
#endif /* FEATURE_PSTN_CALLBACK */

/* OSD settings */

/* Get OSD Control from NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetOSDControl(NatEnv *env, jclass thisClass ,jobject jOSDControlObject)
{
    STATUS  status  =   ERROR;
    PERSISTENT_OSD_CONTROL  osdControl = {{{0}}};

    if (jOSDControlObject)
    {
        /* Get OSD settings */
        status = ENGAPIStorageGetOSDControl (&osdControl);

        if (status == OK)
        {
            /*Serialise OSD Control */
            status = SerialiseOSDControl (env,
                                        (const PERSISTENT_OSD_CONTROL*) &osdControl,
                                    jOSDControlObject);
        }
    }
    return (jint)status;
}

/* Set OSD Control to NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetOSDControl(NatEnv *env, jclass thisClass ,jobject jOSDControlObject)
    {
        STATUS  status  =   ERROR;
        PERSISTENT_OSD_CONTROL  osdControl = {{{0}}};

        if (jOSDControlObject)
        {
            /* DeSerialise OSD Control */
            status = DeSerialiseOSDControl (env,jOSDControlObject, (PERSISTENT_OSD_CONTROL*) &osdControl);
            if (status == OK)
            {
                /* Set OSD settings */
                status =  ENGAPIStorageSetOSDControl (&osdControl);
            }
        }
        return (jint)status;
    }

/* Screen Saver settings */

/* Get Screen Saver settings from NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetScreenSaverSettings(NatEnv *env, jclass thisClass ,jobject jScreenSaverSettingsObject)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    APPMGR_SCREENSAVER_SETTINGS screensaver_settings = {0};
    JNI_SCREENSAVER_SETTINGS_REF jni_ss_settings = NULLVAL;

    if (jScreenSaverSettingsObject)
    {
        jni_ss_settings = (JNI_SCREENSAVER_SETTINGS_REF) NAT_GET_OBJREF(env, jScreenSaverSettingsObject);
        /* Get Screen Saver settings */
        status = ENGAPIStorageGetScreenSaverSettings(&screensaver_settings);

        if (status == OK)
        {
            /*Serialise ScreenSaverSettings object. */
            status = SerialiseScreenSaverSettings(env, &screensaver_settings,
                        jni_ss_settings);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;
    return jRet;
}

/* Set Screen Saver settings to NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetScreenSaverSettings(NatEnv *env, jclass thisClass ,jobject jScreenSaverSettingsObject)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    APPMGR_SCREENSAVER_SETTINGS screensaver_settings = {0};
    JNI_SCREENSAVER_SETTINGS_REF jni_ss_settings = NULLVAL;

    if (jScreenSaverSettingsObject)
    {
        jni_ss_settings = (JNI_SCREENSAVER_SETTINGS_REF) NAT_GET_OBJREF(env, jScreenSaverSettingsObject);

        /* Deserialise ScreenSaverSettings Object. */
        status = DeSerialiseScreenSaverSettings(env, jni_ss_settings,
                    &screensaver_settings);

        if (status == OK)
        {
            /* Set Screen Saver settings */
            status = ENGAPIStorageSetScreenSaverSettings(&screensaver_settings);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;
    return jRet;
}

/* Get Front End Types from NVRAM */
NATEXPORT jintArray NATCALL NATPERSISTENTSTORE_natGetSelectedFrontEndTypes(
    NatEnv *env, jclass thisClass, jint jConfigType)
{
    STATUS status = ERROR;
    USHORT  num_of_front_end = 0;
    jintArray jFrontEndTypeArray = 0;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    if (env != NULL)
    {
        if (jConfigType == JNI_FRONTEND_CONFIG_TYPE_STORED)
        {
            /*Gets the front end type value from NVRAM*/
            status = ENGAPIStorageGetFrontEndTypes(front_end_types, &num_of_front_end);
        }
        else if (jConfigType == JNI_FRONTEND_CONFIG_TYPE_UPDATED)
        {
            /*Gets the front end type value from CORE*/
            status = ENGAPITransportStreamGetFrontEndTypes(front_end_types, &num_of_front_end);
        }

        if (status == OK)
        {
            jFrontEndTypeArray = JavaIntArrayFromCLongArray (env, (ULONG *)front_end_types,
                                                num_of_front_end);
        }
    }
    return jFrontEndTypeArray;
}

/* Set Front End Types to NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSelectedFrontEndTypes(
    NatEnv *env, jclass thisClass, jintArray jFrontEndTypeArray,  jboolean jPersist)
{
    UBYTE count = 0;
    USHORT length = 0;
    STATUS status = ERROR;
    jint* jFrontEndTypes = NULL;
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};

    if ((env != NULL) && (jFrontEndTypeArray != 0))
    {
        length = NAT_GET_ARRAY_LEN(env,jFrontEndTypeArray);
        	jFrontEndTypes = (jint *)NAT_GET_INTARRAY_ELEMENTS(env, jFrontEndTypeArray);

        if (jFrontEndTypes != NULL)
        {
            for (count=0; count<length && count < MAX_SUPPORTED_FRONT_ENDS; count++)
            {
                front_end_types[count] = jFrontEndTypes[count];
            }
            if (jPersist == TRUE)
            {
                /*Sets the front end type value into NVRAM*/
                status = ENGAPIStorageSetFrontEndTypes(front_end_types, length);
            }
            else
            {
                /*Sets the front end type value into CORE*/
                status = ENGAPITransportStreamSetFrontEndTypes(front_end_types, length);
            }
            	NAT_RELEASE_INTARRAY_ELEMENTS(env, jFrontEndTypeArray, jFrontEndTypes);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetInstallationMode(NatEnv *env, jclass thisClass)
    {
        jint    jRet    =   JNI_ERROR;
        USHORT  installation_mode  =   INVALID_MODE;

        /* gets the stored Installation mode from NVRAM */
        if(ENGAPIStorageGetInstallationMode(&installation_mode) == OK)
        {
            jRet = installation_mode;
        }

        return jRet;
    }

/* Sets the Installation Mode to NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetInstallationMode(NatEnv *env, jclass thisClass , jint jInstallationMode)
    {
        jint    retval  =   JNI_ERROR;

        /* sets the Installation mode type value in NVRAM */
        if(ENGAPIStorageSetInstallationMode((USHORT)jInstallationMode) == OK)
        {
            retval  =   JNI_OK;
        }

        return retval;
    }


/* Video settings */

/* Get Video Control from NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetVideoControl(NatEnv *env, jclass thisClass ,jobject jVideoControlObject)
    {
        STATUS status   =   ERROR;
        PERSISTENT_VIDEO_CONTROL    videoControl =  {{{{0}}}};

        if (jVideoControlObject)
        {
            /* Get Video Settings */
            status  =   ENGAPIStorageGetVideoControl (&videoControl);

            if (status == OK)
            {
                /* Serialise */
				status = SerialiseVideoControl (env,
				    							(const PERSISTENT_VIDEO_CONTROL*) &videoControl,
				     							jVideoControlObject );
            }
        }

        return (jint)status;
    }

/* Set Video Control to NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetVideoControl(NatEnv *env, jclass thisClass ,  jobject jVideoControlObject)
    {
        STATUS status   =   ERROR;
        PERSISTENT_VIDEO_CONTROL    videoControl =  {{{{0}}}};

        if(jVideoControlObject)
        {
            /* Serialise */
            status = DeSerialiseVideoControl (env,
                (const JNI_VIDEO_CONTROL_REF) NAT_GET_OBJREF(env,jVideoControlObject),
                (PERSISTENT_VIDEO_CONTROL*) &videoControl);

            if (status == OK)
            {
                /* Get Video Settings */
                status  =   ENGAPIStorageSetVideoControl (&videoControl);
            }
        }
        return (jint)status;
    }

/* VideoGuard Control */

/* Get VideoGuard Control from  NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetVideoGuardControl(NatEnv *env, jclass thisClass ,jobject jVideoGuardControlObject)
{
    STATUS  status  =   ERROR;
    PERSISTENT_VIDEOGUARD_CONTROL videoGuardControl = {{{{0}}}};

    if(jVideoGuardControlObject)
    {
        status = ENGAPIStorageGetVideoGuardControl(&videoGuardControl);

        if (status == OK)
        {
            status = SerialiseVideoGuardControl(env,
                (const PERSISTENT_VIDEOGUARD_CONTROL*) &videoGuardControl, jVideoGuardControlObject);
        }
    }

    return (jint)status;
}

/* Set VideoGuard Control to NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetVideoGuardControl(NatEnv *env, jclass thisClass,jobject jVideoGuardControlObject)
{
    STATUS  status  =   ERROR;
    PERSISTENT_VIDEOGUARD_CONTROL  videoGuardControl = {{{{0}}}};

    if (jVideoGuardControlObject)
    {
        /* Deserialise Video Guard Control object */
        status = DeSerialiseVideoGuardControl (env,
            (const JNI_VIDEOGUARD_CONTROL_REF) NAT_GET_OBJREF(env, jVideoGuardControlObject),
            (PERSISTENT_VIDEOGUARD_CONTROL*) &videoGuardControl );

        if (status == OK)
        {
            /* Set to Persistent Store */
            status = ENGAPIStorageSetVideoGuardControl(&videoGuardControl);
        }
    }
    return (jint)status;
}

/* Set password */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetPassword(NatEnv *env, jclass thisClass ,jbyteArray jPasswordByteArray)
    {
        jint    jRet            = JNI_ERROR ;
        STATUS  status    = ERROR;

        if(jPasswordByteArray)
        {
            USHORT  password_len    = NAT_GET_ARRAY_LEN(env,jPasswordByteArray);
            jbyte*  jpassword       = (jbyte *)NAT_GET_BYTEARRAY_ELEMENTS(env, jPasswordByteArray);

            if(jpassword != NULL)
            {
                /* Now only super user is supported from the CASM.
                *   So, passing SUPER_USER by default. In future, we need to pass current user-id.
                */
                status = ENGAPIStorageSetPassword(CA_SUPER_USER_ID, (UBYTE*)jpassword, (UBYTE)password_len);
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPasswordByteArray, jpassword);
            }
        }

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

        return jRet;
    }

/* LNB Settings */

/* Gets the size of the LNBConfigList */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTotalLNBSettings(NatEnv *env, jclass thisClass)
    {
        jint    jRet            = JNI_ERROR ;
        STATUS  status          = ERROR     ;
        USHORT  num_lnb_config  = 0         ;

        status = ENGAPIStorageGetTotalLNBConfig(&num_lnb_config);
        if(status == OK)
        {
            jRet = num_lnb_config;
        }
        return jRet;
    }

/* Stores the LNB Settings on to the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetLNBSettings(NatEnv *env, jclass thisClass, jint jIndex, jobject jObjLNBConfig)
    {
        jint            jRet                = JNI_ERROR ;
        STATUS          status              = ERROR     ;
        LNB_CONFIG_EX      lnbConfig           = {0}       ;

        if(jObjLNBConfig != 0)
        {
            status = DeSerialiseLNBConfig(env, &lnbConfig, jObjLNBConfig);
            if (status == OK)
            {
                status =   ENGAPIStorageSetLNBConfig((USHORT)jIndex, &lnbConfig);
            }
        }

        if (status == OK)
        {
            jRet = JNI_OK;
        }

        return (jint)status;
    }

/* Gets the LNB Settings from the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetLNBSettings(NatEnv *env, jclass thisClass ,jint jIndex, jobject jObjLNBConfig)
    {
        STATUS          status              = ERROR     ;
        LNB_CONFIG_EX  lnb_config          = {0}       ;

        if(jObjLNBConfig != 0)
        {
            status = ENGAPIStorageGetLNBConfig((USHORT)jIndex, &lnb_config);
            if (status == OK)
            {
                status = SerialiseLNBConfig(env, &lnb_config, jObjLNBConfig);
            }
        }
        return (jint)status;
    }

/* Transport Stream storage and retrievel from Persistent Store */

/* Get total number of transport stream */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTotalTransportStream(NatEnv *env, jclass thisClass )
    {
        jint    jRet                    = JNI_ERROR ;
        STATUS  status                  = ERROR     ;
        USHORT  num_transport_stream    = 0         ;

        status = ENGAPIStorageGetTotalTransportStream(&num_transport_stream);
        if(status == OK)
        {
            jRet = num_transport_stream;
        }

        return jRet;
    }

/* Stores the TransportStream Object on to the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetTransportStream(NatEnv *env, jclass thisClass,jint jIndex,jobject jObjTransportStream)
    {
        STATUS              status          =   ERROR;
        TRANSPORT_STREAM    transportStream =   {{0}};

        if(jObjTransportStream)
        {
            status = DeSerialiseTransportStream (env, jObjTransportStream, &transportStream );
            if (status == OK)
            {
                status = ENGAPIStorageSetTransportStream ((USHORT) jIndex, &transportStream);
            }
        }

        return (jint)status;
    }

/* Gets the TransportStream Object from the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTransportStream(
    NatEnv *env, jclass thisClass, jint jIndex,  jint jSource, jobject jObjTransportStream, jint jFrontEndType)
    {
        STATUS              status          =   ERROR;
        jint                retval          =   JNI_ERROR;
        TRANSPORT_STREAM    transportStream =   {{0}};

        if(jObjTransportStream)
        {
            status = ENGAPITransportStreamGetTSFromIndexSrc ((USHORT) jIndex, (USHORT)jSource,
                                    (ULONG) jFrontEndType, &transportStream);
            if( status == OK)
            {
                status = SerialiseTransportStream (env, jObjTransportStream, &transportStream);
            }
        }

        if( status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Gets the delivery Descriptor at the given index from the NVRAM Persistent store*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetDeliveryDescriptor(
    NatEnv *env, jclass thisClass ,jint jIndex,  jint jSource, jobject jDeliverDescriptorObj, jint jFrontEndType)
    {
        jint    retval  =   JNI_ERROR;
        STATUS  status  =   ERROR;
    	 USHORT front_end_type = 0;

        TRANSPORT_STREAM transport_stream = {{0}};

        if(jDeliverDescriptorObj != 0)
        {
            front_end_type = (ULONG)jFrontEndType;
            status = ENGAPITransportStreamGetTSFromIndexSrc((USHORT)jIndex, (USHORT)jSource,
                                    front_end_type, &transport_stream);

            if(status == OK)
            {
                if((transport_stream.ts_delivery_descriptor).tag == JNI_SATELLITE_TRANSPONDER)
                {
                    status = SerialiseSatelliteDelivery(env, jDeliverDescriptorObj,
                                                        &(transport_stream.ts_delivery_descriptor.network.satellite));
                }
                else if((transport_stream.ts_delivery_descriptor).tag == JNI_CABLE_TRANSPONDER)
                {
                    status = SerialiseCableDelivery(env, jDeliverDescriptorObj,
                                                    &(transport_stream.ts_delivery_descriptor.network.cable));
                }
				else if((transport_stream.ts_delivery_descriptor).tag == JNI_IP_TRANSPONDER)
				{
					status = SerialiseIPDeliveryFromIPDelObj(env, jDeliverDescriptorObj,
		                                                    &(transport_stream.ts_delivery_descriptor.network.ip));
				}
                else if((transport_stream.ts_delivery_descriptor).tag == JNI_TERRESTRIAL_TRANSPONDER)
                {
                    status = SerialiseTerrestrialDelivery(env, jDeliverDescriptorObj,
                                                        &(transport_stream.ts_delivery_descriptor.network.terrestrial));
                }
                else if((transport_stream.ts_delivery_descriptor).tag == JNI_TERRESTRIAL2_TRANSPONDER)
                {
                    status = SerialiseTerrestrial2Delivery(env, jDeliverDescriptorObj,
                                                        &(transport_stream.ts_delivery_descriptor.network.t2_terrestrial));
                }
            }
        }

        if( status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Gets the default entry point index from NVRAM persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetStratupEntryPointIndex(
    NatEnv *env, jclass thisClass, jint jFrontEndType,  jobject epIndex, jobject epSource)
{
    STATUS status = ERROR;
    JNI_INTEGER *ep_index = NULL;
    JNI_INTEGER *ep_source = NULL;
    USHORT entry_point_index = 0;
    USHORT entry_point_src = 0;

    ep_index = (JNI_INTEGER *)NAT_GET_OBJREF(env, epIndex);
    ep_source = (JNI_INTEGER *)NAT_GET_OBJREF(env, epSource);

    /* Get entry_point_index with respect to frontEnd type*/
    status = ENGAPITransportStreamGetStartupEntryPointInfo ((ULONG)jFrontEndType,
                        &entry_point_src, &entry_point_index);

    if ((status == OK) && (NULL != ep_index) && (NULL != ep_source))
    {
        NAT_SET_INT(env, ep_index, jValue, (jint)entry_point_index);
        NAT_SET_INT(env, ep_source, jValue, (jint)entry_point_src);
    }

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* Sets the default entry point index in NVRAM persistent store to the given index */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetStartupEntryPointIndex(
    NatEnv *env, jclass thisClass , jint jIndex, jint jFrontEndType)
{
    STATUS status =   ERROR;

    /* Set default startup_entry_point_index */
    status = ENGAPIStorageSetStartupEntryPointIndex((USHORT)jIndex,
        (ULONG)jFrontEndType);

    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

/* Gets the transport stream type, SATELLITE or CABLE BOX */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTransportStreamType(NatEnv *env, jclass thisClass )
    {
        STATUS status = ERROR;

        status = ENGAPITransportStreamGetEntryPointType();

        return (jint)status;
    }

/****************** User Package **********************/

/* Populates the user object of Java */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetUser(NatEnv *env, jclass thisClass , jint jIndex, jobject jUserObj)
    {
        STATUS				status			= ERROR;
        USER				user			= {0};
        jint				retval			= JNI_ERROR;

        if(jUserObj)
        {
            /* Get the User from NVRAM */
            status = ENGAPIStorageGetUser((USHORT) jIndex, &user);
            if (status == OK)
            {
                /* Serialise the user object with the given index */
                status = SerialiseUser(env, (const USER*) &user, jUserObj);
            }
        }

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;

    }

/* Stores the favourites service list in persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetUser(NatEnv *env, jclass thisClass , jint jUserID, jobject jUserObj, jobjectArray jObjFavListLocator, jint jSize)
    {

        jint			    retval				=  JNI_ERROR;
        STATUS			    status  			=  ERROR;
        USER			    user 				=  {0};
        FAV_SERVICE		    *fav_service_array	=  NULL;

        if (jUserObj)
        {
            /* Deserialise the user */
            status = DeSerialiseUser(env, (USER*) &user, (const JNI_USER_REF) NAT_GET_OBJREF(env,jUserObj));

            if (status == OK )
            {
                if ((user.commit_mask & COMMIT_USER_FAV_MASK) == COMMIT_USER_FAV_MASK)
                {
                    if (jSize > 0)
                    {
                        fav_service_array	= (FAV_SERVICE*)APIMalloc((size_t)(jSize * sizeof (FAV_SERVICE)));
                        if (fav_service_array != NULL)
                        {
                            status = NATPERSISTENTSTORE_DeSerialiseFavLocator (env, jSize, jObjFavListLocator,fav_service_array);
                        }
                    }
                    if (status == OK)
                    {
                        status  =   ENGAPIFavouritesSetFavouriteServiceList((USHORT) jUserID, fav_service_array, (USHORT)jSize);

                    }
                    if (fav_service_array != NULL)
                    {
                        APIFree(fav_service_array);
                    }
                }

                /* Allow only EPGE_NV_MAX_USER_NAME bytes to be stored */
                user.userName[EPGE_NV_MAX_USER_NAME-1] = '\0';

                /* Set the user related attributes into NVRAM */
                if (jUserID == ALL_USER_ID)
                {
                    jUserID = 0;
                }
                status |= ENGAPIStorageSetUser ((USHORT) jUserID, &user);
            }

        }
        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

#ifdef FEATURE_WISHLIST
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetWishListSize(NatEnv *env, jclass thisClass)
{
    USHORT wishlist_size = 0;
    jint jRet = JNI_ERROR;

    if (OK == ENGAPIWishListGetListSize(&wishlist_size))
    {
        jRet = (jint) wishlist_size;
    }
    return jRet;
}

NATEXPORT jint NATPERSISTENTSTORE_natSetWishList(NatEnv *env, jclass thisClass, jobjectArray jObjectArray, jint jSize)
{
    WISH_LIST_ITEM *wish_list_item = NULL;
    JNI_WISH_LIST_ITEM_REF jni_wish_list_item = 0;
    JNI_LOCATOR_OBJREF jni_locator = 0;
    STATUS status = ERROR;
    USHORT array_length = 0;
    USHORT idx = 0;

    if (env != NULL && jObjectArray != 0)
    {
        array_length = NAT_GET_ARRAY_LEN(env, jObjectArray);
        wish_list_item = (WISH_LIST_ITEM *) APIMalloc((size_t)sizeof(WISH_LIST_ITEM) * array_length);
        if (wish_list_item != NULL)
        {
            for(idx = 0; idx < array_length; idx++)
            {
                jni_wish_list_item =  (JNI_WISH_LIST_ITEM_REF) NAT_GET_OBJREF(env,
                    NAT_GET_OBJECTARRAY_ELEMENT(env, jObjectArray, idx));
                if (jni_wish_list_item != NULLVAL)
                {
                    jni_locator = (JNI_LOCATOR_OBJREF) NAT_GET_OBJREF(env,
                        NAT_GET_OBJECT(env, jni_wish_list_item, locator, "Lcom/nds/epg/appbase/Locator;"));
                    if (jni_locator != NULLVAL)
                    {
                        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_locator, contentIdentifier, "Ljava/lang/String;"),
                            (UBYTE *) wish_list_item[idx].content_identifier, EPGE_NV_MAX_LOCATOR_URI_LENGTH) ;
                    }
                }
            }
            status = ENGAPIWishListSetList(wish_list_item, array_length);
            APIFree(wish_list_item);
            wish_list_item = NULL;
        }
        else if (array_length == 0)
        {
            status = ENGAPIWishListRemoveAll();
        }
    }
    return status;
}

NATEXPORT jint NATPERSISTENTSTORE_natGetWishList(NatEnv *env, jclass thisClass,
    jobjectArray jObjWishList, jint jSize)
{
        STATUS  status  = ERROR;
        WISH_LIST_ITEM *wish_list_item = NULL;

    if(jObjWishList)
    {
        wish_list_item = (WISH_LIST_ITEM *)APIMalloc((size_t)(jSize * sizeof (WISH_LIST_ITEM)));
        if (wish_list_item != NULL)
        {
            memset(wish_list_item, 0, (sizeof(WISH_LIST_ITEM) * jSize));
            status = ENGAPIWishListGetList(wish_list_item);
            if (status == OK)
            {
                status = SerialiseWishList(env, jObjWishList, wish_list_item, jSize);
            }
            APIFree(wish_list_item);
        }
    }

    return (jint)status;
}

NATEXPORT jint NATPERSISTENTSTORE_natGetWishListLocatorTypes(NatEnv *env, jclass thisClass,
    jobjectArray jLocTypes, jint jSize)
{
    STATUS  status  = ERROR;
    jint jRet = JNI_ERROR;
    NAT_INT_OBJREF jni_locator_type = NULLVAL;
    LOCATOR_TYPE *loc_type_array = NULL;
    USHORT count = 0;

    if ((jLocTypes) && (jSize > 0))
    {
        loc_type_array = (LOCATOR_TYPE *)APIMalloc((size_t)(jSize * sizeof (LOCATOR_TYPE)));
        if (loc_type_array != NULL)
        {
            memset(loc_type_array, LOCATOR_TYPE_UNKNOWN, (sizeof(LOCATOR_TYPE) * jSize));
            status = ENGAPIWishListGetLocatorTypes(loc_type_array, (ULONG)jSize);
        }
        if (status == OK)
        {
            jRet = JNI_OK;

            /* Serialize the result source array and collapsed array. */
            for (count = 0; count < jSize; count++)
            {
                jni_locator_type =
                    (NAT_INT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jLocTypes, count));

                if (jni_locator_type != NULLVAL)
                {
                    NAT_SET_INT(env, jni_locator_type, value, (jint)loc_type_array[count]);
                }
                else
                {
                    jRet = JNI_ERROR;
                    break;
                }
            }
        }
        if (loc_type_array != NULL)
        {
            APIFree(loc_type_array);
            loc_type_array = NULL;
        }
    }
    return (jint)status;
}
#endif /* FEATURE_WISHLIST */

/* Gets the user profile memory slot status */
NATEXPORT jboolean NATCALL NATPERSISTENTSTORE_natIsValidUserProfileProperty(_in_ NatEnv *env, jclass thisClass, jint jUserCommitMask)
    {
        BOOLEAN is_valid_property    = FALSE;

        is_valid_property = ENGAPIStorageIsValidUserProfileProperty((ULONG)jUserCommitMask);

        return ((is_valid_property == TRUE)? JNI_TRUE : JNI_FALSE);
    }

/* Initialises the favourite service list array during the construction of the service list object */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetFavouriteServiceList(NatEnv *env, jclass thisClass , jint jUserID, jobjectArray jObjFavListLocator, jint jSize,
    	jint jFilter)
    {
        jint    retval  =   JNI_ERROR;

		STATUS				status				= ERROR;
		USHORT				idx				= 0;
		FAV_SERVICE			*fav_service_array	= NULL;

		if(jObjFavListLocator != 0 && jSize > 0)
        {
			fav_service_array	= (FAV_SERVICE*)APIMalloc((size_t)(jSize * sizeof (FAV_SERVICE)));

			if(fav_service_array != NULL)
			{
				for(idx = 0; idx < jSize; idx++)
				{
					fav_service_array[idx].chanNum = ILLEGAL_CHANNEL_NUMBER;
					fav_service_array[idx].userID  = (UBYTE)ILLEGAL_USER_ID;
        }
				status = ENGAPIFavouritesGetFavouriteServiceList((USHORT)jUserID, fav_service_array, (USHORT)jFilter);
        		if (status == OK)
        		{
					status = NATPERSISTENTSTORE_SerialiseFavLocator (env, jSize, jObjFavListLocator,
					fav_service_array);
				}
				APIFree(fav_service_array);
			}
		}

		if (status == OK || jSize == 0)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Gets the active user object */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetActiveUser(NatEnv *env, jclass thisClass , jobject jActiveUserObj)
    {
        jint    retval  =   JNI_ERROR;
        STATUS  status  =   ERROR;
        USHORT  userID  =   0;

        /* get the active user id */
        status = ENGAPIStorageGetActiveUser(&userID);

        /* use this index to get the user object */
        if(status == OK)
        {
            retval = NATPERSISTENTSTORE_natGetUser(env , 0, (jint) userID, jActiveUserObj);
        }

        return retval;
    }

/* Sets the active user with the given userID */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetActiveUser(NatEnv *env, jclass thisClass , jint jUserID)
    {
        jint    retval  =   JNI_ERROR;
        STATUS  status  =   ERROR;

        status  =   ENGAPIStorageSetActiveUser((USHORT)jUserID);

        if(status == OK)
        {
            retval  =   JNI_OK;
        }

        return retval;
    }


/* Copies the settings from one user to the other */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCloneUser(NatEnv *env, jclass thisClass , jint jUserID, jobject jUser)
    {
        STATUS status   = ERROR;
        USER   user     =   {0};
        jint   retval   =   JNI_ERROR;

        if (jUser)
        {
            /* Deserialise the java object */
            status = DeSerialiseUser(env, (USER*) &user, (const JNI_USER_REF) NAT_GET_OBJREF(env,jUser));

            /* Check that the two user IDs are not the same */
            if(status == OK)
            {
               /* Get the favourite service list from the user ID */
                status = ENGAPIFavouritesCopyServiceList( (USHORT) jUserID, user.userID);
            }
        }

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Remove the user from the users list at the given index */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natRemoveUserAtIndex(NatEnv *env, jclass thisClass , jint jIndex, jint jUserId)
    {
        USHORT  idx   =   (USHORT)jIndex;
        USHORT  UserId  =   (USHORT)jUserId;
        STATUS  status  =   ERROR;
        jint    retval  =   JNI_ERROR;

        status  =   ENGAPIStorageRemoveUser (idx, UserId);

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/****************** VideoGuard Package - Blocked Services **********************/

/* Gets the list of blocked services from NVRAM and serialises the data into a JAVA Object */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetBlockedServiceList(NatEnv *env, jclass thisClass , jintArray jBlockedChList)
    {
        STATUS  status  =   OK;
        jint    retval  =   JNI_ERROR;

        if(jBlockedChList)
        {
            LONG    *channelListPtr     =   (LONG*)NAT_GET_INTARRAY_ELEMENTS(env, jBlockedChList);
            if(channelListPtr != NULL)
            {
                USHORT  channelListSize     =   (USHORT)NAT_GET_ARRAY_LEN( env, jBlockedChList );

            /* Get the blocked channels from NVRAM */
            status = ENGAPIBlockedSetBlockedServiceList (channelListPtr, channelListSize);
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jBlockedChList, channelListPtr);
            }
        }

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Stores the list of blocked services to NVRAM by deserialising the data from a JAVA Object */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetBlockedServiceList(NatEnv *env, jclass thisClass , jintArray jBlockedChList, jint jFilter)
    {
        STATUS  status  =   ERROR;
        jint    retval  =   JNI_ERROR;

        if(jBlockedChList)
        {
            LONG    *channelListPtr     =   (LONG*)NAT_GET_INTARRAY_ELEMENTS(env, jBlockedChList);
            if(channelListPtr != NULL)
            {
                USHORT  channelListSize     =   (USHORT)NAT_GET_ARRAY_LEN( env, jBlockedChList );

            /* Get the blocked channels from NVRAM */
            status = ENGAPIBlockedGetBlockedServiceList (channelListPtr, channelListSize, (USHORT) jFilter);
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jBlockedChList, channelListPtr);
            }
        }

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Remove the given service from the blocked service list at the given index */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natRemoveBlockedChannelAtIndex(NatEnv *env, jclass thisClass , jint jIndex)
    {
        jint    retval = JNI_ERROR;
        STATUS  status = ERROR;

        status = ENGAPIBlockedRemoveChannelAtIndex((USHORT)jIndex);

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* clear the blocked service list */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natRemoveAllBlockedService(NatEnv *env, jclass thisClass )
    {
        STATUS  status  =   ERROR;
        jint    retval  =   JNI_ERROR;

        status = ENGAPIBlockedRemoveAllChannels();

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Gets the list of blocked service categories from NVRAM and serialises the data into a JAVA Object */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetBlockedServiceCategoryList(NatEnv *env, jclass thisClass , jobjectArray jBlockedSrvCatList,jint jSize)
    {
        STATUS  status  =   ERROR;
        jint    retval  =   JNI_ERROR;
        DVB_SERVICE_GENRE_INFO *svc_genre_info = NULL;
        USHORT idx = 0;

        if(jBlockedSrvCatList)
        {                    
	        status = OK;
			if(jSize > 0)
            {
                svc_genre_info = (DVB_SERVICE_GENRE_INFO *)APIMalloc((size_t)(jSize * sizeof (DVB_SERVICE_GENRE_INFO)));
                if (svc_genre_info != NULL)
                {           
                    memset(svc_genre_info, 0, (sizeof(DVB_SERVICE_GENRE_INFO) * jSize));                                        
                    for(idx = 0; idx < jSize; idx++)
                    {
                        status |= NATSI_DeSerialiseDVBServiceCategoryImplObj(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jBlockedSrvCatList, idx), (svc_genre_info + idx));
                    }
                }
            }

            if(status == OK)
            {
                /* Set the blocked service categories to NVRAM */
                status = ENGAPIBlockedSetBlockedServiceCategoryList (svc_genre_info, jSize);
            }

            if (svc_genre_info != NULL)
            {
                APIFree(svc_genre_info);
            }
        }

        if (status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/* Stores the list of blocked service categories to NVRAM by deserialising the data from a JAVA Object */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetBlockedServiceCategoryList(NatEnv *env, jclass thisClass , jobjectArray jBlockedSrvCatList)
    {
        STATUS  status  =   ERROR;
        jint    retval  =   JNI_ERROR;
        DVB_SERVICE_GENRE_INFO *svc_genre_info = NULL;
        USHORT idx = 0;
        USHORT  srvCatListSize = 0;
        
        if(jBlockedSrvCatList)
        {
            srvCatListSize = (USHORT)NAT_GET_ARRAY_LEN( env, jBlockedSrvCatList);
            if(srvCatListSize > 0)
            {
                svc_genre_info = (DVB_SERVICE_GENRE_INFO *)APIMalloc((size_t)(srvCatListSize * sizeof (DVB_SERVICE_GENRE_INFO)));
                if (svc_genre_info != NULL)
                {
                    memset(svc_genre_info, 0, (sizeof(DVB_SERVICE_GENRE_INFO) * srvCatListSize));
                    /* Get the blocked service categories from NVRAM */
                    status = ENGAPIBlockedGetBlockedServiceCategoryList(svc_genre_info,srvCatListSize);
                    if (status == OK)
                    {
                        for(idx = 0; idx < srvCatListSize; idx++)
                        {
                            status |= NATSI_SerialiseDVBServiceCategoryImplObj(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jBlockedSrvCatList, idx), (svc_genre_info + idx));
                        }
                    }
                    APIFree(svc_genre_info);
                }
            }
        }

        if (srvCatListSize == 0 || status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

#ifdef FEATURE_TIME_BASED_BLOCK
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTimeBasedServiceBlockConfig(NatEnv *env, jclass thisClass ,jobject jTimeBasedBlockConfig)
{
    STATUS status = ERROR;
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config = {0};

    status = ENGAPIStorageGetTimeBasedBlockConfig(&time_based_block_config,TIME_BASED_BLOCKED_MODE_SERVICE_LOCK);	
	if (status == OK)
	{
		status = SerializeTimeBasedBockConfig(env, &time_based_block_config, jTimeBasedBlockConfig);		
	}

	return (jint)status;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetTimeBasedServiceBlockConfig(NatEnv *env, jclass thisClass , jobject jTimeBasedBlockConfig)
{
    STATUS status = ERROR;
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config = {0};

    status = DeSerializeTimeBasedBockConfig(env, &time_based_block_config, jTimeBasedBlockConfig);
    if (status == OK)
    {
        status = ENGAPIStorageSetTimeBasedBlockConfig(&time_based_block_config,TIME_BASED_BLOCKED_MODE_SERVICE_LOCK);
    }
	
    return (jint)status;
}
#endif
/* Get the XTV control settings from persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetXTVControl(NatEnv *env, jclass thisClass ,jobject jXtvControlObj)
    {
        STATUS					status		=   ERROR;
        PERSISTENT_XTV_CONTROL  xtv_control =	{{{{0}}}};

        if (jXtvControlObj)
        {
            /* Get XTV settings */
            status = ENGAPIStorageGetXTVControl (&xtv_control);

            if (status == OK)
            {
                /*Serialise XTV Control */
                  status = SerialiseXTVControl (env,
							(const PERSISTENT_XTV_CONTROL*) &xtv_control,
							jXtvControlObj);
            }
        }
        return (jint)status;
    }


/* Set the XTV control settings to persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetXTVControl(NatEnv *env, jclass thisClass , jobject jXtvControlObj)
    {
        STATUS					status		=   ERROR;
        PERSISTENT_XTV_CONTROL	xtv_control	=	{{{{0}}}};

        if(jXtvControlObj)
        {
            status =  DeSerialiseXTVControl(env,
                            (const JNI_XTV_CONTROL_REF) NAT_GET_OBJREF(env, jXtvControlObj),
                            (PERSISTENT_XTV_CONTROL*) &xtv_control);
        }

        if(status == OK)
        {
            /* Set XTV settings */
            status =  ENGAPIStorageSetXTVControl(&xtv_control);
        }

        return (jint) status;
    }

/* Get the XTV Disk control settings from persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetXTVDiskControl(NatEnv *env, jclass thisClass ,jobject jXtvDiskControlObj)
    {
        XSTATUS						 xStatus        = XSTATUS_ERROR;
        PERSISTENT_XTV_DISK_CONTROL  xtvDiskControl = {0};

        if (jXtvDiskControlObj)
        {
            /* Get OSD settings */
            xStatus = ENGAPIStorageGetXTVDiskControl (&xtvDiskControl);

            if (xStatus == OK)
            {
                /*Serialise OSD Control */
				xStatus = SerialiseXTVDiskControl(env,
												(const PERSISTENT_XTV_DISK_CONTROL*) &xtvDiskControl,
												jXtvDiskControlObj);
            }
        }
        return (jint)xStatus;
    }


/* Set the XTV Disk control settings to persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetXTVDiskControl(NatEnv *env, jclass thisClass , jobject jXtvDiskControlObj)
    {
        XSTATUS         xStatus						  =   XSTATUS_ERROR;
        PERSISTENT_XTV_DISK_CONTROL xtvDiskControl    =   {0};

        if(jXtvDiskControlObj)
        {
            xStatus =  DeSerialiseXTVDiskControl(env,
                            (const JNI_XTV_DISK_CONTROL_REF)NAT_GET_OBJREF(env, jXtvDiskControlObj),
                            (PERSISTENT_XTV_DISK_CONTROL*) &xtvDiskControl);
        }

        if(xStatus == XSTATUS_OK)
        {
            /* Set XTV Disk settings */
            xStatus =  ENGAPIStorageSetXTVDiskControl (&xtvDiskControl);
        }

        return (jint) xStatus;
    }

/* Get the Playback Control settings from persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetPlaybackControl(NatEnv *env, jclass thisClass, jobject jPlaybackControlObj)
    {
        STATUS status = ERROR;
        PERSISTENT_PLAYBACK_CONTROL playbackControl = {0};

        if (jPlaybackControlObj)
        {
            /* Get Playback settings */
            status = ENGAPIStorageGetPlaybackControl(&playbackControl);

            if (status == OK)
            {
                /*Serialise Playback Control */
                status = SerialisePlaybackControl(env,
                                                (const PERSISTENT_PLAYBACK_CONTROL*) &playbackControl,
                                                jPlaybackControlObj);
            }
        }
        return (jint)status;
    }


/* Set the Playback Control settings to persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetPlaybackControl(NatEnv *env, jclass thisClass, jobject jPlaybackControlObj)
    {
        STATUS status = ERROR;
        PERSISTENT_PLAYBACK_CONTROL playbackControl = {0};

        if(jPlaybackControlObj)
        {
            status =  DeSerialisePlaybackControl(env,
                            (const JNI_PLAYBACK_CONTROL_REF)NAT_GET_OBJREF(env, jPlaybackControlObj),
                            (PERSISTENT_PLAYBACK_CONTROL*) &playbackControl);
        }

        if(status == OK)
        {
            /* Set Playback Control settings */
            status =  ENGAPIStorageSetPlaybackControl(&playbackControl);
        }

        return (jint) status;
    }


/************************************************************************/
/*  Mask to make distinguishion between different DD constant in Java        */
/************************************************************************/
#define DOLBY_DIGITAL_PREFERENCE_MASK           0x0020
#define DOLBY_DIGITAL_OUTPUT_MODE_MASK          0x0030
#define AUDIO_DEVICE_OUTPUT_MODE_MASK          0x0040

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetAudioDeviceOutputMode(NatEnv *env, jclass thisClass, jbyte audioDeviceType)
    {
        DIGITAL_AUDIO_FORMAT_PREFERNCE audioFormatPref;

        if(ENGAPIStorageGetAudioDeviceOutputPref((DIGITAL_AUDIO_DEVICE)audioDeviceType,&audioFormatPref) == ERROR)
        {
            audioFormatPref = DIGITAL_AUDIO_FORMAT_DECODED_PCM_PREF;
        }

        return (AUDIO_DEVICE_OUTPUT_MODE_MASK |(jint)audioFormatPref);
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetAudioDeviceOutputMode(NatEnv *env, jclass thisClass, jbyte audioDeviceType, jint jaudioFormatPref)
{
    STATUS status = ERROR;
    jint   retVal = JNI_ERROR;

    if((jaudioFormatPref & 0x00F0) == AUDIO_DEVICE_OUTPUT_MODE_MASK)
    {
        jaudioFormatPref = (0x000F & jaudioFormatPref);

        status =  ENGAPIStorageSetAudioDeviceOutputPref((DIGITAL_AUDIO_DEVICE)audioDeviceType,
            (DIGITAL_AUDIO_FORMAT_PREFERNCE)jaudioFormatPref);
        if (status == OK)
        {
            retVal = JNI_OK;
        }
        else if(status == ILLEGAL_FEATURE)
        {
            retVal = JNI_PARAM_ERROR;
        }
        else
        {
            retVal = JNI_ERROR;
        }
    }

    return retVal;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetDolbyDigitalOutputMode(NatEnv *env, jclass thisClass)
    {
        DOLBYDIGITAL_OPMODE dolbyOpMode;

        if(ENGAPIStorageGetDolbyOpMode(&dolbyOpMode) == ERROR)
        {
            dolbyOpMode = OPMODE_LINE_MONO;
        }

        return (DOLBY_DIGITAL_OUTPUT_MODE_MASK | (jint)dolbyOpMode);
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetDolbyDigitalOutputMode(NatEnv *env, jclass thisClass, jint jDolbyOpMode)
    {
        STATUS status;
        jint   retVal = JNI_ERROR;

        if((jDolbyOpMode & 0x00F0) == DOLBY_DIGITAL_OUTPUT_MODE_MASK)
        {
            jDolbyOpMode = (0x000F & jDolbyOpMode);

            status = ENGAPIStorageSetDolbyOpMode((DOLBYDIGITAL_OPMODE)jDolbyOpMode);
            if(status == OK)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetDolbyDigitalPreferenceStatus(NatEnv *env, jclass thisClass)
    {
        DOLBYDIGITAL_STATUS dolbyStatus;

        if(ENGAPIStorageGetDolbyEnableStatus(&dolbyStatus) == ERROR)
        {
            dolbyStatus = DD_NOT_PREFERRED;
        }

        return (DOLBY_DIGITAL_PREFERENCE_MASK | (jint)dolbyStatus);
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetDolbyDigitalPreferenceStatus(NatEnv *env, jclass thisClass, jint jDolbyStatus)
    {
        STATUS status;
        jint   retVal = JNI_ERROR;

        if((jDolbyStatus & 0x00F0) == DOLBY_DIGITAL_PREFERENCE_MASK)
        {
            jDolbyStatus = (0x000F & jDolbyStatus);

            status = ENGAPIStorageSetDolbyEnableStatus((DOLBYDIGITAL_STATUS)jDolbyStatus);
            if(status == OK)
            {
                retVal = JNI_OK;
            }
        }

        return retVal;
    }


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetEPGBuffer(NatEnv *env, jclass thisClass, jbyteArray jbufferOut,
        jint jStartIndex, jint jLength)
    {
        jint    retVal          = JNI_ERROR;
        UBYTE   *jEpgBuffer     = NULL;

        if(jbufferOut != 0)
        {
            jEpgBuffer = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jbufferOut);

            if(jEpgBuffer != NULL)
            {
                retVal = ENGAPIStorageGetEpgBuffer(jEpgBuffer,(USHORT)jStartIndex, (USHORT)jLength);
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jbufferOut, jEpgBuffer);
            }
        }

        return retVal;
    }
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetEPGBuffer(NatEnv *env, jclass thisClass, jbyteArray jbufferIn,
        jint jStartIndex, jint jBufferLength)
    {
        jint    retVal          = JNI_ERROR;
        UBYTE   *jEpgBuffer     = NULL;

        if(jbufferIn != 0)
        {
            jEpgBuffer = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jbufferIn);

            if(jEpgBuffer != NULL)
            {
                retVal = ENGAPIStorageSetEpgBuffer(jEpgBuffer, (USHORT)jStartIndex, (USHORT)jBufferLength);
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jbufferIn, jEpgBuffer);
            }
        }

        return retVal;
    }
/****************** OtherNetworkServiceList Manipulations***********************/

/* Gets the size of the NetworkConfigList */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTotalNetworkInfoSettings(NatEnv *env, jclass thisClass, jint jNwInfoType)
    {
        jint    jRet            = JNI_ERROR ;
        STATUS  status          = ERROR     ;
        USHORT  num_network_info= 0         ;

        status = ENGAPIStorageGetTotalNetworkInfo(&num_network_info, jNwInfoType);
        if(status == OK)
        {
            jRet = num_network_info;
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetNetworkInfoSettings(NatEnv *env, jclass thisClass,jint jIndex,jobject jObjNetworkInfo)
    {
        jint                jRet                = JNI_ERROR;
        STATUS              status              = ERROR     ;
        NETWORK_INFO 		network_info 		= {0, {{{{{0}}}}}};

        if (jObjNetworkInfo != 0)
        {
            status = DeSerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
            if (status == OK)
            {
                status = ENGAPIStorageSetNetworkInfo((USHORT)jIndex, &network_info);
            }

            if(status == OK)
            {
                jRet = JNI_OK;
            }
            else if(status == ILLEGAL_PARAMETER)
            {
                jRet = JNI_PARAM_ERROR;
            }
            else
            {
                jRet = JNI_ERROR;
            }

        }

        return jRet;
    }

/* Gets the NetworkInfo Settings from the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetNetworkInfoSettings(NatEnv *env, jclass thisClass ,jint jIndex, jobject jObjNetworkInfo)
    {
        jint                jRet                = JNI_ERROR ;
        STATUS              status              = ERROR     ;
        NETWORK_INFO  network_info 	= {0, {{{{{0}}}}}};
        JNI_NETWORK_INFO_REF jni_network_info     = NULLVAL;

        jni_network_info = (JNI_NETWORK_INFO_REF)NAT_GET_OBJREF(env, jObjNetworkInfo);
        if(jni_network_info != NULLVAL)
        {
            network_info.network_info_type = (UBYTE)NAT_GET_INT(env, jni_network_info, networkInfoType);
            switch(network_info.network_info_type)
            {
                case NETWORK_TYPE_SATELLITE:
                    status = ENGAPIStorageGetNetworkInfo((USHORT)jIndex, &network_info);
                    if(status == OK)
                    {
                        status = SerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
                    }
                    break;
                case NETWORK_TYPE_CABLE:
                    /* Nothing to be done, as this networkinfo used as dynamic input */
                    status = OK;
                    break;
                case NETWORK_TYPE_PRESET_CABLE:
                    status = ENGAPIStorageGetNetworkInfo((USHORT)jIndex, &network_info);
                    if(status == OK)
                    {
                        status = SerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
                    }
                    break;
                case NETWORK_TYPE_TERRESTRIAL:
                case NETWORK_TYPE_ISDB_TERRESTRIAL:
                {
                    status = ENGAPIStorageGetNetworkInfo((USHORT)jIndex, &network_info);
                    if (status == OK)
                    {
                        status = SerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
                    }
                    break;
                }

#ifdef FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT
                case NETWORK_TYPE_ATSC_TERRESTRIAL:
                    status = ENGAPIStorageGetNetworkInfo((USHORT)jIndex, &network_info);
                    if (status == OK)
                    {
                        status = SerialiseNetworkInfo(env, &network_info, jObjNetworkInfo);
                    }
                    break;
#endif /* FEATURE_ENABLE_THIRD_PARTY_ATSC_SCAN_SUPPORT */

                default:
                    break;
            }

            if (status == OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetNetworkConfigSettings(NatEnv *env, jclass thisClass,jint jIndex,jobject jObjNetworkConfig)
    {
        jint                jRet                = JNI_ERROR;
        STATUS              status              = ERROR     ;
        NETWORK_CONFIG      network_config      = {{{0}}};

        if (jObjNetworkConfig != 0)
        {
            status = DeSerialiseNetworkConfig(env, &network_config, jObjNetworkConfig);
            if (status == OK)
            {
                status = ENGAPIStorageSetNetworkConfig((USHORT)jIndex, &network_config);
            }

            if (status == OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetTotalNetworkConfigSettings(NatEnv *env, jclass thisClass, jint jNwInfoType)
    {
        jint    jRet                    = JNI_ERROR ;
        STATUS  status                  = ERROR     ;
        USHORT  num_network_config      = 0         ;

        status = ENGAPIStorageGetTotalNetworkInfo(&num_network_config, jNwInfoType);
        if(status == OK)
        {
            jRet = num_network_config;
        }

        return jRet;
    }

/* Gets the NetworkInfo Settings from the NVRAM Persistent storage */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetNetworkConfigSettings(NatEnv *env, jclass thisClass ,jint jIndex,jobject jObjNetworkConfig)
    {
        jint                jRet                = JNI_ERROR ;
        STATUS              status              = ERROR     ;
        NETWORK_CONFIG      network_config      = {{{0}}};
        CLIENT_NETWORK_INFO data = {{0}};

        if (jObjNetworkConfig != 0)
        {
            status = ENGAPIStorageGetNetworkConfig((USHORT)jIndex, &network_config);
            status |= ENGAPIOnSimGetClientNetworkInfo(network_config.network_id, &data);
        }

        if (status == OK)
        {
            network_config.network_id = data.network_id;
            network_config.num_network_ts = data.num_transponder;
            APIStrnCpy(network_config.network_name, data.network_name, EPGE_NV_MAX_SATELLITE_NAME);

            status = SerialiseNetworkConfig (env, &network_config, jObjNetworkConfig);
        }

	 	jRet = (status == OK)? JNI_OK : JNI_ERROR;
        return jRet;
    }


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetOtherNetworkServiceList(NatEnv *env, jclass thisClass, jobject jObjONSList)
    {
        jint                jRet                    = JNI_ERROR     ;
        STATUS              status                  = ERROR         ;
        DVB_SERVICE_FILTER  dvb_service_filter      = {0};

        JNI_OTHER_NETWORK_SERVICE_LIST_REF jni_other_network_service_list = NULLVAL;

        jni_other_network_service_list = (JNI_OTHER_NETWORK_SERVICE_LIST_REF)NAT_GET_OBJREF(env, jObjONSList);
        if(jni_other_network_service_list != NULLVAL)
        {
            if(NAT_GET_INT(env, jni_other_network_service_list, setFlag))
            {
                status = ENGAPIOnSimCommitOtherNetworkServiceList();
            }
            else
            {
                status = NATSI_DeSerialiseDVBServiceFilterImplObj(env, NAT_GET_OBJECT(env, jni_other_network_service_list, filter, "Lcom/nds/core/epg/si/service/DVBServiceFilterImpl;"), &dvb_service_filter);
                if(status == OK)
                {
                    status = ENGAPIOnSimCommitOtherNetworkServiceListAll(&dvb_service_filter,
                        (OTHER_NETWORK_SERVICES_LIST_TYPE)NAT_GET_INT(env, jni_other_network_service_list, listType),
                        (OTHER_NETWORK_SERVICE_USER_LIST_TYPE)NAT_GET_INT(env, jni_other_network_service_list, userServiceListType),
                        (USHORT)NAT_GET_INT(env, jni_other_network_service_list, size));
                }
            }
        }

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

        return jRet;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natRollbackOtherNetworkServiceList(NatEnv *env, jclass thisClass)
	{
		jint			jRet                    = JNI_ERROR     ;
        	STATUS		status           = ERROR     ;

		status = ENGAPIOnSimRollback();

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

        return jRet;
    }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCommitEPGServiceList(NatEnv *env, jclass thisClass, jint jListCategory)
    {
        jint        jRet            = JNI_ERROR;
        STATUS      status          = ERROR;

        status = ENGAPIServiceQueryCommitEPGServiceList((UBYTE)jListCategory, 0);

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

		return jRet;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCommitEPGServiceListEx(NatEnv *env,
    jclass thisClass, jobject jObjONSList, jint jOperMask)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    JNI_EPG_SERVICE_LIST_IMPL_OBJREF jni_ons_list = NULLVAL;

    jni_ons_list = (JNI_EPG_SERVICE_LIST_IMPL_OBJREF)NAT_GET_OBJREF(env, jObjONSList);
    if (jni_ons_list != NULLVAL)
    {
        status = ENGAPIServiceQueryCommitEPGServiceList((UBYTE)NAT_GET_INT(env, jni_ons_list, listCategory),
        (USHORT)jOperMask);
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natRollBackEPGServiceList(NatEnv *env, jclass thisClass, jint jListCategory)
    {
        jint            jRet             = JNI_ERROR;
        STATUS          status           = ERROR;

        status = ENGAPIServiceQueryRollBackEPGServiceList((UBYTE)jListCategory);

        jRet = (status == OK)? JNI_OK : JNI_ERROR;

		return jRet;
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/**** SCART Connectors ******/


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetScartScreenFormat(NatEnv *env, jclass thisClass , jint jDeviceType)
    {
        jint    retval          =   JNI_ERROR;
        STATUS  status          =   ERROR;
        SCART_PIN8_LEVELS   screenFormat    =   0;

        status = ENGAPIStorageGetScartScreenFormat((USHORT)jDeviceType,
                                                            &screenFormat);

        if(status == OK)
        {
            retval = (jint)screenFormat;
        }

        return retval;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetScartVideoFormat(NatEnv *env, jclass thisClass , jint jDeviceType)
    {
        jint    retval          =   JNI_ERROR;
        STATUS  status          =   ERROR;
        SCART_VIDEO_FORMATS   videoFormat    =   0;

        status = ENGAPIStorageGetScartVideoFormat((USHORT)jDeviceType,
                                                          &videoFormat);

        if(status == OK)
        {
            retval = videoFormat;
        }
        return retval;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetScartScreenFormat(NatEnv *env, jclass thisClass , jint jDeviceType, jint jScreenFormat)
    {
        jint    retval          =   JNI_ERROR;
        STATUS  status          =   ERROR;

        status = ENGAPIStorageSetScartScreenFormat((USHORT)jDeviceType,
                                                           (SCART_PIN8_LEVELS)jScreenFormat);

        if(status == OK)
        {
            retval = JNI_OK;
        }
        return retval;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetScartVideoFormat(NatEnv *env, jclass thisClass , jint jDeviceType, jint jVideoFormat)
    {
        jint    retval          =   JNI_ERROR;
        STATUS  status          =   ERROR;

        status = ENGAPIStorageSetScartVideoFormat((USHORT)jDeviceType,
                                                          (SCART_VIDEO_FORMATS)jVideoFormat);


        switch(status) {
            case OK:
                retval = JNI_OK;
                break;
            case NVRAM_FAILURE:
                retval = JNI_SCART_NVRAM_SET_FAILED;
                break;
            case ILLEGAL_FEATURE:
                retval = JNI_SCART_UNSUPPORTED_OPERATION;
                break;
            case ILLEGAL_PARAMETER:
                retval = JNI_SCART_ILLEGAL_PARAMETER;
                break;
            default:
                break;
        }


        return retval;
    }

/* Gets the Broadcasters Network ID from NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetBroadcasterNetworkId(NatEnv *env, jclass thisClass )
    {
        jint    retval      =   JNI_ERROR;
        STATUS  status      =   ERROR;
        USHORT  networkId   =   0;

        status = ENGAPIStorageGetNetworkId(&networkId);

        if(status == OK)
        {
            retval = (jint) networkId;
        }
        return retval;
    }

/* Sets the Broadcasters Network ID to NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetBroadcasterNetworkId(NatEnv *env, jclass thisClass , jint jNetworkId)
    {
        jint    retval      =   JNI_ERROR;
        STATUS  status      =   ERROR;

        if(jNetworkId > 0)
        {
            status = ENGAPIStorageSetNetworkId((USHORT)jNetworkId);

            if(status == OK)
            {
                retval = JNI_OK;
            }
        }
        return retval;
    }

/* Gets the ServiceList Mode from NVRAM */
NATEXPORT jbyte NATCALL NATPERSISTENTSTORE_natGetServiceListMode(NatEnv *env, jclass thisClass)
    {
        STATUS  status = ERROR;
        UBYTE   mode = 0;

        status = ENGAPIStorageGetServiceListMode(&mode);

        return (status == OK)? (jbyte)mode : (jbyte)JNI_ERROR;
    }

/*Sets the ServiceList Mode to NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetServiceListMode(NatEnv *env, jclass thisClass , jbyte jServiceListMode)
    {
        STATUS  status = ERROR;

        status = ENGAPIStorageSetServiceListMode((UBYTE)jServiceListMode);
        return (status == OK)? (jint)JNI_OK : (jint)JNI_ERROR;
    }


/* Get the EDID Config value from NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetEDIDConfig(NatEnv *env, jclass thisClass)
{
    jint            jRet            = JNI_ERROR;
    STATUS     status          = ERROR;

    UBYTE jmode;

    status = ENGAPIStorageGetEDIDConfig(&jmode);

    if(status == OK)
    {
        jRet = (jint)jmode;
    }

    return jRet;
}

/* Get the Country Code value from NVRAM */
NATEXPORT jstring NATCALL NATPERSISTENTSTORE_natGetCountryCode(NatEnv *env, jclass thisClass)
{
    jstring jCountryStr = 0;
    COUNTRY_CODE country_code = {{0}};

    if (ENGAPIStorageGetCountryCode(&country_code) == OK)
    {
        jCountryStr = JavaStringFromCDataArray(env, country_code.country, sizeof(COUNTRY_CODE));
    }

    return jCountryStr;
}

/* Set the EDID Config value to NVRAM */

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetEDIDConfig(NatEnv *env, jclass thisClass, jbyte jmode)
{
    jint            jRet            = JNI_ERROR;
    STATUS          status          = ERROR;


        status = ENGAPIStorageSetEDIDConfig(jmode);
        jRet = (status == OK) ? JNI_OK : JNI_ERROR;


    return jRet;
}



#ifdef FEATURE_HDSUPPORT
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetHDControl(NatEnv *env, jclass thisClass, jobject jHDControl)
	{
		jint            jRet            = JNI_ERROR	;
        STATUS          status          = ERROR		;

        PERSISTENT_HD_CONTROL      hd_control      = {0};

        if(jHDControl != 0)
        {
            status = ENGAPIStorageGetHDControl(&hd_control);

            if(status == OK)
			{
                status = SerializeHDControl(env, jHDControl, &hd_control);
                jRet = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetHDControl(NatEnv *env, jclass thisClass, jobject jHDControl)
	{
		jint            jRet            = JNI_ERROR	;
        STATUS          status          = ERROR		;

		PERSISTENT_HD_CONTROL      hd_control      = {0};

        if(jHDControl != 0)
        {
            status = DeSerializeHDControl(env, jHDControl, &hd_control);
            if(status == OK)
            {
                status = ENGAPIStorageSetHDControl(&hd_control);
                jRet = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natLoadHDPortSettings(NatEnv *env, jclass thisClass, jobject jHDPort)
	{
        jint    ret     = JNI_ERROR	;
        STATUS  status  = ERROR		;

        PERSISTENT_HD_PORT hd_port = {{0}};

        if(jHDPort != 0)
        {
			/* This Deserialization is require to keep all the properties of HDPort intact. */
			status = DeSerializeHDPort(env, jHDPort, &hd_port);
			if(status == OK)
			{
				status = ENGAPIStorageGetHDPort(&hd_port);
				if(status == OK)
				{
					status = SerializeHDPort(env, jHDPort, &hd_port);
					ret = (status == OK) ? JNI_OK : JNI_ERROR;
				}
			}
		}

        return ret;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSaveHDPortSettings(NatEnv *env, jclass thisClass, jobject jHDPort)
	{
        jint				ret     = JNI_ERROR;
        STATUS				status  = ERROR;
	    PERSISTENT_HD_PORT	hd_port = {{0}};

        if(jHDPort != 0)
        {
            status = DeSerializeHDPort(env, jHDPort, &hd_port);
            if(status == OK)
            {
                status = ENGAPIStorageSetHDPort(&hd_port);
                ret = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }
        return ret;
	}

NATEXPORT jint NATCALL  NATPERSISTENTSTORE_natGetPbitDCRes(NatEnv *env, jclass thisClass)
{
	jint jRet = JNI_ERROR;
	UBYTE video_mode = 0;

	if (ENAPIStorageGetPbitDCVideoMode(&video_mode) == OK)
	{
		jRet = (jint)video_mode;
	}

	return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetPbitDCRes(NatEnv *env, jclass thisClass, jint video_mode)
{
	jint jRet = JNI_ERROR;

	if (ENAPIStoragePutPbitDCVideoMode((UBYTE)video_mode) == OK)
	{
		jRet = JNI_OK;
	}

	return jRet;
}
#endif /* FEATURE_HDSUPPORT */

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetLNBModeTYPE(NatEnv *env, jclass thisClass , jint jLnbMode)
	{
		jint	retval	=	JNI_ERROR;
		STATUS	status	=	ERROR;

        status = ENGAPIStorageSetLNBMode((UBYTE)jLnbMode);

		if(status == OK)
		{
			retval = JNI_OK;
		}

		return retval;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetLNBModeTYPE(NatEnv *env, jclass thisClass)
	{
		jint			jRet		= JNI_ERROR;
		STATUS			status		= ERROR;
        UBYTE           sat_cr_mode = 0;

		status = ENGAPIStorageGetLNBMode(&sat_cr_mode);

		if(status == OK)
		{
            jRet = (jint)sat_cr_mode;
		}
		return jRet;
	}

/*JNI call for setting the SATCR Config UB Set*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSatCrUBConfigSet(NatEnv *env, jclass thisClass , jint jSatCrUBConfigSet)
    {
        jint    retval = JNI_ERROR;
        STATUS  status = ERROR;

        status = ENGAPIStorageSetSatCrUBConfigSet((UBYTE)jSatCrUBConfigSet);

        if(status == OK)
        {
            retval = JNI_OK;
        }

        return retval;
    }

/*JNI call to get the SATCR Config UB Set*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetSatCrUBConfigSet(NatEnv * env,jclass thisClass)
    {
        jint    jSatCrUBConfigSet = -1;/*invalid configset*/
        STATUS  status  = ERROR;
        UBYTE   satcr_ub_config_set = 0;

        status = ENGAPIStorageGetSatCrUBConfigSet(&satcr_ub_config_set);

        if(status == OK)
        {
            jSatCrUBConfigSet = (jint)satcr_ub_config_set;
        }
        return jSatCrUBConfigSet;
    }


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetActiveUserbandInfo(NatEnv *env, jclass thisClass,	jint jTunerId, jobject jobjUserbandconfig, jint satcrIdx)
	{
		jint					jRet	  = JNI_ERROR;
		STATUS					status	  = ERROR;
		USERBAND_CONFIG 		userband  = {0};

		status = ENGAPIStorageGetActiveUserbandInfo((UBYTE)jTunerId, &userband, (USHORT)satcrIdx);

		if(status == OK)
		{
			status = SerialiseUserbandConfig(env, jobjUserbandconfig, &userband);
		}

		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetActiveUserbandInfo(NatEnv *env, jclass thisClass,	jint jTunerId, jobject jobjUserbandconfig, jint satcrIdx)
	{
		jint					jRet		= JNI_ERROR;
		STATUS					status		= ERROR;
		USERBAND_CONFIG 		userband	= {0};

		status = DeSerialiseUserbandConfig(env, jobjUserbandconfig, &userband);
		if(status == OK)
		{
			status = ENGAPIStorageSetActiveUserbandConfigList((UBYTE)jTunerId, &userband, (USHORT) satcrIdx);
		}

		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetSatCrConfig(NatEnv *env, jclass thisClass,	jint jIndex, jobject jobjNetworkInformation)
	{
		STATUS					status	  = ERROR;
		NETWORK_CONFIG  info  = {{{0}}};

		if(ENGAPIStorageGetSatCrConfig((USHORT)jIndex, &info) == OK)
		{
			status = SerialiseNetworkConfig(env, &info, jobjNetworkInformation);
		}

		return  (OK == status )? JNI_OK : JNI_ERROR;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSatCrConfig(NatEnv *env, jclass thisClass,	jint jIndex, jobject jobjNetworkInfo)
{
	STATUS					status		= ERROR;
	NETWORK_CONFIG	 		info		= {{{0}}};

	if( OK == DeSerialiseNetworkConfig(env, &info, jobjNetworkInfo))
	{
		status = ENGAPIStorageSetSatCrConfig((USHORT)jIndex, &info);
	}

	return  (OK == status )? JNI_OK : JNI_ERROR;
}


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetPinControlInfo (NatEnv* env,  jclass thisClass,jobject jobjpincontrol)
	{
		jint			jRet	        = JNI_ERROR;
		STATUS			status	        = ERROR;
		PIN_CONTROL 	parentalconfig  = {0};

		if(env != NULL)
		{
			status = ENGAPIStorageGetPinControl(PIN_TYPE_CARD, &parentalconfig);
			if(status == OK)
			{
				status = SerialisePinControl(env, jobjpincontrol, &parentalconfig);
			}

			if(status == OK)
			{
				jRet = JNI_OK;
			}
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetPinControlInfo(NatEnv* env, jclass thisClass, jobject jobjpincontrol )
	{
		jint					jRet		= JNI_ERROR;
		STATUS					status		= ERROR;
		PIN_CONTROL 		pincontrol	= {0};

		if(env != NULL)
		{
			status = DeSerialisePinControl(env, jobjpincontrol, &pincontrol);
			if(status == OK)
			{
				status = ENGAPIStorageSetPinControl(PIN_TYPE_CARD, &pincontrol);
			}

			if(status == OK)
			{
				jRet = JNI_OK;
			}
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetUserbandConfigList(NatEnv *env, jclass thisClass , jobjectArray jObjUsebandConfiglist, jint jStartIdx, jint jNumUserband, jint satcrIdx)
	{
		jint				jRet				= JNI_ERROR	;
		STATUS				status				= ERROR		;
		SATCR_CONFIG		userband_list		= {{0}}		;

		if(jObjUsebandConfiglist != 0)
		{
			status = DeSerialiseJavaUserbandConfigList(env, jObjUsebandConfiglist, jStartIdx, jNumUserband, &userband_list);
			if(status == OK)
			{
				status = ENGAPIStorageSetUserbandConfigList(&userband_list, (USHORT)satcrIdx);
				if(status == OK)
				{
					jRet = JNI_OK;
				}
			}
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetUserbandConfigList(NatEnv *env, jclass thisClass , jobject jObjArrayUserbandList, jint jStartIdx , jint jNumUserband, jint satcrDevice, jint satcrIdx)
	{
		jint				jRet			= JNI_ERROR 	;
		XSTATUS 			xstatus 		= XSTATUS_ERROR ;
		SATCR_CONFIG		userband_list	= {{0}}			;

		xstatus = ENGAPIStorageGetUserbandConfigList(&userband_list, satcrDevice, (USHORT)satcrIdx);
		if(xstatus == XSTATUS_OK)
		{
			xstatus = SerialiseJavaUserbandConfigObjArray(env, jObjArrayUserbandList, jStartIdx,
														  jNumUserband, &userband_list);
		}

		if(xstatus == XSTATUS_OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetActiveNumOfLnbs(NatEnv *env, jclass thisClass, jint jNumOfLnb)
	{
		jint 	jRet 	= JNI_ERROR;
		STATUS 	status 	= ERROR;

		status = ENGAPIStorageSetActiveNumOfLNBConfig((USHORT)jNumOfLnb);
		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetActiveNumOfLnbs(NatEnv *env, jclass thisClass)
	{
		jint jRet = JNI_ERROR;
		STATUS status = ERROR;
		USHORT num_of_lnb_config;

		status = ENGAPIStorageGetActiveNumOfLNBConfig(&num_of_lnb_config);
		if(status == OK)
		{
			jRet = num_of_lnb_config;
		}

		return jRet;
	}
/* Selects the IR protocol and store toPersistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetActiveIRUnitProtocol(NatEnv *env, jclass thisClass, jint jIRUnit)
	{
		jint 	jRet 	= JNI_ERROR;
		STATUS 	status 	= ERROR;

		status = ENGAPIStorageSetActiveIRUnitProtocol((UBYTE)jIRUnit);
		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}
/* Get the Active IR UNIT protocol value from Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetActiveIRUnitProtocol(NatEnv *env, jclass thisClass, jobject jIRUnit)
	{
		jint 		jRet = JNI_ERROR;
		STATUS 		status = ERROR;
		XULONG 		activeIRUnit = 0;
		NAT_INT_OBJREF jCS =   NULLVAL;

		if ((env != NULL) && (jIRUnit != 0))
		{
			status = ENGAPIStorageGetActiveIRUnitProtocol((UBYTE*)&activeIRUnit);
			if(status == OK)
			{
	        	if ((jCS = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jIRUnit)) != NULLVAL)
	            {
                        NAT_SET_INT(env, jCS, value, activeIRUnit);
	                jRet = JNI_OK;
	            }
			}
		}
		return jRet;
	}


/* Remote TV */

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natEnableRemoteTVControl(NatEnv *env, jclass thisClass, jboolean jEnabled)
	{
		jint	jRet		= JNI_ERROR;
		STATUS	status		= ERROR;

		status = ENGAPIStorageEnableRemoteTVControl(jEnabled);
		if(status == OK)
		{
			jRet = JNI_OK;
		}

		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natIsRemoteTVControlEnabled(NatEnv *env, jclass thisClass)
	{
		jint	jRet				= JNI_ERROR;
		STATUS	status				= ERROR;
		BOOLEAN irReceiverStatus	= FALSE;

		 status = ENGAPIStorageIsRemoteTVControlEnabled(&irReceiverStatus);
		 if(status == OK)
		 {
				jRet = (jint)irReceiverStatus;
		 }
		 return jRet;
	}


/* IP Configuration */

#ifdef FEATURE_IP_SUPPORT
/* Get IPConfig Control from NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetIPConfigControl(NatEnv *env, jclass thisClass ,jobject jIPConfigControlObject)
    {
        STATUS                      status            =   ERROR;
        PERSISTENT_IPCONFIG_CONTROL ip_config_control =   {0};
        jint                        retval            =   JNI_ERROR;

        if (jIPConfigControlObject != 0)
        {
                    /* DeSerialise IPConfig object  to get the device Type in ip_config_control structure*/
            status = DeSerialiseIPConfigControl (env,
                (const JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigControlObject),
                (PERSISTENT_IPCONFIG_CONTROL*) &ip_config_control);
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
            /* Get IPConfig settings */
            status = ENGAPIStorageGetIPConfigControlEx(&ip_config_control);
#else
            /* Get IPConfig settings */
            status = ENGAPIStorageGetIPConfigControl(&ip_config_control);
#endif

            if (status == OK)
            {
                /* Serialise IPConfig settings */
                status = SerialiseIPConfigControl (env,
                    (const PERSISTENT_IPCONFIG_CONTROL*) &ip_config_control,jIPConfigControlObject);
            }
        }

        retval = CovertIPStatusToJNIStatus(GET_IP_PARAMETERS, status);

        return retval;
    }

/* Set IPConfig Control to NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetIPConfigControl(NatEnv *env, jclass thisClass ,jobject jIPConfigControlObject)
    {
        STATUS                      status            =   ERROR;
        PERSISTENT_IPCONFIG_CONTROL ip_config_control =   {0};
        jint                        retval            =   JNI_ERROR;

        if (jIPConfigControlObject != 0)
        {
            /* DeSerialise IPConfig settings */
            status = DeSerialiseIPConfigControl (env,
                (const JNI_IPCONFIG_CONTROL_REF) NAT_GET_OBJREF(env,jIPConfigControlObject),
                (PERSISTENT_IPCONFIG_CONTROL*) &ip_config_control);
            if (status == OK)
            {
                /* Set IPConfig settings */
#ifdef FEATURE_MULTI_IF_COEXISTENCE_SUPPORT
                status = ENGAPIStorageSetIPConfigControlEx(&ip_config_control);
#else
                status = ENGAPIStorageSetIPConfigControl(&ip_config_control);
#endif
            }
        }

        retval = CovertIPStatusToJNIStatus(SET_IP_PARAMETERS, status);

        return retval;
    }

/* Get IP Parameters from CORE */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetIPParameter(NatEnv *env, jclass thisClass, jobject jIPConfigControlObject, jint jIPParameter)
    {
        jint            retval                      =   JNI_ERROR;
        STATUS          status                      =   ERROR;
        IP_VERSION      version                     =   0;
        UBYTE           address[MAX_IP_ADDR_LEN]    =   {0};

        if (jIPConfigControlObject != 0)
        {
            status = ENGAPIStorageGetIPParameter((IP_PARAMETER)jIPParameter, address, &version);

            if (status == OK)
            {
                status = SerialiseIPParameter(env, address, version, (IP_PARAMETER)jIPParameter,jIPConfigControlObject);
            }
        }

        retval = (jint) status;

        return retval;
    }

#endif /* FEATURE_IP_SUPPORT */

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
/* Return path Configuration */
/* Get Returnpath configuration from NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetReturnPathConfiguration(NatEnv *env ,
        jclass thisClass, jobject jReturnPathConfigObj)
{
    STATUS                  status                = ERROR;
    jint                    retval                = JNI_ERROR;
    JNI_RETURNPATH_CONFIG_REF jReturnPathConfig      = NULLVAL;
    PERSISTENT_RETURNPATH_CONFIG rpath_config     = {0};

    if (jReturnPathConfigObj != 0)
    {
        /* Get Returnpath configuration */
        status = ENGAPIStorageGetReturnPathConfiguration(&rpath_config);

        if (status == OK)
        {
            /* Serialise ReturnPath configuration  */
            jReturnPathConfig = (JNI_RETURNPATH_CONFIG_REF) NAT_GET_OBJREF(env,jReturnPathConfigObj);
            NAT_SET_INT(env, jReturnPathConfig, portIndex, (jint)rpath_config.port_index);
            NAT_SET_BYTE(env, jReturnPathConfig, networkDeviceType, (jbyte)rpath_config.device_type);
            retval = JNI_OK;
        }
    }
    return retval;
}
#endif /* defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_DYNAMIC_RETURNPATH) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)*/

#if defined(FEATURE_SELECT_NETWORK_INTERFACE) || defined(FEATURE_NW_USER_PREF_WITHOUT_REBOOT)
/* Set ReturnPath configuration to NVRAM Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetReturnPathConfiguration(NatEnv *env ,
    jclass thisClass, jobject jReturnPathConfigObj)
{
    STATUS                 status             = ERROR;
    jint                   retval             = JNI_ERROR;
    JNI_RETURNPATH_CONFIG_REF jReturnPathConfig  = NULLVAL;
    PERSISTENT_RETURNPATH_CONFIG rpath_config = {0};

    if (jReturnPathConfigObj != 0)
    {
        /* DeSerialise Returnpath configuration*/
        jReturnPathConfig = (JNI_RETURNPATH_CONFIG_REF) NAT_GET_OBJREF(env,jReturnPathConfigObj);
        if (jReturnPathConfig != NULLVAL)
        {
            /* Set ReturnPath configuration */
            rpath_config.port_index  = (USHORT)NAT_GET_INT(env, jReturnPathConfig, portIndex);
            rpath_config.device_type = (UBYTE)NAT_GET_BYTE(env, jReturnPathConfig, networkDeviceType);
            status = ENGAPIStorageSetReturnPathConfiguration(&rpath_config);

            if (status == OK)
            {
                retval = JNI_OK;
            }
        }
    }
    return retval;
}
#endif /*  (FEATURE_SELECT_NETWORK_INTERFACE) || (FEATURE_NW_USER_PREF_WITHOUT_REBOOT) */

/*creates the list of users for the favourite channel*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCreateUserListCache(NatEnv *env, jclass thisClass, jint jChannelNum)
	{
		jint                    jRet            		= JNI_ERROR ;
		USHORT 					user_list_size			= 0;
        STATUS                  status          		= ERROR     ;
        USHORT                  fav_users[EPGE_NV_MAX_NUM_USERS]= {0}      ;

		if( jChannelNum != ILLEGAL_CHANNEL_NUMBER )
		{
        status = ENGAPIFavouritesGetUserListCache((SERVICE_CHANNEL_NUM)jChannelNum, fav_users, &user_list_size );
        if(status == OK)
        {
	            jRet = (jint)user_list_size;
	        }
        }
        return jRet;
	}


/*gives the list of users for the favourite channel*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetUserList(NatEnv * env, jclass thisClass, jint jChannelNum,
        jintArray jintArrayUserList, jint jStartIdx, jint jNumUsers)
    {
        jint            		jRet                = 	JNI_ERROR     ;
		jint 					userindex			= 	0			  ;
		USHORT					user_list_size		= 	0			  ;
        STATUS          		status              = 	ERROR         ;
        USHORT                  fav_users[EPGE_NV_MAX_NUM_USERS]= {0}      ;
		LONG					*user_id_list 		= NULL;



        if((void *)jintArrayUserList != NULL && jChannelNum != ILLEGAL_CHANNEL_NUMBER )
        {
            user_id_list = (LONG *)NAT_GET_INTARRAY_ELEMENTS(env, jintArrayUserList);
			if(user_id_list != NULL)
			{
                status = ENGAPIFavouritesGetUserListCache((SERVICE_CHANNEL_NUM)jChannelNum, fav_users, &user_list_size );
		    	if(status == OK)
		    	{
		    		for(userindex = 0; userindex < jNumUsers; userindex++)
					{
                        user_id_list[userindex] = fav_users[userindex];
					}

		    	}
		    	NAT_RELEASE_INTARRAY_ELEMENTS(env, jintArrayUserList, user_id_list);
			}
    	}
		if( status == OK )
		{
			jRet = JNI_OK;
		}


		return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetNvramVersionInfo(NatEnv *env, jclass thisClass, jobject jNvramVersionInfo)
{
    jint                    jRet                    = JNI_ERROR;
    STATUS                  status                  = ERROR;
    NVRAM_HEADER_INFO       prev_nvram_version      = {0};
    NVRAM_HEADER_INFO       current_nvram_version   = {0};
        JNI_NVRAM_VERSION_INFO_REF jni_nvram_version_info  = NULLVAL;

    if (jNvramVersionInfo != 0)
    {
        status = ENGAPIStorageGetNvramVersionInfo(&prev_nvram_version, &current_nvram_version);

        if (status == OK)
        {
            /*serialize and populate the java object*/
                jni_nvram_version_info = (JNI_NVRAM_VERSION_INFO_REF)NAT_GET_OBJREF(env, jNvramVersionInfo);

                if ( jni_nvram_version_info != NULLVAL )
            {
                    NAT_SET_INT(env, jni_nvram_version_info, prevFormatVersion, (jint) prev_nvram_version.format_version);
                    NAT_SET_INT(env, jni_nvram_version_info, prevUpdateVersion, (jint) prev_nvram_version.update_version);
                    NAT_SET_INT(env, jni_nvram_version_info, formatVersion, (jint) current_nvram_version.format_version);
                    NAT_SET_INT(env, jni_nvram_version_info, updateVersion, (jint) current_nvram_version.update_version);

                jRet = JNI_OK;
            }
         }
     }
     return jRet;
}

#ifdef FEATURE_CALLER_ID_SUPPORT
/* Gets the CallerID Display Duration from NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetCallerIDDisplayDuration(NatEnv *env, jclass thisClass)
    {
        jint    retval      =   JNI_ERROR;
        STATUS  status      =   ERROR;
        UBYTE  duration   =   0;

        status = ENGAPIStorageGetCallerIDDuration(&duration);

        if(status == OK)
        {
            retval = (jint) duration;
        }
        return retval;
    }

/* Sets the CallerID Display Duration to NVRAM */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetCallerIDDisplayDuration(NatEnv *env, jclass thisClass , jint jDuration)
    {
        jint    retval      =   JNI_ERROR;
        STATUS  status      =   ERROR;

        if(jDuration >= 0)
        {
            status = ENGAPIStorageSetCallerIDDuration((UBYTE)jDuration);

            if(status == OK)
            {
                retval = JNI_OK;
            }
        }
        return retval;
    }
#endif /* FEATURE_CALLER_ID_SUPPORT */

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCheckSecondaryPinControlStatus(
        NatEnv *env, jclass thisClass , jint jSecondaryPinId)
{
    jint    jRet    =   JNI_ERROR;
    STATUS  status  =   ERROR;

    status = ENGAPIStorageCheckSecondaryPinControlStatus(
                    (PIN_CONTROL_ITEM_ID)jSecondaryPinId);

    if(status == OK)
        jRet = JNI_OK;

    return jRet;
}


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSecondaryPassword(NatEnv *env,
    jclass thisClass, jint jSecondaryPinId,jbyteArray jPasswordByteArray)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    USHORT password_len = 0;
    jbyte *jpassword = NULL;

    if(jPasswordByteArray)
    {
        password_len = NAT_GET_ARRAY_LEN(env,jPasswordByteArray);
        jpassword = (jbyte *)NAT_GET_BYTEARRAY_ELEMENTS(env, jPasswordByteArray);

        if(jpassword != NULL)
        {
            status = ENGAPIStorageSetSecondaryPassword(
                (PIN_CONTROL_ITEM_ID)jSecondaryPinId,
                (UBYTE*)jpassword,(UBYTE)password_len);
           NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPasswordByteArray, jpassword);
        }
    }

    if(status == OK)
        jRet = JNI_OK;

    return jRet;
}
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSecondaryPinControlState(
    NatEnv *env, jclass thisClass,jint jSecondaryPinId, jboolean state)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;

    status = ENGAPIStorageSetSecondaryPinControlState(
                    (PIN_CONTROL_ITEM_ID)jSecondaryPinId,(UBYTE)state);

    if(status == OK)
        jRet = JNI_OK;

    return jRet;
}

NATEXPORT jboolean NATCALL NATPERSISTENTSTORE_natGetSecondaryPinControlState(
            NatEnv *env, jclass thisClass,jint jSecondaryPinId)
{
    STATUS status = ERROR;
    UBYTE pin_control_state = 0;
    jboolean jPinControlState = NAT_FALSE;

    status = ENGAPIStorageGetSecondaryPinControlState(
                    (PIN_CONTROL_ITEM_ID)jSecondaryPinId,&pin_control_state);

    if(status == OK)
        jPinControlState = (jboolean)pin_control_state;

    return jPinControlState;
}

static STATUS
    DeSerializeScartControl(_in_ NatEnv *env, _in_ jobject jScartControl, _out_ PERSISTENT_SCART_CONTROL *scart_control)
    {
        STATUS status = ERROR;
        JNI_SCART_CONTROL_REF jni_scart_control = NULLVAL;

        if ((jScartControl !=0) && (scart_control != NULL))
        {
            jni_scart_control = (JNI_SCART_CONTROL_REF)NAT_GET_OBJREF(env, jScartControl);
            if(jni_scart_control != NULLVAL)
            {
                scart_control->vcr_screen_format = (USHORT)NAT_GET_INT(env, jni_scart_control, vcrScreenFormat);
                scart_control->tv_screen_format   = (USHORT)NAT_GET_INT(env, jni_scart_control, tvScreenFormat);
                scart_control->vcr_video_format = (USHORT)NAT_GET_INT(env, jni_scart_control, vcrVideoFormat);
                scart_control->tv_video_format   = (USHORT)NAT_GET_INT(env, jni_scart_control, tvVideoFormat);
		  scart_control->commit_mask = (USHORT)NAT_GET_INT(env,jni_scart_control,commitMode);
                status = OK;
            }
        }
        return status;
    }

static STATUS
    SerializeScartControl(_in_ NatEnv *env, _in_ jobject jScartControl, _in_ PERSISTENT_SCART_CONTROL *scart_control)
    {
        STATUS status = ERROR;
        JNI_SCART_CONTROL_REF jni_scart_control = NULLVAL;

        if((jScartControl != 0) && (scart_control != NULL))
        {
            jni_scart_control = (JNI_SCART_CONTROL_REF)NAT_GET_OBJREF(env, jScartControl);
            if(jni_scart_control != NULLVAL)
            {
               NAT_SET_INT(env, jni_scart_control, vcrScreenFormat, scart_control->vcr_screen_format);
               NAT_SET_INT(env, jni_scart_control, tvScreenFormat, scart_control->tv_screen_format);
               NAT_SET_INT(env, jni_scart_control, vcrVideoFormat, scart_control->vcr_video_format);
               NAT_SET_INT(env, jni_scart_control, tvVideoFormat, scart_control->tv_video_format);

               status = OK;
            }
        }

        return status;
    }

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetScartControl(NatEnv *env, jclass thisClass, jobject jScartControl)
	{
		jint            jRet            = JNI_ERROR	;
        STATUS          status          = ERROR		;

        PERSISTENT_SCART_CONTROL      scart_control      = {0};

        if(jScartControl != 0)
        {
            status = ENGAPIStorageGetScartControl(&scart_control);

            if(status == OK)
			{
                status = SerializeScartControl(env, jScartControl, &scart_control);
                jRet = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetScartControl(NatEnv *env, jclass thisClass, jobject jScartControl)
	{
		jint            jRet            = JNI_ERROR	;
        STATUS          status          = ERROR		;

		PERSISTENT_SCART_CONTROL      scart_control      = {0};

        if(jScartControl != 0)
        {
            status = DeSerializeScartControl(env, jScartControl, &scart_control);
            if(status == OK)
            {
                status = ENGAPIStorageSetScartControl(&scart_control);
                jRet = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
	}


#ifdef FEATURE_IP_PDL
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetOCTServerInfo(NatEnv* env, jclass thisClass, jint serverType, jobject jOCTServerInfo)
{
	STATUS  status  =   ERROR;
	OCT_SERVER_INFO server_information = {{0}};

	if (jOCTServerInfo != 0 && env != NULL)
	{
#ifndef FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT
    	status = ENGAPIStorageGetOCTServerInfo((OCT_SERVER_TYPE)serverType, &server_information);
#else
        //TODO: Need to support for IP Multi Process Env.
#endif /* FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT */
		if (status == OK)
		{
			status = SerialiseOCTServerInfoDetails(env,(const OCT_SERVER_INFO*)&server_information, jOCTServerInfo);
	    }
	}

    return (jint)status;
}
#endif /* FEATURE_IP_PDL */

#ifdef FEATURE_GIRGIT_1_0
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetThemeInfo(NatEnv *env, jclass thisClass, jobject jThemeInfo)
	{
		jint                jRet            = JNI_ERROR	;
        STATUS              status          = ERROR		;
        NVRAM_THEME_INFO    theme_info      = {0};

        if(jThemeInfo != 0)
        {
            status = ENGAPIStorageGetThemeInfo(&theme_info);

            if(status == OK)
			{
                status = SerializeThemeInfo(env, jThemeInfo, &theme_info);
                jRet = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
	}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetThemeInfo(NatEnv *env, jclass thisClass, jobject jThemeInfo)
	{
		jint                jRet            = JNI_ERROR	;
        STATUS              status          = ERROR		;
		NVRAM_THEME_INFO    theme_info      = {0};

        if(jThemeInfo != 0)
        {
            status = DeSerializeThemeInfo(env, jThemeInfo, &theme_info);
            if(status == OK)
            {
                status = ENGAPIStorageSetThemeInfo(&theme_info);
                jRet = (status == OK) ? JNI_OK : JNI_ERROR;
            }
        }

        return jRet;
	}
#endif

#ifdef FEATURE_PASSIVE_STANDBY
/* Get passive standby settings from NVRAM Persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetPassiveStandbyControl(NatEnv *env, jclass thisClass ,
    jobject jPassiveStandbyObject)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    PERSISTENT_PSB_CONTROL psb_control = {0};


    if (jPassiveStandbyObject)
    {
        status = ENGAPIStorageGetPassiveStandbyControl(&psb_control);

        if (status == OK)
        {
            status = SerializePassiveStandbyControl(env, jPassiveStandbyObject, &psb_control);
            jRet = (status == OK) ? JNI_OK : JNI_ERROR;
        }
    }
    return jRet;
}

/* Store passive standby settings to Persistent Store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetPassiveStandbyControl(NatEnv *env, jclass thisClass,
    jobject jPassiveStandbyObject)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    PERSISTENT_PSB_CONTROL psb_control = {0};

    if(jPassiveStandbyObject != 0)
    {
        status = DeSerializePassiveStandbyControl(env, jPassiveStandbyObject, &psb_control);

        if(status == OK)
        {
            status = ENGAPIStorageSetPassiveStandbyControl(&psb_control);
            jRet = (status == OK) ? JNI_OK : JNI_ERROR;
        }
    }
    return jRet;
}
#endif /*FEATURE_PASSIVE_STANDBY*/

#ifdef FEATURE_AUTO_FAVOURITES

/* Get the size of the Auto Favourite Service Suppression list */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetAutoFavSupressionServiceListSize(NatEnv *env, jclass thisClass)
{
    STATUS status = ERROR;
    jint   jRet =  JNI_ERROR;
    USHORT list_size = 0;

    status =  ENGAPIAutoFavouritesGetSuppressedServiceListSize(&list_size);

    if (status == OK)
    {
        jRet = (jint) list_size;
    }

    return jRet;
}

/* Gets the Suppressed Services for Auto Favourites list from persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetAutoFavSupressionServiceList(NatEnv *env,
                jclass thisClass, jobjectArray jObjSvcSuppList, jint jSize)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    SERVICE_REF *suppressed_svc_list = NULL;
    AUTO_FAVOURITE_SUPPRESSED_SERVICES autofav_suppressed_svcs = {0};

    if(jObjSvcSuppList != 0 && jSize > 0)
    {
        suppressed_svc_list = (SERVICE_REF*)APIMalloc((size_t)(jSize * sizeof (SERVICE_REF)));

        if(suppressed_svc_list != NULL)
        {
            autofav_suppressed_svcs.svc_list = suppressed_svc_list;

            status = ENGAPIAutoFavouritesGetSuppressedServiceList(&autofav_suppressed_svcs);
            if (status == OK)
            {
                status = SerialiseAutoFavSvcSuppressionList(env,
                            jObjSvcSuppList, &autofav_suppressed_svcs);
            }
            APIFree(suppressed_svc_list);
        }
        jRet = (status == OK)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

/* Stores the Suppressed Services for Auto Favourites list in persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetAutoFavSupressionServiceList(NatEnv *env,
            jclass thisClass, jobjectArray jObjSvcSuppList, jint jSize)
{
    jint jRet = JNI_ERROR;
    STATUS status = OK; /* Shouldn't be initialized to ERROR.*/
    AUTO_FAVOURITE_SUPPRESSED_SERVICES autofav_suppressed_svcs = {0};
    SERVICE_REF *suppressed_svc_list = NULL;

    if(jObjSvcSuppList != 0)
    {
        if(jSize > 0)
        {
            suppressed_svc_list = (SERVICE_REF *) APIMalloc((size_t)(jSize * sizeof (SERVICE_REF)));
            if (suppressed_svc_list != NULL)
            {
                status = DeSerialiseAutoFavSvcSuppressionList(env, jSize,
                                jObjSvcSuppList, suppressed_svc_list);
            }
        }

        if(status == OK)
        {
            autofav_suppressed_svcs.svc_list = suppressed_svc_list;
            autofav_suppressed_svcs.size = (UBYTE)jSize;
            status = ENGAPIAutoFavouritesSetSuppressedServiceList(&autofav_suppressed_svcs);
        }

        if(suppressed_svc_list != NULL)
        {
            APIFree(suppressed_svc_list);
        }

        jRet = (status == OK)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

/* Gets the Auto Favourites Suppressed Genre list from persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetAutoFavGenreSupressionList(NatEnv *env,
            jclass thisClass, jobject jObjGenreSuppList)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    AUTO_FAVOURITE_SUPPRESSED_GENRES autofav_suppressed_genres = {0};
    UBYTE suppressed_genre_list[BYTES_SERVICE_GENRE_LEN] = {0};

    if(jObjGenreSuppList != 0)
    {
        autofav_suppressed_genres.genre_list = suppressed_genre_list;

        status = ENGAPIAutoFavouritesGetSuppressedGenreList(&autofav_suppressed_genres);

        if (status == OK)
        {
            status = SerialiseAutoFavGenreSuppressionList(env, jObjGenreSuppList,
                                                    &autofav_suppressed_genres);
        }

        jRet = (status == OK)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

/* Stores the Suppressed Genre list for Auto Favourites list in persistent store */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetAutoFavGenreSupressionList(NatEnv *env,
                jclass thisClass, jobject jObjGenreSuppList)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    AUTO_FAVOURITE_SUPPRESSED_GENRES autofav_suppressed_genres = {0};
    UBYTE suppressed_genre_list[BYTES_SERVICE_GENRE_LEN] = {0};

    if(jObjGenreSuppList != 0)
    {
        autofav_suppressed_genres.genre_list = suppressed_genre_list;

        status = DeSerialiseAutoFavGenreSuppressionList(env, jObjGenreSuppList,
                                                    &autofav_suppressed_genres);

        if(status == OK)
        {
            status = ENGAPIAutoFavouritesSetSuppressedGenreList(&autofav_suppressed_genres);
        }

        jRet = (status == OK)? JNI_OK : JNI_ERROR;
    }

    return jRet;
}

#endif /* FEATURE_AUTO_FAVOURITES */


NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetMediaControl(NatEnv *env,
    jclass thisClass, jobject jObjMediaControl)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    PERSISTENT_MEDIA_CONTROL media_control = {0};

    if (jObjMediaControl)
    {
            status = DeSerialiseMediaControl(env, jObjMediaControl, &media_control);
            if (status == OK)
            {
                status = ENGAPIStorageSetMediaControl(&media_control);
            }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetMediaControl(NatEnv *env,
    jclass thisClass,  jobject jObjMediaControl)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    PERSISTENT_MEDIA_CONTROL media_control = {0};

    if (jObjMediaControl)
    {
        status = ENGAPIStorageGetMediaControl(&media_control);

        if (status == OK)
        {
            status = SerialiseMediaControl(env, &media_control, jObjMediaControl);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

/*Set the EPG service list information in NVARM at passed index */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetEPGServiceListInfo(NatEnv *env,
    jclass thisClass, jint jIndex, jobject jEPGServiceListInfoObj)
{
    jint                      jRet                   = JNI_ERROR;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    STATUS                    status                 = ERROR;
    EPG_SERVICE_LIST_INFO     list_info              = {0,0};
    JNI_LIST_SORT_CRITERIA_OBJREF jni_list_sort_criteria = NULLVAL;
    JNI_EPG_SERVICE_LIST_INFO_REF jni_epg_srv_list_info = NULLVAL;
    jobject sortCritera = 0;

    if (jEPGServiceListInfoObj != 0)
    {
        jni_epg_srv_list_info = (JNI_EPG_SERVICE_LIST_INFO_REF)NAT_GET_OBJREF(env, jEPGServiceListInfoObj);

        if (jni_epg_srv_list_info != NULLVAL)
        {
            sortCritera = NAT_GET_OBJECT(env, jni_epg_srv_list_info, criteria, "Lcom/nds/epg/servicequery/SortCriteria;");
            jni_list_sort_criteria = (JNI_LIST_SORT_CRITERIA_OBJREF)NAT_GET_OBJREF(env, sortCritera);

            if (jni_list_sort_criteria != NULLVAL)
            {
                list_info.sort_type  = NAT_GET_INT(env, jni_list_sort_criteria, sortType);
                list_info.sort_order = NAT_GET_INT(env, jni_list_sort_criteria, sortOrder);
                list_info.surf_mode = NAT_GET_INT(env, jni_epg_srv_list_info, surfMode);
                status = ENGAPIStorageSetEPGServiceListInfo((UBYTE)jIndex, &list_info);
            }
        }
    }
    if (status == OK)
    {
        jRet = JNI_OK;
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    return jRet;
}

/* Get the EPG servic elist information from NVARM at passed index */
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetEPGServiceListInfo(NatEnv *env, jclass thisClass, jint jIndex, jobject jEPGServiceListInfoObj)
{
    jint                      jRet                   = JNI_ERROR;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    STATUS                    status                 = ERROR;
    EPG_SERVICE_LIST_INFO     list_info              = {0,0,0};
    JNI_LIST_SORT_CRITERIA_OBJREF jni_list_sort_criteria = NULLVAL;
    JNI_EPG_SERVICE_LIST_INFO_REF jni_epg_srv_list_info = NULLVAL;
    jobject sortCritera = 0;

    if (jEPGServiceListInfoObj != 0)
    {
        if (OK == ENGAPIStorageGetEPGServiceListInfo((UBYTE)jIndex, &list_info))
        {
            jni_epg_srv_list_info = (JNI_EPG_SERVICE_LIST_INFO_REF)NAT_GET_OBJREF(env, jEPGServiceListInfoObj);
            if (jni_epg_srv_list_info != NULLVAL)
            {
                sortCritera = NAT_GET_OBJECT(env, jni_epg_srv_list_info, criteria, "Lcom/nds/epg/servicequery/SortCriteria;");
                jni_list_sort_criteria = (JNI_LIST_SORT_CRITERIA_OBJREF)NAT_GET_OBJREF(env, sortCritera);

                if (jni_list_sort_criteria != NULLVAL)
                {
                    NAT_SET_INT(env, jni_list_sort_criteria, sortType, (jint) list_info.sort_type);
                    NAT_SET_INT(env, jni_list_sort_criteria, sortOrder, (jint) list_info.sort_order);
                    NAT_SET_INT(env, jni_epg_srv_list_info, surfMode, (jint) list_info.surf_mode);

                    status = OK;
                }
            }
        }
    }
    if (status == OK)
    {
        jRet = JNI_OK;
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    return jRet;
}

/* Get the broadcaster defined start up service.*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetStartUpChannelNum(NatEnv* env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    USHORT channel_num = 0;

    status = ENGAPIStorageGetStartupService(&channel_num);

    if (status == OK)
    {
        jRet = channel_num;
    }

    return jRet;
}

NATEXPORT void NATCALL NATPERSISTENTSTORE_natSetViewingTimeStatusCallback(
	NatEnv *env, jclass thisClass, jobject jCalbkObjt)
{
	 i16 firstMethodIndx = 0;
	if (jCalbkObjt == 0)
	{
		if(f_viewing_time_info_callback_obj != 0)
		{
			NAT_CLEAR_PERSIST_OBJECT(env, f_viewing_time_info_callback_obj);
		}
		f_viewing_time_info_callback_meth = NULL;
		f_viewing_time_info_callback_obj = 0;
        ENGAPIProfileRegisterViewingTimeStatusHandler(NULL);
	}
	else
	{
		NAT_CLASSREF clsp = NAT_GET_OBJCLASSREF(env, jCalbkObjt);
		if(clsp != NULLVAL)
		{
		f_viewing_time_info_callback_obj = jCalbkObjt;
#ifndef FEATURE_STANDARD_JNI
	    	firstMethodIndx = clsp->first_method_index;
#endif
			f_viewing_time_info_callback_meth = NAT_GET_METHOD(env, clsp,
			firstMethodIndx,"notifyViewingTimeStatus","(I)V" );
			NAT_SET_PERSIST_OBJECT(env, f_viewing_time_info_callback_obj);
			gEnv = env;
        ENGAPIProfileRegisterViewingTimeStatusHandler(
			NotifyJava_UserManagerViewingTimeInfo);
	}
		else
		{
			EPGE_DBG(("NATPERSISTENTSTORE_natSetViewingTimeStatusCallback: Failed to set Call back"));
		}
	}
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetViewingTimeStatus(
    NatEnv *env, jclass thisClass)
{
	jint jRet        = JNI_ERROR;
	STATUS status = ERROR;
	USHORT viewing_status;

	status = ENGAPIProfileGetViewingTimeStatus(&viewing_status);

	jRet = (status == OK)? viewing_status : JNI_ERROR;

	return jRet;
}

static void NotifyJava_UserManagerViewingTimeInfo(_in_ USHORT status)
{
	if ( f_viewing_time_info_callback_meth != NULLVAL )
	{
			CALL_VOID_METHOD_NPARAMS(gEnv,f_viewing_time_info_callback_meth, f_viewing_time_info_callback_obj,0,
			1,(jint)status);

	}
}

/* Refresh the service list for the desired source type */
NATEXPORT jint NATPERSISTENTSTORE_natRefreshServiceList(NatEnv *env, jclass thisClass, jbyte jRefreshMode, jint jSourceType)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;

    if(jSourceType == USER_SERVICE_LIST_SOURCE_TYPE_FAVOURITE)
    {
        status = ENGAPIFavouritesRefreshFavouriteServiceList(jRefreshMode, FALSE);
    }
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    else if (jSourceType == USER_SERVICE_LIST_SOURCE_TYPE_PROFILE_SERVICE)
    {
        status = ENGAPIProfileRefreshServiceList(jRefreshMode);
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_SKIPPED_SERVICE
    else if(jSourceType == USER_SERVICE_LIST_SOURCE_TYPE_SKIPPED_SERVICE) // bnatikar
    {
        status = ENGAPISkippedServiceRefreshServiceList(jRefreshMode);
    }
#endif /* FEATURE_SKIPPED_SERVICE */

    else if(jSourceType == USER_SERVICE_LIST_SOURCE_TYPE_BLOCKED) // bnatikar
    {
        status = ENGAPIBlockedRefreshBlockedServiceList(jRefreshMode);
    }


    if (status == OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetUpnpDeviceSettings(NatEnv *env,
    jclass thisClass, jobject jObjUpnpDeviceSettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    STORAGE_UPNP_DEVICE_SETTINGS settings_info = {0};

    if (0 != jObjUpnpDeviceSettings)
    {
            status = DeSerialiseUpnpDeviceSettings(env, jObjUpnpDeviceSettings, &settings_info);
            if (status == OK)
            {
                status = ENGAPIStorageSetUpnpDeviceSettings(&settings_info);
            }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetUpnpDeviceSettings(NatEnv *env,
    jclass thisClass, jobject jObjUpnpDeviceSettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    STORAGE_UPNP_DEVICE_SETTINGS settings_info = {0};

    if (0 != jObjUpnpDeviceSettings)
    {
        status = ENGAPIStorageGetUpnpDeviceSettings(&settings_info);

        if (status == OK)
        {
            status = SerialiseUpnpDeviceSettings(env, &settings_info, jObjUpnpDeviceSettings);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

#ifdef FEATURE_BLUETOOTH
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetBluetoothAdapterPersistence(NatEnv *env,
    jclass thisClass, jobject jObjBluetoothAdapterPersistence)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    STORAGE_BT_ADAPTER_DEVICE_SETTINGS settings_info = {0};

    if (0 != jObjBluetoothAdapterPersistence)
    {
            status = DeSerialiseBluetoothAdapterPersistence(env, jObjBluetoothAdapterPersistence, &settings_info);
            if (status == OK)
            {
                status = ENGAPIStorageSetBTAdapterDeviceSettings(&settings_info);
            }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetBluetoothAdapterPersistence(NatEnv *env,
    jclass thisClass, jobject jObjBluetoothAdapterPersistence)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    STORAGE_BT_ADAPTER_DEVICE_SETTINGS settings_info = {0};

    if (0 != jObjBluetoothAdapterPersistence)
    {
        status = ENGAPIStorageGetBTAdapterDeviceSettings(&settings_info);

        if (status == OK)
        {
            status = SerialiseBluetoothAdapterPersistence(env, &settings_info, jObjBluetoothAdapterPersistence);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}
#endif /* FEATURE_BLUETOOTH */


#ifdef FEATURE_MRDVR_SRS_CLIENT
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetBookingServerSettings(NatEnv *env,
    jclass thisClass, jobject jObjBookingServerSettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    STORAGE_UPNP_BOOKING_SERVER_SETTINGS settings_info = {0};
    MEDIASERVER_SETTINGS upnp_settings = {0};

    if (0 != jObjBookingServerSettings)
    {
            status = DeSerialiseUpnpBookingServerSettings(env, jObjBookingServerSettings, &settings_info);

            if (status == OK)
            {
                memcpy((char *)upnp_settings.device_udn, (const char *)settings_info.udn, EPGE_NV_MAX_UDN_SIZE);
                memcpy((char *)upnp_settings.friendly_name, (const char *)settings_info.friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

                status = ENGAPIStorageSetUpnpBookingServerSettings(&upnp_settings,TRUE);
            }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetBookingServerSettings(NatEnv *env,
    jclass thisClass, jobject jObjBookingServerSettings)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    STORAGE_UPNP_BOOKING_SERVER_SETTINGS settings_info = {0};
    MEDIASERVER_SETTINGS upnp_settings = {0};

    if (0 != jObjBookingServerSettings)
    {
        status = ENGAPIStorageGetUpnpBookingServerSettings(&upnp_settings);

        if (status == OK)
        {
            memcpy((char *)settings_info.udn, (const char *)upnp_settings.device_udn, EPGE_NV_MAX_UDN_SIZE);
            memcpy((char *)settings_info.friendly_name, (const char *)upnp_settings.friendly_name, EPGE_NV_MAX_FRIENDLY_NAME_SIZE);

            status = SerialiseUpnpBookingServerSettings(env, &settings_info, jObjBookingServerSettings);
        }
    }

    jRet = (status == OK)? JNI_OK : JNI_ERROR;

    return jRet;
}
#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetSubtitlePreference(
            NatEnv *env, jclass thisClass)
{
    jint ret_val = JNI_ERROR;
    SUBTITLE_USER_PREF subtitle_preference = PREF_ENABLE_NONE;

    if (ENGAPIStorageGetSubtitlePreference(&subtitle_preference) == OK)
    {
        ret_val = (jint)subtitle_preference;
    }

    return ret_val;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSubtitlePreference(
            NatEnv *env, jclass thisClass, jint jSubtPref)
{
    jint ret_val = JNI_ERROR;

    if (ENGAPIStorageSetSubtitlePreference((SUBTITLE_USER_PREF)jSubtPref) == OK)
    {
        ret_val = JNI_OK;
    }

    return ret_val;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetSubtitleTypePreference(
            NatEnv *env, jclass thisClass)
{
    jint ret_val = JNI_ERROR;
    SUBTITLE_TYPE_PREF subtitle_type_preference = SUB_TYPE_PREF_NOT_SET;

    if (ENGAPIStorageGetSubtitleTypePreference(&subtitle_type_preference) == OK)
    {
        ret_val = (jint)subtitle_type_preference;
    }

    return ret_val;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetSubtitleTypePreference(
            NatEnv *env, jclass thisClass, jint jSubtTypePref)
{
    jint ret_val = JNI_ERROR;

    if (ENGAPIStorageSetSubtitleTypePreference(
                (SUBTITLE_TYPE_PREF)jSubtTypePref) == OK)
    {
        ret_val = JNI_OK;
    }

    return ret_val;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetDeliveryTagAtIndex(NatEnv* env, jclass thisClass, jint jIndex)
{
    jint jRet          = JNI_ERROR;
    STATUS status      = ERROR;
    UBYTE delivery_tag = 0;

    status = ENGAPIStorageGetDeliveryTagAtIndex((USHORT)jIndex, &delivery_tag);

    if(status == OK)
    {
        jRet = delivery_tag;
    }

    return jRet;
}

NATEXPORT jbyteArray NATCALL NATPERSISTENTSTORE_natGetCUGGroupId(NatEnv *env, jclass thisClass)
{
    UBYTE group_info[EPGE_NV_MAX_CUG_INFO_LENGTH + 1] = {0};
    jbyteArray jGroupInfo = 0;

    if (OK == ENGAPIStorageGetCUGGroupInfo((UBYTE *)&group_info))
    {
        jGroupInfo = JavaByteArrayFromCDataArray(env,(UBYTE *)&group_info,sizeof(group_info));
    }
    return jGroupInfo;
}

/* Set the server URL info in to persistent storage.*/
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetServerUrl(NatEnv* env, jclass thisClass, jint jServerType, jstring jServerURL)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_SERVER_URL_LEN)] = {0};

    if (env == NULL)
    {
        return jRet;
    }
    JavaStringToDVBCUBYTEArray(env,jServerURL,url,EPGE_MAX_SERVER_URL_LEN,CHARSET_ANSI);
    status = ENGAPIStorageSetServerURL((UBYTE)jServerType,url);

    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Get the server URL info from persistent storage.*/
NATEXPORT jstring NATCALL NATPERSISTENTSTORE_natGetServerUrl(NatEnv* env, jclass thisClass, jint jServerType)
{
    STATUS status = ERROR;
    jstring jServerURL = 0;
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_SERVER_URL_LEN)] = {0};

    if (env != NULL)
    {
        status = ENGAPIStorageGetServerURL((UBYTE)jServerType,url);

        if (status == OK)
        {
            jServerURL = allocateJavaStringFromDVBString(env,url);
        }
    }

    return jServerURL;
}

#ifdef FEATURE_GENERIC_QR_CODE_SUPPORT
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetQrcodeUrl(NatEnv* env, jclass thisClass,jstring jQrcodeURL)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_QRCODE_URL_LEN)] = {0};

    if (env == NULL)
    {
        return jRet;
    }
    JavaStringToDVBCUBYTEArray(env,jQrcodeURL,url,EPGE_MAX_QRCODE_URL_LEN,CHARSET_ANSI);
    status = ENGAPIStorageSetQrcodeURL(url);

    if (status == OK)
    {
        jRet = JNI_OK;
    }

    return jRet;
}

/* Get the qrcode URL info from persistent storage.*/
NATEXPORT jstring NATCALL NATPERSISTENTSTORE_natGetQrcodeUrl(NatEnv* env, jclass thisClass)
{
    UBYTE url[SAFE_ARRAY_SIZE(EPGE_MAX_QRCODE_URL_LEN)] = {0};
    jstring jQrcodeURL = 0;

    if (OK == ENGAPIStorageGetQrcodeURL(url))
    {
       jQrcodeURL = allocateJavaStringFromDVBString(env,url);
    }

    return jQrcodeURL;
}
#endif

#ifdef FEATURE_BISS
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natCommitBISSConfigList(
    NatEnv *env, jclass thisClass, jobjectArray jBissConfigList, jint jListSize,jobject jBissFilter)
{
    STATUS status = ERROR;
    BISS_CONFIG_LIST biss_config_list = {0};
    BISS_CONFIG_FILTER biss_filter = {0};

    if (jBissConfigList != 0)
    {
        if (jListSize > 0)
        {
            biss_config_list.biss_config = (BISS_CONFIG_DATA*)APIMalloc(jListSize * sizeof (BISS_CONFIG_DATA));
            biss_config_list.list_size = (USHORT)jListSize;
            if (biss_config_list.biss_config != NULL)
            {
                status = DeSerializeBISSConfigList(env, &biss_config_list , jBissConfigList);
            }
        }
        status = NATBISS_DeSerialiseBissFilter(env,&biss_filter,jBissFilter);

        /*Condition (jListSize == 0) to handle the remove all case*/
        if ((OK == status) || (jListSize == 0))
        {
            biss_config_list.biss_filter.key_type_filter_mask = biss_filter.key_type_filter_mask;
            status = ENGAPIBISSCommitList(&biss_config_list);
        }

        if (biss_config_list.biss_config != NULL)
        {
            APIFree(biss_config_list.biss_config);
        }
    }
    return (status == OK) ? JNI_OK : JNI_ERROR;
}
#endif /* FEATURE_BISS */

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natLNBConnectionConfig(NatEnv *env, jclass thisClass,jbyte jAction, jobject jObjLNBConnectionConfig)
{
     STATUS status = ERROR;
     STORAGE_LNB_CONNECTION_CONFIG_INFO connection_config = {0};

    if (jObjLNBConnectionConfig != 0)
    {
        switch((UBYTE)jAction)
        {
            case GET_LNB_CONNNECTION_CONFIG:
            status = ENGAPIStorageGetLNBConnectionConfig(&connection_config);
            if (OK == status)
            {
                status = SerialiseLNBConnectionConfig(env,&connection_config,jObjLNBConnectionConfig);
            }
            break;

            case SET_LNB_CONNNECTION_CONFIG:
            status = DeSerialiseLNBConnectionConfig(env,&connection_config,jObjLNBConnectionConfig);
            if (OK == status)
            {
                status = ENGAPIStorageSetLNBConnectionConfig(&connection_config);
            }
            break;
        }
    }
    return (jint)(status == OK)?JNI_OK : JNI_ERROR;
}

#ifdef FEATURE_EPG_ADS
/* Gets the  EpgAdConfig*/
NATEXPORT void NATCALL NATPERSISTENTSTORE_natGetAdConfig(NatEnv *env, jclass thisClass, jobject jAdConfigObj)
{
        STATUS status = ERROR;
        STORAGE_EPG_ADS_CONFIG epgAdsConfig = {0};

        if (jAdConfigObj)
        {
            /* Get EpgAdsConfig */
            status = ENGAPIStorageGetEpgAdsConfig(&epgAdsConfig);
            if (status == OK)
            {
                    /*Serialise AdConfig */
                    SerialiseAdConfig(env,
                                                 (const STORAGE_EPG_ADS_CONFIG*) &epgAdsConfig,
                                                 jAdConfigObj);
            }
        }
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetAdConfig(NatEnv *env, jclass thisClass, jobject jAdConfigObj)
{
	STATUS status = ERROR;
	STORAGE_EPG_ADS_CONFIG ad_config = {0};

	if (0 != jAdConfigObj)
	{
		if (OK == DeSerialiseAdConfig(env, &ad_config, jAdConfigObj))
		{
			status = ENGAPIStorageSetEpgAdsConfig(&ad_config);
		}
	}

	return (jint) (OK == status)? JNI_OK : JNI_ERROR;
}
#endif

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetHouseholdInfo(NatEnv *env, jclass thisClass, jobject jHouseHoldObj)
{
    STATUS status = ERROR;
    STORAGE_HOUSEHOLD_INFO hh_info = {0};

    if (0 != jHouseHoldObj)
    {
        status = ENGAPIStorageGetHouseholdInfo(&hh_info);
        if (OK == status)
        {
            /* serialize */
            status = SerialiseHouseholdInfo(env, jHouseHoldObj, &hh_info);
        }
    }

    return (jint) (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetEPGTransparencyLevel(
            NatEnv *env, jclass thisClass, jobject jEpgTranspLevel)
{
    STATUS status = ERROR;
    JNI_INTEGER *jni_epg_transp_level = NULL;
    EPG_TRANSPARENCY_LEVEL epg_transparency_level = 0;

    jni_epg_transp_level = (JNI_INTEGER *)NAT_GET_OBJREF(env, jEpgTranspLevel);

    if (NULL != jni_epg_transp_level)
    {
        status = ENGAPIStorageGetEPGTransparencyLevel(&epg_transparency_level);
        if (status == OK)
        {
             NAT_SET_INT(env, jni_epg_transp_level, jValue, (jint)epg_transparency_level);
        }
    }
    return ((status == OK) ? JNI_OK : JNI_ERROR);
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetEPGTransparencyLevel(
            NatEnv *env, jclass thisClass, jint jEPGTranspLevelSetting)
{
    jint ret_val = JNI_ERROR;

    if (ENGAPIStorageSetEPGTransparencyLevel((EPG_TRANSPARENCY_LEVEL)jEPGTranspLevelSetting) == OK)
    {
        ret_val = JNI_OK;
    }
    return ret_val;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetDCSSNITPID(
            NatEnv *env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    USHORT nit_pid;

    status = ENGAPIStorageGetDCSSNITPID(&nit_pid);
    if(status == OK)
    {
        jRet = nit_pid;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetDCSSNITPID(
            NatEnv *env, jclass thisClass, jint jNitPid)
{
    jint ret_val = JNI_ERROR;

    if (ENGAPIStoragePutDCSSNITPID((USHORT)jNitPid) == OK)
    {
        ret_val = JNI_OK;
    }
    return ret_val;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetDCSSMigrationID(
            NatEnv *env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    UBYTE migration_id = 0;

    status = ENGAPIStorageGetDCSSMigrationId(&migration_id);
    if(status == OK)
    {
        jRet = migration_id;
    }

    return jRet;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetDCSSMigrationID(
            NatEnv *env, jclass thisClass, jint jMigId)
{
    jint ret_val = JNI_ERROR;

    if (ENGAPIStoragePutDCSSMigrationId((UBYTE)jMigId) == OK)
    {
        ret_val = JNI_OK;
    }
    return ret_val;
}

#ifdef FEATURE_PERIODIC_REBOOT
NATEXPORT jint NATCALL NATPERSISTENTSTORE_natGetPeriodicRebootInfo(NatEnv *env, jclass thisClass, jobject jPeriodicRebootObj)
{
    STATUS status = ERROR;
    STORAGE_PERIODIC_REBOOT_INFO periodic_reboot_info = {0};

    if (0 != jPeriodicRebootObj)
    {
        status = ENGAPIStorageGetPeriodicRebootFeatureInfo(&periodic_reboot_info);

        if (OK == status)
        {
              status = SerialisePeriodicRebootInfo(env, jPeriodicRebootObj, &periodic_reboot_info);
        }
    }
    return (jint) (OK == status)? JNI_OK : JNI_ERROR;
}

NATEXPORT jint NATCALL NATPERSISTENTSTORE_natSetPeriodicRebootFeatureStatus(
            NatEnv *env, jclass thisClass, jint jStatus)
{
    jint ret_val = JNI_ERROR;

    if (ENGAPIStorageSetPeriodicRebootFeatureStatus((UBYTE)jStatus) == OK)
    {
        ret_val = JNI_OK;
    }
    return ret_val;
}
#endif

static STATUS DeserialiseSDOSDSafeArea(_in_ NatEnv* env, _in_ jobject jSDOSDSafeAreaObj,
    _out_ STORAGE_SD_OSD_SAFE_AREA *osd_area)
{
    STATUS status = ERROR;
    JNI_SD_OSD_AREA_OBJREF jsd_osd_area = NULLVAL;

    if (jSDOSDSafeAreaObj)
    {
        jsd_osd_area = (JNI_SD_OSD_AREA_OBJREF )NAT_GET_OBJREF(env, jSDOSDSafeAreaObj);

        if (jsd_osd_area != NULL)
        {
            osd_area->x_co_ordinate = NAT_GET_INT(env, jsd_osd_area, x);
            osd_area->y_co_ordinate = NAT_GET_INT(env, jsd_osd_area, y);
            osd_area->width = NAT_GET_INT(env, jsd_osd_area, width);
            osd_area->height = NAT_GET_INT(env, jsd_osd_area, height);
            status = OK;
        }
    }
    return status;
}

static STATUS SerialiseSDOSDSafeArea(_in_ NatEnv *env, _out_ jobject jSDOSDSafeAreaObj,
    _in_ const STORAGE_SD_OSD_SAFE_AREA *osd_area )
{
    STATUS status = ERROR;
    JNI_SD_OSD_AREA_OBJREF jsd_osd_area = NULLVAL;

    if (jSDOSDSafeAreaObj)
    {
        jsd_osd_area  = ( JNI_SD_OSD_AREA_OBJREF ) NAT_GET_OBJREF( env, jSDOSDSafeAreaObj );

        if (jsd_osd_area != NULLVAL)
        {
            NAT_SET_INT(env, jsd_osd_area , x, osd_area->x_co_ordinate);
            NAT_SET_INT(env, jsd_osd_area , y, osd_area->y_co_ordinate);
            NAT_SET_INT(env, jsd_osd_area , width, osd_area->width);
            NAT_SET_INT(env, jsd_osd_area , height, osd_area->height);
            status = OK;
        }
    }
    return status;
}

static STATUS SerializeViewingTimeInfo(_in_ NatEnv *env, _in_ const VIEWING_TIME_INFO *viewing_time_info,
    _out_ jobject jViewingTimeInfo)
{
    STATUS status = ERROR;
    UBYTE start_time_str[TIME_STRING_LENGTH + 1] = {0};
    jstring jTempStartTime = 0;
    JNI_VIEWING_TIME_INFO_REF jni_viewing_time_info = NULLVAL;

    APISnPrintf((char *)start_time_str, TIME_STRING_LENGTH+1, "%04d",
        viewing_time_info->start_time);
    jTempStartTime = JavaStringFromCByteArray(env, start_time_str);

    if (0 != jViewingTimeInfo)
    {
        jni_viewing_time_info =
            (JNI_VIEWING_TIME_INFO_REF)NAT_GET_OBJREF(env, jViewingTimeInfo);
        if (NULLVAL != jni_viewing_time_info)
        {
            NAT_SET_OBJECT(env, jni_viewing_time_info, startTime,
                "Ljava/lang/String;", jTempStartTime);
            NAT_SET_INT(env, jni_viewing_time_info, duration,
                viewing_time_info->duration);
            status = OK;
        }
    }
    return status;
}

static STATUS DeSerializeViewingTimeInfo(_in_ NatEnv *env, _out_ VIEWING_TIME_INFO *viewing_time_info,
    _in_ jobject jViewingTimeInfo)
{
    STATUS status = ERROR;
    UBYTE start_time_str[TIME_STRING_LENGTH + 1] = {0};
    ULONG start_time = 0;
    JNI_VIEWING_TIME_INFO_REF jni_viewing_time_info = NULLVAL;

    if (0 != jViewingTimeInfo)
    {
        jni_viewing_time_info = (JNI_VIEWING_TIME_INFO_REF)NAT_GET_OBJREF(env, jViewingTimeInfo);
        if (NULLVAL != jni_viewing_time_info)
        {
           JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_viewing_time_info, startTime,
                "Ljava/lang/String;"), (UBYTE *) start_time_str, TIME_STRING_LENGTH + 1);
            ENGAPIAppbaseAtoi(start_time_str, &start_time);
            viewing_time_info->start_time = (USHORT)start_time;
            viewing_time_info->duration = (USHORT)NAT_GET_INT(env, jni_viewing_time_info, duration);
            status = OK;
        }
    }
    return status;
}

static STATUS SerialiseHouseholdInfo(_in_ NatEnv *env, _out_ jobject jHouseholdObj, _in_ STORAGE_HOUSEHOLD_INFO *hh_info)
{
    STATUS status = ERROR;
    jstring jTempString = 0;
    JNI_HOUSEHOLD_INFO_REF hh_info_ref = (JNI_HOUSEHOLD_INFO_REF)NAT_GET_OBJREF(env, jHouseholdObj);

    if (NULLVAL != hh_info_ref)
    {
        jTempString = JavaStringFromCDataArray(env, hh_info->domain_id, hh_info->domain_id_len);
        NAT_SET_OBJECT(env, hh_info_ref, domainId, NAT_SIG_JSTRING, jTempString);
        jTempString = JavaStringFromCByteArray(env, hh_info->household_id);
        NAT_SET_OBJECT(env, hh_info_ref, householdId, NAT_SIG_JSTRING, jTempString);
        status = OK;
    }

    return status;
}

#ifdef FEATURE_PERIODIC_REBOOT
static STATUS SerialisePeriodicRebootInfo(_in_ NatEnv *env, _out_ jobject jPeriodicRebootObj, _in_ STORAGE_PERIODIC_REBOOT_INFO *periodic_reboot_info)
{
    STATUS status = ERROR;
    JNI_PERIODIC_REBOOT_INFO_REF periodic_reboot_info_ref = (JNI_PERIODIC_REBOOT_INFO_REF)NAT_GET_OBJREF(env, jPeriodicRebootObj);

   if(periodic_reboot_info_ref != NULLVAL)
   {
      NAT_SET_INT(env, periodic_reboot_info_ref, featureStatus, periodic_reboot_info->feature_status);
      NAT_SET_INT(env, periodic_reboot_info_ref, rebootReason, periodic_reboot_info->reboot_reason);
      NAT_SET_INT(env, periodic_reboot_info_ref, lastMuteStatus, periodic_reboot_info->last_mute_status);
      NAT_SET_INT(env, periodic_reboot_info_ref, lastAudioOutputLevel, periodic_reboot_info->last_audio_output_level);
      NAT_SET_INT(env, periodic_reboot_info_ref, lastTunedChannel, periodic_reboot_info->last_tuned_channel);
      NAT_SET_INT(env, periodic_reboot_info_ref, lastRebootTime, periodic_reboot_info->last_reboot_time);
      status = OK;
   }
   return status;
}
#endif

