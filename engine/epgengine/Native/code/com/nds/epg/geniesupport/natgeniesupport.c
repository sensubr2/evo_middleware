/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : VMEngine
*  Task/Module Name    : Native part of Genie test
*  File Name           : natgeniesupport.c
*  Author              : Basawaraj P & Manjunath
*  Originated          : 06/05/2014
*
*  Description         : This file contains the functions of MW to support Genie
*                        testing.
*
**************************************************************************/
/* ANSI includes */
#include <stdio.h>

/* General includes */
#include "type.h"

#ifdef FEATURE_GENIE_SUPPORT

/* API includes */
#include "apitype.h"
#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "locator.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "jni.h"
#include "nat.h"

/* Intermodule includes */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#endif
#include "core_genie.h"
#include "natlocator.h"

/* Intramodule includes */
#include "apiinit.h"
#include "apicagen.h"
#include "appevent.h"
#include "geniesupport.h"
#include "natgeniesupport.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

#define MAX_ENV_NAME_LENGTH                 (128)

extern int32_t APIDavinci_GetCurrentSubtitleDisplayState();

static STATUS DeSerializeUserIOKey(NatEnv *env, 
                                jobject jUserIOKeyObj, 
                                CORE_SHIM_DEVICE_INFO * user_io_key_info);
static STATUS DeSerializeRfFrontEnd(NatEnv *env, 
                                jobject jRfFrontEndObj, 
                                CORE_SHIM_DEVICE_INFO * rf_front_end_info);



static STATUS DeSerializeUserIOKey(NatEnv *env, 
                                jobject jUserIOKeyObj, 
                                CORE_SHIM_DEVICE_INFO * user_io_key_info)
{
    STATUS status = NOT_OK;
    JNI_GENIE_USERIO_KEY_REF jni_user_io_key = NULLVAL;

    EPGE_DBG(("DeSerializeUserIOKey, --Entry"));

    if((jUserIOKeyObj != 0) && (user_io_key_info != NULL))
    {
        jni_user_io_key = (JNI_GENIE_USERIO_KEY_REF)NAT_GET_OBJREF(env,
                                                                jUserIOKeyObj);
        if(jni_user_io_key != NULLVAL)
        {
            user_io_key_info->device_type = 
                (CORE_SHIM_DEVICE_TYPE)NAT_GET_INT(env, jni_user_io_key, deviceType); 
            user_io_key_info->type.user_io_key.key_value = 
                (uint32_t)NAT_GET_INT(env, jni_user_io_key, keyValue); 
            user_io_key_info->type.user_io_key.key_type = 
                (CORE_SHIM_KEY_TYPE)NAT_GET_INT(env, jni_user_io_key, keyType);

            status = OK;
        }
        else
        {
            EPGE_DBG(("DeSerializeUserIOKey, jni_user_io_key is NULL"));
        }
    }

    EPGE_DBG(("DeSerializeUserIOKey, status:[%d] --Exit", status));

    return (status);
}


static STATUS DeSerializeRfFrontEnd(NatEnv *env, 
                                jobject jRfFrontEndObj, 
                                CORE_SHIM_DEVICE_INFO * rf_front_end_info)
{
    STATUS status = NOT_OK;
    JNI_GENIE_RF_FRONTEND_REF jni_rf_front_end = NULLVAL;

    EPGE_DBG(("DeSerializeRfFrontEnd, --Entry"));

    if((jRfFrontEndObj != 0) && (rf_front_end_info != NULL))
    {
        jni_rf_front_end = (JNI_GENIE_RF_FRONTEND_REF)NAT_GET_OBJREF(env,
                                                                jRfFrontEndObj);
        if(jni_rf_front_end != NULLVAL)
        {
            rf_front_end_info->device_type = 
                        (CORE_SHIM_DEVICE_TYPE)NAT_GET_INT(env, jni_rf_front_end, deviceType);
            rf_front_end_info->type.rf_front_end.device_no = 
                        (DEVICE_NO)NAT_GET_INT(env, jni_rf_front_end, deviceNo);
            rf_front_end_info->type.rf_front_end.mode = 
                        (uint32_t)NAT_GET_INT(env, jni_rf_front_end, tunerMode); 
            rf_front_end_info->type.rf_front_end.event = 
                        (CORE_SHIM_TUNER_EVENTS)NAT_GET_INT(env, jni_rf_front_end, event);

            status = OK;
        }
        else
        {
            EPGE_DBG(("DeSerializeRfFrontEnd, jni_rf_front_end is NULL"));
        }
    }

    EPGE_DBG(("DeSerializeRfFrontEnd, status:[%d] --Exit", status));

    return (status);
}


