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
*  Task/Module Name    :  Native part of Jni constants Module                 *
*  File Name           :  natStream.c                                         *
*  Author              :  Raghu G                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.15  $$Author:   satisha  $$Date:   Jun 25 2007 20:10:28  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specefic headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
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
#include "stream.h"
#include "streamstate.h"

#include "purchase.h"
#include "xtvsim.h"
#include "transportstream.h"
#include "storage.h"
#include "xtveim.h"
#include "context.h"
#include "onsim.h"
#include "favourites.h"
#include "autofav.h"
#include "blocked.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"

/* interactive_headers specific headers */
#include "applog.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "com_nds.h"
#include "jni.h"
#include "natutil.h"
#include "natdvbstringutil.h"
#include "natlocator.h"
#include "natstream.h"
#include "switchback.h"
#include "tpsvcaquisition.h"
#include "nds_comm.h"

#include "nattransportstream.h"
#include "uplayer.h"

#define EPGE_DBG(params)
 
/* Static Global Variables */

/* Stream State change event callback members */
static  jobject     streamStateCallbackObj   = 0;
static  NAT_METHOD ptrStreamStateCallbackMeth = NULLVAL;

/* Stream Speed change event callback members */
static  jobject     streamSpeedCallbackObj  = 0;
static  NAT_METHOD ptrStreamSpeedCallbackMeth = NULLVAL;

/* Stream Position change event callback members */
static  jobject     streamPosCallbackObj  = 0;
static  NAT_METHOD ptrStreamPosCallbackMeth = NULLVAL;

/* Stream tune Request Handler Callback members */
static  jobject     streamTuneRequestHandlerCallbackObj = 0;
static  NAT_METHOD  ptrStreamTuneRequestHandlerEventCallbackMeth = NULLVAL;

/* Stream ReviewBuffer change event callback members */
static  jobject      streamRBCallbackObj = 0;
static  NAT_METHOD ptrStreamRBCallbackMeth = NULLVAL;

#ifdef FEATURE_IP_PDL
/* Latish G - PDL changes */
/* Stream Position change event callback members */
static  jobject     streamMonitorCallbackObj  = 0;
static  NAT_METHOD ptrStreamMonitorCallbackMeth = NULLVAL;
/* Latish G - PDL changes - END */
#endif /*FEATURE_IP_PDL*/

/* Stream Tune state change event callback members */
static  jobject     streamTuneStateCallbackObj  = 0;
static  NAT_METHOD ptrStreamTuneStateCallbackMeth = NULLVAL;

/* Stream update event callback members */
static  jobject streamUpdateCallbackObj = 0;
static  NAT_METHOD ptrStreamUpdateCallbackMeth = NULLVAL;

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
/* Swicth back event callback members */
static  jobject switchBackCallbackObj = 0;
static  NAT_METHOD ptrSwitchBackCallBackMeth = NULLVAL;
#endif

/* Stream offset reached event callback members */
static  jobject    streamOffsetReachedCallbackObj = 0;
static  NAT_METHOD ptrStreamOffsetReachedCallbackMeth = NULLVAL;

static NatEnv * gEnv = NULLVAL;

/*************************** Internal Function declarations ****************************/

/* Serialise the stream object */
static XSTATUS
SerialiseStream(_in_ NatEnv *env, _out_ JNI_STREAM_OBJREF jStream);

/* Notification to the application for change in the stream speed */
void
NotifyJava_StreamSpeedChangeEvent(_in_ STREAM_TYPE streamType , _in_ XLONG newSpeed);

/* Notification to the application for change in the stream speed */
void
NotifyJava_StreamStateChangeEvent(_in_ STREAM_TYPE streamType, _in_ STREAM_STATE newState, _in_ ULONG reason_code);

/* Notification to the application for change in the stream speed */
void
NotifyJava_StreamPosChangeEvent(_in_ PLAYBACK_POSITION newPosOffset, _in_ XLONG newPosition);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
/* Notification to the application for change in the RB state */
void
NotifyJava_StreamRBEvent(_in_ REVIEWBUFFER_STATE newState);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

/* Notify the Application of the Tune state change */
void
    NotifyJava_StreamTuneStateEvent(_in_ TUNE_STATE tune_state);

/* Called When tune request is initated from lower layers  */
static void NotifyJava_tuneRequestHandlerEvent(_in_ TUNE_REQUEST_NOTIFICATION_REASON reason);

/* Notify the Application of the stream update like network timeout. */
void
    NotifyJava_StreamUpdateEvent(_in_ STREAM_TYPE streamType, _in_ ULONG reason_code);

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
/* Notify the Application about the switch Back */
void NotifyJava_SwitchBack(void);
#endif

static void NotifyJava_StreamOffsetReachedEvent(_in_ STREAM_TYPE stream_type, _in_ USHORT offset_type, _in_ ULONG offset_value);

/* Converts a VIDEO_CONFIG structure to a JNI_VIDEO_CONFIG structure */
static STATUS
    SerialiseVideoConfigurationData(_in_ NatEnv *env, _in_ VIDEO_CONFIG* video_config,
                          _out_ JNI_VIDEO_CONFIG_OBJREF jni_video_config_data);
#ifdef FEATURE_IP_PDL
/* Latish G - PDL changes */

void
    NotifyJava_StreamMonitorEvent(_in_ ULONG monitor_id, _in_ ULONG program_id, _in_ ULONG ppc_state);


static STATUS
    DeSerializePPBConfig(NatEnv * env, jobject jPPBConfig, PPB_CONFIG* ppb_config);
/* KirtiK: PDL changes */
static jint
    GetReValueFromStatus(STATUS status);
/* KirtiK: PDL changes - END */
/* Latish G - PDL changes - END */

#endif /*FEATURE_IP_PDL*/

static XSTATUS
    SerialiseChannelInfo(NatEnv *env, DECODING_COMP_INFO *pdec_info, jobject jObjChannelInfo);

static XSTATUS
    SerialiseMusicEventInfo(NatEnv *env, MUSIC_EVENT_INFO *music_event_info, jobject jMusicEventInfo);

static STATUS
DeSerialiseLanguageOverrideFilter(_in_ NatEnv *env, _in_ jobject jLanguageOverrideFilter,
                                        _out_ STREAM_COMPONENT_OVERRIDE_INFO* override_info,
                                        _out_ ISO639* iso_language,_in_ USHORT component_type, _in_ jboolean clear);

static STATUS
    DeSerializePlaybackConfig(NatEnv * env, jobject jplaybackConfig,
              jobject jLocator, PLAY_CONFIG_PARAM * playbackConfigParam);

static STATUS DeSerialiseSubtitleTrackFilter(_in_ NatEnv *env,
        _in_ jobject jTrackFilterObject, _out_ SUBTITLE_TRACK_FILTER *track_filter);

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
static void ConvertTrackType(_in_ SUBTITLE_STANDARD standard, _out_ USHORT *trackType);

static void ConvertSubtitleType(_in_ SUB_TYPE type, _out_ USHORT *subtitleType);
#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

static STATUS DeSerialiseTuneParams(_in_ NatEnv *env,_in_ jobject jTuneParams,
    _out_ EPG_TUNE_PARAMS *tune_params);

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
static jint SerializeStreamContentInfo(_in_ NatEnv * env,
                                       _in_ _out_ jobject jStreamContentInfo,
                                       _in_ AUX_DATA_INFO *aux_data_info,
                                       _in_ USHORT max_content);
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

#ifdef FEATURE_MEDIA_GATEWAY
static XSTATUS SerialiseStreamFollowMeInfo(_in_ NatEnv *env, _in_ XPVR_FOLLOW_ME_INFO* follow_me_info,
                          _out_ JNI_STREAM_FOLLOW_ME_INFO_OBJREF jni_stream_follow_me_info);
#endif /*FEATURE_MEDIA_GATEWAY*/

static STATUS DeSerialiseAddOnRequest(_in_ NatEnv *env,_in_ jobject jObjAddOnRequest,
    _out_ ADD_ON_REQUEST *add_on_request);

/*************************** Internal Function defintions ****************************/

/* Serialise the stream object */
static XSTATUS
    SerialiseStream(_in_ NatEnv *env, _out_ JNI_STREAM_OBJREF jniStream)
    {
        XSTATUS                 xStatus         =   XSTATUS_ERROR;
        STREAM_TYPE             streamType                       ;
        XCONNECTION             currXconn       =   XCONNECTION_INVALID;

        if(jniStream)
        {
            /* Get the Xconnection of the currently active stream */
            xStatus = ENGAPIStreamStateGetCurrentDecoderInfo(&currXconn,&streamType);

            if(xStatus == XSTATUS_OK)
            {
                /* Populate the opbject */

                NAT_SET_INT(env, jniStream, xConnection, currXconn);
                NAT_SET_INT(env, jniStream, type, streamType);
             }
        }
        return xStatus;
    }

/****************** Appliaction Notification Functions ***********************/

/* For EPG Platform shutdown de-register all callback registrations */
void
    com_nds_core_epg_stream_shutdown()
    {
        /* Stream State change event callback members */
        streamStateCallbackObj   = 0;
        ptrStreamStateCallbackMeth  = NULLVAL;
        ENGAPIStreamStateRegisterStreamStateHandler(NULL);

        /* Stream Speed change event callback members */
        streamSpeedCallbackObj  = 0;
        ptrStreamSpeedCallbackMeth = NULLVAL;
        ENGAPIStreamStateRegisterStreamSpeedHandler(NULL);

        /* Stream tune Request Handler Callback members */
        streamTuneRequestHandlerCallbackObj = 0;
        ptrStreamTuneRequestHandlerEventCallbackMeth  = NULLVAL  ;
        ENGAPIStreamStateRegisterTuneRequestCallbackHandler(NULL);

        /* Stream Position change event callback members */
        streamPosCallbackObj  = 0;
        ptrStreamPosCallbackMeth = NULLVAL;
        ENGAPIStreamStateRegisterStreamPosHandler(NULL);

        /* Stream ReviewBuffer change event callback members */
        streamRBCallbackObj     = 0;
        ptrStreamRBCallbackMeth = NULLVAL;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        ENGAPIXTVReviewBufferRegisterRBStateHandler(NULL);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        /* Stream update event callback members */
        streamUpdateCallbackObj = 0;
        ptrStreamUpdateCallbackMeth = NULLVAL;
        ENGAPIStreamStateRegisterStreamUpdateHandler(NULL);

#ifdef FEATURE_IP_PDL
        /* Latish G - PDL changes */
        streamMonitorCallbackObj = 0;
        ptrStreamMonitorCallbackMeth = NULLVAL;
        ENGAPIStreamRegisterStreamMonitorHandler(NULL);
        /* Latish G - PDL changes - END */
#endif /* FEATURE_IP_PDL */

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
        switchBackCallbackObj = 0;
        ptrSwitchBackCallBackMeth = NULLVAL;
        ENGAPISwitchBackRegisterSwitchBackHandler(NULL);
#endif

        streamOffsetReachedCallbackObj = 0;
        ptrStreamOffsetReachedCallbackMeth = NULLVAL;
        ENGAPIStreamOffsetReachedHandler(NULL);

        gEnv = NULL;
        ENGAPIStreamShutdown();
    }


/* Notify the Application of the change in the stream speed */
void
    NotifyJava_StreamSpeedChangeEvent(_in_ STREAM_TYPE streamType, _in_ XLONG newSpeed)
    {
        if ( ptrStreamSpeedCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamSpeedCallbackMeth, streamSpeedCallbackObj, 0, 2,(jint)streamType,  (jint)newSpeed);
        }
    }

/* Notify the Application of the change in the stream state */
void
    NotifyJava_StreamStateChangeEvent(_in_ STREAM_TYPE streamType, _in_ STREAM_STATE newState, _in_ ULONG reason_code)
    {
        if ( ptrStreamStateCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamStateCallbackMeth, streamStateCallbackObj, 0, 3, (jint)streamType,  (jint)newState, (jint)reason_code);
        }
    }

/* Notify the Application of the change in the stream postion */
void
    NotifyJava_StreamPosChangeEvent(_in_ PLAYBACK_POSITION newPosOffset, _in_ XLONG newPosition)
    {
        if ( ptrStreamPosCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamPosCallbackMeth, streamPosCallbackObj, 0, 2,(jint)newPosOffset,  (jint)newPosition);
        }
    }

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
/* Notify the Application of the change in the RB state change*/
void
    NotifyJava_StreamRBEvent(_in_ REVIEWBUFFER_STATE newState)
    {
        if ( ptrStreamRBCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamRBCallbackMeth, streamRBCallbackObj, 0, 1,(jint)newState);
        }
    }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

/* Notify the Application of the Tune state changed */
void
    NotifyJava_StreamTuneStateEvent(_in_ TUNE_STATE tune_state)
    {
        if ( ptrStreamTuneStateCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamTuneStateCallbackMeth, streamTuneStateCallbackObj, 0, 1,(jint)tune_state);
        }
    }

/* Called When tune request initated from lower layers needs to be notified to Java    */
static void NotifyJava_tuneRequestHandlerEvent(_in_ TUNE_REQUEST_NOTIFICATION_REASON reason)
{
    if ( ptrStreamTuneRequestHandlerEventCallbackMeth != NULLVAL)
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamTuneRequestHandlerEventCallbackMeth,
                       streamTuneRequestHandlerCallbackObj,
                       0,   /* refs mask */
                       1,   /* num params */
                       (jint)reason);
    }
}

/* Notify the Application of the update in the stream state like network timeout. */
void
    NotifyJava_StreamUpdateEvent(_in_ STREAM_TYPE streamType,
                                                _in_ ULONG reason_code)
    {
        if (ptrStreamUpdateCallbackMeth != NULL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamUpdateCallbackMeth, streamUpdateCallbackObj, 0, 2, (jint)streamType, (jint)reason_code);
        }
    }

