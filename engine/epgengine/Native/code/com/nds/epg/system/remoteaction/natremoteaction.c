/*          Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  RemoteAction Handling                               *
*  File Name           :  natremoteaction                                     *
*  Author              :  Ashwin Nagaraja                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Module which deals with remote action requests from *
                          Panorama Agent or Companion Device                  *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include "string.h"
#include "type.h"

#ifdef FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT

#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

#include "apitype.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicontext.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "apiofs.h"
#include "apigui.h"
#include "apiprov.h"
#include "api_ffs.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* LPS Header files */
#include "lpsapi_common.h"

/* NVRAM specific headers */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "applog.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "remoteaction.h"
#include "dlna.h"
#include "purchase.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "nat.h"
#include "natstream.h"
#include "natlocator.h"
#include "natremoteaction.h"
#include "natlocator.h"
#include "natdlna.h"
#include "nathd.h"
#include "natpurchase.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_NATREMOTEACTION_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef ENABLE_DIAL_SERVER
#if !defined(CUSTOM_MAX_STRING_BUFFER_SIZE)
#error "CUSTOM_MAX_STRING_BUFFER_SIZE defined and needs to be atleast 5200 for DIAL Feature"
#endif
#endif

static NatEnv *f_environment = NULL;
static jobject   f_RemoteActionCallbackObj = 0;
static NAT_METHOD f_RemoteActionCallbackMethod = NULLVAL;

static void NotifyJava_RemoteAction(REMOTE_ACTION_SOURCE source, REMOTE_ACTION_TYPE action);

static STATUS DeSerialiseRemoteActionDataObj(_in_ NatEnv *env,
    _in_ jobject jRemoteActionDataEventObj, _in_ REMOTE_ACTION_PAYLOAD *request_event);
static void GetNavObjectType(char * upnp_class, NAV_OBJECT_TYPE *obj_type);
static int ConstructNavObject(REMOTEACTION_EXTERNAL_PLAY_PARAMS *external_play_params, NAV_OBJECT *nav_object);

static STATUS DeserialiseRemoteActionResponseObject(_in_ NatEnv* env, _in_ jobject responseObject, 
                                                                 _in_out_ REMOTE_ACTION_UIDIALOG_PARAMS* uiDialogParam);


NATEXPORT void NATCALL NATREMOTEACTION_natSetRemoteActionCallback(NatEnv *env , jclass this, jobject jHandler)
{
    NAT_CLASSREF clsp = NULL;
    i16 firstMethodIndx = 0;

    EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionListener()"));

    if (jHandler == 0)
    {
        ENGAPIRemoteActionRegisterRemoteActionHandler(NULL);
        if (f_RemoteActionCallbackObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, f_RemoteActionCallbackObj);
            f_RemoteActionCallbackObj = 0;
        }
        f_RemoteActionCallbackMethod = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jHandler);
        f_RemoteActionCallbackObj = jHandler;
#ifndef FEATURE_STANDARD_JNI
        firstMethodIndx = clsp->first_method_index;
#endif
        f_RemoteActionCallbackMethod = NAT_GET_METHOD(env, clsp,
                firstMethodIndx, "remoteActionEvent", "(II)V");
        f_RemoteActionCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_RemoteActionCallbackObj);
        f_environment = env;

        ENGAPIRemoteActionRegisterRemoteActionHandler(NotifyJava_RemoteAction);
    }
}