/* 
    To simulate ethernet removed usecase.
    param: state = FALSE -> ethernet removed(disconnect state).
                   TRUE -> reset back(connect state).
    return: jStatus = JNI_OK on success
                      JNI_ERROR on failure                 
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natSetEthernetConnectionState(
                                                        NatEnv *env,
                                                        jclass thisClass,
                                                        jboolean state)
{
    jint jStatus = JNI_ERROR;

    EPGE_DBG(("NATGENIESUPPORT_natSetEthernetConnectionState, state:[%d] --Entry", 
                                                                    state));

    if(OK == ENGAPIGENIESUPPORTSetEthernetConnectionState((TAG)state))
    {
        jStatus = JNI_OK;
    }

    EPGE_DBG(("NATGENIESUPPORT_natSetEthernetConnectionState, jStatus:[%d] --Exit", 
                                                                    jStatus));
    return (jStatus);
}


NATEXPORT void NATCALL NATGENIESUPPORT_natGenieSelfPost( 
                                         NatEnv*     env, 
                                         jclass     thisClass,
                                         jint       jEventId,
                                         jobject    jObjdroidSelfPostEventPayload )
{
    ULONG genie_payload = 0;

    EPGE_DBG(("NATGENIESUPPORT_natGenieSelfPost, jEventId:[0x0%x] -- Entry", jEventId));

    switch(jEventId)
    {
        case SELF_POST_ITV_KEY_PRESS:
            genie_payload = EV_KEY;
            break;

        case SELF_POST_ITV_AUTO_STANDBY_WARNING:
            genie_payload = AP_EV_ITV_AUTO_STANDBY_WARNING;
            break;
            
        case SELF_POST_ITV_THERMAL_STATE_CHANGE:
            genie_payload = EV_TEMPERATURE_WARNING;
            break;

        case SELF_POST_ITV_REMINDER:
            genie_payload = AP_EV_XCATALOG_NOTIFY_REMIND;
            break;

        case SELF_POST_ITV_REMINDER_AUTO_TUNE:
            genie_payload = AP_EV_XCATALOG_NOTIFY_AUTO_TUNE;
            break;

        case SELF_POST_ITV_ITV_EXIT_REASON_PPC:
            genie_payload = AP_EV_XCATALOG_NOTIFY_PPC;
            break;

        case SELF_POST_ITV_CONFLICT:
            genie_payload = AP_EV_XCONFLICT_NOTIFY;
            break;

        case SELF_POST_ITV_BOOK_FROM_ITV:
            genie_payload = AP_EV_ITV_BOOK_FROM_ITV;
            break;

        case SELF_POST_ITV_HDD_POWER_STATE_CHANGE:
            genie_payload = AP_EV_XDEVICE_MANAGER;
            break;

        case SELF_POST_ITV_RECORDED_EOF_EXIT:
            genie_payload = AP_EV_ITV_RECORDED_EOF;
            break;

        case SELF_POST_ITV_USER_MONITORING_TIMER_EXPIRED:
            genie_payload = AP_EV_ITV_USER_MONITORING_TIMER_EXPIRED;
            break;

        case SELF_POST_ITV_USER_MONITORING_EMM_RECEIVED:
            genie_payload = AP_EV_ITV_USER_MONITORING_EMM_RECEIVED;
            break;

        case SELF_POST_ITV_SI_MONITORING_TIMER_EXPIRED:
            genie_payload = AP_EV_ITV_SI_MONITORING_TIMER_EXPIRED;
            break;

        case SELF_POST_ITV_DEVICE_ATTACHED:
            genie_payload = EV_PNP_DEVICE_ATTACH;
            break;

        case SELF_POST_ITV_DEVICE_DETACHED:
            genie_payload = EV_PNP_DEVICE_DETACH;
            break;

        case SELF_POST_ITV_STOP_PLAYBACK:
            genie_payload = AP_EV_ITV_STOP_PLAYBACK;
            break;

        case SELF_POST_ITV_SIGNAL_LOSS:
            genie_payload = EV_SERVICE_STATUS;
            break;

        /*case SELF_POST_ITV_OVER_AIR_MESSAGE:
            ca_msg_payload.msg_number = CA_MSG_OVER_AIR_OSD;
            APISendSelfEvent(EV_CA_MSG_DISPLAY, &ca_msg_payload, sizeof(PL_CA_OSD_MSG));
            break;

        case SELF_POST_ITV_CARD_STATUS:
              app_payload.card_type =   CA_INTERACTIVE_CARD;
              app_payload.card_status   =   CA_CARD_IN_TRANSITION;
              APISendSelfEvent(EV_CA_CARD_STATUS, &app_payload, sizeof(PL_CA_CARD_STATUS));
            break;
         */

        case SELF_POST_ITV_VIEWING_PROBLEM:
            genie_payload = EV_CA_EVENT_VIEWING_STATUS;
            break;

        case SELF_POST_ITV_PROFILE_VIEWING_BLOCKED:
            genie_payload = AP_EV_MISC_PROFILE_VIEWING_STATUS_CHANGE;
            break;

        case SELF_POST_ITV_REMOTE_ACTION:
            genie_payload = AP_EV_MISC_REMOTE_BOOK_NOTIFICATION;
            break;

        case SELF_POST_ITV_TIME_BASED_BLOCKED:
            genie_payload = AP_EV_EPG_RESTRICTION_TIME_BASED_BLOCKED;
            break;

        case SELF_POST_ITV_FORCE_TUNE:
            genie_payload = AP_EV_ITV_FORCE_TUNE;
            break;

        default:
            EPGE_DBG(("!!! ERROR : Application is posting invalid event"));
            jEventId = 0;
            break;
    }

    if(0 != jEventId)
    {
        APISendSelfEvent(AP_EV_GENIE_EXIT_REASON_CODE, (void *)&genie_payload, sizeof(genie_payload));
    }

    EPGE_DBG(("NATGENIESUPPORT_natGenieSelfPost -- Exit"));
}