#ifdef FEATURE_IP_PDL
/* KirtiK - PDL changes */
void
    NotifyJava_StreamMonitorEvent(_in_ ULONG monitor_id, _in_ ULONG program_id, _in_ ULONG ppc_state)
    {
        if ( ptrStreamMonitorCallbackMeth != NULLVAL )
        {
            CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamMonitorCallbackMeth, streamMonitorCallbackObj, 0, 3,(jint)monitor_id,
            (jint)program_id,(jint)ppc_state);

/* KirtiK - PDL changes END */
        }
    }
#endif /* FEATURE_IP_PDL */

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
/* Notify the Application of the about the switch Back */
void NotifyJava_SwitchBack(void)
{
    if (ptrSwitchBackCallBackMeth != NULL )
    {
        CALL_VOID_METHOD_0PARAM(gEnv, ptrSwitchBackCallBackMeth, switchBackCallbackObj);
    }
}
#endif

void
    NotifyJava_StreamOffsetReachedEvent(_in_ STREAM_TYPE stream_type, _in_ USHORT offset_type, _in_ ULONG offset_value)
{
    if ( ptrStreamOffsetReachedCallbackMeth != NULLVAL )
    {
        CALL_VOID_METHOD_NPARAMS(gEnv, ptrStreamOffsetReachedCallbackMeth, streamOffsetReachedCallbackObj, 0, 3,(jint)stream_type,
        (jint)offset_type,(jint)offset_value);
    }
}

/************** Registration of Application for Callbacks **********************/

/* Notification for the change in stream position */
NATEXPORT jint NATCALL NATSTREAM_natSetStreamPositionCallback(NatEnv *env, jclass thisClass , jobject jStreamPositionHandlerObj)
    {
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (jStreamPositionHandlerObj == 0))
        {
            ENGAPIStreamStateRegisterStreamPosHandler(NULL);

            if (streamPosCallbackObj)
            {
			NAT_CLEAR_PERSIST_OBJECT(env, streamPosCallbackObj);
                streamPosCallbackObj  = 0;
            }
		ptrStreamPosCallbackMeth = NULLVAL;

        }
        else
        {
			clsp = NAT_GET_OBJCLASSREF(env, jStreamPositionHandlerObj);
			if(clsp != NULLVAL)
			{
	            streamPosCallbackObj        = jStreamPositionHandlerObj;
#ifndef FEATURE_STANDARD_JNI
				meth_index = clsp->first_method_index;
#endif
				ptrStreamPosCallbackMeth    =NAT_GET_METHOD(env, clsp, meth_index, "streamPositionEvent", "(II)V");
				if(streamPosCallbackObj != (jobject)0)
				{
					streamPosCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamPosCallbackObj);
				}
				gEnv = env;
	            ENGAPIStreamStateRegisterStreamPosHandler(NotifyJava_StreamPosChangeEvent);
			}
			else
			{
				EPGE_DBG(("NATSTREAM_natSetStreamPositionCallback: Failed to set the call back"));			}
        }
        return JNI_OK;
    }


/* Notification for the change in stream speed */
NATEXPORT jint NATCALL NATSTREAM_natSetStreamSpeedCallback(NatEnv *env, jclass thisClass , jobject jStreamSpeedHandlerObj)
    {

    	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (jStreamSpeedHandlerObj == 0))
        {
            ENGAPIStreamStateRegisterStreamSpeedHandler(NULL);

            if (streamSpeedCallbackObj)
            {
		  NAT_CLEAR_PERSIST_OBJECT(env, streamSpeedCallbackObj);
                streamSpeedCallbackObj  = 0;
            }
            ptrStreamSpeedCallbackMeth = NULLVAL;

        }
        else
        {
			clsp = NAT_GET_OBJCLASSREF(env, jStreamSpeedHandlerObj);
			if(clsp != NULLVAL)
			{
	            streamSpeedCallbackObj = jStreamSpeedHandlerObj;
				#ifndef FEATURE_STANDARD_JNI
					meth_index = clsp->first_method_index;
				#endif
				ptrStreamSpeedCallbackMeth  = NAT_GET_METHOD(env, clsp, meth_index, "streamSpeedEvent", "(II)V");
				if(streamSpeedCallbackObj != (jobject)0)
				{
					streamSpeedCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamSpeedCallbackObj);
				}
				gEnv = env;
	            ENGAPIStreamStateRegisterStreamSpeedHandler(NotifyJava_StreamSpeedChangeEvent);
			}
			else
			{
				EPGE_DBG(("NATSTREAM_natSetStreamSpeedCallback: Failed to set Call back"));
			}
        }
        return JNI_OK;
    }

/*  Function for registering the Tune Request Callback  */
NATEXPORT jint NATCALL NATSTREAM_natSetTuneRequestHandlerCallback(NatEnv *env,
                                            jclass thisClass ,jobject jtuneRequestHandlerObject)
{
    jint jstatus = JNI_ERROR;
    NAT_CLASSREF clsp       = NULLVAL;
    i16 firstMethodIndx = 0;
    if ((env == NULL) || (jtuneRequestHandlerObject == 0))
    {
        ENGAPIStreamStateRegisterTuneRequestCallbackHandler(NULL);
        if(streamTuneRequestHandlerCallbackObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, streamTuneRequestHandlerCallbackObj);
            streamTuneRequestHandlerCallbackObj  = 0;
        }
        ptrStreamTuneRequestHandlerEventCallbackMeth = NULLVAL;
        jstatus = JNI_OK;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jtuneRequestHandlerObject);
        if(clsp != NULLVAL)
        {
            streamTuneRequestHandlerCallbackObj = jtuneRequestHandlerObject;
#ifndef FEATURE_STANDARD_JNI
            firstMethodIndx = clsp->first_method_index;
#endif
            if(streamTuneRequestHandlerCallbackObj != (jobject)0)
            {
                ptrStreamTuneRequestHandlerEventCallbackMeth = NAT_GET_METHOD(env, clsp, 
                                        firstMethodIndx, "tuneRequestHandlerEvent", "(I)V");
                streamTuneRequestHandlerCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamTuneRequestHandlerCallbackObj);
                gEnv =env;
                ENGAPIStreamStateRegisterTuneRequestCallbackHandler(NotifyJava_tuneRequestHandlerEvent);
                jstatus = JNI_OK;
            }
        }
        else
        {
            EPGE_DBG(("NATTRANSPORTSTREAM_natSetSignalInformationCallback: Failed to set Call back"));
            jstatus = JNI_ERROR;
        }
    }
    return jstatus;
}

/* Notification for the change in stream state */
NATEXPORT jint NATCALL NATSTREAM_natSetStreamStateCallback(NatEnv *env, jclass thisClass , jobject jStreamStateHandlerObj)
    {
    	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (jStreamStateHandlerObj == 0))
        {
            ENGAPIStreamStateRegisterStreamStateHandler(NULL);

            if (streamStateCallbackObj)
            {
			NAT_CLEAR_PERSIST_OBJECT(env, streamStateCallbackObj);
                streamStateCallbackObj  = 0;
            }
            ptrStreamStateCallbackMeth = NULLVAL;
        }
        else
        {
			clsp = NAT_GET_OBJCLASSREF(env, jStreamStateHandlerObj);
			if(clsp != NULLVAL)
			{
	            streamStateCallbackObj      = jStreamStateHandlerObj;
				#ifndef FEATURE_STANDARD_JNI
					meth_index = clsp->first_method_index;
				#endif
				ptrStreamStateCallbackMeth  =  NAT_GET_METHOD(env, clsp, meth_index, "streamStateEvent", "(III)V");
				if(streamStateCallbackObj != (jobject)0)
				{
					streamStateCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamStateCallbackObj);
				}
				gEnv = env;
	            ENGAPIStreamStateRegisterStreamStateHandler(NotifyJava_StreamStateChangeEvent);
			}
			else
			{
				EPGE_DBG(("NATSTREAM_natSetStreamStateCallback: Failed to set the call back"));
			}
        }
        return JNI_OK;
    }

/* Notification for the change in RB state */
NATEXPORT jint NATCALL NATSTREAM_natSetRBCallback(NatEnv *env, jclass thisClass , jobject jStreamRBHandlerObj)
{
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
 	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (jStreamRBHandlerObj == 0))
        {
            ENGAPIXTVReviewBufferRegisterRBStateHandler(NULL);

            if (streamRBCallbackObj)
            {
			NAT_CLEAR_PERSIST_OBJECT(env, streamRBCallbackObj);
                streamRBCallbackObj  = 0;
            }
            ptrStreamRBCallbackMeth = NULLVAL;
        }
        else
        {
		clsp = NAT_GET_OBJCLASSREF(env, jStreamRBHandlerObj);
			if(clsp != NULLVAL)
			{
	            streamRBCallbackObj         = jStreamRBHandlerObj;
#ifndef FEATURE_STANDARD_JNI
				meth_index = clsp->first_method_index;
#endif
				ptrStreamRBCallbackMeth     = NAT_GET_METHOD(env, clsp, meth_index, "streamRBEvent", "(I)V");
				if(streamRBCallbackObj != (jobject)0)
				{
					streamRBCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamRBCallbackObj);
				}
				gEnv = env;
	            ENGAPIXTVReviewBufferRegisterRBStateHandler(NotifyJava_StreamRBEvent);
			}
			else
			{
				EPGE_DBG(("NATSTREAM_natSetRBCallback: Failed to set the call back"));
			}
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        return JNI_OK;
}

/* Notification for the tune state changed */
NATEXPORT jint NATCALL
    NATSTREAM_natSetStreamTuneStateCallback(NatEnv *env, jclass thisClass , jobject jStreamTuneStatedHandlerObj)
    {
        int meth_index = 0;
        NAT_CLASSREF clsp = NULLVAL;
        if ((env == NULL) || (jStreamTuneStatedHandlerObj == 0))
        {
            ENGAPIStreamStateRegisterStreamTuneStateHandler(NULL);

            if (streamTuneStateCallbackObj)
            {
            NAT_CLEAR_PERSIST_OBJECT(env, streamTuneStateCallbackObj);
                streamTuneStateCallbackObj  = 0;
            }
        ptrStreamTuneStateCallbackMeth = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jStreamTuneStatedHandlerObj);
            if(clsp != NULLVAL)
            {
                streamTuneStateCallbackObj = jStreamTuneStatedHandlerObj;
#ifndef FEATURE_STANDARD_JNI
                meth_index = clsp->first_method_index;
#endif
                ptrStreamTuneStateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "StreamTuneStateNotify", "(I)V");
                if(streamTuneStateCallbackObj != (jobject)0)
                {
                    streamTuneStateCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamTuneStateCallbackObj);
                }
                gEnv = env;
                ENGAPIStreamStateRegisterStreamTuneStateHandler(NotifyJava_StreamTuneStateEvent);
            }
            else
            {
                EPGE_DBG(("NATSTREAM_natSetStreamTuneStateCallback: Failed to Set the call back"));
            }
        }
        return JNI_OK;
    }

/* Notification for any update in stream state like network timeout. */
NATEXPORT jint NATCALL
    NATSTREAM_natSetStreamUpdateCallback(NatEnv *env, jclass thisClass , jobject jStreamUpdateHandlerObj)
    {
        int meth_index = 0;
        NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (jStreamUpdateHandlerObj == 0))
        {
            ENGAPIStreamStateRegisterStreamUpdateHandler(NULL);

            if (streamUpdateCallbackObj)
            {
                NAT_CLEAR_PERSIST_OBJECT(env, streamUpdateCallbackObj);
                streamUpdateCallbackObj  = 0;
            }
            ptrStreamUpdateCallbackMeth = NULLVAL;
        }
        else
        {
            clsp = NAT_GET_OBJCLASSREF(env, jStreamUpdateHandlerObj);
            if(clsp != NULLVAL)
            {
                streamUpdateCallbackObj = jStreamUpdateHandlerObj;
#ifndef FEATURE_STANDARD_JNI
                meth_index = clsp->first_method_index;
#endif
                ptrStreamUpdateCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "streamUpdateEvent", "(II)V");
                if(streamUpdateCallbackObj != (jobject)0)
                {
                    streamUpdateCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamUpdateCallbackObj);
                }
                gEnv = env;
                ENGAPIStreamStateRegisterStreamUpdateHandler(NotifyJava_StreamUpdateEvent);
            }
            else
            {
                EPGE_DBG(("NATSTREAM_natSetStreamUpdateCallback: Failed to Set the call back"));
            }
        }
        return JNI_OK;
    }

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE

NATEXPORT void NATCALL NATSTREAM_natSetSwitchBackCallback(NatEnv *env, jclass thisClass,
    jobject jSwitchBackHandlerObj)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (jSwitchBackHandlerObj == 0))
    {
        ENGAPISwitchBackRegisterSwitchBackHandler(NULL);

        if (switchBackCallbackObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, streamUpdateCallbackObj);
            switchBackCallbackObj  = 0;
        }
        ptrSwitchBackCallBackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jSwitchBackHandlerObj);
        if(clsp != NULLVAL)
        {
            switchBackCallbackObj = jSwitchBackHandlerObj;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            ptrSwitchBackCallBackMeth = NAT_GET_METHOD(env, clsp, meth_index, "notifySwitchBack", "()V");
            if (switchBackCallbackObj != (jobject)0)
            {
                switchBackCallbackObj = NAT_SET_PERSIST_OBJECT(env, switchBackCallbackObj);
            }
            gEnv = env;
            ENGAPISwitchBackRegisterSwitchBackHandler(NotifyJava_SwitchBack);
        }
        else
        {
            EPGE_DBG(("NATSTREAM_natSetSwitchBackCallback: Failed to Set the call back"));
        }
    }
}
#endif