NATEXPORT jint NATCALL NATREMOTEACTION_natGetRemoteActionData(
    _in_ NatEnv *env, _in_ jclass thisClass, _out_ jobject jRemoteActionDataEvent)
{
    jint jRet = JNI_OK;
    STATUS status = ERROR;
    JNI_REMOTE_ACTION_DATA_REF jni_remote_action_data = NULLVAL;
    JNI_REMOTE_ACTION_PDL_DATA_REF jni_pdl_data = NULLVAL;
    JNI_REMOTE_ACTION_DEVICE_INFO_REF jni_dev_data = NULLVAL;
    JNI_REMOTE_ACTION_STREAMPLAY_DATA_REF jni_stream_play_data = NULLVAL;
    JNI_VIDEO_MODE_EXT_REF jvideo_mode_ext = NULLVAL;
    NAT_BOOLEAN_OBJREF jni_bool = NULLVAL;
    NAT_INT_OBJREF jni_integer = NULLVAL;
    JNI_LOCATOR jni_loc = {0};
    LOCATOR loc = {0};
    REMOTE_ACTION_PAYLOAD *p_remote_action_payload = NULL;
    jobject jTempData = 0;
    jstring temp_string = 0;
    jbyteArray jpinArray = 0;
    REMOTE_ACTION_RESPONSE_EVENT *remote_action_response_event = NULL;

    EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData()"));

    p_remote_action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));
    memset(p_remote_action_payload, 0, sizeof(REMOTE_ACTION_PAYLOAD));

    if ((env != NULL)&&(jRemoteActionDataEvent != 0)&&(p_remote_action_payload !=NULL))
    {
        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
        EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData: jni_remote_action_data[%p", jni_remote_action_data));
        if (jni_remote_action_data != NULLVAL)
        {
            status = ENGAPIREMOTEACTIONGetRemoteActionData(p_remote_action_payload);
            if (status == OK)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_remote_action_data, handle, p_remote_action_payload->handle);

                switch (NAT_GET_INT(env, jni_remote_action_data, actionType))
                {
                    case REMOTE_ACTION_SET_AUDIO_STATUS :
                    case REMOTE_ACTION_SET_SUBTITLE_STATUS :
                    case REMOTE_ACTION_SET_STANDBY_STATUS :
                    case REMOTE_ACTION_SET_HDMI_OUTPUT_STATUS :
                    case REMOTE_ACTION_SET_URGENT_MESSAGES_ICON_ENABLE_STATUS :
                    case REMOTE_ACTION_SET_AUTO_STANDBY_STATUS :
                    case REMOTE_ACTION_SET_SPDIF_AUDIO_OUTPUT :
                        jni_bool = (NAT_BOOLEAN_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_remote_action_data, data, "Ljava/lang/Object;"));
                        if (jni_bool != NULLVAL)
                        {
                            NAT_SET_BOOLEAN(env, jni_bool, value, ((p_remote_action_payload->data.enable == TRUE) ? NAT_TRUE : NAT_FALSE));
                            EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData : boolean val : [%d]",p_remote_action_payload->data.enable));
                        }
                        break;

                    case REMOTE_ACTION_SET_AUDIO_VOLUME:
                    case REMOTE_ACTION_SET_AUDIO_DELAY :
                    case REMOTE_ACTION_SET_SCART_TV_VIDEO_OUTPUT_FORMAT :
                    case REMOTE_ACTION_SET_RECORD_START_GUARD_TIME :
                    case REMOTE_ACTION_SET_RECORD_END_GUARD_TIME :
                    case REMOTE_ACTION_SET_DISK_MANAGEMENT_MODE :
                    case REMOTE_ACTION_SET_REVIEW_BUFFER_DEPTH :
                    case REMOTE_ACTION_SET_SD_VIDEO_ASPECT_RATIO :
                    case REMOTE_ACTION_SET_HD_VIDEO_ASPECT_RATIO :
                    case REMOTE_ACTION_SET_SD_VIDEO_CONVERSION_SETTING :
                    case REMOTE_ACTION_SET_HD_VIDEO_CONVERSION_SETTING :
                    case REMOTE_ACTION_SET_SCART_VCR_VIDEO_OUTPUT_FORMAT :
                    case REMOTE_ACTION_SET_REMINDER_NOTIFICATION_TIME :
                    case REMOTE_ACTION_SET_REMINDER_AUTO_TUNE_STATUS :
                    case REMOTE_ACTION_SET_CHANNEL_BANNER_TIMEOUT :
                    case REMOTE_ACTION_SET_PARENTAL_LEVEL :
                    case REMOTE_ACTION_SET_HDMI_DIGITAL_AUDIO_FORMAT :
                    case REMOTE_ACTION_SET_SPDIF_AUDIO_FORMAT:
                    case REMOTE_ACTION_SET_HDMI_AUDIO_DELAY:
                    case REMOTE_ACTION_SET_RCU_PROTOCOL:
                    case REMOTE_ACTION_SET_PDL_PLAYSTART_MODE:
					case REMOTE_ACTION_GET_UI_DIALOG:
                        jni_integer = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_remote_action_data, data, "Ljava/lang/Object;"));
                        if (jni_integer != NULLVAL)
                        {
                            NAT_SET_INT(env, jni_integer, value, ((jint)p_remote_action_payload->data.value));
                            EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData : integer value : [%lu]",p_remote_action_payload->data.value));
                        }
                        break;

                    case REMOTE_ACTION_SET_HDMI_VIDEO_OUTPUT_RESOLUTION :
                        jvideo_mode_ext = (JNI_VIDEO_MODE_EXT_REF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_remote_action_data, data, "Lcom/nds/core/epg/system/hd/HDResInfoImpl;"));
                        if (jvideo_mode_ext != NULL)
                        {
                            NAT_SET_INT(env, jvideo_mode_ext, resolution, ((jint)p_remote_action_payload->data.video_mode.resolution));
                            NAT_SET_INT(env, jvideo_mode_ext, refreshRate, ((jint)p_remote_action_payload->data.video_mode.refresh_rate));
                        }
                        break;

                    case REMOTE_ACTION_SET_PRIMARY_AUDIO_LANGUAGE :
                    case REMOTE_ACTION_SET_SECONDARY_AUDIO_LANGUAGE :
                    case REMOTE_ACTION_SET_PRIMARY_SUBTITLE_LANGUAGE :
                    case REMOTE_ACTION_SET_SECONDARY_SUBTITLE_LANGUAGE :
                    case REMOTE_ACTION_SET_EPG_LANGUAGE :
                        temp_string = JavaStringFromCByteArray(env, p_remote_action_payload->data.string);
                        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                        if (jni_remote_action_data != NULLVAL)
                        {
                            NAT_SET_OBJECT(env, jni_remote_action_data, data, "Ljava/lang/String;", temp_string);
                        }
                        break;

                    case REMOTE_ACTION_SET_PLAYBACK_PIN:
                        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                        if (jni_remote_action_data != NULLVAL)
                        {
                            jpinArray = JavaByteArrayFromCDataArray(env,p_remote_action_payload->data.pin, REMOTE_ACTION_PIN_MAX_LENGTH);
                            NAT_SET_OBJECT(env, jni_remote_action_data, data, "[B", jpinArray);
                        }
                        break;

                    case REMOTE_ACTION_PDL_EVENT_BOOKING:
                        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                        if (jni_remote_action_data != NULL)
                        {
                            loc.loc_type = LOCATOR_TYPE_IP_EVENT;
                            loc.loc.ip_evt_loc = p_remote_action_payload->data.remote_pdl_params.locator.loc.ip_evt_loc;
                            status = NATLOCATOR_JNILocatorFromEngine(env, &jni_loc, &loc);
                            if (status == OK)
                            {
                                jTempData = NAT_GET_OBJECT(env,jni_remote_action_data,data,NAT_SIG_JOBJ);
                                if(0!=jTempData)
                                {
                                    NATLOCATOR_SerialiseLocator(env, jTempData, &jni_loc);
                                }
                            }
                        }
                        break;

                    case REMOTE_ACTION_PDL_EVENT_BOOKING_EX:
                    case REMOTE_ACTION_GET_OFFER_DETAILS:
                        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                        if (jni_remote_action_data != NULL)
                        {
                            jni_pdl_data = (JNI_REMOTE_ACTION_PDL_DATA_REF)NAT_GET_OBJREF(env,
                                NAT_GET_OBJECT(env, jni_remote_action_data, data, NAT_SIG_JOBJ));
                            EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData: jni_pdl_data[%p", jni_pdl_data));

                            if (jni_pdl_data != NULL)
                            {
                                NAT_SET_INT(env, jni_pdl_data, purchaseRequired,
                                    ((jint)p_remote_action_payload->data.remote_pdl_params.pdl_data.purchase_required));

                                EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData: "
                                    "purchase_required[%lu] offer_id[%lu]",
                                    p_remote_action_payload->data.remote_pdl_params.pdl_data.purchase_required,
                                    p_remote_action_payload->data.remote_pdl_params.offer_id));

                                NAT_SET_LONG_FROM_CINT(env, jni_pdl_data, offerId,
                                    p_remote_action_payload->data.remote_pdl_params.offer_id);

                                loc.loc_type = LOCATOR_TYPE_IP_EVENT;
                                /*Setting origin type to default value Remote_Network*/
                                loc.origin_type = ORIGIN_TYPE_REMOTE_NETWORK;
                                loc.loc.ip_evt_loc = p_remote_action_payload->data.remote_pdl_params.locator.loc.ip_evt_loc;
                                APIStrnCpy(loc.content_identifier,
                                    p_remote_action_payload->data.remote_pdl_params.locator.content_identifier,
                                    EPGE_MAX_LOCATOR_URI_LENGTH);

                                status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                    NAT_GET_OBJECT(env, jni_pdl_data, locator, "Lcom/nds/core/epg/si/event/IPEventLocatorImpl;"), &loc);
                            }
                        }
                        break;

                    case REMOTE_ACTION_GET_DEVICE_INFORMATION:
                        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                        if (jni_remote_action_data != NULL)
                        {
                            jni_dev_data = (JNI_REMOTE_ACTION_DEVICE_INFO_REF)NAT_GET_OBJREF(env,
                                   NAT_GET_OBJECT(env, jni_remote_action_data, data, NAT_SIG_JOBJ));
                            EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData: jni_dev_data[%p", jni_dev_data));

                            if (jni_dev_data != NULL)
                            {
                                NAT_SET_INT(env, jni_dev_data, type,
                                    ((jint)p_remote_action_payload->data.device_info_params.dev_info_type));
                            }
                        }
                        break;

                    case REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING:
                    case REMOTE_ACTION_PDL_EVENT_REMOVE_BOOKING:
                        jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                        if (jni_remote_action_data != NULL)
                        {
                            jni_pdl_data = (JNI_REMOTE_ACTION_PDL_DATA_REF)NAT_GET_OBJREF(env,
                                NAT_GET_OBJECT(env, jni_remote_action_data, data, NAT_SIG_JOBJ));
                            if (jni_pdl_data != NULL)
                            {
                                if (p_remote_action_payload->action_type == REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING)
                                {
                                    NAT_SET_OBJECT(env, jni_pdl_data, fecm, "[B",
                                        JavaByteArrayFromCDataArray(env,
                                        (UBYTE*) p_remote_action_payload->data.remote_pdl_params.pdl_data.fecm,
                                        CASM_MAX_PURCHASE_BUNDLE_SIZE));

#ifdef SAFEC_LIB_SUPPORT
                                    if (strnlen_s((const char *)p_remote_action_payload->data.remote_pdl_params.pin,
                                            REMOTE_ACTION_PIN_MAX_LENGTH) > 0)
#else
                                    if (strnlen((const char *)p_remote_action_payload->data.remote_pdl_params.pin,
                                            REMOTE_ACTION_PIN_MAX_LENGTH) > 0)
#endif /* SAFEC_LIB_SUPPORT */
                                    {
                                        NAT_SET_OBJECT(env, jni_pdl_data, pin, "[B",
                                             JavaByteArrayFromCDataArray(env,
                                             (UBYTE*) p_remote_action_payload->data.remote_pdl_params.pin,
                                             REMOTE_ACTION_PIN_MAX_LENGTH));
                                    }
                                }
                                loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
                                loc.loc.xtv_prog_id = p_remote_action_payload->data.remote_pdl_params.locator.loc.xtv_prog_id;
                                status = NATLOCATOR_SerialiseLocatorFromEngineLocator(env,
                                    NAT_GET_OBJECT(env, jni_pdl_data, locator, "Lcom/nds/core/epg/xtvsi/XTVEventLocatorImpl;"), &loc);
                            }
                        }
                        break;

                    case REMOTE_ACTION_REBOOT :
                    case REMOTE_ACTION_FACTORY_RESET :
                    case REMOTE_ACTION_FORMAT_HARDDISK :
                    case REMOTE_ACTION_EXIT_NETFLIX_APPLICATION: 
                        break;

                    case REMOTE_ACTION_STREAMPLAYER_SET_POSITION:
                    case REMOTE_ACTION_STREAMPLAYER_SET_SPEED:
                    case REMOTE_ACTION_STREAMPLAYER_PLAY_STOP:
                    case REMOTE_ACTION_STREAMPLAYER_PLAY_START:
                        jni_stream_play_data = (JNI_REMOTE_ACTION_STREAMPLAY_DATA_REF)NAT_GET_OBJREF(env,
                            NAT_GET_OBJECT(env, jni_remote_action_data, data, "Ljava/lang/Object;"));

                        if (jni_stream_play_data != NULL)
                        {
                            NAT_SET_INT(env, jni_stream_play_data, streamType, ((jint)p_remote_action_payload->data.remote_play_params.stream_type));
                            EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData : integer value : [%u]",p_remote_action_payload->data.remote_play_params.stream_type));
                        }
                        break;

                    case REMOTE_ACTION_LAUNCH_NETFLIX_APPLICATION:
                        if (p_remote_action_payload->data.dial_payload != NULL)
                        {
                            temp_string = JavaStringFromCByteArray(env, p_remote_action_payload->data.dial_payload);
                            jni_remote_action_data = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEvent);
                            if (jni_remote_action_data != NULLVAL)
                            {
                                NAT_SET_OBJECT(env, jni_remote_action_data, data, "Ljava/lang/String;", temp_string);
                            }
                        }
                        break;
                    default :
                        status = ERROR;
                        break;
                }
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("NATREMOTEACTION_natGetRemoteActionData: error input, "
            "jRemoteActionDataEvent[%p] p_remote_action_payload[%p]",
            jRemoteActionDataEvent, p_remote_action_payload));
    }
    if (status != OK)
    {
        remote_action_response_event = (REMOTE_ACTION_RESPONSE_EVENT *)APIMalloc(sizeof(REMOTE_ACTION_RESPONSE_EVENT));
        if(remote_action_response_event != NULL)
        {
            memset(remote_action_response_event, 0, sizeof(REMOTE_ACTION_RESPONSE_EVENT));

            remote_action_response_event->request_event.source = p_remote_action_payload->source;
            remote_action_response_event->request_event.action_type = p_remote_action_payload->action_type;
            remote_action_response_event->request_event.handle = p_remote_action_payload->handle;
            remote_action_response_event->status = REMOTE_ACTION_STATUS_FAILURE;
            remote_action_response_event->reason = UNKNOWN_ERROR;

            ENGAPIREMOTEACTIONSetRemoteActionStatus(remote_action_response_event);

            APIFree(remote_action_response_event);
            remote_action_response_event = NULL;
        }
        else
        {
            EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData() - remote_action_response_event malloc fail"));
        }
        jRet = JNI_ERROR;
    }
    if(p_remote_action_payload !=NULL)
    {
        APIFree(p_remote_action_payload);
        p_remote_action_payload = NULL;
    }
    EPGE_DBG(("NATREMOTEACTION_natGetRemoteActionData : jRet : [%ld]", jRet));
    return jRet;
}