/* 
    To simulate Remote(IR) and Front panel key press, 
    IR & FP keys sent from genie tests will be passed first to SHIM,
    SHIM will post to core, core will post to EPG via APP_QUEUE(actual flow).
    - jUserIOKeyObj = contains details like IR/FP, EV kay value from genie test.

    Genie test -> SHIM,
    SHIM -> CORE -> APP_QUEUE -> EPG -> operation performed.

    genie test should first disable IR & FP keys by calling 
    NATGENIESUPP_natBlockUnblockExternalKeys() with TRUE than call 
    NATGENIESUPPORT_natSetUserIOKey() function to pass EV keys to perform 
    operation, at the end of test again call 
    NATGENIESUPP_natBlockUnblockExternalKeys() with FALSE to reset. 
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natSetUserIOKey(NatEnv *env, 
                                                        jclass thisclass, 
                                                        jobject jUserIOKeyObj)
{
    jint jStatus = JNI_ERROR;
    STATUS ret_status = NOT_OK;
    LONG status = NOT_OK;
    CORE_SHIM_DEVICE_INFO user_io_key_info = {0};

    EPGE_DBG(("NATGENIESUPPORT_natSetUserIOKey, --Entry"));

    if((env != NULL) && (jUserIOKeyObj != 0))
    {
        ret_status = DeSerializeUserIOKey(env, jUserIOKeyObj, &user_io_key_info);
        if(ret_status == OK)
        {           
            status = ENGAPIGENIESUPPORTSetUserIOKey(&user_io_key_info);
            if(status == OK)
            {
                jStatus = JNI_OK;
            }
        }       
    }
    else
    {
        jStatus = JNI_PARAM_ERROR;
        EPGE_DBG(("NATGENIESUPPORT_natSetUserIOKey, Invalid param"));
    }   

    EPGE_DBG(("NATGENIESUPPORT_natSetUserIOKey, jStatus:[%d], status:[%d], ret_status:[%u] --Exit", 
                                            jStatus, status, ret_status));

    return (jStatus);
}


/*
    To Block and Unblock IR/FP keys.
    param: externalKeyFlag = TRUE -> to Block keys
                             FALSE -> to UnBlock keys
    return: jStatus = JNI_OK on success
                      JNI_ERROR on failure
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natBlockUnblockExternalKeys(
                                                    NatEnv *env,
                                                    jclass thisClass,
                                                    jboolean externalKeyFlag)
{
    jint jStatus = JNI_ERROR;

    EPGE_DBG(("NATGENIESUPPORT_natBlockUnblockExternalKeys, externalKeyFlag:[%d] --Entry", 
                                                    externalKeyFlag));
    
    if(OK == ENGAPIGENIESUPPORTBlockUnblockExternalKeys(externalKeyFlag))
    {
        jStatus = JNI_OK;
    }

    EPGE_DBG(("NATGENIESUPPORT_natBlockUnblockExternalKeys, jStatus:[%d] --Exit", 
                                                                    jStatus));
    return (jStatus);
}

/*
    The API will save current NDS UTC time (mutc, mjd) on a file outside box in bin folder used for mounting
    This is used in EIT Canning to remember box time after reboot as the TDT is acquired from a stored TDT 
    section(not through RF stream) after reboot.
   
    return: jStatus = JNI_OK on success
                      JNI_ERROR on failure
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natSaveCurrentTime(
                                                    NatEnv *env,
                                                    jclass thisClass)
{
    jint jStatus = JNI_ERROR;

    EPGE_DBG(("NATGENIESUPPORT_natSaveCurrentTime  --Entry"));
    
    if(OK == ENGAPIGENIESUPPORTSaveCurrentTime())
    {
        jStatus = JNI_OK;
    }

    EPGE_DBG(("NATGENIESUPPORT_natSaveCurrentTime, jStatus:[%d] --Exit", 
                                                                    jStatus));
    return (jStatus);
}



/*
    To simulate RF removed usecase.
    param: jRfFrontEndObj = below details to be filled 
                            - tuner DeviceNo, 
                            - tuner mode(DVBS/DVBS2/DVBT) - currently tuner mode is not used. 
                            - event(Unlocked & locked) 
                            to be passed from genie test.
    return: jStatus = JNI_OK on success
                    = JNI_ERROR on failure
                    = JNI_PARAM_ERROR on invalid param
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natSetRfFrontEnd(NatEnv *env, 
                                                        jclass thisClass, 
                                                        jobject jRfFrontEndObj)
{
    jint jStatus = JNI_ERROR;
    STATUS ret_status = NOT_OK;
    LONG status = NOT_OK;
    CORE_SHIM_DEVICE_INFO rf_front_end_info = {0};


    EPGE_DBG(("NATGENIESUPPORT_natSetRfFrontEnd, --Entry"));

    if((env != NULL) && (jRfFrontEndObj != 0))
    {
        ret_status = DeSerializeRfFrontEnd(env, jRfFrontEndObj, &rf_front_end_info);
        if(ret_status == OK)
        {           
            status = ENGAPIGENIESUPPORTSetRfFrontEnd(&rf_front_end_info);
            if(status == OK)
            {
                jStatus = JNI_OK;
            }
        }       
    }
    else
    {
        jStatus = JNI_PARAM_ERROR;
        EPGE_DBG(("NATGENIESUPPORT_natSetRfFrontEnd, Invalid param"));
    }   

    EPGE_DBG(("NATGENIESUPPORT_natSetRfFrontEnd, jStatus:[%d], status:[%u], ret_status:[%d] --Exit", 
                                            jStatus, status, ret_status));

    return (jStatus);
}


/*
    To simulate Full HDD usecase for disk type Internal, External and USB.
    params: percentage - user quota value in percentage(it should be inbetween 1 to 100 range).
    return: JNI_OK on success
            JNI_ERROR on failure
            JNI_PARAM_ERROR on invalid param(if percentage value is not inbetween 1 to 100)
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natSetUserQuotaPercentage(NatEnv *env, 
                                                            jclass thisClass,
                                                            jshort percentage)
{
    jint jStatus = JNI_ERROR;


    EPGE_DBG(("NATGENIESUPPORT_natSetUserQuotaPercentage, --Entry"));

    if ((percentage > 0) && (percentage <= 100)) {
        if (OK == ENGAPIGENIESUPPORTSetUserQuotaSize(percentage))
        {
            jStatus = JNI_OK;
        }
    }
    else
    {
        jStatus = JNI_PARAM_ERROR;
        EPGE_DBG(("NATGENIESUPPORT_natSetUserQuotaPercentage, Invalid param"));
    }


    EPGE_DBG(("NATGENIESUPPORT_natSetUserQuotaPercentage, jStatus:[%d] --Exit", 
                                            jStatus));

    return (jStatus);
}


/*
    To simulate HDMI removed usecase.
    param: hdmiFlag = FALSE - HDMI device disconnet state
                      TRUE - HDMI device connect state
    returns: JNI_TRUE on success
             JNI_FALSE on failure
*/
NATEXPORT jboolean NATCALL NATGENIESUPPORT_natSetHdmiStatus(NatEnv *env, 
                                                        jclass thisClass, 
                                                        jboolean hdmiState)
{
    jboolean jStatus = JNI_FALSE;


    EPGE_DBG(("NATGENIESUPPORT_natSetHdmiStatus, hdmiState:[%d] --Entry", 
                                                            hdmiState));

    if (TRUE == ENGAPIGENIESUPPORTSetHdmiStatus(hdmiState))
    {
        jStatus = JNI_TRUE;
    }

    EPGE_DBG(("NATGENIESUPPORT_natSetHdmiStatus, jStatus:[%d] --Exit", 
                                            jStatus));

    return (jStatus);
}