NATEXPORT jint NATCALL NATSTREAM_natSetStreamOffsetReachedCallback(NatEnv *env, jclass thisClass,
    jobject jStreamOffsetHandlerObj)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (jStreamOffsetHandlerObj == 0))
    {
        ENGAPIStreamOffsetReachedHandler(NULL);

        if (streamOffsetReachedCallbackObj)
        {
            NAT_CLEAR_PERSIST_OBJECT(env, streamUpdateCallbackObj);
            streamOffsetReachedCallbackObj  = 0;
        }
        ptrStreamOffsetReachedCallbackMeth = NULLVAL;
    }
    else
    {
        clsp = NAT_GET_OBJCLASSREF(env, jStreamOffsetHandlerObj);
        if(clsp != NULLVAL)
        {
            streamOffsetReachedCallbackObj = jStreamOffsetHandlerObj;
#ifndef FEATURE_STANDARD_JNI
            meth_index = clsp->first_method_index;
#endif
            ptrStreamOffsetReachedCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "StreamOffsetNotify", "(III)V");
            if (streamOffsetReachedCallbackObj != (jobject)0)
            {
                streamOffsetReachedCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamOffsetReachedCallbackObj);
            }
            gEnv = env;
            ENGAPIStreamOffsetReachedHandler(NotifyJava_StreamOffsetReachedEvent);
        }
        else
        {
            EPGE_DBG(("NATSTREAM_natSetStreamOffsetReachedCallback: Failed to Set callback"));
        }
    }

    return JNI_OK;
}

/*************** JNI Function definitions exposed to Java App ***********************/

/* tunes To the given Service Reference */
NATEXPORT jint NATCALL NATSTREAM_natTune(NatEnv *env, jclass thisClass, jobject jObjLocator, jobject jObjconflictHandle,
    jobject jTuneParams, jobject jObjTuneStatus, jobject jObjAddOnRequest)
{
    STATUS status = ERROR;
    XSTATUS         xstatus             = XSTATUS_ERROR;
    jint            jstatus             = JNI_ERROR;
    LOCATOR         locator             = {0};
    NAT_INT_OBJREF  jConflict           = NULLVAL;
    NAT_INT_OBJREF  jTuneStatus         = NULLVAL;
    TUNE_STATE      tune_state          = 0;
    PLAY_ERR_STATE  play_err_state      = PLAY_ERR_STATE_NONE;
    CONTEXT_ID      context_id          = CONTEXT_ID_INVALID;
    EPG_TUNE_PARAMS tune_param          = {0};
    ADD_ON_REQUEST  add_on_request      = {{{0},},};
    EPGE_TUNE_PARAM  engine_tune_param = {{0},0};
    USHORT primary_srv_index = 0;

    if((jObjconflictHandle != 0) && (jObjLocator != 0) && (jObjTuneStatus != 0)
        && (jTuneParams != 0) && (jObjAddOnRequest != 0))
    {
        /*  Deserialise the Locator Object to get the native LOCATOR ref    */
        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator, &locator);
        xstatus |= DeSerialiseTuneParams(env, jTuneParams ,&tune_param);
        xstatus |= DeSerialiseAddOnRequest(env, jObjAddOnRequest, &add_on_request);
        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if((xstatus == OK)&& (status == OK))
        {
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            ENGAPISwitchBackSetParams(context_id, &locator,
                &add_on_request.switch_back_attrubute);
#endif

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            if (add_on_request.attribute_type == ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION)
            {
                ENGAPITPSvcAcqSetParams(TRUE,&(add_on_request.deliv_desc));
            }
            else
            {
                ENGAPITPSvcAcqSetParams(FALSE,NULL);
            }
#endif

            /*  If it is an XTV Event locator, then call playback   */
            if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                xstatus = ENGAPIStreamStateStartPlayBack (context_id, &locator,
                    0, &play_err_state);

                if(xstatus == XSTATUS_OK)
                {
                    /* By default play start is considered as synchronous */
                    tune_state = TUNE_STATE_INITIATED;
                }
                else if (play_err_state == EVENT_NOT_STARTED)
                {
                    xstatus = (XSTATUS)EVENT_NOT_STARTED;
                }
                else if (play_err_state == PLAY_ERR_PLAYBACK_FAILED)
                {
                    xstatus = (XSTATUS)PLAY_ERR_PLAYBACK_FAILED;
                }
                else if (play_err_state == PLAY_ERR_CONTENT_NOT_AVAILABLE)
                {
                    xstatus = (XSTATUS)PLAY_ERR_CONTENT_NOT_AVAILABLE;
                }
            }
            else    /* If the locator is a DVB service or TS service, call live tune */
            {
                engine_tune_param.locator = locator;
                engine_tune_param.force_tune = tune_param.force_tune;
                engine_tune_param.is_conversion_required = TRUE;
                engine_tune_param.offset_type = tune_param.offset_type;
                engine_tune_param.offset_value = tune_param.offset_value;
                engine_tune_param.offset_mask = tune_param.offset_mask;
                engine_tune_param.context_id = context_id;
                engine_tune_param.session_handle = 0;
                engine_tune_param.speed = PLAYER_IP_LIVE_SPEED_ILLEGAL;

                /*Whenever EPG makes call with secondary service triplet then conversion is not required  (CQ2207761)*/
                if (TRUE == SERVICEQUERY_IsHybridSecondaryService(&locator, &primary_srv_index))
                {
                    engine_tune_param.is_conversion_required = FALSE;
                }
                xstatus = ENGAPIStreamStateLiveTuneEx(&engine_tune_param);
                if (xstatus == XSTATUS_NOT_AVAILABLE)
                {
                    /* failed to tune so update the conflict handle */
                    jConflict = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjconflictHandle);
                    if (jConflict != NULLVAL)
                    {
                        NAT_SET_INT(env, jConflict, value, engine_tune_param.conflict_handle);
                    }
                }
            }

            if(xstatus == XSTATUS_OK)
            {
                /* Filling the Success state of the tune */
                jTuneStatus = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjTuneStatus);
                if (jTuneStatus != NULLVAL)
                {
                   NAT_SET_INT(env, jTuneStatus, value, engine_tune_param.tune_state);
                }
            }

            if(xstatus == ILLEGAL_FEATURE)
            {
                jstatus = JNI_PARAM_ERROR;
            }
            else
            {
                jstatus = (jint)xstatus;
            }
        }
    }
    return jstatus;
}

NATEXPORT jint NATCALL
	NATSTREAM_natCatchupLive(NatEnv *env, jclass thisClass, jint jXConnection, jobject jObjconflictHandle)
    {
        jint        jRet            =   JNI_ERROR;
        XULONG      conflict_handle =   0;
        NAT_INT_OBJREF conflict       =   NULLVAL;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        XSTATUS xstatus = XSTATUS_ERROR;

        if(jXConnection > XCONNECTION_INVALID)
        {
                if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
                {
                    xstatus = ENGAPIStreamStateCatchLive(context_id, &conflict_handle);
                    if(xstatus == OK)
                    {
                        jRet = JNI_OK;
                    }
                    else if (xstatus == (XSTATUS)SWAP_IN_PROGRESS)
                    {
                        jRet = (jint)SWAP_IN_PROGRESS;
                    }
                    else
                    {
                        /* failed to tune so update the conflict handle */
                        if ((conflict = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jObjconflictHandle)) != NULLVAL)
                        {
                            NAT_SET_INT(env, conflict, value, conflict_handle);
                        }
                    }
                }
        }
        return jRet;
    }

/* Plays back a stream with the given playback configration*/
NATEXPORT jint NATCALL
        NATSTREAM_natPlaybackConfig(NatEnv *env, jclass thisClass, jobject jLocator, jobject jPlaybackConfig)
    {
        jint jRet = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;
		STATUS status = ERROR;
        PLAY_CONFIG_PARAM  playback_config = {0};
        PLAY_ERR_STATE play_err_state = PLAY_ERR_STATE_NONE;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        if ((jPlaybackConfig != 0) && (jLocator != 0))
        {
            status = DeSerializePlaybackConfig(env, jPlaybackConfig, jLocator, &playback_config);
            status |= ENGAPIContextGetPrimaryContextID(&context_id);

            if (status == OK)
            {
                xstatus = ENGAPIStreamStateStartConfiguredPlayBack(context_id, &playback_config,
                                                                            &play_err_state);
            }
        }

        if (xstatus == XSTATUS_OK)
        {
            jRet    =   JNI_OK;
        }
        else if (xstatus == (XSTATUS)SWAP_IN_PROGRESS)
        {
            jRet    = (jint)SWAP_IN_PROGRESS;
        }
        else if (play_err_state == EVENT_NOT_STARTED)
        {
            jRet = (jint)EVENT_NOT_STARTED;
        }
        else if (play_err_state == PLAY_ERR_PLAYBACK_FAILED)
        {
            jRet = (jint)PLAY_ERR_PLAYBACK_FAILED;
        }
        else if (play_err_state == PLAY_ERR_EHDD_NOT_ENABLED)
        {
            jRet = (jint)PLAY_ERR_EHDD_NOT_ENABLED;
        }
        else if (play_err_state == PLAY_ERR_CONTENT_NOT_AVAILABLE)
        {
            jRet = (jint)PLAY_ERR_CONTENT_NOT_AVAILABLE;
        }

        EPGE_DBG(("NATSTREAM_natPlaybackConfig jRet[%d]", jRet));
        return jRet;
    }

/* checks if the given service is currently streaming i.e, isShowing */
NATEXPORT jint NATCALL NATSTREAM_natIsShowing (NatEnv *env, jclass thisClass, jobject jObjLocator, jobject jObjShowStatus)
    {
        jint     jstatus         = JNI_ERROR;
        LOCATOR  currLocator     = {0};
        LOCATOR  recvdLocator    = {0};
        BOOLEAN  showing         = FALSE;
        XSTATUS  xStatus         = XSTATUS_ERROR;
        LOCATOR  scheduler_locator = {0};
        NAT_INT_OBJREF showStatusOutVal = NULLVAL;

        if((jObjLocator) && (jObjShowStatus))
        {
            xStatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator, &recvdLocator);

            xStatus |= ENGAPIStreamStateGetCurrentDecoderLocator(&currLocator);

            if(currLocator.loc_type != LOCATOR_TYPE_XTV_EVENT && xStatus == XSTATUS_OK)
            {
                xStatus = ENGAPIDvbEimGetCurrentEventInfo(&currLocator);
            }

            if(currLocator.loc_type == LOCATOR_TYPE_DVB_EVENT && recvdLocator.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                xStatus |= ENGAPIXtvEimGetXTVEventSchedulerEventLocator(&recvdLocator, &scheduler_locator);
                recvdLocator = scheduler_locator;
            }
            if(xStatus == XSTATUS_OK)
            {
                xStatus = ENGAPIAppBaseEqualLocator(&currLocator, &recvdLocator, &showing);

                if (xStatus == OK)
                {
			 showStatusOutVal = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jObjShowStatus);

			NAT_SET_INT(env, showStatusOutVal, value, (showing ? JNI_TRUE : JNI_FALSE));
                    jstatus = JNI_OK;
                }
            }
        }
        return jstatus;
    }

/************************Audio Track Implementation**************************/

#define IS_VALID_LANG_CODE(lang)  (lang[0]==0x00 && lang[1]==0x00 && lang[2]==0x00)?FALSE:TRUE

/* Initialise the Audio track */
NATEXPORT jint NATCALL NATSTREAM_natInitaliseAudioTrack(NatEnv *env, jclass thisClass,jobject jObjAudioTrack)
    {
        jint            jstatus = JNI_ERROR;
		JNI_TRACK_OBJREF jniTrack;
        USHORT          track_idx;
        ENGINE_AUDIO_DESC audio_desc = {0};
        UBYTE           langName[LANG_CODE_STR_LEN+1];
		jobject			jtempLangName = 0;

        if(jObjAudioTrack)
        {
		jniTrack = (JNI_TRACK_OBJREF)NAT_GET_OBJREF(env, jObjAudioTrack);

            if (jniTrack != NULLVAL)
            {
		     if(ENGAPIStreamGetActiveAudioTrack(&track_idx,
                        (XCONNECTION)NAT_GET_INT(env, jniTrack, xConn)) == OK)
                {
			  if(track_idx==(USHORT)NAT_GET_INT(env, jniTrack, index))
                    {
				NAT_SET_INT(env, jniTrack, isActive, (jint)TRUE);
                    }
                }

		      if(ENGAPIStreamGetAudioTrackDesc((USHORT)NAT_GET_INT(env, jniTrack, index),
                                    &audio_desc,(XCONNECTION)NAT_GET_INT(env, jniTrack, xConn))==OK)
                {
			NAT_SET_INT(env, jniTrack, trackType, audio_desc.type);
			NAT_SET_INT(env, jniTrack, componentTag, audio_desc.component_tag);
			NAT_SET_INT(env, jniTrack, trackComponentType, audio_desc.content_type);

                    langName[0] = audio_desc.lang.lang[0];
                    langName[1] = audio_desc.lang.lang[1];
                    langName[2] = audio_desc.lang.lang[2];
                    langName[3] = '\0';

                    if (IS_VALID_LANG_CODE(audio_desc.lang.lang))
                    {
					    jtempLangName =JavaStringFromCByteArray(env, langName);
                    }

					jniTrack = (JNI_TRACK_OBJREF)NAT_GET_OBJREF(env, jObjAudioTrack);
					NAT_SET_OBJECT(env, jniTrack, iso639lang, "Ljava/lang/String;", jtempLangName);

                    jstatus  = JNI_OK;
                }
            }
        }
        return jstatus;
    }


/* Sets the audio track at the given index in the list as active */
NATEXPORT jint NATCALL NATSTREAM_natSetAudioTrackActive(NatEnv *env, jclass thisClass, jint idx, jint jXConnection)
    {
        jint jstatus = JNI_ERROR;

        if (ENGAPIStreamSetActiveAudioTrack((USHORT)idx, (XCONNECTION)jXConnection) == OK)
        {
             jstatus = JNI_OK;
        }
        return jstatus;
    }