NATEXPORT void NATCALL NATREMOTEACTION_natGetLocatorByType(NatEnv *env, jclass thisClass, jobject jObjLocator)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    STATUS status = ERROR;

    EPGE_DBG((" NATREMOTEACTION_natGetLocatorByType() "));

    if ((NULL != env) && (0 != jObjLocator))
    {
        status = ENGAPIREMOTEACTIONGetRemoteActionData(&remote_action_payload);
        if (OK == status)
        {
            NATLOCATOR_SerialiseLocatorFromEngineLocator(env, jObjLocator,
                &remote_action_payload.data.remote_play_params.locator);
        }
    }
}

NATEXPORT void NATCALL NATREMOTEACTION_natGetRemotePlaybackConfigs(NatEnv *env, jclass thisClass, jobject jObjPbConfig)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    STATUS status = ERROR;

    EPGE_DBG((" NATREMOTEACTION_natGetRemotePlaybackConfigs() "));

    if ((NULL != env) && (0 != jObjPbConfig))
    {
        status = ENGAPIREMOTEACTIONGetRemoteActionData(&remote_action_payload);
        if (OK == status)
        {
            NATSTREAM_SerializePlaybackConfigsFromEngineConfigs(
                env, jObjPbConfig,
                &remote_action_payload.data.remote_play_params.playback_config);
        }
    }
}