/*
    To simulate USB/SATA/WIFI device unplugged and plugged use case.
    param: device_id; device id passed from genie(0, 1)
           usbState; FALSE -> simulates unplugged state.
                     TRUE -> resets(plugged state)
    returns: JNI_TRUE on success
             JNI_FALSE on failure   
*/
NATEXPORT jboolean NATCALL NATGENIESUPPORT_natSetUsbStatus(NatEnv *env, 
                                                        jclass thisClass,
                                                        jint deviceId,
                                                        jboolean usbState)
{
    jboolean jStatus = JNI_FALSE;


    EPGE_DBG(("NATGENIESUPPORT_natSetUsbStatus, deviceId:[%d], usbState:[%d] --Entry", 
                                                            deviceId, usbState));

    if (TRUE == ENGAPIGENIESUPPORTSetUsbStatus(deviceId, usbState))
    {
        jStatus = JNI_TRUE;
    }

    EPGE_DBG(("NATGENIESUPPORT_natSetUsbStatus, jStatus:[%d] --Exit", 
                                            jStatus));

    return (jStatus);
}

/*
    To simulate smartcard removed/insert/wrong_card usecase.
    param: smartCardState = 0 - smart card remove(OSD 1)
                      1 - smart card insert(OSD 0)
                      2 - wrong card insert(OSD 2)
    returns: JNI_TRUE on success
             JNI_FALSE on failure
*/
NATEXPORT jboolean NATCALL NATGENIESUPPORT_natSetSmartCardStatus(NatEnv *env,
                                                                jclass thisClass,
                                                                jbyte smartCardState)
{
    jboolean jStatus = JNI_FALSE;
    ULONG genie_payload = smartCardState;
 
    EPGE_DBG(("NATGENIESUPPORT_natSetSmartCardStatus smartCardState:[%d], genie_payload:[%u] --Entry", 
          smartCardState, genie_payload));
    
    if( (OK == APISendSelfEvent(AP_EV_GENIE_EVENT_CARD_SIMULATION, (void *)&genie_payload, sizeof(genie_payload))))
    {
        jStatus = JNI_TRUE;
    }

    EPGE_DBG(("NATGENIESUPPORT_natSetSmartCardStatus jStatus:[%d] --Exit", jStatus));
    
    return (jStatus);
}