/* Gets the number of Audio tracks for the current event*/
NATEXPORT jint NATCALL NATSTREAM_natGetAudioTrackCount(NatEnv *env, jclass thisClass, jint jXConnection)
    {
        jint jcount = 0;
        USHORT track_count = 0;

        if( ENGAPIStreamGetAudioTrackCount(&track_count, (XCONNECTION)jXConnection) == OK )
        {
              jcount = (jint)track_count;
        }
        return jcount;
    }

/* Gets the active audio track */
NATEXPORT jint NATCALL NATSTREAM_natSeekActiveAudioTrack(NatEnv *env, jclass thisClass, jint jXConnection)
    {
        USHORT      track_idx       =   0;
        jint        jRetIndex   =   JNI_ERROR;

        if( ENGAPIStreamGetActiveAudioTrack(&track_idx,(XCONNECTION)jXConnection) == OK )
        {
            jRetIndex = (jint)track_idx;
        }
        return jRetIndex;
    }

/* Override the language for audio/subtitles based on passed filter*/

NATEXPORT jint NATCALL NATSTREAM_natSelectOverrideLanguage(NatEnv *env, jclass thisClass,jint jComponentType,jobject jLanguageOverrideFilter)
{
    STATUS  status  = ERROR;
    ISO639  isolang = {{0}};
    jint    retVal  = JNI_ERROR;
    STREAM_COMPONENT_OVERRIDE_INFO  override_info = {{{0}}};
    jboolean clear = JNI_FALSE;

    if (jLanguageOverrideFilter)
    {
        /* Deserialise the object */
        status = DeSerialiseLanguageOverrideFilter(env, jLanguageOverrideFilter,
                         &override_info, &isolang, (USHORT)jComponentType, clear);
        if (status == OK)
        {
            /* set language override info  */
            status = ENGAPIStreamSelectOverrideLanguage (XCONNECTION_INVALID, &override_info, &isolang);

            if(status == OK)
            {
                retVal = JNI_OK;
            }
        }
    }
    return retVal;
}

NATEXPORT jint NATCALL NATSTREAM_natSelectOverrideLanguageInAdvance(NatEnv *env,
    jclass thisClass, jint jStreamComponentType, jint jNextStreamType, jobject jLanguageOverrideFilter,  jboolean clear)
{
    STATUS  status  = ERROR;
    ISO639  isolang = {{0}};
    jint retVal  = JNI_ERROR;
    STREAM_COMPONENT_OVERRIDE_INFO  override_info = {{{0}}};

    if (jLanguageOverrideFilter)
    {
        /* Deserialise the object */
        status = DeSerialiseLanguageOverrideFilter(env, jLanguageOverrideFilter,
                         &override_info, &isolang, (USHORT)jStreamComponentType, clear);

        if (status == OK)
        {
            /* set language override info  */
            status = ENGAPIStreamSelectOverrideLanguageInAdvance(&override_info, &isolang, jNextStreamType);

            if(status == OK)
            {
                retVal = JNI_OK;
            }
        }
    }
    return retVal;
}

/*Gets component description from SI table */
NATEXPORT jint NATCALL NATSTREAM_natGetComponentDescription(NatEnv *env,
    jclass thisClass,jint jComponentType, jint jComponentTag, jint jXConnection,
    jobject jObjDvbString)
{
    jint retVal = JNI_ERROR;
    USHORT size = MAX_STRING_LEN;
    DVB_STRING dvb_str = {{0},0};
    STATUS status = ERROR;

    status = ENGAPIStreamGetComponentDescription((USHORT)jComponentType,
                (USHORT)jComponentTag, (XCONNECTION)jXConnection, dvb_str.dvb_string, &size);

    if (OK == status)
    {
        dvb_str.dvb_string[size]= '\0';
        dvb_str.dvb_charset = determineUnicodePageEx(dvb_str.dvb_string);
        NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString(env,jObjDvbString,&dvb_str);
        retVal = JNI_OK;
    }
    return retVal;
}

/***********************Subtitle Track Implementation***************************/
#ifdef FEATURE_ALL_SUBTITLING_SERVICES
/* Initialise the subtitle Track */
NATEXPORT jint NATCALL NATSTREAM_natInitaliseSubtitleTrack(
            NatEnv *env, jclass thisClass,jobject jObjSubtitleTrack)
    {
        jint            jstatus = JNI_ERROR;
        JNI_SUBTITLE_TRACK_OBJREF jniSubtitleTrack = NULLVAL;
        UBYTE           langName[LANG_CODE_STR_LEN+1];
        jobject         jtempLangName = 0;
        ENGINE_SUBTITLE_PROPERTIES subt_prop = {{{0}},{0}};
        ENGINE_SUBTITLE_PROPERTIES cur_subt_prop = {{{0}},{0}};
        USHORT          track_type = 0;
        USHORT          subtitle_type = 0;

        if (jObjSubtitleTrack)
        {
            jniSubtitleTrack = (JNI_SUBTITLE_TRACK_OBJREF) NAT_GET_OBJREF(env, jObjSubtitleTrack);

            if (jniSubtitleTrack != NULLVAL)
            {
                if (ENGAPIStreamGetSubtitleTrackProperties(
                        (USHORT)NAT_GET_INT(env, jniSubtitleTrack, index),
                        (XCONNECTION)NAT_GET_INT(env, jniSubtitleTrack, xConn),
                        &subt_prop) == OK)
                {
                    langName[0] = subt_prop.iso_lang.lang[0];
                    langName[1] = subt_prop.iso_lang.lang[1];
                    langName[2] = subt_prop.iso_lang.lang[2];
                    langName[3] = '\0';

                    jtempLangName = JavaStringFromCByteArray(env, langName);
                    jniSubtitleTrack = (JNI_SUBTITLE_TRACK_OBJREF) NAT_GET_OBJREF(env, jObjSubtitleTrack);
                    NAT_SET_OBJECT(env, jniSubtitleTrack, iso639lang,
                            "Ljava/lang/String;", jtempLangName);

                    ConvertTrackType(subt_prop.info.standard, &track_type);
                    ConvertSubtitleType(subt_prop.info.sub_type, &subtitle_type);

                    NAT_SET_INT(env, jniSubtitleTrack, trackType, track_type);
                    NAT_SET_INT(env, jniSubtitleTrack, subtitleType, subtitle_type);

                    /* Checking for Active track */
                    if (OK == ENGAPIStreamGetCurrentSubtitleTrackProperties(
                        (XCONNECTION)NAT_GET_INT(env, jniSubtitleTrack, xConn), &cur_subt_prop))
                    {
                        if ((subt_prop.iso_lang.lang[0]== cur_subt_prop.iso_lang.lang[0]) &&
                            (subt_prop.iso_lang.lang[1]== cur_subt_prop.iso_lang.lang[1]) &&
                            (subt_prop.iso_lang.lang[2]== cur_subt_prop.iso_lang.lang[2]) &&
                            (cur_subt_prop.info.standard == subt_prop.info.standard) &&
                            (cur_subt_prop.info.sub_type == subt_prop.info.sub_type))
                        {
                            NAT_SET_INT(env, jniSubtitleTrack, isActive, (jint)TRUE);
                        }
                    }
                    jstatus  = JNI_OK;
                }
            }
        }
        return jstatus;
    }

static void ConvertTrackType(_in_ SUBTITLE_STANDARD standard, _out_ USHORT *track_type)
{
    switch (standard)
    {
        case STANDARD_DVB_SUBTITLE:
            *track_type = SUBTITLE_TRACK_TYPE_DVB;
            break;

        case STANDARD_TXT_SUBTITLE:
            *track_type = SUBTITLE_TRACK_TYPE_TTXT;
            break;

        case STANDARD_CC608:
            *track_type = SUBTITLE_TRACK_TYPE_EIA_CC_608;
            break;

        case STANDARD_CC708:
            *track_type = SUBTITLE_TRACK_TYPE_EIA_CC_708;
            break;

        case STANDARD_SCTE_SUBTITLE:
            *track_type = SUBTITLE_TRACK_TYPE_SCTE27;
            break;

        default:
            *track_type = SUBTITLE_TRACK_TYPE_INVALID;
            break;
    }
}

static void ConvertSubtitleType(_in_ SUB_TYPE type, _out_ USHORT *subtitle_type)
{
    switch (type)
    {
        case SUBTITLE_TYPE_NONE:
            *subtitle_type = SUBTITLE_SUB_TYPE_NONE;
            break;

        case SUBTITLE_TYPE_NORMAL:
            *subtitle_type = SUBTITLE_SUB_TYPE_NORMAL;
            break;

        case SUBTITLE_TYPE_HARD_OF_HEARING:
            *subtitle_type = SUBTITLE_SUB_TYPE_HARD_OF_HEARING;
            break;

        default:
            *subtitle_type = SUBTITLE_SUB_TYPE_INVALID;
            break;
    }
}

/* Sets the subtitle track at the given index in the list as teh active track */
NATEXPORT jint NATCALL NATSTREAM_natSetSubtitleTrackActive(
            NatEnv *env, jclass thisClass, jint idx, jint jXConnection)
    {
        jint jstatus = JNI_ERROR;

        if (ENGAPIStreamSetActiveSubtitleTrack((USHORT)idx,
                (XCONNECTION)jXConnection) == OK)
        {
             jstatus = JNI_OK;
        }
        return jstatus;
    }

NATEXPORT jintArray NATCALL NATSTREAM_natGetSubtitleTrackIndexes(
            NatEnv *env, jclass thisClass, jint jXConnection, jobject jTrackfilter)
    {
        STATUS status = ERROR;
        jintArray ret = 0;
        SUBTITLE_TRACK_FILTER track_filter = {0};
        USHORT *track_indexes = NULL;
        USHORT track_count = 0;

        if (jTrackfilter)
        {
            status = DeSerialiseSubtitleTrackFilter(env,
                        jTrackfilter, &track_filter);

            if (status == OK)
            {
                status = ENGAPIStreamGetSubtitleTrackCount(
                            &track_count, (XCONNECTION)jXConnection);

                if ((status == OK) && (track_count != 0))
                {
                    track_indexes = (USHORT *)APIMalloc(sizeof(USHORT) * track_count);

                    if (track_indexes != NULL)
                    {
                        memset(track_indexes, 0x00, (sizeof(USHORT) * track_count));

                        status = ENGAPIStreamGetSubtitleTrackIndexes(
                                    (XCONNECTION)jXConnection, &track_filter,
                                    &track_count, track_indexes);

                        if (status == OK)
                        {
                            ret = JavaIntArrayFromCShortArray(env, track_indexes, track_count);
                        }
                        APIFree(track_indexes);
                        track_indexes = NULL;
                    }
                }
            }
        }

        return ret;
    }

/* Gets the active subtitle track */
NATEXPORT jint NATCALL NATSTREAM_natSeekActiveSubtitleTrack(NatEnv *env,
            jclass thisClass, jint jXConnection)
    {
        USHORT      track_idx;
        jint        jRetIndex   = JNI_ERROR;

        if (ENGAPIStreamGetActiveSubtitleTrack(&track_idx, (XCONNECTION)jXConnection) == OK)
        {
             jRetIndex = (jint)track_idx;
        }

        return jRetIndex;
    }

/* Enables or Disables the subtitle */
NATEXPORT jint NATCALL NATSTREAM_natDisplaySubtitles(NatEnv *env, jclass thisClass, jboolean subtitleEnable)
    {
        jint        retValue    = JNI_ERROR;
        STATUS      status      = ERROR;

        status = ENGAPIStreamDisplaySubtitles((BOOLEAN)subtitleEnable);

        if(status == OK)
        {
            retValue = JNI_OK;
        }

        return retValue;
    }

#endif /* FEATURE_ALL_SUBTITLING_SERVICES */

NATEXPORT jint NATCALL NATSTREAM_natEnableComponent(NatEnv *env, jclass thisClass,jint componentType, jboolean enable)
    {
        jint retValue = JNI_ERROR;
        STATUS status = ERROR;
        status = ENGAPIStreamEnableComponent((USHORT)componentType,(BOOLEAN)enable);
        if(status == OK)
        {
            retValue = JNI_OK;
        }
        return retValue;
    }

NATEXPORT jint NATCALL NATSTREAM_natUpdateComponent(NatEnv *env, jclass thisClass, jint componentType, jboolean enable)
    {
        jint retValue = JNI_ERROR;
        STATUS status = ERROR;
        status = ENGAPIStreamUpdateComponent((USHORT)componentType,(BOOLEAN)enable);
        if(status == OK)
        {
            retValue = JNI_OK;
        }
        return retValue;
    }

/* Converts a JNI_COMPONENT_LANGUAGE_OVERRIDE_FILTER structure to STREAM_COMPONENT_OVERRIDE_INFO type */
static STATUS
DeSerialiseLanguageOverrideFilter(_in_ NatEnv *env, _in_ jobject jLanguageOverrideFilter,
                                        _out_ STREAM_COMPONENT_OVERRIDE_INFO* override_info,
                                        _out_ ISO639* iso_language,_in_ USHORT component_type, _in_ jboolean clear)
{
    STATUS status = ERROR;
    jobject isoLang_temp = 0;
    JNI_LANGUAGE_OVERRIDE_FILTER_OBJREF jLangFilter = {0};
    UBYTE lang[LANG_CODE_STR_LEN + 1] = {0};

    jLangFilter = (JNI_LANGUAGE_OVERRIDE_FILTER_OBJREF)NAT_GET_OBJREF(env,jLanguageOverrideFilter);

    if (jLangFilter != NULLVAL)
    {
        override_info->subcomponent_type = (USHORT)NAT_GET_INT(env, jLangFilter, trackType);
        override_info->selction_type = (USHORT)NAT_GET_INT(env, jLangFilter, overridenSelectionType);
        override_info->index = (USHORT)NAT_GET_INT(env, jLangFilter, index);
        override_info->componenet_type = component_type;

        if (clear != JNI_TRUE)
        {
            isoLang_temp = NAT_GET_OBJECT(env, jLangFilter, isoLang, "Ljava/lang/String;");

            /* create c ubyte array from the java string */
            if (0 != isoLang_temp)
            {
                JavaStringToCUBYTEArray(env, isoLang_temp, lang, LANG_CODE_STR_LEN) ;
                memcpy(iso_language->lang, lang, LANG_CODE_STR_LEN);
            }
        }
        status = OK;
    }

    return status;
}