NATEXPORT jstring NATCALL NATREMOTEACTION_natGetServerUdn(NatEnv *env, jclass thisClass)
{
    jstring jServerUdn = 0;
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    STATUS status = ERROR;
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    UBYTE udn[REMOTE_ACTION_AVT_MAX_UDN_SIZE + 1]= {0};

    EPGE_DBG(("NATREMOTEACTION_natGetServerUdn()"));

    if (NULL != env)
    {
        status = ENGAPIREMOTEACTIONGetRemoteActionData(&remote_action_payload);
        if (OK == status)
        {
            status = APPBASE_GetUdnFromCU(remote_action_payload.data.remote_play_params.locator.content_identifier,
                                                     REMOTE_ACTION_AVT_MAX_UDN_SIZE + 1, udn);
            EPGE_DBG(("NATREMOTEACTION_natGetServerUdn:APPBASE_GetUdnFromCU: status[%d] udn[%s]", status, udn));
            if ((OK == status) && (udn[0] != '\0'))
            {
                jServerUdn = JavaStringFromCByteArray(env, udn);
            }
        }
    }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
    EPGE_DBG(("NATREMOTEACTION_natGetServerUdn: jServerUdn[%x]", jServerUdn));
    return jServerUdn;
}


NATEXPORT void NATCALL NATREMOTEACTION_natGetHNDObject(NatEnv *env, jclass thisClass, jobject jHNDObject)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    STATUS status = ERROR;
    NAV_OBJECT nav_object;

    EPGE_DBG((" NATREMOTEACTION_natGetHNDObject() "));

#ifdef FEATURE_MEDIA_EXTENDER
    if ((NULL != env) && (0 != jHNDObject))
    {
        status = ENGAPIREMOTEACTIONGetRemoteActionData(&remote_action_payload);
        if (OK == status)
        {
            /*Populate DLNA Object here*/
            status = ConstructNavObject(&(remote_action_payload.data.remote_play_params.external_play_params), &nav_object);

            /* serialise HND Object. */
           status = NATDLNA_ComposeHNDObject(env, jHNDObject, &nav_object);
        }
    }
#endif /*FEATURE_MEDIA_EXTENDER*/
}

NATEXPORT jint NATCALL NATREMOTEACTION_natgetHNDObjectType(NatEnv *env, jclass thisClass)
{
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    STATUS status = ERROR;
    NAV_OBJECT_TYPE obj_type = CDS_DUMMY;

    EPGE_DBG((" NATREMOTEACTION_natgetHNDObjectType() "));

    if (NULL != env)
    {
        status = ENGAPIREMOTEACTIONGetRemoteActionData(&remote_action_payload);
        if (OK == status)
        {     
            GetNavObjectType((char *) &(remote_action_payload.data.remote_play_params.external_play_params.item_class),&obj_type);
        }
    }

    EPGE_DBG((" NATREMOTEACTION_natgetHNDObjectType() returning type=%d", obj_type));
   
    return ((jint)obj_type);
}