/*
    SerializeMediaConnectionDetails - serialise media connection details
    param: XCONN_DETAILS *media_connection_details
           jobject jObjMediaConnectionDetails
    returns: OK if successful else NOT_OK
*/
static STATUS SerializeMediaConnectionDetails(_in_ NatEnv *env, 
                                        _in_ XCONN_DETAILS *media_connection_details, 
                                        _in_out_ jobject jObjMediaConnectionDetails)
{
    STATUS status = ERROR;
    JNI_GENIE_MEDIA_CONN_DETAILS_REF jni_media_connection_details = NULLVAL;

    /* Input validation is not done, since this static fuction invoked after passing valid arguments */

    jni_media_connection_details = (JNI_GENIE_MEDIA_CONN_DETAILS_REF)NAT_GET_OBJREF(env,jObjMediaConnectionDetails);
    if (NULLVAL != jni_media_connection_details)
    {
        NAT_SET_INT(env, jni_media_connection_details, frontEndDeviceType, media_connection_details->prod_frontend_type);
        status = OK;
    }

    return status;
}

/*
    NATGENIESUPPORT_natGetMediaConnectionDetails - Get media connection details of given type and param
    param: jint jMediaConnectionType - media connection type like LIVE, SI or RECORD
           jobject jObjMediaConnectionParam - media connection parameter (ex : service ref for RECORD)
           jobject jObjMediaConnectionDetails   - output paramter to hold xconn details like front end type
    returns: OK if successful else NOT_OK
*/
NATEXPORT jint NATCALL NATGENIESUPPORT_natGetMediaConnectionDetails(_in_ NatEnv *env,
                                                                            _in_ jclass thisClass,
                                                                            _in_ jint jMediaConnectionType,
                                                                            _in_ jobject jObjMediaConnectionParam,
                                                                            _out_ jobject jObjMediaConnectionDetails)
{
    jint jStatus = JNI_ERROR;
    STATUS ret_status = ERROR;
    XCONN_DETAILS xconn_details = {0};
    MEDIA_CONN_PARAM media_conn_param = {0};
    LOCATOR locator = {0};

    EPGE_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails --Entry")); 

    if((NULL != env) && (jObjMediaConnectionDetails != 0))
    {
        media_conn_param.media_conn_type = jMediaConnectionType;

        EPGE_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails --jMediaConnectionType = %d", jMediaConnectionType)); 

        switch(media_conn_param.media_conn_type)
        {
            case MEDIA_CONNECTION_TYPE_LIVE:
            case MEDIA_CONNECTION_TYPE_SI:
                /* For other valid xconn types, there is no parameter passed */
                EPGE_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails valid xconn type"));
                ret_status = OK;
                break;

            case MEDIA_CONNECTION_TYPE_RECORD:

                if(jObjMediaConnectionParam != 0)
                {
                    ret_status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,jObjMediaConnectionParam,&locator);
                    if((OK == ret_status) &&
                       ((LOCATOR_TYPE_DVB_SERVICE == locator.loc_type) ||
                        (LOCATOR_TYPE_DVB_REF_SERVICE == locator.loc_type) ||
                        (LOCATOR_TYPE_DVB_TS_SERVICE == locator.loc_type)))
                    {
                        media_conn_param.media_conn_type_param.service_ref = locator.loc.srv_ref;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("NATLOCATOR_DeSerialiseLocatorToEngineLocator is failed (0x%x) or locator.loc_type is invalid (%d)",
                            ret_status,
                            locator.loc_type));
                        ret_status = ERROR;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails jObjMediaConnectionParam is invalid"));
                }
                break;

            default :
                EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails - invalid media conn type = %d", media_conn_param.media_conn_type));
                break;
        }

        if(OK == ret_status)
        {
            ret_status = ENGAPIGENIESUPPORTGetMediaConnectionDetails(&media_conn_param,&xconn_details);
            if(OK != ret_status)
            {
                EPGE_ERROR_DBG(("ENGAPIGENIESUPPORTGetMediaConnectionDetails is failed with ret_status 0x%x", ret_status));
            }
            else
            {
                EPGE_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails prod_frontend_type = %d", xconn_details.prod_frontend_type));
                ret_status = SerializeMediaConnectionDetails(env,&xconn_details,jObjMediaConnectionDetails);
                if(OK != ret_status)
                {
                    EPGE_ERROR_DBG(("SerializeMediaConnectionDetails is failed with ret_status 0x%x", ret_status));
                }
                else
                {
                    jStatus = JNI_OK;
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails invalid arguments"));
    }

    EPGE_DBG(("NATGENIESUPPORT_natGetMediaConnectionDetails ret_status:[0x%x] --Exit", ret_status));
    return ret_status;
}

/** 
 * Get cmaf test automation server ip address
 * return: cmafAutomationServerAddress on success 
 *		   null on failure
 */
NATEXPORT jstring NATCALL NATGENIESUPPORT_natgetCmafTestAutomationServerAddress(NatEnv *env , jobject obj)
{
    STATUS ret_status = NOT_OK;
    UBYTE cstring[255] = {0};
    jstring cmafAutomationServerAddress = 0;

    ret_status = CLIENT_GetCmafTestAutomationServerAddress(cstring);
    if(ret_status != OK)
    {
        EPGE_ERROR_DBG(("NATGENIESUPPORT_natgetCmafTestAutomationServerAddress failed in CLIENT_GetCmafTestAutomationServerAddress with status %d",ret_status));
    }
    else
    {
        cmafAutomationServerAddress = allocateJavaStringFromDVBString(env, cstring);
        EPGE_DBG(("NATGENIESUPPORT_natgetCmafTestAutomationServerAddress returns with status %d cmafAutomationServerAddress %s ",ret_status, cstring));
    }
    return cmafAutomationServerAddress;
}

/*
    To simulate RF Remote Low Battery usecase.
    param: batteryLevel = In Percentage to simulate the event.
    returns: JNI_TRUE on success
             JNI_FALSE on failure
 */
NATEXPORT jboolean NATCALL NATGENIESUPPORT_natRFRemoteSetBatteryLevel( NatEnv *env,
                                                                       jclass thisClass,
                                                                       jbyte batteryLevel)
{
    jboolean jStatus = JNI_FALSE;


    EPGE_DBG(("NATGENIESUPPORT_natSetHdmiStatus, hdmiState:[%d] --Entry",
                                                            hdmiState));

    if (TRUE == ENGAPIGENIESUPPORTSetRFRemoteBatteryLevel(batteryLevel))
    {
        jStatus = JNI_TRUE;
    }

    EPGE_DBG(("NATGENIESUPPORT_natSetHdmiStatus, jStatus:[%d] --Exit",
                                            jStatus));

    return (jStatus);
}

NATEXPORT jint NATCALL NATGENIESUPPORT_natgetSubtitleStatus(_in_ NatEnv *env,
                                                            _in_ jclass thisClass)
{
    jint ret_status = 0;

    EPGE_DBG(("NATGENIESUPPORT_natgetSubtitleStatus --Entry")); 

    ret_status = APIDavinci_GetCurrentSubtitleDisplayState();

    EPGE_DBG(("NATGENIESUPPORT_natgetSubtitleStatus ret_status:[0x%x] --Exit", ret_status));
    return ret_status;
}

NATEXPORT jint NATCALL NATGENIESUPPORT_natsetHousekeepingConfig(_in_ NatEnv *env,_in_ jclass thisClass,
                                            _in_ jint start_time,_in_ jint end_time,_in_ jint rule_mask,_in_ jint hk_reason,
                                            _in_ jint threshold_time)
{

      jint ret_status = NOT_OK;
      EPGE_DBG(("NATGENIESUPPORT_natsetHousekeepingConfig --Entry"));

 
      EPGE_DBG(("NATGENIESUPPORT_natsetHousekeepingConfig starttime  :%d hk_reason : %d rule mask : %d threshold_time  :%d ",start_time,hk_reason,rule_mask,threshold_time));
#ifdef FEATURE_HOUSEKEEPING

      ret_status = HOUSEKEEPING_SetHouseKeepingConfiguration(start_time,end_time,rule_mask,hk_reason,threshold_time);
#endif
      return ret_status;
}

NATEXPORT jstring NATCALL NATGENIESUPPORT_natgetEnvValue(_in_ NatEnv *env,_in_ jclass thisClass,_in_ jstring jname)
{

    jstring result;
    jchar *chars_u16 = NULL;
    USHORT len =0;
    char name[MAX_ENV_NAME_LENGTH] = {0};
    int idx;

    chars_u16 = NAT_GET_STRING_CHARS(env,jname);
    EPGE_DBG(("NATGENIESUPPORT_natgetEnvValue --chars_u16:%s",chars_u16));

    len =(USHORT)NAT_GET_STRING_LEN(env,jname);

    EPGE_DBG(("NATGENIESUPPORT_natgetEnvValue --len:%u",len));
    for (idx = 0; idx < len && idx < MAX_ENV_NAME_LENGTH; idx++) {
        name[idx] = (char)chars_u16[idx];
    }
    name[idx] = '\0';
    const char * value = ENGAPIGetEnvValue((const char *)name);
    EPGE_DBG(("NATGENIESUPPORT_natgetEnvValue --value:%s",value));

    if (value != NULL)
        result = NAT_NEW_STRING(env, value, strlen((char *)value));
    else
        result = NULL;

    EPGE_DBG(("NATGENIESUPPORT_natgetEnvValue --result:%p",result));

    NAT_RELEASE_STRING_CHARS (env,jname,chars_u16);
    return result;
}

#endif /* FEATURE_GENIE_SUPPORT */