static STATUS DeSerialiseSubtitleTrackFilter(_in_ NatEnv *env,
        _in_ jobject jTrackFilterObject, _out_ SUBTITLE_TRACK_FILTER *track_filter)
{
    STATUS status = ERROR;
    JNI_SUBTITLE_TRACK_FILTER_OBJREF jTrackFilter = {0};

    jTrackFilter = (JNI_SUBTITLE_TRACK_FILTER_OBJREF)
                                    NAT_GET_OBJREF(env, jTrackFilterObject);

    if (jTrackFilter != NULLVAL)
    {
        track_filter->list_type_mask = (USHORT)NAT_GET_INT(env, jTrackFilter, listTypeMask);
        track_filter->track_type_mask = (USHORT)NAT_GET_INT(env, jTrackFilter, trackTypeMask);
        track_filter->sub_type_mask = (USHORT)NAT_GET_INT(env, jTrackFilter, subTypeMask);

        status = OK;
    }
    return status;
}

/*********** Music Event related ************/
/* Get the music event information */
NATEXPORT jint NATCALL NATSTREAM_natGetMusicEventInfo(NatEnv *env, jclass thisClass, jobject jMusicEventInfo)
	{
		XSTATUS				xstatus				= XSTATUS_ERROR;
		jint				jRet			 	= JNI_ERROR;
		MUSIC_EVENT_INFO	music_event_info	= {{0}};

		if(jMusicEventInfo != 0)
		{
			xstatus = ENGAPIStreamGetMusicEventInfo(&music_event_info);
		}

		if(xstatus == XSTATUS_OK)
		{
			xstatus = SerialiseMusicEventInfo(env, &music_event_info, jMusicEventInfo);
		}

		if(xstatus == XSTATUS_OK)
		{
			jRet = JNI_OK;
		}
		return jRet;
	}

static XSTATUS
	SerialiseMusicEventInfo(NatEnv *env, MUSIC_EVENT_INFO *music_event_info, jobject jMusicEventInfo)
{
    XSTATUS                 xstatus                 = XSTATUS_ERROR;
    JNI_MUSIC_EVENT_INFO_OBJREF jni_music_event_info    = NULLVAL;
    jstring jtempalbumName = 0;
    jstring jtempartistName = 0;
    jstring jtemplabelName = 0;
    jstring jLocalAlbumName = 0;
    jstring jLocalArtistName = 0;
    jstring jLocalLabelName = 0;

    jstring jtempsongTitle = 0;

    jni_music_event_info = (JNI_MUSIC_EVENT_INFO_OBJREF)NAT_GET_OBJREF(env, jMusicEventInfo);

    if((jni_music_event_info != NULLVAL) && (music_event_info != NULLVAL))
    {
        jtempalbumName = JavaStringFromCByteArray(env, music_event_info->albumName);
        jLocalAlbumName = NAT_SET_PERSIST_OBJECT(env, jtempalbumName);

        jtempartistName = JavaStringFromCByteArray(env, music_event_info->artistName);
        jLocalArtistName = NAT_SET_PERSIST_OBJECT(env, jtempartistName);

        jtemplabelName = JavaStringFromCByteArray(env, music_event_info->labelName);
        jLocalLabelName = NAT_SET_PERSIST_OBJECT(env, jtemplabelName);

        jtempsongTitle = JavaStringFromCByteArray(env, music_event_info->songTitle);

        jni_music_event_info = (JNI_MUSIC_EVENT_INFO_OBJREF) NAT_GET_OBJREF(env, jMusicEventInfo);

        if (jni_music_event_info != NULLVAL)
        {
            NAT_SET_OBJECT(env, jni_music_event_info, albumName, "Ljava/lang/String;", jtempalbumName);
            NAT_SET_OBJECT(env, jni_music_event_info, artistName, "Ljava/lang/String;", jtempartistName);
            NAT_SET_OBJECT(env, jni_music_event_info, labelName, "Ljava/lang/String;", jtemplabelName);
            NAT_SET_OBJECT(env, jni_music_event_info, songTitle, "Ljava/lang/String;", jtempsongTitle);
        }

        NAT_CLEAR_PERSIST_OBJECT(env, jLocalAlbumName);
        NAT_CLEAR_PERSIST_OBJECT(env, jLocalArtistName);
        NAT_CLEAR_PERSIST_OBJECT(env, jLocalLabelName);
        xstatus = XSTATUS_OK;
    }
    return xstatus;
}

/*********** PVR Features related ************/