NATEXPORT void NATCALL NATREMOTEACTION_natSetRemoteActionStatus(
    _in_ NatEnv *env, _in_ jclass thisClass, _in_ jobject jRemoteActionResponseEvent)
{
    JNI_REMOTE_ACTION_RESPONSE_EVENT_REF jni_response_event  =NULLVAL;
    REMOTE_ACTION_RESPONSE_EVENT *remote_action_response_event = NULL;
    JNI_REMOTE_ACTION_DATA_REF jni_data_event = NULLVAL;
    JNI_REMOTE_ACTION_DEVICE_INFO_REF jni_device_info = NULLVAL;
    NAT_INT_OBJREF req_id_data = NULLVAL;
    PURCHASE_OPTION purchase_option = {0};
    STATUS status = ERROR;

    jobject data_event = 0;
    jint action_type = 0;
    jobject response_object = 0;

    EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus"));

    jni_response_event = (JNI_REMOTE_ACTION_RESPONSE_EVENT_REF)NAT_GET_OBJREF(env,
        jRemoteActionResponseEvent);

    remote_action_response_event = (REMOTE_ACTION_RESPONSE_EVENT *)APIMalloc(sizeof(REMOTE_ACTION_RESPONSE_EVENT));

    if ((jni_response_event != NULLVAL) && (remote_action_response_event != NULL))
    {
        memset(remote_action_response_event, 0, sizeof(REMOTE_ACTION_RESPONSE_EVENT));

        remote_action_response_event->status = (ULONG)NAT_GET_INT(env, jni_response_event, status);
        remote_action_response_event->reason = (ULONG)NAT_GET_INT(env, jni_response_event, reason);

        status = DeSerialiseRemoteActionDataObj(env, NAT_GET_OBJECT(env, jni_response_event,
            dataEvent, "Lcom/nds/epg/system/remoteaction/RemoteActionDataEventImpl;"),
            &remote_action_response_event->request_event);
        EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : status[%d]", status));

        data_event = NAT_GET_OBJECT(env, jni_response_event, dataEvent, 
                                                "Lcom/nds/epg/system/remoteaction/RemoteActionDataEventImpl;");
        EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus: data_event %X", data_event));

        jni_data_event = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, data_event);
        action_type = NAT_GET_INT(env,jni_data_event,actionType);
        EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus: action_type %d remote_action_response_event->status: %d",
                action_type, remote_action_response_event->status));

        if(action_type == REMOTE_ACTION_GET_UI_DIALOG)
        {
            if(remote_action_response_event->status == REMOTE_ACTION_STATUS_SUCCESS)
            {
                remote_action_response_event->response_data.uidialog_params.is_dialog_shown = TRUE;

                response_object = NAT_GET_OBJECT(env, jni_response_event,
                        responseobject, "Lcom/nds/epg/system/remoteaction/RemoteActionUIDialogDataImpl;");
                if(response_object != 0)
                {
                    status |= DeserialiseRemoteActionResponseObject(env, response_object, 
                                       &remote_action_response_event->response_data.uidialog_params);
                }
            }
            else if((remote_action_response_event->status == REMOTE_ACTION_STATUS_FAILURE) &&
                ((remote_action_response_event->reason== UIDIALOG_NOT_SHOWN)))
            {
                remote_action_response_event->response_data.uidialog_params.is_dialog_shown = FALSE;
                status = OK;
            }
            else
            {
                EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : Get UI Dialog, response status FAILURE"));
                status = ERROR;
            }
        }
        else if (action_type == REMOTE_ACTION_GET_OFFER_DETAILS)
        {
            status = OK;
            if (remote_action_response_event->status == REMOTE_ACTION_STATUS_SUCCESS)
            {
                response_object = NAT_GET_OBJECT(env, jni_response_event,
                        responseobject, "Lcom.nds.core.epg.videoguard/PurchaseOptionImpl;");
                EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus: response_object %X", response_object));
                if (0 != response_object)
                {
                    status = NATPURCHASE_DeSerializePurchaseOption(env,
                                            response_object, &purchase_option);
                    EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus: "
                        "NATPURCHASE_DeSerializePurchaseOption: status: %X"
                        "entitlement_type: %d entitlement_status: %d price: %s",
                        status, purchase_option.entitlement_type,
                        purchase_option.entitlement_status,
                        purchase_option.price_array));

                    remote_action_response_event->response_data.purchase_option.entitlement_type =
                                        purchase_option.entitlement_type;
                    remote_action_response_event->response_data.purchase_option.entitlement_status =
                                        purchase_option.entitlement_status;

                    APIStrnCpy(
                            remote_action_response_event->response_data.purchase_option.price_array,
                            purchase_option.price_array,
                            EPGE_MAX_PRICE_STRING_LENGTH);

#ifdef SAFEC_LIB_SUPPORT
                    memcpy_s((void *)remote_action_response_event->response_data.purchase_option.problem,
                        CA_MAX_NUM_PROBLEM_BYTES,
                        (const void *)purchase_option.extra_info.problem,
                        CA_MAX_NUM_PROBLEM_BYTES);
#else /* ! SAFEC_LIB_SUPPORT */
                    memcpy((void *)remote_action_response_event->response_data.purchase_option.problem,
                           (const void *)purchase_option.extra_info.problem,
                            CA_MAX_NUM_PROBLEM_BYTES);
#endif /* SAFEC_LIB_SUPPORT */
                }
                else
                {
                    EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : PurchaseOption not set"));
                    status = ERROR;
                }
            }
            else if ((remote_action_response_event->status == REMOTE_ACTION_STATUS_FAILURE) &&
                ((remote_action_response_event->reason != FAILURE_NONE)))
            {
                EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : failure "
                    "reason[%d]", remote_action_response_event->reason));
                status = OK;
            }
            else
            {
                EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : "
                    "response status [%d] reason [%d] not updated properly",
                    remote_action_response_event->status, remote_action_response_event->reason));
                status = ERROR;
            }
        }
        else if(action_type == REMOTE_ACTION_GET_DEVICE_INFORMATION)
        {
            status = OK;
            if (remote_action_response_event->status == REMOTE_ACTION_STATUS_SUCCESS)
            {
                response_object = NAT_GET_OBJECT(env, jni_response_event,
                        responseobject, "Lcom/nds/epg/system/remoteaction/RemoteActionDeviceInfoImpl;");
                if(response_object != 0)
                {
                    jni_device_info = (JNI_REMOTE_ACTION_DEVICE_INFO_REF)NAT_GET_OBJREF(env, response_object);
                    if (NULLVAL != jni_device_info)
                    {
                        remote_action_response_event->response_data.device_info.dev_info_type =
                                    NAT_GET_INT(env, jni_device_info, type);
                        EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : dev_info_type[%d]",
                            remote_action_response_event->response_data.device_info.dev_info_type));

                        if (remote_action_response_event->response_data.device_info.dev_info_type ==
                                REMOTE_ACTION_DEVICE_INFO_TYPE_CATALOG_ID)
                        {
                            req_id_data = NAT_GET_OBJREF(env,
                                NAT_GET_OBJECT(env, jni_device_info, value, NAT_SIG_JOBJ));
                            if (req_id_data != NULLVAL)
                            {
                                remote_action_response_event->response_data.device_info.dev_info_value =
                                    NAT_GET_INT(env, req_id_data, value);
                            }
                        }
                        EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : dev_info_value[%d]",
                            remote_action_response_event->response_data.device_info.dev_info_value));
                     }
                }
            }
            else if ((remote_action_response_event->status == REMOTE_ACTION_STATUS_FAILURE) &&
                ((remote_action_response_event->reason != FAILURE_NONE)))
            {
                EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : failure "
                    "reason[%d]", remote_action_response_event->reason));
                status = OK;
            }
            else
            {
                EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : Get Device Info, response status FAILURE"));
                status = ERROR;
            }
        }
        else
        {
            status |= NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                            NAT_GET_OBJECT(env, jni_response_event, locator, "Lcom/nds/core/epg/si/event/LocatorImpl;"),
                            &remote_action_response_event->locator);

            EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionStatus : xtv_prog_id[%d] status[%d]",
                remote_action_response_event->locator.loc.xtv_prog_id, status));
        }
        EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus: status %d", status));

        if(status == OK)
        {
            status = ENGAPIREMOTEACTIONSetRemoteActionStatus(remote_action_response_event);
            EPGE_DBG(("NATREMOTEACTION_natSetRemoteActionstatus: ENGAPIREMOTEACTIONSetRemoteActionStatus: status %d", status));
        }

        if(remote_action_response_event !=NULL)
        {
            APIFree(remote_action_response_event);
            remote_action_response_event = NULL;
        }
    }
}


static STATUS DeserialiseRemoteActionResponseObject(_in_ NatEnv* env, _in_ jobject responseObject, 
                                                                 _in_out_ REMOTE_ACTION_UIDIALOG_PARAMS* uiDialogParam)
{
	JNI_REMOTE_ACTION_UIDIALOG_DATA_REF jni_response_object = NULLVAL;

	jstring uidialogtitle;
	jintArray jActionTypeArray;
	jobjectArray jActionStringArray;
	jstring actionString;
	jint* jActionType;

	USHORT loop_index;
	USHORT num_of_actions;
	STATUS status = ERROR;


	if(uiDialogParam != NULL)
	{
		jni_response_object = (JNI_REMOTE_ACTION_UIDIALOG_DATA_REF)NAT_GET_OBJREF(env, responseObject);
		if(jni_response_object != NULLVAL)
		{
			uidialogtitle = NAT_GET_OBJECT(env, jni_response_object, ui_dialog_title, "Ljava/lang/String;");
			
			status = JavaStringToUTF8ByteArray(env, uidialogtitle, uiDialogParam->dialog_title,REMOTE_ACTION_UIDIALOG_STRING_MAX_LEN);

			uiDialogParam->dialog_type = NAT_GET_INT(env,jni_response_object,dialog_type);
			
			jActionTypeArray = NAT_GET_OBJECT(env, jni_response_object, action_type, NAT_SIG_JINT_ARR);

			jActionType = NAT_GET_INTARRAY_ELEMENTS(env,jActionTypeArray);
			
			jActionStringArray = NAT_GET_OBJECT(env, jni_response_object, action_string, NAT_SIG_JSTRING_ARR);
			
			num_of_actions = NAT_GET_ARRAY_LEN(env, jActionStringArray);
			uiDialogParam->actions_num = num_of_actions;
			
			for(loop_index = 0; loop_index < num_of_actions; loop_index++)
			{
				uiDialogParam->action[loop_index] = jActionType[loop_index];
				actionString = NAT_GET_OBJECTARRAY_ELEMENT(env, jActionStringArray, loop_index);
				status = JavaStringToUTF8ByteArray(env, actionString, uiDialogParam->action_string[loop_index],REMOTE_ACTION_UIDIALOG_STRING_MAX_LEN);
			}

		}
	}

	return status;
}