/*  Gets the parent service of the given event .
    Note :IN - StreamHandle, OUT - jDvbServiceObj
*/
NATEXPORT jint NATCALL NATSTREAM_natGetServiceLocator(NatEnv *env, jclass thisClass , jint jXConnection, jobject jDvbServiceLocatorObj)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR;
        LOCATOR     service_loc     = {0};
        jint        jRet            = JNI_ERROR;

        /*jniDvbService = (JNI_DVB_SERVICE_IMPL *)GET_OBJPTR(env, jDvbServiceObj);*/

        if(jDvbServiceLocatorObj && jXConnection > XCONNECTION_INVALID)
        {
            xstatus = ENGAPIStreamStateGetServiceLocator ((XCONNECTION)jXConnection, &service_loc);

            xstatus |= (XSTATUS)NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jDvbServiceLocatorObj, &service_loc);

            if(xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

/* Gets the service for the given xconnection or the last tune requested service */
NATEXPORT jint NATCALL NATSTREAM_natGetLastTuneRequestedServiceLocator(NatEnv *env, jclass thisClass , jint jXConnection, jobject jDvbServiceLocatorObj)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR;
        LOCATOR     service_loc     = {0};
        jint        jRet            = JNI_ERROR;

        if (jDvbServiceLocatorObj && jXConnection > XCONNECTION_INVALID)
        {
            xstatus = ENGAPIStreamStateGetLastTuneRequestedServiceLocator(
                                            (XCONNECTION)jXConnection,
                                            &service_loc);

            xstatus |= (XSTATUS)NATLOCATOR_SerialiseLocatorFromEngineLocator(
                                            env,
                                            jDvbServiceLocatorObj,
                                            &service_loc);

            if (xstatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }

        return jRet;
    }

/* Gets the event of the given stream type */
NATEXPORT jint NATCALL NATSTREAM_natGetStream(NatEnv *env, jclass thisClass , jobject jStreamObj)
    {
        jint    jRet   =   JNI_ERROR;

        if(jStreamObj)
        {
		           if( SerialiseStream(env,(JNI_STREAM_OBJREF)NAT_GET_OBJREF(env, jStreamObj)) == XSTATUS_OK)
            {
                jRet    =   JNI_OK;
            }
        }

        return jRet;
    }

/* Checks if the given event size is in the RB size */
NATEXPORT jint NATCALL NATSTREAM_natIsInRBDepth(NatEnv *env, jclass thisClass , jint jXConnection, jobject jIsInRBDepthObj)
    {
        jint        jRet            =   JNI_ERROR;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        XBOOL       result          =   XFALSE;
        XSTATUS     xStatus         =   XSTATUS_ERROR;
       NAT_INT_OBJREF enabled_outval = NULLVAL;

        if(jIsInRBDepthObj && jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIXTVReviewBufferIsInReviewBufferDepth ((XCONNECTION)jXConnection, &result);

            if (XSTATUS_OK == xStatus)
            {
                if ((enabled_outval = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jIsInRBDepthObj)) != NULLVAL)
                {
			NAT_SET_INT(env, enabled_outval,value, (result ? JNI_TRUE : JNI_FALSE));
                    jRet = JNI_OK;
                }
            }
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        return (jRet);
    }



NATEXPORT jint NATCALL NATSTREAM_natGetPosition (NatEnv *env, jclass thisClass , jint jXConnection, jobject jStreamPos)
    {
        jint            jRet        =   JNI_ERROR;
        XSTATUS         xStatus     =   XSTATUS_ERROR;
        LONG            position    =   0;
		NAT_INT_OBJREF jPos       =   NULLVAL;
        if(jStreamPos && jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIStreamStateGetPlayPosition(jXConnection,&position);
            if(xStatus == XSTATUS_OK)
            {
                if ((jPos = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jStreamPos)) != NULLVAL)
                {
				NAT_SET_INT(env, jPos, value, position);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }


NATEXPORT jint NATCALL NATSTREAM_natGetPositionEX (NatEnv *env, jclass thisClass , jint jXConnection, jint jOrigin,jobject jStreamPos)
    {
        jint            jRet        =   JNI_ERROR;
        XSTATUS         xStatus     =   XSTATUS_ERROR;
        LONG            position    =   0;
		NAT_INT_OBJREF jPos       =   NULLVAL;
        if(jStreamPos && jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIStreamStateGetPlayPositionEX(jXConnection,(XPOSITION_OFFSET)jOrigin,&position);

            if(xStatus == XSTATUS_OK)
            {
                if ((jPos = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jStreamPos)) != NULLVAL)
                {
				NAT_SET_INT(env, jPos, value, position);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }

/* Sets the current position of playback for the event */
NATEXPORT jint NATCALL NATSTREAM_natSetPosition(NatEnv *env, jclass thisClass , jint jOffset, jint jPosition, jint jXConnection)
    {
        XSTATUS xStatus =   XSTATUS_ERROR;
        jint    jRet    =   JNI_ERROR;

        if(jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIStreamStateSetPlayPosition (  (XCONNECTION)jXConnection,
                                                (XPOSITION_OFFSET) jOffset,
                                                (XLONG)jPosition);
            if(xStatus == XSTATUS_OK)
            {
                jRet    =   JNI_OK;
            }
            else if (xStatus == (XSTATUS)SWAP_IN_PROGRESS)
            {
                jRet = (jint)SWAP_IN_PROGRESS;
            }
        }
        return jRet;
    }


/* Sets the playback speed to the stream */
NATEXPORT jint NATCALL NATSTREAM_natGetSpeed(NatEnv *env, jclass thisClass , jint jXConnection, jobject jStreamSpeed)
    {
        XSTATUS         xStatus =   XSTATUS_ERROR;
        LONG            speed   =   0;
        jint            jRet    =   JNI_ERROR;
	   NAT_INT_OBJREF jSpeed =   NULLVAL;

        if(jStreamSpeed && jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIStreamStateGetSpeed((XCONNECTION) jXConnection, &speed);

            if(xStatus == XSTATUS_OK)
            {
               if ((jSpeed = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jStreamSpeed)) != NULLVAL)
                {
			NAT_SET_INT(env, jSpeed, value, speed);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }

/* Sets the playback speed to the stream */
NATEXPORT jint NATCALL NATSTREAM_natSetSpeed(NatEnv *env, jclass thisClass , jint jXConnection, jint jStreamSpeed)
{
    XSTATUS xStatus =   XSTATUS_ERROR;
    jint    jRet    =   JNI_ERROR;
    PLAY_ERR_STATE play_err_state = PLAY_ERR_STATE_NONE;

    if(jXConnection > XCONNECTION_INVALID)
    {
        xStatus = ENGAPIStreamStateSetSpeed ( (XCONNECTION) jXConnection,
                                (XLONG) jStreamSpeed, &play_err_state);

        if(xStatus == XSTATUS_OK)
        {
          jRet    =   JNI_OK;
        }
        else if (xStatus == (XSTATUS)SWAP_IN_PROGRESS)
        {
            jRet = (jint)SWAP_IN_PROGRESS;
        }
        else if (play_err_state != PLAY_ERR_STATE_NONE)
        {
          jRet = (jint)play_err_state;
        }
    }
    return jRet;
}

/* Stops the streaming of the given event */
NATEXPORT jint NATCALL NATSTREAM_natStopStreaming(NatEnv *env, jclass thisClass , jint jXConnection)
    {
        XSTATUS xStatus =   XSTATUS_ERROR;
        jint    jRet    =   JNI_ERROR;

#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
        if(jXConnection > XCONNECTION_INVALID)
#endif
        {
            xStatus = ENGAPIStreamStateStopDecoder();

            if(xStatus == XSTATUS_OK)
            {
                jRet = JNI_OK;
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATSTREAM_natSetVideoStopMode(NatEnv *env, jclass thisClass, jint jXConnection, jint jVideoMode)
    {
        jint    jRet    =   JNI_ERROR;
        XSTATUS  xstatus  =   ERROR;

        xstatus = ENGAPIStreamStateSetVideoStopMode(jXConnection,(VIDEO_STOP_MODES)jVideoMode);
        if(xstatus == OK)
        {
            jRet = JNI_OK;
        }
        return jRet;
    }

/* Gets the start offset of the stream */
NATEXPORT jint NATCALL NATSTREAM_natGetStartOffset(NatEnv *env, jclass thisClass, jint jXConnection, jobject jStartOffsetObj)
    {
        XSTATUS xStatus     =   XSTATUS_ERROR;
        jint    jRet        =   JNI_ERROR;
        XLONG  startOffset   =   0;

	    NAT_INT_OBJREF jStartOffset = NULLVAL;

        if(jStartOffsetObj && (jXConnection > XCONNECTION_INVALID))
        {
            xStatus = ENGAPIStreamGetEITStartOffset(jXConnection,&startOffset);

            if(xStatus == XSTATUS_OK)
            {
		     if ((jStartOffset = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jStartOffsetObj)) != NULLVAL)
                {
			  NAT_SET_INT(env, jStartOffset, value, startOffset);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }

/* Gets the start time of the stream */
NATEXPORT jint NATCALL NATSTREAM_natGetStartTime(NatEnv *env, jclass thisClass, jint jXConnection, jobject jStartTimeObj)
    {
        XSTATUS xStatus     =   XSTATUS_ERROR;
        jint    jRet        =   JNI_ERROR;
        XLONG  startTime   =   0;

	        NAT_INT_OBJREF jStartTime = NULLVAL;

        if(jStartTimeObj && (jXConnection > XCONNECTION_INVALID))
        {
            xStatus = ENGAPIStreamGetRealStartTime(jXConnection,&startTime);

            if(xStatus == XSTATUS_OK)
            {
                if ((jStartTime = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jStartTimeObj)) != NULLVAL)
                {
			NAT_SET_INT(env, jStartTime, value, startTime);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }


/* Gets the end offset of the stream */
NATEXPORT jint NATCALL NATSTREAM_natGetEndOffset(NatEnv *env, jclass thisClass, jint jXConnection, jobject jEndOffsetObj)
    {
        XSTATUS xStatus     =   XSTATUS_ERROR;
        jint    jRet        =   JNI_ERROR;
        XLONG  endOffset   =   0;

           NAT_INT_OBJREF jEndOffset = NULLVAL;

        if(jEndOffsetObj && jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIStreamGetEITEndOffset(jXConnection,&endOffset);

            if(xStatus == XSTATUS_OK)
            {
              if ((jEndOffset = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jEndOffsetObj)) != NULLVAL)
                {
			NAT_SET_INT(env, jEndOffset, value, endOffset);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }

NATEXPORT jint NATCALL NATSTREAM_natGetDuration(NatEnv *env, jclass thisClass, jint jXConnection, jobject jDurationObj)
    {
        XSTATUS xStatus     =   XSTATUS_ERROR;
        jint    jRet        =   JNI_ERROR;
        XLONG  duration    =   0;

		NAT_INT_OBJREF jDuration = NULLVAL;

        if(jDurationObj && jXConnection > XCONNECTION_INVALID)
        {
            xStatus = ENGAPIStreamGetRealDuration(jXConnection,&duration);

            if(xStatus == XSTATUS_OK)
            {
                if ((jDuration = (NAT_INT_OBJREF) NAT_GET_OBJREF(env, jDurationObj)) != NULLVAL)
                {
			NAT_SET_INT(env, jDuration, value, duration);
                    jRet = JNI_OK;
                }
            }
        }
        return jRet;
    }

/* Start audio video decoding */
NATEXPORT jint NATCALL NATSTREAM_natStartAVDecoding(NatEnv *env, jclass thisClass)
    {
        jint    jRet    =   JNI_ERROR;
        STATUS  status  =   ERROR;

        status = ENGAPIStreamStartAVDecoding();

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

/* Stop audio video decoding */
NATEXPORT jint NATCALL NATSTREAM_natStopAVDecoding(NatEnv *env, jclass thisClass , jint jVideoMode)
    {
        jint    jRet    =   JNI_ERROR;
        STATUS  status  =   ERROR;

        status = ENGAPIStreamStopAVDecoding((VIDEO_STOP_MODES)jVideoMode);

        if(status == OK)
        {
            jRet = JNI_OK;
        }

        return jRet;
    }

/*Get Current Locator */
NATEXPORT jint NATCALL NATSTREAM_natGetCurrentDecoderLocator(NatEnv *env, jclass thisClass, jobject jObjEventLocator)
    {
        jint    jRet    =   JNI_ERROR;
        STATUS  status  =   ERROR;
        LOCATOR locator =   {0};

           if (jObjEventLocator)
           {
               status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
               if(locator.loc_type != LOCATOR_TYPE_XTV_EVENT && status == OK)
               {
                    status = ENGAPIDvbEimGetCurrentEventInfo(&locator);
               }
               if(status == OK)
               {
                    status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jObjEventLocator, &locator);
               }
           }
           if(status == OK)
           {
               jRet = JNI_OK;
           }

           return jRet;
    }

/* copy the application data from infrastructure to application */
NATEXPORT jint NATCALL NATSTREAM_natGetStreamVideoParameter(NatEnv *env, jclass thisClass , jobject jObVideoConfigData)
    {
        jint            ret = JNI_ERROR;
        VIDEO_CONFIG    Video_Parameter = {0};

        if((env != NULL) && (jObVideoConfigData != 0))
        {
            /* Enquire the Video parameter from Core */
            if (ENGAPIStreamGetVideoParameter (&Video_Parameter) == OK)
            {
            SerialiseVideoConfigurationData(env, &Video_Parameter, (JNI_VIDEO_CONFIG_OBJREF) NAT_GET_OBJREF(env, jObVideoConfigData));
                ret = JNI_OK;
            }
        }

        return ret;
    }

/* Sets the playback speed to the stream */
NATEXPORT jint NATCALL NATSTREAM_natGetContentDeliveryType(NatEnv *env, jclass thisClass , jint jXConnection)
    {
        jint jRet = JNI_ERROR;
        STATUS status = ERROR;
        ULONG content_delivery_type = 0;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        status = ENGAPIContextGetPrimaryContextID(&context_id);

        if ((OK == status) && (jXConnection != XCONNECTION_INVALID))
        {
            status = ENGAPIStreamGetContentDeliveryType(context_id, &content_delivery_type);
            EPGE_DBG(("NATSTREAM_natGetContentDeliveryType content_delivery_type : %d,status : %d",content_delivery_type,
                status));

            if (OK == status)
            {
                jRet = content_delivery_type;
            }
        }
        return jRet;
    }

/* Converts a VIDEO_CONFIG structure to a JNI_VIDEO_CONFIG structure */
static STATUS
    SerialiseVideoConfigurationData(_in_ NatEnv *env, _in_ VIDEO_CONFIG* video_config,
                          _out_ JNI_VIDEO_CONFIG_OBJREF jni_video_config_data)
    {
        STATUS status = ERROR;

        if ((video_config != NULL) && (jni_video_config_data != NULLVAL))
        {
            /* Video parameter updates */
	NAT_SET_INT(env, jni_video_config_data, horzResolution, (jint)(video_config->horiz_res));
	NAT_SET_INT(env, jni_video_config_data, vertResolution, (jint)(video_config->vert_res));
	NAT_SET_INT(env, jni_video_config_data, aspectRatio, (jint)(video_config->aspect_ratio));
	NAT_SET_INT(env, jni_video_config_data, frameRate, (jint)(video_config->fr));
	NAT_SET_BOOLEAN(env, jni_video_config_data, isLineStdAllowed, (jboolean)(video_config->line_std_allowed));

            status = OK;
        }

        return status;
    }

/* Update the current running component status to application */
NATEXPORT jint NATCALL NATSTREAM_natGetCurrentComponentStatus (NatEnv *env, jclass thisClass , jint jComponentType, jobject jComponentStatus)
    {
        jint            ret = JNI_ERROR;
	 NAT_INT_OBJREF jCS =   NULLVAL;
        XULONG          CompontnStatus = 0;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

                if ((env != NULL) && jComponentStatus)
        {
            /* Enquire the component status from Core */
            if ((OK == ENGAPIContextGetPrimaryContextID(&context_id)) &&
            (ENGAPIStreamGetCurrentComponentStatus (context_id, jComponentType, &CompontnStatus) == OK))
            {
              if ((jCS = (NAT_INT_OBJREF)NAT_GET_OBJREF(env, jComponentStatus)) != NULLVAL)
                {
			NAT_SET_INT(env, jCS, value, CompontnStatus);
                    ret = JNI_OK;
                }
            }
        }
        return ret;
    }
/* Method to get the Review Buffer Events Status */
NATEXPORT jint NATCALL NATSTREAM_natIsRBEventsUnsaved(NatEnv *env, jclass thisClass)
        {
            jint                    jRet                    = JNI_ERROR         ;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            XSTATUS                 xstatus                 = XSTATUS_ERROR     ;
            XULONG                  rb_num_unsaved_items    = 0                 ;
            XULONG                  rb_total_num_items      = 0                 ;
            XPROGRAM_ID             rb_progid               = 0                 ;

            /* Get the review buffer info from XTV */
            xstatus = ENGAPIXTVReviewBufferGetReviewBufferInfo(&rb_progid, &rb_num_unsaved_items, &rb_total_num_items);

            if(xstatus == JNI_OK)
            {
                jRet = rb_num_unsaved_items;
            }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            return jRet;
        }


#ifdef FEATURE_IP_PDL
/* Latish G - PDL changes */

static STATUS
    DeSerializePPBConfig(NatEnv * env, jobject jPPBConfig, PPB_CONFIG* ppb_config)
    {
        STATUS             status          = ERROR;
	JNI_PPB_CONFIG_OBJREF jni_ppb_config  = NULLVAL;

        if (jPPBConfig != 0)
        {
		 jni_ppb_config =  (JNI_PPB_CONFIG_OBJREF)NAT_GET_OBJREF(env, jPPBConfig);
        }

        if ( (jni_ppb_config != NULLVAL) && (ppb_config != NULL) )
        {
            ppb_config->ppb_mode    = (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE)NAT_GET_INT(env, jni_ppb_config, mode);
            ppb_config->offset      = (XLONG)(NAT_GET_INT(env, jni_ppb_config, offset));
            status = OK;
        }

        return status;
    }

#endif /* FEATURE_IP_PDL */

/* Serailization of Playback configs */
STATUS NATSTREAM_SerializePlaybackConfigsFromEngineConfigs
    (NatEnv* env, jobject jObjplaybackConfig, PLAY_CONFIG_PARAM *playbackConfigParam)
    {
        STATUS status = ERROR;
        JNI_PLAYBACK_CONFIG_OBJREF jni_playback_config = NULLVAL;
#ifdef FEATURE_DRM_ABR_VOD
        jbyteArray jTempByteArray = 0;
#endif
        jni_playback_config = (JNI_PLAYBACK_CONFIG_OBJREF)NAT_GET_OBJREF(env, jObjplaybackConfig);
        if ((NULL != playbackConfigParam) && (NULLVAL != jni_playback_config))
        {
            NAT_SET_INT(env, jni_playback_config, pbConfigMask, playbackConfigParam->config_mask);
            NAT_SET_INT(env, jni_playback_config, offset, playbackConfigParam->offset);
            NAT_SET_INT(env, jni_playback_config, position, playbackConfigParam->position);
            NAT_SET_INT(env, jni_playback_config, previewMode, (jint)playbackConfigParam->preview_mode);
            NAT_SET_INT(env, jni_playback_config, speed, playbackConfigParam->speed);
            NAT_SET_INT(env, jni_playback_config, ledMode, playbackConfigParam->led_mode);

#ifdef FEATURE_DRM_ABR_VOD
            NAT_SET_INT(env, jni_playback_config, encryptionScheme, playbackConfigParam->extra_pb_info.encryption_scheme);
            NAT_SET_LONG_FROM_CINT(env, jni_playback_config, offerId, playbackConfigParam->extra_pb_info.offer_id);
            if (playbackConfigParam->extra_pb_info.fecm.data != NULL)
            {
                jTempByteArray = JavaByteArrayFromCDataArray(env,
                    playbackConfigParam->extra_pb_info.fecm.data, playbackConfigParam->extra_pb_info.fecm.length);
                NAT_SET_OBJECT(env, jni_playback_config, fecm, "[B", jTempByteArray);
            }
#endif

            status = OK;
        }

        return status;
    }

static STATUS
        DeSerializePlaybackConfig(NatEnv* env, jobject jplaybackConfig,
                   jobject jLocator, PLAY_CONFIG_PARAM * playbackConfigParam)
    {
        STATUS status = ERROR;
	    JNI_PLAYBACK_CONFIG_OBJREF  jni_playback_config  = NULLVAL;

#ifdef FEATURE_DRM_ABR_VOD
	    USHORT length = 0;
	    jbyteArray jFECM = 0;
#endif

        if (jplaybackConfig != 0)
        {
            jni_playback_config = (JNI_PLAYBACK_CONFIG_OBJREF)NAT_GET_OBJREF(env, jplaybackConfig);
        }

        if ( (jni_playback_config != NULLVAL) && ( playbackConfigParam != NULL) )
        {
            playbackConfigParam->config_mask = (XULONG)(NAT_GET_INT(env, jni_playback_config,pbConfigMask));
            playbackConfigParam->speed = (XLONG)(NAT_GET_INT(env, jni_playback_config, speed));
            playbackConfigParam->offset = (XPOSITION_OFFSET)(NAT_GET_INT(env, jni_playback_config, offset));
            playbackConfigParam->position = NAT_GET_INT(env, jni_playback_config, position);
            playbackConfigParam->preview_mode = (XBOOL)NAT_GET_INT(env, jni_playback_config, previewMode);
            playbackConfigParam->led_mode = (XLED_MODE)NAT_GET_INT(env, jni_playback_config, ledMode);
            playbackConfigParam->is_catchup = (XBOOL)NAT_GET_INT(env, jni_playback_config, catchup);
            status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jLocator, &(playbackConfigParam->pb_locator));

#ifdef FEATURE_DRM_ABR_VOD

            playbackConfigParam->extra_pb_info.encryption_scheme = NAT_GET_INT(env, jni_playback_config, encryptionScheme);
            playbackConfigParam->extra_pb_info.offer_id = NAT_GET_LONG_LO(NAT_GET_LONG(env, jni_playback_config, offerId));
            playbackConfigParam->extra_pb_info.catalog_id = NAT_GET_INT(env, jni_playback_config, catalogId);

            jFECM = NAT_GET_OBJECT(env, jni_playback_config, fecm, "[B");
            if (jFECM != (jbyteArray)0)
            {
                length = NAT_GET_ARRAY_LEN(env, jFECM);
                playbackConfigParam->extra_pb_info.fecm.length = length;
                /*Note : free of playbackConfigParam->extra_pb_info.fecm.data will happen in streamstate after setting
                                       fecm data to XTV*/
                if (playbackConfigParam->extra_pb_info.fecm.data = (UBYTE *)APIMalloc(length) != NULL)
                {
                    JavaByteArrayToCUBYTEArray(env, jFECM, playbackConfigParam->extra_pb_info.fecm.data, length);
                }
                else
                {
                    status = ERROR;
                }
            }
#endif
        }

        return status;
    }

NATEXPORT jint NATCALL NATSTREAM_natIsPlaybackPossible(NatEnv* env, jclass thisClass, jint jProgramID, jobject jPPBConfig)
    {
        jint        retValue    = JNI_ERROR;
#ifdef FEATURE_IP_PDL
        STATUS      status      = ERROR;
        PPB_CONFIG  ppb_config  = {0};
        BOOLEAN     possible    = FALSE;

        status = DeSerializePPBConfig(env, jPPBConfig, &ppb_config);

        if (status == OK)
        {
            status = ENGAPIStreamIsPlaybackPossible((XPROGRAM_ID)jProgramID, &ppb_config, &possible);

/* KirtiK: PDL changes */
            retValue = GetReValueFromStatus(status);

            if (retValue == OK)
            {
                if (possible == TRUE)
                {
                    retValue = JNI_TRUE;
                }
                else
                {
                    retValue = JNI_FALSE;
                }
            }
/* KirtiK: PDL changes  - END */
        }
#endif /* FEATURE_IP_PDL */
        return retValue;
    }



NATEXPORT jint NATCALL NATSTREAM_natCreateMonitor(NatEnv *env, jclass thisClass, jint jProgramID, jobject jPPBConfig)
    {
        jint        retValue    = JNI_ERROR;
#ifdef FEATURE_IP_PDL
        STATUS      status      = ERROR;
        PPB_CONFIG  ppb_config  = {0};
        XULONG      monitor_id  = 0;
/* KirtiK: PDL changes */
           BOOLEAN      enough_content = FALSE;
/* KirtiK: PDL changes - END*/

        status = DeSerializePPBConfig(env, jPPBConfig, &ppb_config);

        if (status == OK)
        {
/* KirtiK: PDL changes */
            status = ENGAPIStreamCreateMonitor((XPROGRAM_ID)jProgramID,
                                                &ppb_config,
                                                &monitor_id,
                                                &enough_content,
                                                FALSE);

            retValue = GetReValueFromStatus(status);

            if (retValue == OK)
            {
                if (monitor_id == XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL)
                {
                    if (enough_content == TRUE)
                    {
                        retValue = (int) JNI_STATUS_ALREADY_ENOUGH_CONTENT_TO_PLAY;
                    }
                    else
                    {
                        retValue = (int) JNI_ERROR;
                    }
                }
                else
                {
                    retValue = (int) monitor_id;
                }
            }
/* KirtiK: PDL changes - END */
        }
#endif /* FEATURE_IP_PDL */

        return retValue;
    }

NATEXPORT jint NATCALL NATSTREAM_natDestoryMonitor(NatEnv *env, jclass thisClass, jint jMonitorID)
    {
        jint    retValue    = JNI_ERROR;
#ifdef FEATURE_IP_PDL
        STATUS  status      = ERROR;

        status = ENGAPIStreamDestroyMonitor((XULONG)jMonitorID);
/* KirtiK: PDL changes */
        retValue = GetReValueFromStatus(status);
/* KirtiK: PDL changes - END */
#endif /* FEATURE_IP_PDL */
        return retValue;
    }




NATEXPORT jint NATCALL NATSTREAM_natSetStreamMonitorCallBack(NatEnv *env, jclass thisClass, jobject jStreamMonitorHandler)
    {
#ifdef FEATURE_IP_PDL
        int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;

        if ((env == NULL) || (jStreamMonitorHandler == 0))
        {
            ENGAPIStreamRegisterStreamMonitorHandler(NULL);
            if (streamMonitorCallbackObj)
            {
				NAT_CLEAR_PERSIST_OBJECT(env, streamMonitorCallbackObj);
                streamMonitorCallbackObj  = 0;
            }
            ptrStreamMonitorCallbackMeth = NULLVAL;
        }
        else
        {
			clsp = NAT_GET_OBJCLASSREF(env, jStreamMonitorHandler);
			if(clsp != NULLVAL)
			{
	            streamMonitorCallbackObj        = jStreamMonitorHandler;
#ifndef FEATURE_STANDARD_JNI
				meth_index = clsp->first_method_index;
#endif
				ptrStreamMonitorCallbackMeth    = NAT_GET_METHOD(env, clsp, meth_index, "event", "(III)V");

				if(streamTuneStateCallbackObj != (jobject)0)
				{
					streamMonitorCallbackObj = NAT_SET_PERSIST_OBJECT(env, streamMonitorCallbackObj);
				}
	            ENGAPIStreamRegisterStreamMonitorHandler(NotifyJava_StreamMonitorEvent);
			}
			else
			{
				EPGE_DBG(("NATSTREAM_natSetStreamMonitorCallBack: Failed to Set the call back"));
			}
        }
        return JNI_OK;
#else
        return JNI_ERROR;
#endif /* FEATURE_IP_PDL */
    }

NATEXPORT jint NATCALL NATSTREAM_natGetTuneStatus(NatEnv *env, jclass thisClass)
{
	jint                    	jTuneState    = JNI_ERROR        	 ;
	STATUS		 	status 		 = ERROR			  ;
	TUNE_STATE 		tune_state	 = TUNE_STATE_NONE	  ;
       CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        status = ENGAPIContextGetPrimaryContextID(&context_id);

        if (OK == status)
        {
            status = ENGAPIStreamStateGetTuneStatus(context_id, &tune_state);
        }

	if(status == OK)
	{
		jTuneState = tune_state;
	}

	return jTuneState;
}

/* Gets the current decoding stream state */
NATEXPORT jint NATCALL NATSTREAM_natGetCurrentStreamState(NatEnv *env, jclass thisClass)
{
    jint    jCurrentStreamState = JNI_ERROR;
    STATUS	status 		 = ERROR;
    STREAM_STATE   stream_state = STREAM_STATE_NONE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

     status = ENGAPIContextGetPrimaryContextID(&context_id);
    if (OK == status)
    {
        status = ENGAPIStreamStateGetCurrentDecoderStreamState(context_id, &stream_state);
    }
    if(status == OK)
    {
        jCurrentStreamState = stream_state;
    }

    return jCurrentStreamState;
}

#ifdef FEATURE_IP_PDL
/* KirtiK: PDL changes */
static jint
    GetReValueFromStatus(STATUS status)
    {
        jint    retValue    = JNI_ERROR;

        switch(status)
        {
            case XSTATUS_OK:
                retValue = JNI_OK;
                break;
            case XSTATUS_NO_SUCH_PROG:
                /* status for no prog Id found */
                retValue = JNI_STATUS_NO_SUCH_EVENT;
                break;
            case XSTATUS_LIST_FULL:
                /* return status for list full */
                retValue = JNI_STATUS_LIST_FULL;
                break;
            case XSTATUS_INVALID_HANDLE:
                /* status for handle not valid */
                retValue = JNI_STATUS_INVALID_HANDLE;
                break;
            case XSTATUS_PROGRAM_NOT_SUPPORTED:
                /* status for not a PDL item. */
                retValue = JNI_STATUS_NOT_DOWNLOAD_EVENT;
                break;
                /*return status if required data is not available*/
            case XSTATUS_NOT_AVAILABLE:
                retValue = JNI_STATUS_NOT_AVAILABLE;
                break;
            default:
                break;
        }

        return retValue;
    }
/* KirtiK: PDL changes - END */
#endif /* FEATURE_IP_PDL */

/* Latish G - PDL changes END */

static XSTATUS
    SerialiseChannelInfo(NatEnv *env, DECODING_COMP_INFO *pdec_info,
        jobject jObjChannelInfo)
    {
        XSTATUS                 xstatus                 = XSTATUS_ERROR ;
	 JNI_CHANNEL_INFO_OBJREF jni_pdec_info          = NULLVAL;
        USHORT                  comp_index              = 0     ;

		jni_pdec_info = (JNI_CHANNEL_INFO_OBJREF)NAT_GET_OBJREF(env, jObjChannelInfo);

        if((jni_pdec_info != NULLVAL) && (pdec_info != NULL))
        {
		NAT_SET_INT(env, jni_pdec_info, videoPID, INVALID_PID);
		NAT_SET_INT(env, jni_pdec_info, audioPID, INVALID_PID);
		NAT_SET_INT(env, jni_pdec_info, subtitlePID, INVALID_PID);
		NAT_SET_INT(env, jni_pdec_info, pcrPID, INVALID_PID);
		NAT_SET_INT(env, jni_pdec_info, pcrPID, (jint) (pdec_info->pcr_pid));

            for(comp_index = 0; comp_index < MAX_DECODING_COMPONENTS; comp_index++)
            {
                if(pdec_info->comp_info[comp_index].comp_pid == INVALID_PID)
                {
                    break;
                }
                else
                {
                        switch(pdec_info->comp_info[comp_index].comp_type)
                        {
                            case CT_VIDEO:
					    NAT_SET_INT(env, jni_pdec_info, videoPID, (jint) (pdec_info->comp_info[comp_index].comp_pid));
                                    break;
                            case CT_AUDIO:
					    NAT_SET_INT(env, jni_pdec_info, audioPID, (jint) (pdec_info->comp_info[comp_index].comp_pid));
                                    break;
                            case CT_SUBTITLES:
					    NAT_SET_INT(env, jni_pdec_info, subtitlePID, (jint) (pdec_info->comp_info[comp_index].comp_pid));
                                    break;
                            default:
                                    break;
                        }
                }
            }
            xstatus = XSTATUS_OK;
        }
        return xstatus;
    }

/* Gets the Channel Information */
NATEXPORT jint NATCALL NATSTREAM_natGetChannelInfo(NatEnv *env, jclass thisClass, jobject jObjChannelInfo)
{
    XSTATUS             xstatus    = XSTATUS_ERROR;
    jint                jRet       = JNI_ERROR;
    DECODING_COMP_INFO  pdec_info  = {{{0}}};

    if(jObjChannelInfo != 0)
    {
        xstatus = ENGAPIStreamGetChannelInfo (&pdec_info);
    }

    if(xstatus == XSTATUS_OK)
    {
        xstatus = SerialiseChannelInfo(env, &pdec_info, jObjChannelInfo);
    }

    if(xstatus == XSTATUS_OK)
    {
        jRet = JNI_OK;
    }
    return jRet;
}

/* Checks if Macro Vision is enabled for the given service */
NATEXPORT jint NATCALL NATSTREAM_natIsMacroVisionEnabled(NatEnv *env, jclass thisClass)
{
     STATUS                status  = ERROR;
     jint                  jRet    = JNI_ERROR;

     status = ENGAPIGetMacroVisionStatus();

     if(status == OK)
     {
        jRet = JNI_TRUE;
     }
     else if(status == NOT_OK)
     {
        jRet = JNI_FALSE;
     }

     return jRet;
}

#ifdef FEATURE_USER_PRIVATE_DATA_SUPPORT
NATEXPORT jint NATCALL NATSTREAM_natGetStreamComponentInfoSize(_in_ NatEnv *env,
                                                               _in_ jobject jStreamContentInfo,
                                                               _in_ jint jStreamComponentType,
                                                               _out_ jintArray jCompontentAuxillaryInfoSizeArray,
                                                               _out_ jintArray jCompontentTypeMaskArray)
{
    jint *jCompInfoSizeArray = NULL;
    jint *jCompTypeArray = NULL;

    USHORT count = 0;

    if ((jCompontentAuxillaryInfoSizeArray != 0) && (jCompontentTypeMaskArray != 0))
    {
        /* Convert the Java integer array to native integer array */
        jCompInfoSizeArray = NAT_GET_INTARRAY_ELEMENTS(env, jCompontentAuxillaryInfoSizeArray);
        jCompTypeArray  = NAT_GET_INTARRAY_ELEMENTS(env, jCompontentTypeMaskArray);

        /* ERROR condition Return zero */
        EPGE_DBG(("NATSTREAM_natGetStreamComponentInfoSize: jCompInfoSizeArr = 0x%x",
            "jCompTypeArr = 0x%x", jCompInfoSizeArray, jCompTypeArray));

        if (NULL != jCompInfoSizeArray)
        {
            if (NULL != jCompTypeArray)
            {
                /* Get the client configuration auxillary item size value
                    and retrieve the auxillary metadata and cache the retrieved data */
                count = ENGAPIGetMaxContentDataAndCache(jStreamComponentType,
                                            (int*)jCompInfoSizeArray, (int*)jCompTypeArray);
                NAT_RELEASE_INTARRAY_ELEMENTS(env, jCompontentTypeMaskArray, jCompTypeArray);
            }
            NAT_RELEASE_INTARRAY_ELEMENTS(env, jCompontentAuxillaryInfoSizeArray, jCompInfoSizeArray);
        }
    }

    EPGE_DBG(("NATSTREAM_natGetStreamComponentInfoSize: COUNT - %d", count));

    return (jint)count;
}

/* Retrive, serialize and update the stream content information for the given component type */
NATEXPORT void NATCALL NATSTREAM_natInitializeStreamContentInfo(_in_ NatEnv * env,
                                                                _in_ _out_ jobject jStreamContentInfo,
                                                                _in_ jint jStreamComponentType)
{
    XSTATUS xstatus    = XSTATUS_ERROR;
    AUX_DATA_INFO *aux_data_info = NULL;
    USHORT max_content = 0;

    /* Get the auxillary content in a temporary AUX_DATA_INFO structure */
    xstatus = ENGAPIStreamGetCachedStreamAuxInfo(&aux_data_info, (USHORT)jStreamComponentType, &max_content);

    if(xstatus == OK)
    {
        /* Copy the cached data and serialize */
        xstatus = SerializeStreamContentInfo(env, jStreamContentInfo, aux_data_info, max_content);

        FreeStreamContentCacheMemory(jStreamComponentType);
    }

    EPGE_DBG(("NATSTREAM_natInitializeStreamContentInfo: ENGAPIStreamGetCachedStreamAuxInfo "
            "xstatus = 0x%x", xstatus));
}

static jint SerializeStreamContentInfo(_in_ NatEnv * env,
                                       _in_ _out_ jobject jStreamContentInfo,
                                       _in_ AUX_DATA_INFO *aux_data_info,
                                       _in_ USHORT max_content)
{
    XSTATUS xstatus    = XSTATUS_ERROR;
    JNI_STREAM_CONTENT_INFO_OBJREF jni_stream_content_info_val = NULLVAL;
    jint *jAuxDataList = NULL;
    jintArray jTempArray = 0;
    jobjectArray jAuxDataStringList = 0;
    jstring jTempString = 0;
    USHORT AuxData_id_size =0;
    USHORT list_index = 0;
    USHORT AuxData_list_size = 0;
    USHORT temp_len = 0;

    jni_stream_content_info_val = (JNI_STREAM_CONTENT_INFO_OBJREF )NAT_GET_OBJREF(env, jStreamContentInfo);

    EPGE_DBG(("SerializeStreamContentInfo: aux_data_info = 0x%x",
            "jni_stream_content_info_val = 0x%x", aux_data_info, jni_stream_content_info_val));

    if ((NULLVAL != jni_stream_content_info_val) && (NULL != aux_data_info))
    {
        jAuxDataStringList = NAT_GET_OBJECT(env, jni_stream_content_info_val, value, NAT_SIG_JSTRING_ARR);

        if(0 != jAuxDataStringList)
        {
            AuxData_list_size = NAT_GET_ARRAY_LEN(env, jAuxDataStringList);
        }

        jTempArray = NAT_GET_OBJECT(env, jni_stream_content_info_val, id, NAT_SIG_JINT_ARR);

        if (0 != jTempArray)
        {
            AuxData_id_size = (UBYTE)NAT_GET_ARRAY_LEN(env, jTempArray);
            jAuxDataList = (jint*) NAT_GET_INTARRAY_ELEMENTS(env, jTempArray);
        }

        EPGE_DBG(("SerializeStreamContentInfo : AuxData_list_size = 0x%x",
                    "AuxData_id_size = 0x%x, AuxData_id_size = 0x%x",
                    AuxData_list_size, AuxData_id_size, AuxData_id_size));

        if((0 != AuxData_list_size) && (0 != AuxData_id_size) && (max_content == AuxData_id_size))
        {
            for(list_index = 0; list_index < AuxData_id_size ; list_index++)
            {
                jAuxDataList[list_index] = (jint)aux_data_info[list_index].content_label;

                if(aux_data_info[list_index].content != NULL)
                {
                    xstatus = APIStrLen((const UBYTE*)aux_data_info[list_index].content,&temp_len);

                    EPGE_DBG(("SerializeStreamContentInfo: Content - %s, len - %d",
                        "Content type = 0x%x",aux_data_info[list_index].content,
                        temp_len, jAuxDataList[list_index]));

                    jTempString = JavaStringFromCDataArray(env,
                    aux_data_info[list_index].content, temp_len);
                }

                NAT_SET_OBJECTARRAY_ELEMENT(env, jAuxDataStringList, (list_index), jTempString);

                NAT_RELEASE_INTARRAY_ELEMENTS(env, jTempArray, jAuxDataList);
            }
            xstatus = XSTATUS_OK;
        }
    }

    return (jint)xstatus;
}
#endif /* FEATURE_USER_PRIVATE_DATA_SUPPORT */

NATEXPORT jint NATCALL NATSTREAM_natEnableStreams(NatEnv * env, jclass thisClass, jboolean jEnable, jint jRecordReasonCode, jint jFunctionalityType)
    {
        jint    jRet    = JNI_ERROR;
        XSTATUS xstatus = XSTATUS_ERROR;

        xstatus = ENGAPIStreamEnableStreams((XBOOL) jEnable, (XUSHORT)jRecordReasonCode, (XUSHORT)jFunctionalityType);

        if(xstatus == XSTATUS_OK)
        {
            jRet = JNI_OK;
        }

        return (jint)xstatus;
    }

NATEXPORT jint NATCALL NATSTREAM_natGetTimeForReadyToPlayback(NatEnv* env,
    jclass thisClass, jint monitorID, jobject jTimeToPlay)
{
    jint jRet = JNI_ERROR;
#ifdef FEATURE_IP_PDL
    XSTATUS xstatus = XSTATUS_ERROR;
    XDURATION time_to_play = XDURATION_NULL;
    NAT_INT_OBJREF jni_time_to_play = NULLVAL;

    xstatus = ENGAPIStreamGetTimeForReadyToPlayback((XULONG)monitorID, &time_to_play);
    EPGE_DBG(("NATSTREAM_natGetTimeForReadyToPlayback xstatus[%d],time_to_play[%ld]",
        xstatus,time_to_play));
    if (xstatus == XSTATUS_OK)
    {
        jni_time_to_play = (NAT_INT_OBJREF )NAT_GET_OBJREF(env, jTimeToPlay);
        if (jni_time_to_play != NULLVAL)
        {
            NAT_SET_INT(env, jni_time_to_play, value, (jint)time_to_play);
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }
    }
    jRet = GetReValueFromStatus(xstatus);
#endif /*FEATURE_IP_PDL*/
    return jRet;
}


static STATUS DeSerialiseTuneParams(_in_ NatEnv *env,_in_ jobject jTuneParams ,
    _out_ EPG_TUNE_PARAMS *tune_params)
{
    STATUS status = ERROR;
    JNI_TUNE_PARAMS_OBJREF jni_tune_params = NULLVAL;

    jni_tune_params = (JNI_TUNE_PARAMS_OBJREF)NAT_GET_OBJREF(env, jTuneParams);
    if (jni_tune_params != NULLVAL)
    {
        tune_params->offset_value = NAT_GET_INT(env, jni_tune_params, offsetValue);
        tune_params->offset_type = NAT_GET_INT(env, jni_tune_params, offsetType);
        tune_params->offset_mask = NAT_GET_INT(env,jni_tune_params, tuneParamMask);
        tune_params->force_tune = (BOOLEAN)NAT_GET_INT(env, jni_tune_params, forceTune);
        status = OK;
    }
    return status;
}

#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
NATEXPORT jint NATCALL NATSTREAM_natGetSwitchBackService(NatEnv* env, jclass thisClass,
    jint servType, jobject jObjLocator)
{
    STATUS status = ERROR;
    LOCATOR locator = {0};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if ((jObjLocator) && (status == OK))
    {
        status = ENGAPISwitchBackGetService(context_id, (SWITCH_BACK_SERVICE_TYPE)servType,
            &locator);
        if (status == OK)
        {
           status = NATLOCATOR_SerialiseLocatorFromEngineLocator (env, jObjLocator, &locator);
        }
    }

    return (status == OK)? JNI_OK: JNI_ERROR;
}

NATEXPORT jboolean NATCALL NATSTREAM_natIsSwitchBackValid(NatEnv* env, jclass thisClass)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    BOOLEAN is_valid = FALSE;

    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if (status == OK)
    {
        is_valid = ENGAPISwitchBackIsValid(context_id);
    }

    return (is_valid == TRUE) ? JNI_TRUE: JNI_FALSE;
}
#endif /*FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE*/

#ifdef FEATURE_MEDIA_GATEWAY
NATEXPORT jint NATCALL NATSTREAM_natInitiateStreamFollowMe(NatEnv* env, jclass thisClass,
                            jint jXConnection)
{
    jint        jRet        = JNI_ERROR;
    STATUS      status      = ERROR;
    XSTATUS     xstatus     = XSTATUS_ERROR;
    CONTEXT_ID  context_id  = CONTEXT_ID_INVALID;

    if(jXConnection > XCONNECTION_INVALID)
    {
        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if(status == OK)
        {
            xstatus = ENGAPIStreamStateInitiateStreamFollowMe(context_id,(XCONNECTION) jXConnection);
            if(xstatus == XSTATUS_OK)
            {
              jRet = JNI_OK;
            }
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATSTREAM_natGetStreamFollowMeInfo(NatEnv* env, jclass thisClass,
                            jobject jObjLocator, jobject jObjStreamFollowMeInfo)
{
    jint        jRet        = JNI_ERROR;
    XSTATUS     xstatus     = XSTATUS_ERROR;
    STATUS      status      = ERROR;
    LOCATOR     locator     = {0};
    CONTEXT_ID  context_id  = CONTEXT_ID_INVALID;
	JNI_STREAM_FOLLOW_ME_INFO_OBJREF jni_stream_follow_me_info = NULLVAL;
    XPVR_FOLLOW_ME_INFO   follow_me_info = {0};

    if((jObjLocator != 0) && (jObjStreamFollowMeInfo != 0))
    {
        xstatus = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env, jObjLocator, &locator);
        status = ENGAPIContextGetPrimaryContextID(&context_id);

        if((xstatus == OK) && (status == OK))
        {
            xstatus = ENGAPIStreamStateGetStreamFollowMeInfo(context_id, &locator, &follow_me_info);
            if(xstatus == XSTATUS_OK)
            {
				jni_stream_follow_me_info = (JNI_STREAM_FOLLOW_ME_INFO_OBJREF)NAT_GET_OBJREF(env, jObjStreamFollowMeInfo);

				xstatus = SerialiseStreamFollowMeInfo(env, &follow_me_info, jni_stream_follow_me_info);
                jRet= (xstatus == XSTATUS_OK)? JNI_OK: JNI_ERROR;
            }
        }
    }
    return jRet;
}

static XSTATUS SerialiseStreamFollowMeInfo(_in_ NatEnv *env, _in_ XPVR_FOLLOW_ME_INFO* follow_me_info,
                          _out_ JNI_STREAM_FOLLOW_ME_INFO_OBJREF jni_stream_follow_me_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((follow_me_info != NULL) && (jni_stream_follow_me_info != NULLVAL))
    {
        NAT_SET_INT(env, jni_stream_follow_me_info, position, (jint)(follow_me_info->follow_me_position));
        NAT_SET_INT(env, jni_stream_follow_me_info, isInitiated, (jint)(follow_me_info->is_follow_me));

        xstatus = XSTATUS_OK;
    }
    return xstatus;
}
#endif /*FEATURE_MEDIA_GATEWAY*/

#ifdef FEATURE_USB_CAM
NATEXPORT jint NATCALL NATSTREAM_natIsCAMServiceTuned(NatEnv *env, jclass thisClass)
{
    jint        jRet        = JNI_ERROR;
    STATUS      status      = ERROR;
    BOOLEAN     cam_decoding       = FALSE;
    CONTEXT_ID  context_id  = CONTEXT_ID_INVALID;

    status = ENGAPIContextGetPrimaryContextID(&context_id);

    if (OK == status)
    {
        cam_decoding = ENGAPIIsCAMserviceTuned(context_id);

        if (cam_decoding == TRUE)
        {
            jRet = JNI_TRUE;
        }
        else
        {
            jRet = JNI_FALSE;
        }
    }
    return jRet;
}
#endif /*FEATURE_USB_CAM*/
static STATUS DeSerialiseAddOnRequest(_in_ NatEnv *env,_in_ jobject jObjAddOnRequest,
    _out_ ADD_ON_REQUEST *add_on_request)
{
    STATUS status = ERROR;
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
    jobject jSwicthBackAttribute = 0;
    jobject jObjLocator = 0;
    JNI_SWITCH_BACK_ATTRIBUTE_OBJREF jni_switch_back_attribute = NULLVAL;
#endif
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
    jobject jDelivDesc = 0;
#endif
    JNI_ADD_ON_REQUEST_OBJREF jni_add_on_request = NULLVAL;

    jni_add_on_request = (JNI_ADD_ON_REQUEST_OBJREF)NAT_GET_OBJREF(env, jObjAddOnRequest);
    if (jni_add_on_request != NULLVAL)
    {
        add_on_request->attribute_type = (USHORT)NAT_GET_INT(env, jni_add_on_request, attributeType);

        if (add_on_request->attribute_type == ATTRIBUTE_TYPE_SWITCH_BACK)
        {
            #ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            jSwicthBackAttribute = NAT_GET_OBJECT(env, jni_add_on_request, switchBackAttribute,
                "[Lcom/nds/epg/stream/SwitchBackAttribute;");

            if (jSwicthBackAttribute != 0)
            {
                jni_switch_back_attribute = (JNI_SWITCH_BACK_ATTRIBUTE_OBJREF)NAT_GET_OBJREF(env, jSwicthBackAttribute);
                jObjLocator = NAT_GET_OBJECT(env, jni_switch_back_attribute, servLoc, "[Lcom/nds/epg/appbase/Locator;");
                if ( jObjLocator!= 0)
                {
                    status = NATLOCATOR_DeSerialiseLocatorToEngineLocator(env,
                        jObjLocator, &(add_on_request->switch_back_attrubute.src_loc));
                }
            }
            #endif
        }
        else if (add_on_request->attribute_type == ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION)
        {
            #ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            jDelivDesc = NAT_GET_OBJECT(env, jni_add_on_request, deliveryDesc,
                "[Lcom/nds/epg/system/transportstream/DVBDeliveryDescriptor;");

            if (jDelivDesc != 0)
            {
                status = DeSerialiseSatelliteDelivery(env, jDelivDesc, &add_on_request->deliv_desc.network.satellite);
            }
            #endif
        }
        else
        {
            /* Application has not set the valid parameter*/
            status = OK;
        }
    }
    return status;
}