static STATUS DeSerialiseRemoteActionDataObj(_in_ NatEnv *env,
    _in_ jobject jRemoteActionDataEventObj, _in_ REMOTE_ACTION_PAYLOAD *request_event)
{
    STATUS status = OK;
    JNI_REMOTE_ACTION_DATA_REF jni_data_event = NULLVAL;
    JNI_REMOTE_ACTION_PDL_DATA_REF jni_pdl_data = NULLVAL;
	NAT_INT_OBJREF req_id_data = NULLVAL;

    if (request_event != NULL)
    {
        jni_data_event = (JNI_REMOTE_ACTION_DATA_REF)NAT_GET_OBJREF(env, jRemoteActionDataEventObj);

        if(jni_data_event != NULLVAL)
        {
            request_event->source = NAT_GET_INT(env, jni_data_event, source);
            request_event->action_type = NAT_GET_INT(env, jni_data_event, actionType);
            request_event->handle = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_data_event, handle));
            EPGE_DBG(("DeSerialiseRemoteActionDataObj : source[%d] action_type[%d] handle[%d]",
                request_event->source, request_event->action_type, request_event->handle));

            switch (request_event->action_type)
            {
                case REMOTE_ACTION_SET_AUDIO_STATUS :
                case REMOTE_ACTION_SET_SUBTITLE_STATUS :
                case REMOTE_ACTION_SET_STANDBY_STATUS :
                case REMOTE_ACTION_SET_HDMI_OUTPUT_STATUS :
                case REMOTE_ACTION_SET_URGENT_MESSAGES_ICON_ENABLE_STATUS :
                case REMOTE_ACTION_SET_AUTO_STANDBY_STATUS :
                case REMOTE_ACTION_SET_AUDIO_VOLUME:
                case REMOTE_ACTION_SET_AUDIO_DELAY :
                case REMOTE_ACTION_SET_SCART_TV_VIDEO_OUTPUT_FORMAT :
                case REMOTE_ACTION_SET_RECORD_START_GUARD_TIME :
                case REMOTE_ACTION_SET_RECORD_END_GUARD_TIME :
                case REMOTE_ACTION_SET_DISK_MANAGEMENT_MODE :
                case REMOTE_ACTION_SET_REVIEW_BUFFER_DEPTH :
                case REMOTE_ACTION_SET_SD_VIDEO_ASPECT_RATIO :
                case REMOTE_ACTION_SET_HD_VIDEO_ASPECT_RATIO :
                case REMOTE_ACTION_SET_SD_VIDEO_CONVERSION_SETTING :
                case REMOTE_ACTION_SET_HD_VIDEO_CONVERSION_SETTING :
                case REMOTE_ACTION_SET_HDMI_VIDEO_OUTPUT_RESOLUTION :
                case REMOTE_ACTION_SET_SCART_VCR_VIDEO_OUTPUT_FORMAT :
                case REMOTE_ACTION_SET_REMINDER_NOTIFICATION_TIME :
                case REMOTE_ACTION_SET_REMINDER_AUTO_TUNE_STATUS :
                case REMOTE_ACTION_SET_CHANNEL_BANNER_TIMEOUT :
                case REMOTE_ACTION_SET_PARENTAL_LEVEL :
                case REMOTE_ACTION_SET_HDMI_DIGITAL_AUDIO_FORMAT :
                case REMOTE_ACTION_SET_PRIMARY_AUDIO_LANGUAGE :
                case REMOTE_ACTION_SET_SECONDARY_AUDIO_LANGUAGE :
                case REMOTE_ACTION_SET_PRIMARY_SUBTITLE_LANGUAGE :
                case REMOTE_ACTION_SET_SECONDARY_SUBTITLE_LANGUAGE :
                case REMOTE_ACTION_SET_EPG_LANGUAGE :
                case REMOTE_ACTION_SET_SPDIF_AUDIO_FORMAT:
                case REMOTE_ACTION_SET_HDMI_AUDIO_DELAY:
                case REMOTE_ACTION_SET_RCU_PROTOCOL:
                case REMOTE_ACTION_SET_PDL_PLAYSTART_MODE:
                case REMOTE_ACTION_SET_SPDIF_AUDIO_OUTPUT:
                case REMOTE_ACTION_REBOOT :
                case REMOTE_ACTION_FACTORY_RESET :
                case REMOTE_ACTION_FORMAT_HARDDISK :
                case REMOTE_ACTION_STREAMPLAYER_SET_POSITION:
                case REMOTE_ACTION_STREAMPLAYER_SET_SPEED:
                case REMOTE_ACTION_STREAMPLAYER_PLAY_STOP:
                case REMOTE_ACTION_STREAMPLAYER_PLAY_START:
                case REMOTE_ACTION_LAUNCH_NETFLIX_APPLICATION:
                case REMOTE_ACTION_EXIT_NETFLIX_APPLICATION:
                    break;

				case REMOTE_ACTION_GET_UI_DIALOG:

						req_id_data = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECT(env, jni_data_event, data, NAT_SIG_JOBJ));

						if (req_id_data != NULLVAL)
						{
							request_event->data.value = NAT_GET_INT(env,req_id_data,value);
						}						
					break;

                case REMOTE_ACTION_PDL_EVENT_BOOKING_EX:
                case REMOTE_ACTION_GET_OFFER_DETAILS:
                    jni_pdl_data = (JNI_REMOTE_ACTION_PDL_DATA_REF)NAT_GET_OBJREF(env,
                        NAT_GET_OBJECT(env, jni_data_event, data, NAT_SIG_JOBJ));
                    if (jni_pdl_data != NULLVAL)
                    {
                        request_event->data.remote_pdl_params.pdl_data.purchase_required =
                            NAT_GET_INT(env, jni_pdl_data, purchaseRequired);
                        EPGE_DBG(("DeSerialiseRemoteActionDataObj : purchaseRequired[%d]",
                            request_event->data.remote_pdl_params.pdl_data.purchase_required));

                        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                            NAT_GET_OBJECT(env, jni_pdl_data, locator, "Lcom/nds/core/epg/si/event/LocatorImpl;"),
                            &(request_event->data.remote_pdl_params.locator));
                    }
                    break;

                case REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING:
                case REMOTE_ACTION_PDL_EVENT_REMOVE_BOOKING:
                    jni_pdl_data = (JNI_REMOTE_ACTION_PDL_DATA_REF)NAT_GET_OBJREF(env,
                        NAT_GET_OBJECT(env, jni_data_event, data, NAT_SIG_JOBJ));
                    if (jni_pdl_data != NULLVAL)
                    {
                        if (request_event->action_type == REMOTE_ACTION_PDL_EVENT_CONFIRM_BOOKING)
                        {
                            JavaByteArrayToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_pdl_data, fecm, "[B"),
                                request_event->data.remote_pdl_params.pdl_data.fecm, CASM_MAX_PURCHASE_BUNDLE_SIZE);
                        }
                        status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                            NAT_GET_OBJECT(env, jni_pdl_data, locator, "Lcom/nds/core/epg/si/event/XTVEventLocatorImpl;"),
                            &(request_event->data.remote_pdl_params.locator));
                    }
                    break;

                default :
                    status = ERROR;
                    break;
            }
        }
    }
    return status;
}

NATEXPORT void NATCALL NATREMOTEACTION_natSetApplicationStatus(NatEnv *env,
                       jclass thisClass, jobject jappReasonInfo, jint reason)
{
    STATUS status = ERROR;
    JNI_APPLICATION_RESPONSE_INFO jni_app_response_info = NULLVAL;

    EPGE_DBG(("NATREMOTEACTION_natSetApplicationStatus env[%d],reason[%d]",env,reason));
    jni_app_response_info = (JNI_APPLICATION_RESPONSE_INFO)NAT_GET_OBJREF(env, jappReasonInfo);
    /* This object is used for application context info if it is required,
       otherwise it acts as dummy object*/

    if (NULL != env)
    {
        status = ENGAPIREMOTEACTIONSetApplicationStatus((ULONG)reason);
    }
    EPGE_DBG(("NATREMOTEACTION_natSetApplicationStatus status[%d]",status));
}

void com_nds_core_epg_system_remoteaction_shutdown(void)
{
    f_RemoteActionCallbackObj = 0;
    f_RemoteActionCallbackMethod = NULLVAL;
    f_environment = NULL;
    ENGAPIRemoteActionRegisterRemoteActionHandler(NULL);
}

static void NotifyJava_RemoteAction(REMOTE_ACTION_SOURCE source, REMOTE_ACTION_TYPE action)
{
    EPGE_DBG(("NotifyJava_RemoteAction"));

    CALL_VOID_METHOD_NPARAMS(f_environment, f_RemoteActionCallbackMethod,
                         f_RemoteActionCallbackObj,
                        0, /* refs mask */
                        2, /* Number of parameters passed */
                        (jint)source,
                        (jint)action);
}

static void GetNavObjectType(char * upnp_class, NAV_OBJECT_TYPE *obj_type)
{
    /* standard container types */

    if(strcmp(upnp_class, "object.container") == 0)
    {
        *obj_type = CDS_CONTAINER;
    }
    else if(strcmp(upnp_class, "object.container.person") == 0)
    {
        *obj_type = CDS_PERSON;
    }
    else if(strcmp(upnp_class, "object.container.album") == 0)
    {
        *obj_type = CDS_ALBUM;
    }
    else if(strcmp(upnp_class, "object.container.playlistContainer") == 0)
    {
        *obj_type = CDS_PLAYLIST_CONTAINER;
    }
    else if(strcmp(upnp_class, "object.container.genre") == 0)
    {
        *obj_type = CDS_GENRE;
    }
    else if(strcmp(upnp_class, "object.container.storageSystem") == 0)
    {
        *obj_type = CDS_STORAGE_SYSTEM;
    }
    else if(strcmp(upnp_class, "object.container.storageVolume") == 0)
    {
        *obj_type = CDS_STORAGE_VOLUME;
    }
    else if(strcmp(upnp_class, "object.container.storageFolder") == 0)
    {
        *obj_type = CDS_STORAGE_FOLDER;
    }
    else if(strcmp(upnp_class, "object.container.person.musicArtist") == 0)
    {
        *obj_type = CDS_MUSIC_ARTIST;
    }
    else if(strcmp(upnp_class, "object.container.album.photoAlbum") == 0)
    {
        *obj_type = CDS_PHOTO_ALBUM;
    }
    else if(strcmp(upnp_class, "object.container.album.musicAlbum") == 0)
    {
        *obj_type = CDS_MUSIC_ALBUM;
    }
    else if(strcmp(upnp_class, "object.container.genre.musicGenre") == 0)
    {
        *obj_type = CDS_MUSIC_GENRE;
    }
    else if(strcmp(upnp_class, "object.container.genre.movieGenre") == 0)
    {
        *obj_type = CDS_MOVIE_GENRE;
    }
    /* private container types */
    else if(strcmp(upnp_class, "object.container.audioRoot") == 0)
    {
        *obj_type = PRIVATE_AUDIO_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.videoRoot") == 0)
    {
        *obj_type = PRIVATE_VIDEO_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.imageRoot") == 0)
    {
        *obj_type = PRIVATE_IMAGE_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.internetRoot") == 0)
    {
        *obj_type = PRIVATE_INTERNET_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.folderRoot") == 0)
    {
        *obj_type = PRIVATE_FOLDER_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.genreRoot") == 0)
    {
        *obj_type = PRIVATE_GENRE_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.publisherRoot") == 0)
    {
        *obj_type = PRIVATE_PUBLISHER_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.albumRoot") == 0)
    {
        *obj_type = PRIVATE_ALBUM_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.playlistRoot") == 0)
    {
        *obj_type = PRIVATE_PLAYLIST_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.artistRoot") == 0)
    {
        *obj_type = PRIVATE_ARTIST_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.dateRoot") == 0)
    {
        *obj_type = PRIVATE_DATE_ROOT;
    }
    else if(strcmp(upnp_class, "object.container.allRoot") == 0)
    {
        *obj_type = PRIVATE_ALL_ROOT;
    }
    /* ITEM TYPES */
    else if(strcmp(upnp_class, "object.item") == 0)
    {
        *obj_type = CDS_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.audioItem") == 0)
    {
        *obj_type = CDS_AUDIO_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.imageItem") == 0)
    {
        *obj_type = CDS_IMAGE_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.playlistItem") == 0)
    {
        *obj_type = CDS_PLAYLIST_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.textItem") == 0)
    {
        *obj_type = CDS_TEXT_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.videoItem") == 0)
    {
        *obj_type = CDS_VIDEO_ITEM;
    }
    else if(strcmp(upnp_class, "object.item.audioItem.audioBook") == 0)
    {
        *obj_type = CDS_AUDIO_BOOK;
    }
    else if(strcmp(upnp_class, "object.item.audioItem.audioBroadcast") == 0)
    {
        *obj_type = CDS_AUDIO_BROADCAST;
    }
    else if(strcmp(upnp_class, "object.item.audioItem.musicTrack") == 0)
    {
        *obj_type = CDS_MUSIC_TRACK;
    }
    else if(strcmp(upnp_class, "object.item.imageItem.photo") == 0)
    {
        *obj_type = CDS_PHOTO;
    }
    else if(strcmp(upnp_class, "object.item.videoItem.musicVideoClip") == 0)
    {
        *obj_type = CDS_MUSIC_VIDEOCLIP;
    }
    else if(strcmp(upnp_class, "object.item.videoItem.movie") == 0)
    {
        *obj_type = CDS_MOVIE;
    }
    else if(strcmp(upnp_class, "object.item.videoItem.videoBroadcast") == 0)
    {
        *obj_type = CDS_VIDEO_BROADCAST;
    }
    else
    {
        *obj_type = CDS_DUMMY;
    }
}

static int ConstructNavObject(REMOTEACTION_EXTERNAL_PLAY_PARAMS *external_play_params, NAV_OBJECT *nav_object)
{

  memset(nav_object, 0, sizeof(NAV_OBJECT));

  GetNavObjectType((char *)external_play_params->item_class,&nav_object->type);

  switch(nav_object->type)
  {
        case CDS_AUDIO_ITEM:
        case CDS_MUSIC_TRACK:
        case CDS_AUDIO_BROADCAST:
        {
            strcpy((char *)nav_object->generic_object.audio_item.item.object.title,(char *)external_play_params->content_title);
            strcpy((char *)nav_object->generic_object.audio_item.item.res,(char *)external_play_params->content_url);
        }
            break;

        case CDS_VIDEO_ITEM:
        case CDS_MOVIE:
        case CDS_MUSIC_VIDEOCLIP:
        case CDS_VIDEO_BROADCAST:
        {
            strcpy((char *)nav_object->generic_object.video_item.item.object.title,(char *)external_play_params->content_title);
            strcpy((char *)nav_object->generic_object.video_item.item.res,(char *)external_play_params->content_url);
        }
            break;

        default:
            break;
  }

   return OK;
}

#endif /* FEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT */

