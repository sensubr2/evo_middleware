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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Application engine client module                *
*  File Name           :  StreamState.c                                       *
*  Author              :  Santosh K                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Stream                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.36.1.9  $$Author:   Ruchid  $$Date:   Jul 11 2007 12:59:14  *
*                                                                             *
******************************************************************************/


/* Std includes */
#include <time.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "deviceman.h"
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
#include "pcdbif_rmd.h"
#endif

#include "uplayer.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apievent.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apicaprv.h"
#include "api_ieng.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "api_upnp.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "apierror.h"
#include "apiplay.h"
#include "api_vod.h"
#include "content_util.h"
#include "apicommon.h"
#include "timebasedblock.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* Engine Related includes */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "xtvcontrol.h"
#include "dvbsim.h"
#include "stream.h"
#include "streamstate.h"
#include "xtvreviewbuffer.h"
#include "parental.h"
#include "videoguard.h"
#include "dvbeim.h"
#include "purchase.h"
#include "states.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvrcm.h"
#include "corestubs.h"
#include "blocked.h"
#include "onsim.h"
#include "biss.h"
#include "appmgr.h"
#include "usermonitoring.h"
#include "autofav.h"
#include "remoteavtaction.h"
#include "favourites.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "appeng_mutex.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"
#include "switchback.h"
#include "clientdef.h"
#include "mediaplayer.h"
#include "uplayerclient.h"

#ifdef FEATURE_DATA_RETRIEVER
#include "dataretriever.h"
#include <nds/xstd.h>
/* CMCF Inc */
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "apimdm.h"
#endif
#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
#include "tpsvcaquisition.h"
#endif
#ifdef FEATURE_HEP_BILL_ON_VIEW
#include "billonview.h"
#endif

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "urcm.h"
#include "appurcm.h"
#endif

/* For Logger */
#include "appenglog.h"

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ccs_notification.h"
#ifdef ENABLE_REF_API_SUPPORT
/*PPM include*/
#include "apippm.h"
#include "vwss_sp_ref_notification.h"
#endif

#endif

#if defined(FEATURE_OPEN_APP_SUPPORT) && defined(FEATURE_EPG_ADS)
#include "epgads.h"
#endif

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /*FEATURE_AMS*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_tuning_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#include "pmm.h"
UBYTE   g_smst_comp_id = INVALID_COMP_ID;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#include "player.h"
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#if (defined(FEATURE_CABLE_VOD) || defined (FEATURE_IP_VOD))
#include "playervod.h"
#endif /* FEATURE_CABLE_VOD || FEATURE_IP_VOD */

#if (defined FEATURE_OPEN_APP_SUPPORT && defined FEATURE_MEDIA_GATEWAY_CLIENT)
#include "mgwclient.h"
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
#include "logger_dbus_init.h"
#endif

#ifdef EPGENGINE_CONFIG_STATISTIC_ENGINE
/* SE Specefic */
#include "setypes.h"
#include "hp.h"
#include "sequery.h"
#include "sedbm.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "statengineinit.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_STREAMSTATE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Macros and constants */

/* Valid Speed is bound by a driver restriction, which says, -120K <= speed <= 120K ,
i.e a valid speed should be within -120K to 120K
*/
#define VALID_SPEED(speed) (      \
        (speed >= (-120000L))  && \
        (speed <= (120000L)))

/* A stream is considered to be running if :
    - if the stream state is STARTED or CREATED or STARTING mode */
#define IS_STREAM_RUNNING()  \
         ((f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING)|| \
          (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_CREATED) || \
            (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED) || \
          (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTED))


/* Checks if IS_STREAM_RUNNING (as above) or STOPPING */
#define IS_STREAM_ACTIVE()  \
         ((IS_STREAM_RUNNING() || \
           (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)) && \
           (f_streaming_state_ptr->decoder.stream_type != STREAM_TYPE_NONE))

/* Playback is considered to be running if STREAM_TYPE_PLAYBACK is in either of the states:
   STREAM_STATE_STARTING, STREAM_STATE_CREATED or STREAM_STATE_STARTED */
#define IS_PLAYBACK_RUNNING()       \
        ((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK) &&   \
         IS_STREAM_RUNNING())

/* RB Playback is considered to be running if STREAM_TYPE_REVIEWBUFFER_PLAYBACK is in either:
   STREAM_STATE_STARTING, STREAM_STATE_CREATED or STREAM_STATE_STARTED */
#define IS_RB_PLAYBACK_RUNNING()    \
        ((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)  &&   \
         IS_STREAM_RUNNING())

/* live is considered to be running if STREAM_TYPE_LIVE is in either of the states:
   STREAM_STATE_STARTING, STREAM_STATE_CREATED or STREAM_STATE_STARTED */
#define IS_LIVE_RUNNING()           \
        ((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE)                &&  \
         IS_STREAM_RUNNING())

/* Playback stop is considered to be pending if the stream type is STREAM_TYPE_REVIEWBUFFER_PLAYBACK or
    STREAM_TYPE_PLAYBACK and the stream state is STREAM_STATE_STOPPING */
#define IS_PLAYBACK_STOP_REQUESTED()  \
        (((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)  ||  \
        (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK))                &&  \
        (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING))

/* Set Transition Pending Bit Mask */
#define SET_PENDING_TRANSITION(t_state)   \
        (f_streaming_state_ptr->transition_data.pending_mask |= t_state);     \
        (f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_PENDING)

/* Check if any transition is pending through transition mask  */
#define IS_TRANSITION_PENDING(t_state)      \
        ((f_streaming_state_ptr->transition_data.pending_mask & t_state) == t_state)

/* Clear Transition Pending Bit Mask */
#define CLEAR_PENDING_TRANSITION(t_state)   \
        (f_streaming_state_ptr->transition_data.pending_mask &= ~(t_state))

/* Check if any stream transition is pending */
#define IS_STREAM_TRANSITION_PENDING()        \
        (IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_RB_STOP) || \
            IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_RB_CLEANUP) || \
                IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_PLAYBACK_STOP))

#define IS_VALID_PLAYBACK_CONFIG(pb_config_mask)   \
        ((f_playback_config.config_mask & pb_config_mask) == pb_config_mask)

/* A stream is considered to be running if :
    - if the stream state is STARTED or CREATED or STARTING mode for given stream_state_ptr */
#define IS_STREAMSTATE_RUNNING(streaming_state_ptr)  \
         ((streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING)|| \
          (streaming_state_ptr->decoder.stream_state == STREAM_STATE_CREATED) || \
            (streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED) || \
          (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTED))

/* Checks if IS_STREAMSTATE_RUNNING (as above) or STOPPING  for given stream_state_ptr */
#define IS_STREAMSTATE_ACTIVE(streaming_state_ptr)  \
         ((IS_STREAMSTATE_RUNNING(streaming_state_ptr) || \
           (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)) && \
           (streaming_state_ptr->decoder.stream_type != STREAM_TYPE_NONE))


#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
#define SET_MP_SESSION_HANDLE(VALIDAION) (VALIDAION)
#else
#define SET_MP_SESSION_HANDLE(VALIDAION)
#endif

#define PAUSE_SPEED 0

/* Channel Zapping modes */
typedef enum
    _CHANNEL_ZAP_MODE
    {
        CHANNEL_ZAP_MODE_NONE               = 0,
        CHANNEL_ZAP_MODE_WATCH              = 1,
        CHANNEL_ZAP_MODE_FAST_ZAP           = 2,
        CHANNEL_ZAP_MODE_FAST_ZAP_TIMEOUT   = 3,
        CHANNEL_ZAP_MODE_LAST
    } CHANNEL_ZAP_MODE;

typedef enum _METADATA_REQ_STATUS
{
    METADATA_REQ_STATUS_NONE,
    METADATA_REQ_STATUS_SUCCESS,
    METADATA_REQ_STATUS_FAILED
}METADATA_REQ_STATUS;

typedef enum _PLUGIN_TRANSITION_TYPE
{
    PTT_NONE = 0x00,
    PTT_LIVE_TO_LIVE = 0x01,                /* LIVE to LIVE. live plugin used */
    PTT_LIVE_TO_ABRCONTPLAY = 0x02,         /* LIVE to ABR Linear/ABR VOD. live plugin will be stopped and ABR plugin will be started */
    PTT_ABRCONTPLAY_TO_LIVE = 0x03,         /* ABR linear/ABR VOD to LIVE. ABR plugin will be stopped and live plugin will be started */
    PTT_ABRCONTPLAY_TO_ABRCONTPLAY = 0x04,  /* ABR linear to ABR VOD. ABR plugin used */
    PTT_PLAYBACK_TO_ABRCONTPLAY = 0X05,     /* PLAYBACK to ABR linear. ABR plugin used */
    PTT_ABRCONTPLAY_TO_PLAYBACK = 0X06      /* ABR linear to PLAYBACK. ABR plugin used */
}PLUGIN_TRANSITION_TYPE;
/* Structure definitions */

/* Context info structure */
typedef struct
    _CONTEXT_INFO {
        XLOCATOR        destination_locator;
    } CONTEXT_INFO;


typedef struct
    _UPLAYER_DATA
    {
        PLAYER_SESSION_HANDLE session_handle;
    }UPLAYER_DATA;

/* Decoder info structure */
typedef struct
    _DECODER_DATA
    {
        XCONNECTION xconn;
        STREAM_STATE stream_state;
        STREAM_TYPE stream_type;
        LOCATOR loc;
        CONTEXT_INFO context_info;
#ifdef FEATURE_MR_DVR_CLIENT
        NW_EVENT_CACHE nw_event_cache;
#endif
#ifdef FEATURE_DATA_RETRIEVER
        ULONG content_delivery_type;
#endif
        XULONG cur_session_handle;
        XULONG prev_session_handle;
        PLAYBACK_POSITION pause_reason;
        UPLAYER_DATA uplayer_data;

#ifdef FEATURE_CONTENT_STREAMING
        UBYTE          dev_ip_address[REMOTE_DEVICE_IP_MAX_LENGTH];
#endif /* FEATURE_CONTENT_STREAMING */
    }DECODER_DATA;

typedef struct _METADATA_REQ_INFO
{
    METADATA_REQ_STATUS md_req_status;
    ERROR_REASON_CODE error_reason_code; /* This is applicable only if request failed */
}METADATA_REQ_INFO;

/* Pending action structure */
typedef struct
    _PENDING_ACTION
    {
        STREAM_TYPE type;
        LOCATOR loc;
        XLONG speed;
        XPOSITION_OFFSET position_origin;
        XLONG position; /*this position is always with respect to beginning of the file*/
        ULONG position_mask;
#ifdef FEATURE_DATA_RETRIEVER
        DR_REQUEST_ID dr_request_id;
#endif
        METADATA_REQ_INFO md_req_info;
        XSTOP_MODE stop_mode;
        BOOLEAN is_fast_zap_tune;   /*@brief Tells if the new live tune is on fast channel zapping time out */
        BOOLEAN is_stop_mode_overriden;
        XULONG session_handle;      /* Current Tune requested handle. For MP use */
        CONTEXT_ID context_id;
        PLUGIN_TRANSITION_TYPE ptt; /* unified player plugin transition type */
    }TRANSITION_PARAMS;

typedef struct
    _ZAPPING_STATE
    {
        CHANNEL_ZAP_MODE  mode;
        ULONG             time_stamp; /* last processed channel change time stamp */
        LOCATOR           locator;
        XULONG            session_handle; /* Current Tune requested handle. For MP use */
    }ZAPPING_STATE;

/* Required Info for Transitions */
typedef struct
    _TRANSITION_DATA
    {
        TRANSITION_PARAMS           action;
        TRANSITION_STATE            state;
        TRANSITION_TYPE             type;
        TRANSITION_PENDING_MASK     pending_mask;
    }TRANSITION_DATA;

/* Streaming state structure - holds the stream state at any given point of time */
typedef struct
    _STREAMING_STATE
    {
        DECODER_DATA        decoder;
        TRANSITION_DATA     transition_data;
        ZAPPING_STATE       zapping_state;
    }STREAMING_STATE;

typedef struct _XTV_PVR_ENABLE_INFO
    {
        XBOOL enabled;
    XBOOL pending;
    XPVR_ENABLED_INFO enable_info;
    }XTV_PVR_ENABLE_INFO;


/* Global variables */

#if ((defined FEATURE_HYBRID_SERVICE_LIST) || ((defined FEATURE_OPEN_APP_SUPPORT) && (defined FEATURE_EPG_ADS)))
static BOOLEAN f_is_first_live_tune_initiated = FALSE;
#endif /*FEATURE_HYBRID_SERVICE_LIST || ((defined FEATURE_OPEN_APP_SUPPORT) && (defined FEATURE_EPG_ADS)))*/

static STREAMING_STATE  f_streaming_state[MAX_NUMBER_OF_CONTEXTS];

static STREAMING_STATE *f_streaming_state_ptr = &f_streaming_state[0];

static  PLAY_CONFIG_PARAM  f_playback_config;

static XTV_PVR_ENABLE_INFO f_pvr_enable_info = {0};

/* This the timer started when entered fast channel zapping mode */
static ULONG f_fastZapTimerId = INVALID_TIMER_ID;

static STREAM_EVENT f_last_stream_state_status[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};

static CONTEXT_ID f_fast_zap_tune_context_id = CONTEXT_ID_INVALID;

#ifdef FEATURE_CONTENT_STREAMING
static ContentStreamingStatusCallback f_stream_status_cb = NULL;
#endif /* FEATURE_CONTENT_STREAMING */

static TuneRequestHandlerEventCallback f_tune_request_event_callback = NULL;

#ifdef FEATURE_AMS
/* This the timer started when do channel zap to log Tuned Satellite info */
static ULONG f_AMSLiveTuneTimerId = INVALID_TIMER_ID;
#endif

/* Internal function prototypes */

static void UpdateLastStreamStateStatus(STREAM_TYPE streamType,
                        STREAM_STATE newStreamState, ULONG reason_code);

static XSTATUS HandleForEnablePVR(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *enable_info);

static void ProcessStreamTransition( _in_ TRANSITION_PENDING_MASK pending_tr_mask );

static XSTATUS
    HandleStreamNotifications( _in_ ULONG  event, _in_ void *payload, BOOLEAN is_propagate);

static XSTATUS
    ProcessPendingAction (_in_ BOOLEAN notify_app);

static XSTATUS
    PendingStartPlayBack(LOCATOR *xtv_locator, XULONG position, BOOLEAN notify_app);

static XSTATUS StartPlayBack(_in_ PLAYER_SESSION_START_PARAM *param, _in_ LOCATOR *xtv_locator);

static void
    UpdateLiveTransitionstateData(_in_ SERVICE_REF  service_ref ,_in_ LOCATOR  *locator,_in_ BOOLEAN is_fast_zap_tune, _in_ EPGE_TUNE_PARAM *tune_param);

static void
    HandleTimeStamp(_in_ TUNE_STATE *tune_state,_in_ ULONG ticks);

static XSTATUS
    HandleChannelZap(_in_ BOOLEAN same_service,_out_ BOOLEAN *is_fast_zap_tune,_out_ ULONG *ticks,_in_out_ EPGE_TUNE_PARAM *tune_param);

static void HandlePreLiveTuneSetup(void);

static BOOLEAN  CheckTunerConflict(XLOCATOR *src_locator,_in_ LOCATOR * locator,XULONG  * conflict_exists);

static BOOLEAN IsMetaDataQueryRequired(LOCATOR *locator);

static XSTATUS
    HandleTransition(_out_ TUNE_STATE *tune_state);

static XSTATUS
    HandleTransitionfromLive(XCONNECTION xconnection, _in_ TRANSITION_PARAMS *action);

static XSTATUS
    HandleTransitionFromPlayBackOrRBPB(_in_ XCONNECTION xconnection,_in_ BOOLEAN is_same_service);

static XSTATUS
    HandleTransitionfromNone(_in_ BOOLEAN is_primary);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static XSTATUS
 StartReviewBufferPlayBack(_in_ XLONG speed, XPOSITION_OFFSET position_origin, XLONG position);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
static STATUS
    NotifyConflict(XRCM_CONFLICT_HANDLE  conflict_handle);
#endif
static STREAMING_STATE* GetStreamStateReferenceFromContextID(_in_ CONTEXT_ID context_id);

static STREAMING_STATE* GetStreamStateReferenceFromXconn(_in_ XCONNECTION xconn);

static void
    DumpCurrentStreamState(void);

static BOOLEAN
    ValidateXconn( _in_ XCONNECTION xconnection);

static void
    UpdateCurrentTransitionType(_in_ BOOLEAN same_service);

static void
    SetTransitionRules(_in_ BOOLEAN is_primary);

static BOOLEAN IsValidPlaybackEvent(XPROGRAM_ID xprogram_id);

static PLAY_ERR_STATE GetPlayErrorStateFromCardErrorState(_in_ VIDEOGUARD_CARD_ERR_STATE sc_status);

/* Checks if the new service request to be tuned to is to be considered as the same service or not*/
static BOOLEAN
    IsSameServiceTuned(_in_ SERVICE_REF* service_ref, _in_ BOOLEAN force_tune);

/* Clear the transition data and CA related problems on stop decoder */

static void
    CleanNWPbConfigData(void);

static void
    ClearTransitionData(void);

#ifdef FEATURE_DATA_RETRIEVER
static XSTATUS GetPlaybackURL(_in_ LOCATOR *xtv_locator, _out_ XUCHAR *pb_uri);
#endif

/* prototypes for callback functions */
StreamPosHandler streamPosChangeCallback;

StreamStateHandler streamStateChangeCallback;

StreamSpeedHandler streamSpeedChangeCallback;

StreamTuneStateHandler streamTuneStateCallback;

StreamUpdateHandler streamUpdateCallback;

/* Start Timer for processing Live tune request */
static STATUS
    StartLiveTuneTimer(void);

/* Process the pending tune request after timeout */
static STATUS
    ProcessTuneTimerProc (_in_ TAG user_data);

/* Notifies the application when there is a change in stream state */
static void NotifyJava_StreamStateChange (_in_ STREAM_TYPE streamType,
    _in_ STREAM_STATE newStreamState,  _in_ ULONG reason_code, BOOLEAN is_propagate);

/* Notifies the application when there is a change in stream state */
static void
    NotifyJava_PlaybackPosChange (_in_ PLAYBACK_POSITION newPositionOffset, _in_ XLONG newPosition, _in_ LOCATOR *xtv_locator);

static void SetDecoderLocatorToLPS(void);

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
/* Notifies the Mediaplayer when there is a change in stream state */
static STATUS NotifyMP_StreamStateChange(_in_ STREAM_STATE newStreamState,_in_ ERROR_REASON_CODE reason_code);

/* Notifies the Mediaplayer when there is a change in stream speed */
static STATUS NotifyMP_StreamSpeedChange(_in_ LONG new_speed);

/* Notifies the Mediaplayer when there is a change in Tune state */
static STATUS NotifyMP_StreamTuneStateChange(_in_ TUNE_STATE tune_state);

static STATUS NotifyMP_PlaybackPosChange(
    MEDIAPLAYER_POSITION new_position_offset,
    LONG new_position, _in_ LOCATOR *xtv_locator);

static STATUS UpdateContentType(MEDIAPLAYER_NOTIFY_PAYLOAD *mp_notify_pl);

static STATUS GetSessionHandleFromXconn(_in_ XCONNECTION xconn, _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle);
#endif

/* Notifies the application when there is a change in stream speed*/
static void
    NotifyJava_StreamSpeedChange(_in_ STREAM_TYPE stream_type, _in_ LONG newSpeed);

/* Notifies the application when live tune is initiated */
static void
    NotifyJava_StreamTuneStateChange(_in_ TUNE_STATE tune_state);

/* Notifies the application when there is an update in the stream. */
static void
    NotifyJava_StreamUpdate( _in_ STREAM_TYPE stream_type, _in_ ULONG reason_code, BOOLEAN is_propagate);

static void ConfigureLiveVideoStopMode( PLAYER_SESSION_HANDLE handler,
                                                    PLAYER_STOP_MODE stop_mode);

static void ResetVideoStopMode(void);

static BOOLEAN IsValidPlaybackRequest(_in_ LOCATOR *xtv_event_locator);

static XSTATUS
    SetPlaybackConfigToXtv(_in_ XPVR_PLAY_PARAMS_HANDLE play_params_handle,
                               _in_ XULONG position, _in_ LOCATOR *xtv_locator, _in_ XLOCATOR *src_locator);


/* Checks if the given xtv event is currently being played. */
static BOOLEAN IsCurrentlyPlaying(_in_ LOCATOR *xtv_event_locator);

static ERROR_REASON_CODE
    ConvertXTVErrorReasonCodeToEngineCode(ULONG xtv_reason_code);

#ifdef ENABLE_MR_DVR_CLIENT
/* Used to update the last viewed position in MRDVR server for the
   current decoding content */
static STATUS UpdateLastViewedPosition(LONG lvp);

/* Used to update the event viewed status in MRDVR server for the
   current decoding content */
static STATUS UpdateRemoteEventViewedStatus(BOOLEAN is_viewed);

/* Used to update the event fully viewed status in MRDVR server for the
   current decoding content */
static STATUS UpdateRemoteEventFullyViewedStatus(BOOLEAN is_fully_viewed);
#endif

#ifdef FEATURE_DATA_RETRIEVER
static XSTATUS PrepareForNWPlayback(void);

static STATUS CreateDRRequestForPlaybackData(_in_ LOCATOR *locator);

static void DestroyPlaybackDRRequest(void);

static void STREAMSTATE_PlayBackResponseHandler(_in_ DR_RESPONSE *response);

static STATUS GetContextIdFromDRRequestId(_in_ DR_REQUEST_ID dr_request_id,
                                                _out_ CONTEXT_ID* context_id);
static void MapDRResponeToMDRequestErrorCode(_in_ DR_RESPONSE_STATUS response_status,
                                             _out_ ERROR_REASON_CODE *reason_code);
#endif

static BOOLEAN IsNetworkPlayback(void);

static STATUS UpdateContextInfo(_in_ CONTEXT_ID *context_id_list,
                                                    _in_ USHORT number_of_contexts);

static STATUS UpdateStreamStateReferenceFromContextID(_in_ CONTEXT_ID context_id);

static STATUS UpdateStreamStateReferenceFromXconn(_in_ XCONNECTION xconn);

static STATUS GetStreamingStateIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ UBYTE *streaming_state_index);

static ULONG GetErrorReasonCodeFromXstatus(_in_ XSTATUS xstatus);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static TRANSITION_PENDING_MASK GetPendingStatesForRBTransitions(void);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
static void EnableWatermarkingContent(_in_ XCONNECTION xconnection, _in_ BOOLEAN enable);
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */

static XSTATUS SetLvpUpdateTriggerOffset(XCONNECTION play_xconn);

static STATUS UpdateLVPOnXTVTrigger(_in_ ULONG xtv_param);

static STATUS HandleNotifyOffsetReachedEvent(_in_ ULONG handle, _in_ XCONNECTION xconn, _in_ ULONG xtv_event);

#ifdef FEATURE_CONTENT_STREAMING
static STATUS GetSessionHandleFromIPAddress(_in_ UBYTE *ip_address,
    _out_ PLAYER_SESSION_HANDLE *session_handle);

static STATUS GetRemoteDeviceInfoFromContextID(_in_ CONTEXT_ID context_id,
    _out_ REMOTE_CLIENT_INFO *remote_client_info);

static BOOLEAN IsStreamingActive(_in_ UBYTE *dev_ip);

static void UpdateTransitionData(_in_ PLAYER_SESSION_HANDLE session_handle,
    _in_ PL_REQUEST_START_CONTENT_STREAMING *payload);

static STATUS ProcessContentStreamingStartRequest(_in_ PL_REQUEST_START_CONTENT_STREAMING *payload);

static void UpdateTransitionData(_in_ PLAYER_SESSION_HANDLE session_handle,
    _in_ PL_REQUEST_START_CONTENT_STREAMING *payload);

static STATUS GetContextIDFromSessionHandle(_in_ PLAYER_SESSION_HANDLE session_handle,
        _out_ CONTEXT_ID *context_id);

static XSTATUS HandleSessionStopForContentStreaming(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionStartForContentStreaming(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static REMOTE_ACTION_ERROR MapUplayerErrorToCoreError(_in_ STATUS status);

#endif /* FEATURE_CONTENT_STREAMING */

/*New static function for Unified Player*/
static void GetLiveVideoStopMode(PLAYER_STOP_MODE *video_stop_mode);

static XSTATUS GetXconnFromPlayerSessionHandle(_in_ PLAYER_SESSION_HANDLE player_session_handle,
                                                            _out_ XCONNECTION *xconn);

static XSTATUS StartPlayerSession(_in_ PLAYER_SESSION_START_PARAM *start_param,
                                        PLAYER_SESSION_HANDLE *session_handle, XCONNECTION *xconnection);

static XSTATUS ConvertPlayerStatusToXstatus(_in_ STATUS player_status);

static void GetPlayerConfigurationForLive(_out_ PLAYER_SESSION_START_PARAM  *config_params);

static ERROR_REASON_CODE ConvertPlayerErrorCodeToEngineCode(_in_ PLAYER_ERROR_REASON    pl_reason);

static XSTATUS HandleSessionStart(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionStartForLive(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionStartForPlayback(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionStop(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionConfigured(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionStopForLive(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionConfiguredForLive(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionStopForPlayback(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                    _in_ XCONNECTION *xconn, BOOLEAN is_propagate);

static XSTATUS HandleSessionSpeed(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                    _in_ XCONNECTION *xconn);


static XSTATUS HandleSessionPosition(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn);

static XSTATUS HandleSessionPositionBeginning(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconn);

static XSTATUS HandleSessionPositionEnd(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn);


static XSTATUS HandleSessionPositionCurrent(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                    _in_ XCONNECTION *xconn);

static XSTATUS HandleSessionWarning(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn, BOOLEAN is_propagate);


static STATUS HandleSessionWarningForStream(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconn, _in_ BOOLEAN is_propagate);

static STATUS HandleSessionOffsetReached(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                    _in_ XCONNECTION *xconnection);

static STATUS HandleSessionBufferDepthExpired(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconnection);

static STATUS HandleSessionError(_in_ PLAYER_NOTIFY_PAYLOAD *payload);


static XSTATUS GetSpeed(_in_ PLAYER_SESSION_HANDLE session_handle, _out_ XLONG *speed);

static XSTATUS SetSpeed(_in_ PLAYER_SESSION_HANDLE session_handle, _in_ XLONG speed);


static XSTATUS SetPosition(_in_ PLAYER_SESSION_HANDLE session_handle, _in_ XPOSITION_OFFSET origin,
                                _in_ XLONG position_in_ms);

static XSTATUS GetPosition(_in_ PLAYER_SESSION_HANDLE session_handle,
                                _in_ PLAYER_OFFSET offset, _out_ XLONG *position);


static XSTATUS StopPlayerSession(_in_ PLAYER_SESSION_HANDLE handle,
                                        _in_ PLAYER_STOP_MODE stop_mode, _in_ LONG stop_reason);

static XSTATUS GetPlayerConfigurationForPlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                        _in_ XULONG position, _in_ LOCATOR *xtv_locator);

static void GetPlayerConfigurationForRBPlayback(_in_out_ PLAYER_SESSION_START_PARAM *param,
                                                         _in_ XPVR_RB_HANDLE rb_handle);

static XSTATUS GetPlayerConfigurationForRemotePlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                        _in_ XULONG position, _in_ LOCATOR *xtv_locator);

static XSTATUS GetPlayerConfigurationForLocalAndHomeNetworkPlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                        _in_ XULONG position, _in_ LOCATOR *xtv_locator);


static XSTATUS HandleUplayerNotifications(_in_ PLAYER_NOTIFY_PAYLOAD *payload, BOOLEAN is_propagate);


#if defined(FEATURE_NETWORK_LIVE_PAUSE_SUPPORT)||defined(FEATURE_DASH_LINEAR)
static void UpdatePluginTransitionType(_in_ LOCATOR *cur_loc,
    _in_ LOCATOR *new_loc, _out_ PLUGIN_TRANSITION_TYPE *ptt);
#endif
#ifdef FEATURE_NETWORK_LIVE_PAUSE_SUPPORT
static XSTATUS StartNetworkPlayBack(_in_ XCONNECTION xconnection, _in_ XLONG new_speed);
#endif /* FEATURE_NETWORK_LIVE_PAUSE_SUPPORT */


static void GetPlayerConfigurationForABRLinear(_out_ PLAYER_SESSION_START_PARAM *param);

#ifdef FEATURE_DASH_LINEAR
static void GetPlayerConfigurationForDASHLinear(_out_ PLAYER_SESSION_START_PARAM *param);
#endif

static void PopulatePlayerConfiguration(_in_out_ PLAYER_SESSION_START_PARAM *start_param);

static XSTATUS StopLivePlayerSession(_in_ PLAYER_STOP_MODE video_stop_mode);

static STATUS GetServiceDeliveryFromServiceLocator(_in_ LOCATOR *ser_loc,
    _out_ HYBRID_SERVICE_INFO *delivery_info);


#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static XSTATUS GetPlayerConfigurationForIPClientPlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                         _in_ LOCATOR *xtv_locator);
static XSTATUS PendingStartIpClientPlayBack(BOOLEAN notify_app);
#endif

#ifdef FEATURE_AMS
/* Common API to be moved out if required */
UBYTE STREAMSTATE_MapAPIToDVBDescriptorTag(UBYTE tag);

static STATUS StartAMSLiveTuneInfoTimer(void);

static STATUS ProcessAMSLiveTuneInfoTimerProc(_in_ TAG user_data);

#endif /*FEATURE_AMS*/


/*********************External Functions exposed*****************************/

/* Notification Registration Functions */

/* Registers the application for notification of change in playback position */
void
    ENGAPIStreamStateRegisterStreamPosHandler(_in_ StreamPosHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamPosHandler"));
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamPosHandler handler = %u",handler));
        streamPosChangeCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIStreamStateRegisterStreamPosHandler"));

        STREAM_MODULE_UNLOCK;
    }

/* Registers the application for notification of change in stream state and will also provide the reason for change */
void
    ENGAPIStreamStateRegisterStreamStateHandler(_in_ StreamStateHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamStateHandler"));
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamStateHandler handler = %u",handler));
        streamStateChangeCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIStreamStateRegisterStreamStateHandler"));

        STREAM_MODULE_UNLOCK;
    }

/* Registers the application for notification of change in playback speed */
void
    ENGAPIStreamStateRegisterStreamSpeedHandler(_in_ StreamSpeedHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamSpeedHandler"));
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamSpeedHandler handler = %u",handler));
        streamSpeedChangeCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIStreamStateRegisterStreamSpeedHandler"));

        STREAM_MODULE_UNLOCK;
    }

/* Registers the application for notification of live tune initiated */
void
    ENGAPIStreamStateRegisterStreamTuneStateHandler(_in_ StreamTuneStateHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamTuneStateHandler"));
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamTuneStateHandler called for handler = %u",handler));
        streamTuneStateCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIStreamStateRegisterStreamTuneStateHandler"));

        STREAM_MODULE_UNLOCK;
    }

/* Registers the application for notification of change in stream state like network timeout. */
void
    ENGAPIStreamStateRegisterStreamUpdateHandler(_in_ StreamUpdateHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamUpdateHandler"));
        EPGE_DBG(("ENGAPIStreamStateRegisterStreamUpdateHandler handler = %u",handler));
        streamUpdateCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIStreamStateRegisterStreamUpdateHandler"));

        STREAM_MODULE_UNLOCK;
    }

/* Registers the application for notification of change in stream state and will also provide the reason for change */
void ENGAPIStreamOffsetReachedHandler(_in_ StreamOffsetReachedHandler handler)
{
    EPGE_DBG(("ENGAPIStreamOffsetReachedHandler NOT SUPPORTED"));
}

XSTATUS ENGAPIStreamStateLiveTune(_in_ LOCATOR *locator,
    _out_ XULONG  *conflict_handle, _in_ BOOLEAN force_tune,
    _out_ TUNE_STATE *tune_state, _in_ BOOLEAN is_conversion_required, _in_ CONTEXT_ID context_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EPGE_TUNE_PARAM tune_param = {{0},0};

    if ((locator != NULL) && (conflict_handle != NULL) && (tune_state != NULL))
    {
        memcpy(&tune_param.locator, locator, sizeof(LOCATOR));
        SET_MP_SESSION_HANDLE(tune_param.session_handle = INVALID_PLAYER_SESSION_HANDLE);
        tune_param.context_id = context_id;
        tune_param.force_tune = force_tune;
        tune_param.is_conversion_required = is_conversion_required;
        tune_param.speed = PLAYER_IP_LIVE_SPEED_ILLEGAL;

        xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);

        *tune_state = tune_param.tune_state;
        *conflict_handle = tune_param.conflict_handle;

        EPGE_DBG(("ENGAPIStreamStateLiveTune : tune_state[%d] conflict_handle[%d]", *tune_state, *conflict_handle));
    }

    return xstatus;
}

XSTATUS ENGAPIStreamStateCheckTunerConflicts(_in_ EPGE_CONFLICT_PARAM * conflict_param)
{
    STATUS status = ERROR;
    SERVICE_REF service_ref = {0};
    XLOCATOR src_locator = {0};
    XSTATUS xstatus = XSTATUS_OK;
    XBOOL conflict_exists = XFALSE;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateCheckTunerConflicts"));

    EPGE_DBG(("ENGAPIStreamStateCheckTunerConflicts:  called for [service id ,ts id,network id]"
            "[%d %d %d ]", conflict_param->locator.loc.srv_ref.service_id,
            conflict_param->locator.loc.srv_ref.transport_stream_id,
            conflict_param->locator.loc.srv_ref.original_network_id));

    status= APPBASE_GetServiceReferenceFromLocator(&(conflict_param->locator), &service_ref);
    if(status == OK)
    {
        if(OK == APPBASE_GetSourceLocatorFromServiceRef(&service_ref, &src_locator,FALSE))
        {
            conflict_exists = CheckTunerConflict(&src_locator,&(conflict_param->locator),&(conflict_param->conflict_handle));
            EPGE_DBG(("ENGAPIStreamStateCheckTunerConflict: conflict_exists[%d]",conflict_exists));
            if(conflict_exists ==TRUE)
            {
                /* Clears the timer, if tune fails due to tuner conflict
                   during, live tune scenario */
                TRANSPORTSTREAM_ClearSignalLockTimer(conflict_param->context_id);
                /* tuner is not available */
                xstatus =XSTATUS_NOT_AVAILABLE;
#ifdef FEATURE_UPNP_MEDIARENDERER
                REMOTEAVTACTION_NotifyStreamErrors(
                    &(conflict_param->locator), STREAM_TYPE_LIVE, AVT_ERROR_TRANSPORT_LOCKED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
            }
        }
    }
    EPGE_DBG((" ENGAPIStreamStateCheckTunerConflicts return status = %d ",xstatus));
    EPGE_EXIT_DBG(("ENGAPIStreamStateCheckTunerConflicts"));
    return xstatus;
}

/* used to tune to the supplied service reference */
XSTATUS ENGAPIStreamStateLiveTuneEx(_in_out_ EPGE_TUNE_PARAM *tune_param)
{
    XLOCATOR src_locator;
    XBOOL same_service = XFALSE;
    SERVICE_REF service_ref = {0};
    XBOOL conflict_exists = XFALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN is_fast_zap_tune = FALSE;
    STATUS status = ERROR;
    USHORT primary_srv_index = 0;
    ULONG  ticks             = 0;
    LOCATOR *locator         = NULL;
    XULONG  *conflict_handle = NULL;
    TUNE_STATE *tune_state   = NULL;
    CONTEXT_ID context_id    = CONTEXT_ID_INVALID;
    BOOLEAN force_tune       = FALSE;
    BOOLEAN is_conversion_required = FALSE;
    FRONTEND_TYPE fe_type = INVALID_FRONTEND;
    FRONTEND_SUB_TYPE fe_sub_type = FRONTEND_SUB_TYPE_UNAVAILABLE;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateLiveTuneEx"));

    EPGE_IPC_MILESTONE_DBG(("IPCMSLS START 1 ENGAPIStreamStateLiveTuneEx"));
    if (NULL != tune_param)
    {
        locator = &tune_param->locator;
        conflict_handle = &tune_param->conflict_handle;
        force_tune = tune_param->force_tune;
        tune_state = &tune_param->tune_state;
        context_id = tune_param->context_id;
        is_conversion_required = tune_param->is_conversion_required;

        status = UpdateStreamStateReferenceFromContextID(context_id);
        if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
        {
            xstatus = SWAP_IN_PROGRESS;
            /* If swap is in progress, no tune request is entertained */
        }
        else if ((locator != NULL) && (conflict_handle != NULL) && (tune_state != NULL) &&
            (OK == status) && (NULL != f_streaming_state_ptr))
        {
            EPGE_DBG(("ENGAPIStreamStateLiveTuneEx: Live tune called for [service id ,ts id,network id]"
            "[%d %d %d ]  force_tune = %d context_id=%d", locator->loc.srv_ref.service_id,
            locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.original_network_id,force_tune, context_id));
            EPGE_CHANNEL_CHANGE_DBG(("CCA: ENGAPIStreamStateLiveTuneEx: Live tune called for service id = %d"
            ,locator->loc.srv_ref.service_id));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (IsEMSRequestedTuneToChannel( ))
            {
                EPGE_DBG(("Sending Message to EMS"));
                msg.msg_class =E_EMS_SRV_CLASS_TUNE_TO_CHANNEL;
                msg.type = E_EMS_SRV_MSG_CLASS_TYPE_TUNE_EX_START;
                msg.info.ems_tune_info.onid= locator->loc.srv_ref.original_network_id;
                msg.info.ems_tune_info.ts_id= locator->loc.srv_ref.transport_stream_id;
                msg.info.ems_tune_info.service_id= locator->loc.srv_ref.service_id;
                EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

            if ((is_conversion_required == TRUE) &&
                (TRUE ==SERVICEQUERY_IsHybridSecondaryService(locator, &primary_srv_index)))
            {
                status = SERVICEQUERY_GetPrimaryServiceLocatorAtIndex(locator, primary_srv_index);
                if (status != OK)
                {
                    EPGE_ERROR_DBG(("ENGAPIServiceQueryFindService: FAILED to get hybrid primary service locator"));
                }
            }

            /* Check if the tunning is allowed on that  service */
            APPBASE_GetServiceReferenceFromLocator(locator, &service_ref);


            status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(locator,
                &epg_serv_info);

            if(status == OK)
            {
                if (IS_IP_DELIVERY(epg_serv_info.hybrid_serv_info.delivery_type))
                {
                    fe_type = IP_FRONTEND;
#ifdef FEATURE_IP_ABR_STREAMING
                    fe_sub_type = FRONTEND_SUB_TYPE_ABR;
#endif
                }
#ifdef FEATURE_AUTO_STANDBY_REBOOT
                PMM_CachePseudoTunedChannel(epg_serv_info.actual_channel_num);
#endif
            }
            /*Reset the No signal timer on each tune call */
            TRANSPORTSTREAM_HandleLiveTune(fe_type, fe_sub_type, context_id);


            if(OK == APPBASE_GetSourceLocatorFromServiceRef(&service_ref, &src_locator,FALSE))
            {
                /*check if the tune is requested to same service or not */
            same_service = IsSameServiceTuned(&service_ref, force_tune);
            if(same_service == TRUE)
            {
                EPGE_ERROR_DBG(("ENGAPIStreamStateLiveTuneEx: Live tune requested to the same service"));

                if (f_streaming_state_ptr->decoder.cur_session_handle != INVALID_PLAYER_SESSION_HANDLE)
                {
                    /* Update the to mediaplayer with session handle only if valid */
                    if (OK != ENGAPIMEDIAPLAYERUpdateCurrentHandle(context_id, f_streaming_state_ptr->decoder.cur_session_handle))
                    {
                        EPGE_ERROR_DBG(("ENGAPIMEDIAPLAYERUpdateCurrentHandle: unable to update the current handle"));
                    }
                }
                else if (tune_param->session_handle != INVALID_PLAYER_SESSION_HANDLE)
                {
                    /* Update the mediaplayer with session handle into decoder info incase it is not updated
                       like the case of QML tuning to alling to the iApp Tuned service after iApp exit. */
                    EPGE_ERROR_DBG(("ENGAPIMEDIAPLAYERUpdateCurrentHandle: Update the current session handle"));
                    SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = tune_param->session_handle);
                }
            }

            /* Handle fast channel zap for tunning to the different channel */
            xstatus = HandleChannelZap(same_service,&is_fast_zap_tune,&ticks,tune_param);

            /* we're requesting a different service, let's attempt a channel tune */
            if((!same_service) && (f_streaming_state_ptr->zapping_state.mode != CHANNEL_ZAP_MODE_FAST_ZAP))
            {
                if(TRUE == STREAMSTATE_IsTuningAllowedOnGivenService(locator))
                {
                    /* Check imediate live tuner conflict*/
                    conflict_exists = CheckTunerConflict(&src_locator,locator,conflict_handle);
                    if(conflict_exists ==TRUE)
                    {
                        /* Clears the timer, if tune fails due to tuner conflict
                           during, live tune scenario */
                        TRANSPORTSTREAM_ClearSignalLockTimer(context_id);
                        /* tuner is not available */
                        xstatus =XSTATUS_NOT_AVAILABLE;

#ifdef FEATURE_UPNP_MEDIARENDERER
                        REMOTEAVTACTION_NotifyStreamErrors(
                            locator, STREAM_TYPE_LIVE, AVT_ERROR_TRANSPORT_LOCKED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                    }
                    else
                    {
                        /* Intialize the setting for the other modules before live tune init  */
                        HandlePreLiveTuneSetup();

                        /* Set the new LIVE transition information in f_streaming_state_ptr->transition_data.action  */
                            UpdateLiveTransitionstateData(service_ref ,locator,is_fast_zap_tune, tune_param);

                        xstatus = HandleTransition (tune_state);
                    }
                }
                else
                {
                    xstatus = ILLEGAL_FEATURE;
#ifdef FEATURE_UPNP_MEDIARENDERER
                    REMOTEAVTACTION_NotifyStreamErrors(
                        locator, STREAM_TYPE_LIVE, AVT_ERROR_ACTION_NOT_ALLOWED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                    EPGE_DBG((" ENGAPIStreamStateLiveTuneEx: ILLEGAL_FEATURE"));
                }
            }

            /*CQ-ULive00991702: Update the time stamp only when the tune state is initiated, pending or skipped*/

            HandleTimeStamp(tune_state,ticks);
            }
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (IsEMSRequestedTuneToChannel())
            {
                EPGE_DBG(("Sending Message to EMS"));
                memset(&msg, 0, sizeof(EMS_SRV_MSG));
                msg.msg_class =E_EMS_SRV_CLASS_TUNE_TO_CHANNEL;
                msg.type = E_EMS_SRV_MSG_CLASS_TYPE_TUNE_EX_COMPLETE;
                msg.info.ems_tune_info.stream_type= f_streaming_state_ptr->decoder.stream_type;
                msg.info.ems_tune_info.stream_state = f_streaming_state_ptr->decoder.stream_state;
                msg.info.ems_tune_info.context_id= context_id; /* Need to confirm whether context_id == tuner_id (using context_id to identify main or pip) */
                msg.info.ems_tune_info.tune_ex_status = (same_service)?XSTATUS_OK_NO_RETUNE:xstatus;
                msg.info.ems_tune_info.service_type = epg_serv_info.serv_type;
                msg.info.ems_tune_info.channel_num = epg_serv_info.actual_channel_num;
                msg.info.ems_tune_info.onid= locator->loc.srv_ref.original_network_id;
                msg.info.ems_tune_info.ts_id= locator->loc.srv_ref.transport_stream_id;
                msg.info.ems_tune_info.service_id= locator->loc.srv_ref.service_id;
                EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
        }
    }

#ifdef FEATURE_XTV_TWO_STEP_INIT
    DVBSIM_ResetPVRModeTimer();
    DVBSIM_EnablePVRModeEntry();
#endif

#ifdef FEATURE_MEDIA_GATEWAY
/*Enable services during manual tune call by EPG*/
    UPNPCLIENT_EnableServices();
#endif
    EPGE_CHANNEL_CHANGE_DBG((" CCA:  End of function ENGAPIStreamLiveTune status = %d ",xstatus));
    EPGE_DBG((" ENGAPIStreamStateLiveTuneEx return status = %d ",xstatus));
    DumpCurrentStreamState();
    EPGE_EXIT_DBG(("ENGAPIStreamStateLiveTuneEx"));

    STREAM_MODULE_UNLOCK;

    return xstatus;
}

/* used to start playback for the supplied xprogram identifier */
XSTATUS
    ENGAPIStreamStateStartPlayBack (_in_ CONTEXT_ID context_id,
        _in_ LOCATOR *xtv_event_locator, _in_ XULONG position,
            _out_ PLAY_ERR_STATE *play_err_state)
{
    EPGE_PLAYBACK_PARAM playback_param = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    if ((NULL != xtv_event_locator) && (NULL != play_err_state))
    {
        playback_param.session_handle = INVALID_PLAYER_SESSION_HANDLE;
        playback_param.context_id = context_id;
        memcpy(&playback_param.xtv_event_locator, xtv_event_locator, sizeof(LOCATOR));
        playback_param.position = position;
        xstatus = ENGAPIStreamStateStartPlayBackEx(&playback_param);

        *play_err_state = playback_param.play_err_state;
    }

    EPGE_DBG(("ENGAPIStreamStateStartPlayBack: Return Status = %u",xstatus));
    return xstatus;
}

/* used to start playback for the supplied xprogram identifier and session_handle*/
XSTATUS
    ENGAPIStreamStateStartPlayBackEx (EPGE_PLAYBACK_PARAM *playback_param)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    BOOLEAN same_event = FALSE;
    /*If FEATURE_HDD_EXTENDER_SUPPORT is not defined, 'is_content_available' should
    always be TRUE as the content for the event will always be present*/
    BOOLEAN is_content_available = TRUE;
    TUNE_STATE tune_state = TUNE_STATE_NONE;
    STATUS status = ERROR;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateStartPlayBackEx"));

    if (NULL != playback_param)
    {
        status = UpdateStreamStateReferenceFromContextID(playback_param->context_id);
        if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
        {
            xstatus = SWAP_IN_PROGRESS;
            /* If swap is in progress, no playback request is entertained */
        }
        else if ((IsValidPlaybackRequest(&playback_param->xtv_event_locator) == TRUE) && (OK == status))
        {
            EPGE_DBG((" ENGAPIStreamStateStartPlayBackEx for prog id = [%ld],\
                position = %ld ",playback_param->xtv_event_locator.loc.xtv_prog_id,playback_param->position));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            EPGE_DBG((" ENGAPIStreamStateStartPlayBackEx for content_identifier = [%s] \
                origin type: [%d]",playback_param->xtv_event_locator.content_identifier,
                playback_param->xtv_event_locator.origin_type));
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
            EPGE_DBG((" ENGAPIStreamStateStartPlayBackEx for origin type: [%d]",playback_param->xtv_event_locator.origin_type));

            same_event = IsCurrentlyPlaying(&playback_param->xtv_event_locator);

            /* CQ762335: Playback start should be requested even if the current stream state is in
            STARTING or STOPPING mode. */
            if (!same_event)
            {
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
                /*The below API should be called only for the Local origin events, because if the
                request for playback is for a Home Network disk event, this API will fail as
                the content for the event will be available on a remote disk */
                if (playback_param->xtv_event_locator.origin_type == ORIGIN_TYPE_LOCAL)
                {
                    is_content_available = ENGAPIXtvEimIsContentAvailable(&playback_param->xtv_event_locator);
                    EPGE_DBG(("ENGAPIStreamStateStartPlayBackEx: is_content_available = %d",is_content_available));
                }
#endif
                if (is_content_available == TRUE)
                {
#if defined(FEATURE_NETWORK_LIVE_PAUSE_SUPPORT) || defined(FEATURE_DASH_LINEAR)
                    UpdatePluginTransitionType(&f_streaming_state_ptr->decoder.loc, &playback_param->xtv_event_locator, &(f_streaming_state_ptr->transition_data.action.ptt));
#endif
                    /* Update transition action */
                    SET_MP_SESSION_HANDLE(f_streaming_state_ptr->transition_data.action.session_handle = playback_param->session_handle);
                    f_streaming_state_ptr->transition_data.action.type = STREAM_TYPE_PLAYBACK;
                    memcpy(&(f_streaming_state_ptr->transition_data.action.loc),
                                      &playback_param->xtv_event_locator, sizeof(LOCATOR));
                    f_streaming_state_ptr->transition_data.action.position = playback_param->position;

                #ifdef FEATURE_BISS
                        BISS_ClearBissDecodingServiceState();
                #endif /* FEATURE_BISS */

                    /* first trigger live transition */
                    xstatus = HandleTransition(&tune_state);

                    if (xstatus == XSTATUS_ASYNCHRONOUS)
                    {
                        xstatus = XSTATUS_OK;
                    }
                    else if (xstatus == XSTATUS_EHDD_NOT_ENABLED)
                    {
                          EPGE_DBG(("ENGAPIStreamStateStartPlayBackEx: XSTATUS_EHDD_NOT_ENABLED"));
                          playback_param->play_err_state = PLAY_ERR_EHDD_NOT_ENABLED;
                    }
                    else if (xstatus != XSTATUS_OK)
                    {
                          EPGE_DBG(("ENGAPIStreamStateStartPlayBackEx: Failed"));
                          playback_param->play_err_state = PLAY_ERR_PLAYBACK_FAILED;
                    }
                }
                /*Returning Playback error as content is not available in External HDD*/
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
                else
                {
                    xstatus = XSTATUS_ERROR;
                    playback_param->play_err_state = PLAY_ERR_CONTENT_NOT_AVAILABLE;
                    EPGE_DBG(("ENGAPIStreamStateStartPlayBackEx: Content is not available in disk"));
                }
#endif
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamStateStartPlayBackEx: Failed to start playback as there is a pending request for PB"));
            }
        }
        else
       {
            EPGE_ERROR_DBG(("ENGAPIStreamStateStartPlayBackEx: Playback is not initiated as it is an invalid request."));
            playback_param->play_err_state = EVENT_NOT_STARTED;

#ifdef FEATURE_UPNP_MEDIARENDERER
            /* To Do: If it requires any handling in REMOTEAVTACTION module
               for LOCATOR changes. */
            REMOTEAVTACTION_NotifyStreamErrors(
                                &playback_param->xtv_event_locator, STREAM_TYPE_PLAYBACK,
                                AVT_ERROR_ACTION_NOT_ALLOWED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
        }

    }

    EPGE_DBG(("ENGAPIStreamStateStartPlayBackEx: Return Status = %u",xstatus));
    EPGE_EXIT_DBG((" ENGAPIStreamStateStartPlayBackEx"));
    DumpCurrentStreamState();

    STREAM_MODULE_UNLOCK;

    return xstatus;
}

/*Playback parameters needs to be configured by EPG */
XSTATUS
    ENGAPIStreamStateStartConfiguredPlayBack (_in_ CONTEXT_ID context_id,
        _in_ PLAY_CONFIG_PARAM *playback_config_param, _out_ PLAY_ERR_STATE *play_err_state)
    {
        XSTATUS          xstatus = XSTATUS_ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateStartConfiguredPlayBack"));

        if (NULL != playback_config_param && NULL != play_err_state)
        {
            EPGE_DBG(("ENGAPIStreamStateStartConfiguredPlayBack: speed = %u,offset = %u,position = %u,xprog_id = %ld,preview_mode = %d", \
            playback_config_param->speed,playback_config_param->offset,playback_config_param->position, \
            playback_config_param->pb_locator.loc.xtv_prog_id,playback_config_param->preview_mode));
            EPGE_DBG(("ENGAPIStreamStateStartConfiguredPlayBack: origin_type = %ld",  playback_config_param->pb_locator.origin_type));

            /* If event is in start guard time and part of review buffer,
             * xtv will fail to playback that event. In this case,Engine should
             * validate and throw the error to application.
             */
            if(VALID_SPEED(playback_config_param->speed))
            {
                f_playback_config.offset = playback_config_param->offset;
                f_playback_config.position = playback_config_param->position;
                f_playback_config.speed = playback_config_param->speed;
                f_playback_config.preview_mode= playback_config_param->preview_mode;
                f_playback_config.led_mode = playback_config_param->led_mode;
                f_playback_config.pb_locator = playback_config_param->pb_locator;
                f_playback_config.valid_session = TRUE;
                f_playback_config.config_mask = playback_config_param->config_mask;
                f_playback_config.is_catchup = playback_config_param->is_catchup;

#ifdef FEATURE_DRM_ABR_VOD
                f_playback_config.extra_pb_info.fecm.length =
                    playback_config_param->extra_pb_info.fecm.length;
                f_playback_config.extra_pb_info.fecm.data=
                    playback_config_param->extra_pb_info.fecm.data;
                f_playback_config.extra_pb_info.offer_id =
                    playback_config_param->extra_pb_info.offer_id;
                f_playback_config.extra_pb_info.encryption_scheme =
                    playback_config_param->extra_pb_info.encryption_scheme;

                if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_CATALOG_ID_MASK)) {
                f_playback_config.extra_pb_info.catalog_id =
                playback_config_param->extra_pb_info.catalog_id;
                }
#endif

                xstatus =
                       ENGAPIStreamStateStartPlayBack(context_id,
                            &playback_config_param->pb_locator,
                            playback_config_param->position, play_err_state);

                if(*play_err_state == EVENT_NOT_STARTED)
                {
                    f_playback_config.valid_session = FALSE;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIStreamStateStartConfiguredPlayBack: Invalid speed = %u",playback_config_param->speed));
            }
        }

        EPGE_DBG(("ENGAPIStreamStateStartConfiguredPlayBack: Return Status = %u",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamStateStartConfiguredPlayBack"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS ENGAPIStreamStateGetCachedNWEventInfo(
                           _in_ LOCATOR *locator,
                           _out_ NW_EVENT_CACHE* event_info)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_MR_DVR_CLIENT
        STATUS status = ERROR;
        BOOLEAN same_loc = FALSE;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#endif
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCachedNWEventInfo  "));

#ifdef FEATURE_MR_DVR_CLIENT

        if (locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
        status = ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            status = UpdateStreamStateReferenceFromContextID(context_id);
        }
        if ((event_info != NULL) && (locator != NULL) && (OK == status))
        {
            status = ENGAPIAppBaseEqualLocator(locator,
                  &(f_streaming_state_ptr->decoder.loc), &same_loc);

                if ((status == OK) && (same_loc == TRUE) &&
                        (f_streaming_state_ptr->decoder.nw_event_cache.is_valid == TRUE))
            {
                EPGE_DBG(("ENGAPIStreamStateGetCachedNWEventInfo Getting from decoder data"));
                    memcpy(event_info,&f_streaming_state_ptr->decoder.nw_event_cache,sizeof(NW_EVENT_CACHE));
                    xstatus = XSTATUS_OK;
                }
            }
        }
#endif/*FEATURE_MR_DVR_CLIENT*/

        EPGE_DBG(("ENGAPIStreamStateGetCachedNWEventInfo xstatus: [%d] ", xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamStateGetCachedNWEventInfo"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS ENGAPIStreamStateCatchLive(_in_ CONTEXT_ID context_id, _out_ XULONG * conflict_handle)
{
    return ENGAPIStreamStateCatchLiveEx(INVALID_PLAYER_SESSION_HANDLE, context_id, conflict_handle);
}

XSTATUS ENGAPIStreamStateCatchLiveEx(_in_ XULONG session_handle, _in_ CONTEXT_ID context_id, _out_ XULONG * conflict_handle)
{
    XSTATUS         xstatus    = XSTATUS_ERROR;
    STATUS          status     = ERROR;
    EPGE_TUNE_PARAM tune_param = {{0},0};

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateCatchLive"));

    status = UpdateStreamStateReferenceFromContextID(context_id);
    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if ((OK == status) && (NULL != f_streaming_state_ptr))
    {
        EPGE_DBG(("ENGAPIStreamStateCatchLive: current decoder stream_type = [%d]"
                "transition_type = [%d]",f_streaming_state_ptr->decoder.stream_type,
            f_streaming_state_ptr->transition_data.type));

        if(IS_RB_PLAYBACK_RUNNING())
        {
            if (f_streaming_state_ptr->transition_data.type != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
            {
                xstatus = ENGAPIStreamStateGetServiceLocator(f_streaming_state_ptr->decoder.xconn, &(tune_param.locator));
                if (xstatus == XSTATUS_OK)
                {
                    SET_MP_SESSION_HANDLE(tune_param.session_handle = session_handle);
                    tune_param.context_id = context_id;
                    tune_param.force_tune = FALSE;
                    tune_param.is_conversion_required = FALSE;
                    tune_param.speed = PLAYER_IP_LIVE_SPEED_ILLEGAL;

                    xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);

                    if( conflict_handle != NULL )
                    {
                        *conflict_handle = tune_param.conflict_handle;
                    }
                }
            }
            else
            {
                xstatus = XSTATUS_OK;
                EPGE_DBG(("ENGAPIStreamStateCatchLive: ENGAPIStreamStateLiveTune() request is already processed"));
            }
        }
    }
    EPGE_DBG(("ENGAPIStreamStateCatchLive: Return Status = %u",xstatus));
    EPGE_EXIT_DBG((" ENGAPIStreamStateCatchLive"));

    STREAM_MODULE_UNLOCK;

    return xstatus;
}


/* used to stop whatever is current showing whether playback (including live
pause) or live.*/
XSTATUS
    ENGAPIStreamStateStopDecoder(void)
    {
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        XSTATUS xstatus = XSTATUS_ERROR;

        STREAM_MODULE_LOCK;
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            xstatus = ENGAPIStreamStateStopDecoderEx(context_id);
        }
        STREAM_MODULE_UNLOCK;

        return xstatus;
    }


/* used to update the prev_session_handle to session of prev tune initiated by EPG,
if prev_session_handle is invalid , this is for scenario, where current tune was not done via mediaplayer*/
XSTATUS
    ENGAPIStreamStateStopDecoderUpdateMPInfo( _in_ CONTEXT_ID context_id, _in_ XULONG session_handle)
    {
        XSTATUS     xstatus = XSTATUS_ERROR;
        STATUS      status  = ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateStopDecoderUpdateMPInfo"));

        xstatus = ENGAPIStreamStateStopDecoderEx(context_id);
        status = UpdateStreamStateReferenceFromContextID(context_id);

        if ((OK == status) && (NULL != f_streaming_state_ptr) &&
            (f_streaming_state_ptr->decoder.prev_session_handle == INVALID_PLAYER_SESSION_HANDLE))
        {
            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = session_handle);
        }

        EPGE_EXIT_DBG(("ENGAPIStreamStateStopDecoderUpdateMPInfo"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS ENGAPIStreamStateStopDecoderEx(CONTEXT_ID context_id)
    {
            XSTATUS      xstatus = XSTATUS_ERROR;
            STREAM_TYPE  stream_type = STREAM_TYPE_NONE;
            STATUS status = ERROR;
            BOOLEAN is_primary = FALSE;
            PLAYER_STOP_MODE video_stop_mode = PLAYER_STOP_MODE_DEFAULT;
            OPERATING_MODES mode = NORMAL_MODE;

            STREAM_MODULE_LOCK;

            EPGE_ENTRY_DBG(("ENGAPIStreamStateStopDecoderEx"));

            status = UpdateStreamStateReferenceFromContextID(context_id);

            if ((OK == status) && (NULL != f_streaming_state_ptr))
            {
                stream_type = f_streaming_state_ptr->decoder.stream_type;

                EPGE_DBG(("ENGAPIStreamStateStopDecoderEx: stopping the current stream type = %d",stream_type));

                /*Stop the fast channel zapping timer and reset the fast channel mode to none.
                If the timer is not cleared on timer expiry it will tune to the cached fast channel zap channel.*/
                memset (&f_streaming_state_ptr->zapping_state, 0, sizeof(ZAPPING_STATE));
                f_streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_NONE;
                if(f_fastZapTimerId != INVALID_TIMER_ID)
                {
                    /* Clear the current timer if it is not expired */
                    TIMERUTIL_StopTimer(f_fastZapTimerId);
                    f_fastZapTimerId = INVALID_TIMER_ID;
                }

                /* CQ762335: Process stop request only if the stream is running */
                if(IS_LIVE_RUNNING())
                {
                    xstatus = XSTATUS_OK;
                    if ((OK == ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary))
                                        && (TRUE == is_primary))
                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                         xstatus = XTVREVIEWBUFFER_HandleStopDecoding(stream_type);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                        EPGE_DBG(("ENGAPIStreamStateStopDecoderEx: XTVREVIEWBUFFER_HandleStopDecoding xstatus = %d",xstatus));
                    }
                    if (XSTATUS_ASYNCHRONOUS == xstatus)
                    {
                       /* Core will be posting Eit PF notifications only for primary context at present
                          Need to ensure this when core posts for secondary context as well. */
                        /*For Media Gateway Client -
                            PF subtable shall be created via add supplementary section on PF response from GW
                            On xconn destroy it shall be removed.
                            Enable/disable service for EIT PF not required*/
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
                        DVBSIM_DisableEitService(&f_streaming_state_ptr->decoder.loc.loc.srv_ref, EIT_PF);
#endif
                        memset (&f_streaming_state_ptr->transition_data.action, 0, sizeof(TRANSITION_PARAMS));
                        SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_STOP);
                        f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
                        xstatus = XSTATUS_OK;
                    }
                    else if (XSTATUS_OK == xstatus)
                    {
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
                        if((CLIENT_PureInteractiveExitExtension() == TRUE) && (ENGAPIStatesGetApplicationType() != A_ITV))
                        {
                            /* While going to standby, the last epg service should not be set. This is done to tune back
                               to the previously tuned service on exit of standby and pressing back key on the current tuned
                               service on itv scenarios. */
                            APIGetStandby(&mode);
                            if(f_streaming_state_ptr->decoder.loc.loc_type == LOCATOR_TYPE_DVB_SERVICE && mode != STANDBY_MODE)
                            {
                                ENGAPIAppStateSetLastEPGServiceViewed(&f_streaming_state_ptr->decoder.loc);
                            }
                        }
#endif
                        GetLiveVideoStopMode(&video_stop_mode);
                        xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                                        video_stop_mode, PLAYER_ERROR_REASON_OK);

                        EPGE_DBG(("ENGAPIStreamStateStopDecoderEx: StopPlayerSession xstatus[%d]",xstatus));
                        if(xstatus == XSTATUS_OK)
                        {
                          /* Clear the current decoder info */
                          f_streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                          f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
                          SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                          SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);
                          ClearTransitionData();
                        }
                        else
                        {
                            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                            EPGE_FATAL_DBG(("ENGAPIStreamStateStopDecoderEx : Stream failed to stop"));
                        }
                    }
                }
                else if(IS_PLAYBACK_RUNNING() || IS_RB_PLAYBACK_RUNNING())
                {
#ifdef ENABLE_MR_DVR_CLIENT
                    UpdateLastViewedPosition(0);
                    /*Clearing network cache information*/
                    memset(&f_streaming_state_ptr->decoder.nw_event_cache,0,sizeof(NW_EVENT_CACHE));
#endif

                    xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                                f_streaming_state_ptr->transition_data.action.stop_mode,
                                                PLAYER_ERROR_REASON_OK);
                    EPGE_DBG(("ENGAPIStreamStateStopDecoder: StopPlayerSession status %d",xstatus));

                    if( xstatus == XSTATUS_OK)
                    {
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                        xstatus = XTVREVIEWBUFFER_HandleStopDecoding(stream_type);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                        ClearTransitionData();
                        SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_PLAYBACK_STOP);
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                        if (XSTATUS_ASYNCHRONOUS == xstatus)
                        {
                          SET_PENDING_TRANSITION(GetPendingStatesForRBTransitions());
                          xstatus = XSTATUS_OK;
                        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                        EnableWatermarkingContent(f_streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
                    }
                    else
                    {
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                        EPGE_FATAL_DBG(("ENGAPIStreamStateStopDecoderEx : Stream failed to stop"));
                    }
                    ResetVideoStopMode();
                }
                else
                {
                    /* CQ762335: If stream stop request is already made.
                       xstatus is set to XSTATUS_OK, to avoid throwing exception to application*/
                    ClearTransitionData();
                    xstatus = XSTATUS_OK;
                }

                EPGE_DBG(("ENGAPIStreamStateStopDecoder: return status = %d , f_streaming_state_ptr->transition_data.state = %d transition_pending_mask = 0x%x ",
                    xstatus, f_streaming_state_ptr->transition_data.state, f_streaming_state_ptr->transition_data.pending_mask));

            }
            EPGE_EXIT_DBG(("ENGAPIStreamStateStopDecoderEx"));

            STREAM_MODULE_UNLOCK;

            return xstatus;
        }

/* Sets the video stop mode with a given valid xconnection */
XSTATUS
    ENGAPIStreamStateSetVideoStopMode(_in_ XCONNECTION xconnection,
                                            _in_ VIDEO_STOP_MODES mode)
    {
        XSTATUS  xstatus  =   XSTATUS_OK;
        STATUS status = ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateSetVideoStopMode"));
        EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode mode = %ld",mode));

        status = UpdateStreamStateReferenceFromXconn(xconnection);

        if ((OK == status) && (NULL != f_streaming_state_ptr) &&
            (f_streaming_state_ptr->decoder.xconn != XCONNECTION_INVALID))
        {
            if(mode == FZ_DEFAULT)
            {
               mode = (ULONG)CLIENT_GetVideoStopMode();
            }
            f_streaming_state_ptr->transition_data.action.is_stop_mode_overriden = TRUE;
            switch(mode)
            {
                  case FZ_FRAME:
                    f_streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_FREEZE;
                    break;

                  case FZ_BLACK:
                    f_streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_BLACK;
                    break;

                  case FZ_DEFAULT:
                    f_streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_DEFAULT;
                    break;

                  default:
                    f_streaming_state_ptr->transition_data.action.is_stop_mode_overriden = FALSE;
                    xstatus = XSTATUS_ERROR;
                    break;
            }
            EPGE_DBG((" ENGAPIStreamStateSetVideoStopMode xstatus = %d",xstatus));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            EPGE_ERROR_DBG((" ENGAPIStreamStateSetVideoStopMode Current Decoder xconn is invalid"));
        }
        EPGE_EXIT_DBG(("ENGAPIStreamStateSetVideoStopMode"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

/* used to set the playback speed of the stream identified by the supplied xconnection */
XSTATUS ENGAPIStreamStateSetSpeed( _in_ XCONNECTION xconnection,
            _in_ XLONG new_speed, _out_ PLAY_ERR_STATE *play_err_state)
{
    XSTATUS         xstatus = XSTATUS_ERROR;
    VIDEOGUARD_CARD_ERR_STATE  card_err_status = VIDEOGUARD_CARD_ERR_STATE_NONE;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    XPVR_XCON_INFO   xconn_info = {0};
    STATUS status = ERROR;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateSetSpeed"));

    status = UpdateStreamStateReferenceFromXconn(xconnection);
    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if(VALID_SPEED(new_speed) && (play_err_state != NULL) &&
        (OK == status) && (NULL != f_streaming_state_ptr))
    {
        stream_type = f_streaming_state_ptr->decoder.stream_type;
        *play_err_state = PLAY_ERR_STATE_NONE;
        if(CLIENT_IsXtvSupportReqInCardlessOp() == TRUE)
        {
            VIDEOGUARD_GetCardErrorStatus(&card_err_status);
            *play_err_state = GetPlayErrorStateFromCardErrorState(card_err_status);
        }

        EPGE_DBG(("ENGAPIStreamStateSetSpeed: play_err_state = %d",*play_err_state));

        if((*play_err_state == PLAY_ERR_STATE_NONE) && IS_STREAM_RUNNING())
        {
            EPGE_DBG(("ENGAPIStreamStateSetSpeed: new_speed = %ld,xconnection = %ld ",new_speed,xconnection));
            if ((stream_type == STREAM_TYPE_PLAYBACK) || ( stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                xstatus = SetSpeed(f_streaming_state_ptr->decoder.uplayer_data.session_handle, (XLONG)new_speed);

               if(xstatus == XSTATUS_OK && VALID_REWIND_SPEED(new_speed) && (stream_type == STREAM_TYPE_PLAYBACK))
               {
                 /* Update fully viewed status for both remote and local content. */
                 if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
                 {
                   if(XPVR_GetXconnInfo ((XCONNECTION)xconnection, &xconn_info) == XSTATUS_OK)
                   {
                     if (XSTATUS_OK == XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID(xconn_info.prog_id,FALSE))
                     {
                       EPGE_DBG(("ENGAPIStreamSetSpeed:XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID success"));
                     }
                     else
                     {
                       EPGE_DBG(("ENGAPIStreamSetSpeed:XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID failed!!!"));
                     }
                   }
                 }
#ifdef ENABLE_MR_DVR_CLIENT
                 else if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
                 {
                    if (UpdateRemoteEventFullyViewedStatus(FALSE) != OK)
                    {
                        xstatus = XSTATUS_ERROR;
                    }
                 }
#endif
               }
            }
            else if(stream_type == STREAM_TYPE_LIVE)
            {
                /* ULive01302286: There is no Recording support for OTT service,
                Engine is not expected to start RB on OTT service instead should be using live set speed APIs of XTV*/
                if (STREAMSTATE_ISTunedToIPService(xconnection))
                 {
                      xstatus = SetSpeed(f_streaming_state_ptr->decoder.uplayer_data.session_handle, (XLONG)new_speed);

                      EPGE_DBG(("ENGAPIStreamStateSetSpeed: new_speed = %ld,xconnection = %ld,xstatus = %d",new_speed,xconnection,xstatus));
                 }
                 else
                 {
                     /* For NON OTT service RB should start normally */
#ifdef FEATURE_NETWORK_LIVE_PAUSE_SUPPORT
                    xstatus = StartNetworkPlayBack(xconnection, new_speed);
#elif (defined(EPGENGINE_CONFIG_ENABLE_RB_SUPPORT) || defined(EPGENGINE_CONFIG_ENABLE_IPC_RB))
                    xstatus = StartReviewBufferPlayBack( new_speed, XPOSITION_OFFSET_END, 0);
#endif /* defined (FEATURE_XTV_TWO_STEP_INIT) && defined (FEATURE_NETWORK_LIVE_PAUSE_SUPPORT) */
                    EPGE_DBG(("ENGAPIStreamStateSetSpeed: new_speed = %ld,Status = %d",new_speed,xstatus));
                 }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateSetSpeed: Failed to set speed"));
        }
    }
    EPGE_DBG(("ENGAPIStreamStateSetSpeed return Status = %d,new_speed = %u",xstatus,new_speed));
    EPGE_EXIT_DBG(("ENGAPIStreamStateSetSpeed"));

    STREAM_MODULE_UNLOCK;

    return xstatus;
}

/* used to set the position of the playback idenitifed by the supplied xconnection. note the
position is relative to the offset which can be either the beginning, current or end of the
playback. the new position should be supplied in milliseconds.
*/
XSTATUS
    ENGAPIStreamStateSetPlayPosition(_in_ XCONNECTION xconnection,
                    _in_ XPOSITION_OFFSET position_offset, _in_ XLONG position)
    {
        XSTATUS       xstatus = XSTATUS_ERROR;
        STREAM_TYPE   stream_type = STREAM_TYPE_NONE;
        XPVR_XCON_INFO   xconn_info = {0};

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateSetPlayPosition"));

        EPGE_DBG(("ENGAPIStreamStateSetPlayPosition position = %ld,position_offset= %d",position,position_offset));

        if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
        {
            xstatus = SWAP_IN_PROGRESS;
        }
        else if ((OK == UpdateStreamStateReferenceFromXconn(xconnection)) && IS_STREAM_RUNNING())
        {
            stream_type = f_streaming_state_ptr->decoder.stream_type;
            if (stream_type & (STREAM_TYPE_PLAYBACK | STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                /* ULive00885522 : 15 minute jump was not happening during RB Playback.
            position has to be adjusted for RB Playback. */
                /* In MRDVR file cut wont happen as its playing the streaming content */
                if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
                {
                    xstatus = XPVR_GetXconnInfo (xconnection, &xconn_info);
                    if (( xstatus == XSTATUS_OK) && (position_offset == XPOSITION_OFFSET_START))
                    {
                         position += xconn_info.file_cut_position ;
                    }
                }
                xstatus = SetPosition(f_streaming_state_ptr->decoder.uplayer_data.session_handle, position_offset, position);
            }
            else if (stream_type & STREAM_TYPE_LIVE)
            {
                /* ULive01302286: There is no Recording support for OTT service,
                Engine is not expected to start RB on OTT service instead should be using live set position APIs of XTV*/
                if (STREAMSTATE_ISTunedToIPService(xconnection))
                 {
                      xstatus = SetPosition(f_streaming_state_ptr->decoder.uplayer_data.session_handle, position_offset, position);
                      EPGE_DBG(("ENGAPIStreamStateSetPlayPosition: position = %ld,position_offset = %d,xconnection = %ld,xstatus = %d",position,position_offset,xconnection,xstatus));
                 }
                 else
                 {
                     /* For NON OTT service RB should start normally */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                     xstatus = StartReviewBufferPlayBack(PVR_SPEED_PLAY, position_offset, position);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                     EPGE_DBG(("ENGAPIStreamStateSetPlayPosition: position = %ld,position_offset = %d,Status = %d",position,position_offset,xstatus));
                 }
            }
        }

        EPGE_DBG(("ENGAPIStreamStateSetPlayPosition return Status = %d",xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamStateSetPlayPosition"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }


XSTATUS ENGAPIStreamStateGetSpeed(_in_ XCONNECTION xconnection, _out_ LONG *speed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetSpeed"));
        EPGE_DBG(("ENGAPIStreamStateGetSpeed xconn = %ld",xconnection));

#if defined (FEATURE_XTV_TWO_STEP_INIT) && !defined (FEATURE_MR_DVR_CLIENT) && !defined (FEATURE_NETWORK_LIVE_PAUSE_SUPPORT)
        if(SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
        {
            status = UpdateStreamStateReferenceFromXconn(xconnection);
            if ((OK == status) && (NULL != f_streaming_state_ptr))
            {
                xstatus = GetSpeed(f_streaming_state_ptr->decoder.uplayer_data.session_handle, speed);
            }
        }
        EPGE_DBG(("ENGAPIStreamStateGetSpeed return Status = %d,speed = %ld",xstatus,*speed));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetSpeed"));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetPlayPosition"));
        EPGE_DBG(("ENGAPIStreamStateGetPlayPosition xconn = %ld",xconnection));

        status = UpdateStreamStateReferenceFromXconn(xconnection);
        if ((OK == status) && (NULL != f_streaming_state_ptr))
        {
            if(GetPosition(f_streaming_state_ptr->decoder.uplayer_data.session_handle, PLAYER_OFFSET_BEGINNING, position) == XSTATUS_OK)
            {
                *position = STREAM_AdjustPlayPosition(xconnection, *position);
            }
        }
        EPGE_DBG(("ENGAPIStreamStateGetPlayPosition position = %ld",*position));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetPlayPosition "));
        return XSTATUS_OK;
    }

XSTATUS
    ENGAPIStreamStateGetPlayPositionEX(_in_ XCONNECTION xconnection,_in_ XPOSITION_OFFSET position_offset, _out_ LONG *position)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetPlayPositionEX"));
        EPGE_DBG(("ENGAPIStreamStateGetPlayPositionEX xconn = %ld",xconnection));

        status = UpdateStreamStateReferenceFromXconn(xconnection);
        if ((OK == status) && (NULL != f_streaming_state_ptr))
        {
            if(GetPosition(f_streaming_state_ptr->decoder.uplayer_data.session_handle, position_offset, position) == XSTATUS_OK)
            {
                *position = STREAM_AdjustPlayPosition(xconnection, *position);
            }
        }
        EPGE_DBG(("ENGAPIStreamStateGetPlayPositionEX position = %ld",*position));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetPlayPositionEX "));
        return XSTATUS_OK;
    }

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
XSTATUS ENGAPIstreamStateGetIPCRBDuration(ULONG *real_duration)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS  pl_status = PLAYER_STATUS_ERROR;
    EPGE_ENTRY_DBG(("ENGAPIstreamStateGetIPCRBDuration"));

    /* for IPclient realduration works only in case of RB, TBD  for recorded playback */

    if(f_streaming_state_ptr!=NULL&&\
    ((f_streaming_state_ptr->decoder.stream_type==STREAM_TYPE_REVIEWBUFFER_PLAYBACK)||\
    (f_streaming_state_ptr->decoder.stream_type==STREAM_TYPE_LIVE)))
    {
        pl_status = PLAYER_GetDuration(f_streaming_state_ptr->decoder.uplayer_data.session_handle,real_duration);
        xstatus = ConvertPlayerStatusToXstatus(pl_status);
     }
    EPGE_EXIT_DBG(("ENGAPIstreamStateGetIPCRBDuration"));
    return xstatus;
}
#endif
#ifdef FEATURE_MEDIA_GATEWAY
XSTATUS ENGAPIStreamstateCompareLiveLocWithRBLoc(CONTEXT_ID context_id)
{
    STREAMING_STATE *streaming_state_ptr = NULL;
    XSTATUS   xstatus = XSTATUS_ERROR;
    XLOCATOR  xlocator = {0};
    XBOOL valid_event_id = XFALSE;
    MW_EVENT_REF mw_event_ref = {0};

    streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

    if(NULL == streaming_state_ptr)
    {
        EPGE_DBG (("GetStreamStateReference failed"));
        xstatus = XSTATUS_ERROR;
    }

    XTVREVIEWBUFFER_GetRBXLocator(&xlocator);
    xstatus = XMW_LOCATOR_ReadEvent(&xlocator,&valid_event_id,&mw_event_ref);

    EPGE_DBG(("serviceId[%x][%x] Org.NetworkId[%x][%x] Transp.StrmId[%x][%x]"
            ,streaming_state_ptr->decoder.loc.loc.srv_ref.service_id
            ,mw_event_ref.service_id
            ,streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id
            ,mw_event_ref.original_network_id
            ,streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id
            ,mw_event_ref.transport_stream_id));

    if((XSTATUS_OK==xstatus)&&(streaming_state_ptr->decoder.loc.loc.srv_ref.service_id == mw_event_ref.service_id) && \
        (streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id == mw_event_ref.original_network_id) &&\
        (streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id == mw_event_ref.transport_stream_id))
    {
        EPGE_DBG (("Locator Comparision Success"));
        xstatus = XSTATUS_OK;
    }
    else
    {
        EPGE_DBG (("Locator Comparision Failed"));
    }
    return xstatus;
}
#endif
   XSTATUS
    ENGAPIStreamStateGetPausedReason(_in_ CONTEXT_ID context_id, _out_ PLAYBACK_POSITION * reason)
    {

        XSTATUS   xstatus = XSTATUS_ERROR;
        STATUS  status = ERROR;
        STREAM_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetPausedReason"));

        status = UpdateStreamStateReferenceFromContextID(context_id);

        if((OK == status) && (NULL != f_streaming_state_ptr) && (NULL != reason))
        {
            if((IS_PLAYBACK_RUNNING() || IS_RB_PLAYBACK_RUNNING()))
            {
                *reason = f_streaming_state_ptr->decoder.pause_reason;
            }
            else
            {
                *reason = STREAM_PLAYBACK_CURR;
            }
            xstatus = XSTATUS_OK;
        }
        else
        {
            *reason = STREAM_PLAYBACK_NONE;
        }
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetPausedReason "));
        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

/* retrieves the current showing channel event reference */
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderLocator(_out_ LOCATOR *locator)
    {
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        XSTATUS xstatus = XSTATUS_ERROR;

        STREAM_MODULE_LOCK;
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, locator);
        }
        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderLocatorEx(_in_ CONTEXT_ID context_id,
                    _out_ LOCATOR *locator)
    {
        XSTATUS         xstatus     = XSTATUS_ERROR;
        XPVR_XCON_INFO  xconn_info  = {0};
        XCONNECTION     xconnection = XCONNECTION_INVALID;
        STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
        STATUS status  =ERROR;

        STREAM_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentDecoderLocatorEx"));

        status = UpdateStreamStateReferenceFromContextID(context_id);

        if((OK == status) && (NULL != f_streaming_state_ptr) && IS_STREAM_ACTIVE())
        {
                xconnection = f_streaming_state_ptr->decoder.xconn;
                stream_type = f_streaming_state_ptr->decoder.stream_type;
            if((STREAM_TYPE_PLAYBACK == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type))
            {
                locator->loc_type = LOCATOR_TYPE_XTV_EVENT;

                /* Check for MRDVR playback. If a origin is n/w then the playback is for MRDVR event */
                if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
                {
#ifdef FEATURE_GATEWAY_CLIENT_STREAM
                    /* In case of recorded content streaming initiated by the IP Client to gateway STB,
                                    locator information is already present in the streaming state pointer, hence copying
                                    the data to locator instead of getting it from XPVR*/
                    memcpy(locator, &(f_streaming_state_ptr->decoder.loc), sizeof(LOCATOR));
                    xstatus = OK;
#else
                    xstatus= XPVR_GetXconnInfo(xconnection, &xconn_info);
                    if (xstatus == XSTATUS_OK)
                    {
                        locator->loc.xtv_prog_id =  xconn_info.prog_id;
                        locator->origin_type = ORIGIN_TYPE_LOCAL;
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
                        locator->content_identifier[0] = '\0';
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
                        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocatorEx: xtv_prog_id =%u",locator->loc.xtv_prog_id));
                    }
#endif /* FEATURE_GATEWAY_CLIENT_STREAM */

                }
                else if ((f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK) ||
                         (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
                {
                    /* Remote content playback */
                    memcpy(locator, &(f_streaming_state_ptr->decoder.loc), sizeof(LOCATOR));
                    xstatus = OK;
                }
            }
            else
            {
                xstatus = ENGAPIStreamStateGetServiceLocator(xconnection,locator);
                EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator: locator->loc.srv_ref.service_id = %d",locator->loc.srv_ref.service_id));
            }
        }
        DumpCurrentStreamState();
        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocatorEx: Return Status = %u",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetCurrentDecoderLocatorEx"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

/* used to retrieve the xconnection and stream type of whatever is currently showing */
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfo(_out_ XCONNECTION * xconnection,
                                            _out_ STREAM_TYPE * stream_type)
    {
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        XSTATUS xstatus = XSTATUS_ERROR;

        STREAM_MODULE_LOCK;

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, xconnection, stream_type);
        }

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }


/* Function to fetch the streaming state for given context Id*/
static STREAMING_STATE* GetStreamStateReferenceFromContextID(_in_ CONTEXT_ID context_id)
{
    UBYTE streaming_state_index = 0;
    STREAMING_STATE *streaming_state_ptr = NULL;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (context_id == (CONTEXT_ID)f_streaming_state[streaming_state_index].decoder.context_info.destination_locator.type.context.context_id)
        {
            streaming_state_ptr = &f_streaming_state[streaming_state_index];
            break;
        }
    }
    return streaming_state_ptr;
}

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfoEx ( _in_ CONTEXT_ID context_id,
                _out_ XCONNECTION * xconnection, _out_ STREAM_TYPE * stream_type)
    {
        XSTATUS   xstatus = XSTATUS_ERROR;
        STATUS  status = ERROR;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo "));

        /*streaming_state_ptr is used to fetch the xconnection and stream_type for given context id */
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if((NULL != streaming_state_ptr) && (IS_STREAMSTATE_ACTIVE(streaming_state_ptr)))
        {
            xstatus = XSTATUS_OK;

            if(xconnection)
            {
                *xconnection = streaming_state_ptr->decoder.xconn;
                EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo[xconn  = %d ]", \
                    streaming_state_ptr->decoder.xconn));
            }

            if(stream_type)
            {
                *stream_type = streaming_state_ptr->decoder.stream_type ;

                EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo[ streamType = %d ]", \
                    streaming_state_ptr->decoder.stream_type));
            }

        }

        EPGE_EXIT_DBG((" ENGAPIStreamStateGetCurrentDecoderInfo"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

/* given a valid xconnection returns its service reference */
XSTATUS
    ENGAPIStreamStateGetServiceLocator(_in_ XCONNECTION xconnection, _out_ LOCATOR *service_loc)
    {
        STREAM_TYPE     stream_type     =   STREAM_TYPE_NONE;
        XSTATUS         xstatus         =   XSTATUS_ERROR;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        MW_EVENT_REF    mw_event_ref    =   {0};
        XBOOL           valid_event_id  =   XFALSE;
        XLOCATOR        xlocator;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
       /* streaming_state_ptr used to get the stream state pointer for given xconnection*/
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetServiceLocator"));
        EPGE_DBG(("ENGAPIStreamStateGetServiceLocator xconn = %ld",xconnection));

        streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

        if((NULL != streaming_state_ptr) && (service_loc != NULL) && (IS_STREAMSTATE_ACTIVE(streaming_state_ptr)))
        {

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
            stream_type = streaming_state_ptr->decoder.stream_type;
#else
            stream_type = STREAM_GetStreamType(xconnection);
#endif
            if((stream_type == STREAM_TYPE_LIVE) && (xconnection ==  streaming_state_ptr->decoder.xconn))
            {
                /* Get the Current service ref from the LIVE Xconnection */
                service_loc->loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                service_loc->extra_info.cache_info = streaming_state_ptr->decoder.loc.extra_info.cache_info;
                service_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                xstatus = XSTATUS_OK;
            }
            else if(stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK || stream_type == STREAM_TYPE_REVIEWBUFFER)
            {
                /* Get the service Ref from the RB XLOCATOR structure*/
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT

                /* Get the Current service ref from the LIVE Xconnection */
                service_loc->loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                service_loc->extra_info.cache_info = streaming_state_ptr->decoder.loc.extra_info.cache_info;
                service_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                xstatus = XSTATUS_OK;
#else
                XTVREVIEWBUFFER_GetRBXLocator(& xlocator);
                xstatus = XMW_LOCATOR_ReadEvent(&xlocator,
                                                &valid_event_id,
                                                &mw_event_ref);
                if(xstatus == XSTATUS_OK)
                {
                    service_loc->loc.srv_ref.service_id             =   mw_event_ref.service_id;
                    service_loc->loc.srv_ref.transport_stream_id    =   mw_event_ref.transport_stream_id;
                    service_loc->loc.srv_ref.original_network_id    =   mw_event_ref.original_network_id;
                    service_loc->loc_type                           = LOCATOR_TYPE_DVB_SERVICE;
                    /* CQ#886072 - "Do you want to tune to another channel" pop-up is displayed
                      if Bouquet operations are performed on a live paused service */
                    service_loc->extra_info.cache_info = streaming_state_ptr->decoder.loc.extra_info.cache_info;
                }
#endif
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
            }
            else if ((stream_type == STREAM_TYPE_HTTP_PLAYBACK) &&
                    (xconnection ==  streaming_state_ptr->decoder.xconn))
            {
                /* Get the Current service ref from the HTTP plyaback xcon */
                service_loc->loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                service_loc->extra_info.cache_info = streaming_state_ptr->decoder.loc.extra_info.cache_info;
                service_loc->loc_type = LOCATOR_TYPE_DVB_SERVICE;
                xstatus = XSTATUS_OK;
            }
            else
            {
                EPGE_DBG(("ENGAPIStreamStateGetServiceLocator: Invalid Stream type. "
                    "Stream type [%d], xconnection [%u]", stream_type, xconnection));
            }
            EPGE_DBG(("ENGAPIStreamStateGetServiceLocator service id =%d ",service_loc->loc.srv_ref.service_id));
        }
        EPGE_DBG(("ENGAPIStreamStateGetServiceLocator return Status = %d ",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetServiceLocator"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

/* returns service reference of the given xconnection or the last tune
     requested service according to the current channel ZAP mode */
XSTATUS
    ENGAPIStreamStateGetLastTuneRequestedServiceLocator(_in_ XCONNECTION xconnection,  _out_ LOCATOR *service_loc)
{
    XSTATUS         xstatus         =   XSTATUS_OK;
    STATUS status = ERROR;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateGetLastTuneRequestedServiceLocator"));
    EPGE_DBG(("ENGAPIStreamStateGetLastTuneRequestedServiceLocator xconn = %ld",xconnection));

    if (service_loc != NULL)
    {
        /* Get the Current service ref from the LIVE Xconnection */
        if (STREAMSTATE_IsLiveInFastZapMode())
        {
            status = UpdateStreamStateReferenceFromXconn(xconnection);
            if ((OK == status) && (NULL != f_streaming_state_ptr))
            {
                memcpy(service_loc,&(f_streaming_state_ptr->zapping_state.locator),sizeof(LOCATOR));
            }
            else
            {
                xstatus = XSTATUS_ERROR;
            }
        }
        else
        {
            xstatus = ENGAPIStreamStateGetServiceLocator(xconnection, service_loc);
        }
        EPGE_DBG(("ENGAPIStreamStateGetLastTuneRequestedServiceLocator service id =%d ",service_loc->loc.srv_ref.service_id));
    }
    else
    {
        xstatus = XSTATUS_ERROR;
    }

    EPGE_DBG(("ENGAPIStreamStateGetLastTuneRequestedServiceLocator return Status =%d ",xstatus));
    EPGE_EXIT_DBG((" ENGAPIStreamStateGetLastTuneRequestedServiceLocator"));

    STREAM_MODULE_UNLOCK;

    return xstatus;
}

/*RD: check if this should be Engine api or not*/
XSTATUS
    ENGAPIStreamStateGetSourceLocAndDestLoc(_in_ CONTEXT_ID context_id,
        _in_ SERVICE_REF* service, _out_ XLOCATOR*  pDestLocator, _out_ XLOCATOR* pSrcLocator )
    {
        XSTATUS         status = ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetSourceLocAndDestLoc"));
        /* get the Source Locator */
        if( (pSrcLocator != NULL) && (service != NULL ))
        {
            status = APPBASE_GetSourceLocatorFromServiceRef(service,  pSrcLocator, FALSE);
        }
        /* get the Destination Locator */

        UpdateStreamStateReferenceFromContextID(context_id);
        if(pDestLocator != NULL)
        {
            memcpy(pDestLocator, &(f_streaming_state_ptr->decoder.context_info.destination_locator), sizeof(XLOCATOR));
        }
        EPGE_DBG((" ENGAPIStreamStateGetSourceLocAndDestLoc: return status = %d", status));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetSourceLocAndDestLoc: "));

        STREAM_MODULE_UNLOCK;

        return status;
    }

STATUS
     ENGAPIStreamStateGetTuneStatus(_in_ CONTEXT_ID context_id, TUNE_STATE* tune_state)
    {
        STATUS status = ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetTuneStatus"));

        status = UpdateStreamStateReferenceFromContextID(context_id);

        if ((OK == status) && (NULL != f_streaming_state_ptr) && (tune_state != NULL))
        {
            *tune_state = TUNE_STATE_NONE;

            if (f_streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP)
            {
                *tune_state = TUNE_STATE_SKIPPED;
            }
            else if(f_streaming_state_ptr->transition_data.state == TRANSITION_STATE_PENDING)
            {
                *tune_state = TUNE_STATE_PENDING;
            }
            else if(IS_STREAM_ACTIVE())
            {
                *tune_state = TUNE_STATE_INITIATED;
            }
        }
        EPGE_DBG((" ENGAPIStreamStateGetTuneStatus: return status = %d", status));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetTuneStatus: "));

        STREAM_MODULE_UNLOCK;

        return status;
    }

STATUS ENGAPIStreamStateHandleHttpPlayback(_in_ ULONG xconn,
                _in_ SERVICE_REF *service_ref, _in_ BOOLEAN is_playback_starting)
{
    STATUS status = ERROR;
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    CONTEXT_INFO context_info = {{{{0}}}};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#endif

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateHandleHttpPlayback"));

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)

    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        status = SWAP_IN_PROGRESS;
    }
    else
    {
        status = ENGAPIContextGetPrimaryContextID(&context_id);
    }
    if (OK == status)
    {
        status = UpdateStreamStateReferenceFromContextID(context_id);
    }
    if ((OK == status) && (NULL != f_streaming_state_ptr))
    {
        if ((is_playback_starting == TRUE) && (service_ref != NULL) &&
            (STREAMSTATE_IsStreamTypeNONE(context_id) == TRUE))
        {
            f_streaming_state_ptr->decoder.xconn = xconn;
            f_streaming_state_ptr->decoder.stream_type = STREAM_TYPE_HTTP_PLAYBACK;
            f_streaming_state_ptr->decoder.loc.loc.srv_ref = *service_ref;
            f_streaming_state_ptr->decoder.loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
            f_streaming_state_ptr->decoder.loc.extra_info.cache_info.cache_index = 0;
            f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;

            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;

            if (ENGAPIStorageGetDeploymentMode() != DEPLOYMENT_MODE_UNICAST)
            {
                /*
                 * As core has created a new xcon for HTTP playback, Engine needs to start AV decoding here,
                 * as Engine could have stoped last AV decoding to handle blocked channel etc.
                 * Clear existing block on AV decoding and Start Video decoding for HTTP playback.
                 */
                STREAM_ResetAVBlockingModulesMask((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
            }

            status = STREAM_HideAVComponents((TAG)(ULONG)context_id, AV_BLOCK_REQ_MODULE_STREAM, FALSE);
            SetDecoderLocatorToLPS();
#ifdef FEATURE_BISS
            /* Clear the Biss Info cached for the tuned service on starting playback */
            BISS_ClearBissDecodingServiceState();
#endif
        }
        else if ((is_playback_starting == FALSE) &&
                (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_HTTP_PLAYBACK))
        {
            /* Clear the current decoder info and stream transition data. */
            context_info = f_streaming_state_ptr->decoder.context_info;
            memset (&f_streaming_state_ptr->decoder, 0, sizeof(DECODER_DATA));
            f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
            f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;
            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
            f_streaming_state_ptr->decoder.context_info = context_info;
            SetDecoderLocatorToLPS();
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIStreamStateHandleHttpPlayback: INVALID STATE / PARAMETERS."));
        }
    }
#else
    status = ILLEGAL_FEATURE;
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    EPGE_DBG(("ENGAPIStreamStateHandleHttpPlayback: Exit status [%d]", status));
    EPGE_EXIT_DBG(("ENGAPIStreamStateHandleHttpPlayback"));

    STREAM_MODULE_UNLOCK;

    return status;
}

/* Gets the current decoding stream state */
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderStreamState(_in_ CONTEXT_ID context_id,
                            _out_ STREAM_STATE* current_stream_state)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentDecoderStreamState"));

        status = UpdateStreamStateReferenceFromContextID(context_id);

        if ((OK == status) && (NULL != f_streaming_state_ptr) && (current_stream_state != NULL))
        {
           *current_stream_state = f_streaming_state_ptr->decoder.stream_state;
           xstatus = XSTATUS_OK;
        }

        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderStreamState: status [%d]", xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamStateGetCurrentDecoderStreamState"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

STATUS
    ENGAPIStreamStateGetContextIDList(_out_ CONTEXT_ID *context_id_list,
                    _out_ USHORT *used_no_contexts)
    {
        USHORT max_no_contexts = 0;
        STATUS status = ERROR;
        UBYTE context_index = 0;

        STREAM_MODULE_LOCK;
        if ((NULL != context_id_list) && (NULL != used_no_contexts))
        {
            status = APIGetNoOfContexts (&max_no_contexts, used_no_contexts);
            if (OK == status)
            {
                for (context_index = 0; context_index < *used_no_contexts;
                                context_index++)
                {
                    *(context_id_list + context_index) =
                        (CONTEXT_ID)f_streaming_state[context_index].decoder.context_info.destination_locator.type.context.context_id;
                }
            }
        }
        STREAM_MODULE_UNLOCK;

        return status;
    }

STATUS
    ENGAPIStreamStateGetLastStreamStateStatus(_in_ CONTEXT_ID context_id, _out_ STREAM_EVENT *stream_event)
    {
        STATUS status = ERROR;
        UBYTE stream_status_index=  0;

        STREAM_MODULE_LOCK;
        if (NULL != stream_event)
        {
            status = GetStreamingStateIndexFromContextID(context_id, &stream_status_index);
            if (OK == status)
            {
                stream_event->streamType = f_last_stream_state_status[stream_status_index].streamType;
                stream_event->newStreamState = f_last_stream_state_status[stream_status_index].newStreamState;
                stream_event->reason_code = f_last_stream_state_status[stream_status_index].reason_code;
            }
        }
        STREAM_MODULE_UNLOCK;

        return status;
    }

XSTATUS
    ENGAPIStreamStateStopAllDecoders()
    {
        UBYTE streaming_state_index = 0;
        XSTATUS   xstatus = XSTATUS_ERROR;

        STREAM_MODULE_LOCK;
        for (streaming_state_index = 0; streaming_state_index < EPGE_MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
        {
            if (TRUE == ENGAPIStreamStateIsContextActive(
                                (CONTEXT_ID)f_streaming_state[streaming_state_index].decoder.context_info.destination_locator.type.context.context_id))
            {
                xstatus = ENGAPIStreamStateStopDecoderEx(
                                (CONTEXT_ID)f_streaming_state[streaming_state_index].decoder.context_info.destination_locator.type.context.context_id);
            }
            else
            {
                xstatus = XSTATUS_OK;
            }
        }
        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

BOOLEAN
    ENGAPIStreamStateIsContextActive(_in_ CONTEXT_ID context_id)
    {
        XSTATUS   xstatus = XSTATUS_ERROR;
        XCONNECTION xconnection = XCONNECTION_INVALID;
        BOOLEAN is_active = FALSE;

        STREAM_MODULE_LOCK;
        xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id,
                                                                &xconnection, NULL);

        if ((XSTATUS_OK == xstatus) && (XCONNECTION_INVALID != xconnection))
        {
            is_active = TRUE;
        }
        STREAM_MODULE_UNLOCK;

        return is_active;
    }

BOOLEAN
    ENGAPIStreamStateIsAnyContextActive(void)
    {
        BOOLEAN is_active = FALSE;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT used_no_contexts = 0;
        USHORT list_index = 0;

        STREAM_MODULE_LOCK;
        if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts))
        {
            for (list_index= 0; (list_index < EPGE_MAX_NUMBER_OF_CONTEXTS) &&
                (list_index < used_no_contexts); list_index++)
            {
                if (TRUE == ENGAPIStreamStateIsContextActive(context_id_list[list_index]))
                {
                    is_active = TRUE;
                    break;
                }
            }
        }
        STREAM_MODULE_UNLOCK;

        return is_active;
    }

/*
 * Ganeshkumars - 02062016
 * Added CONTEXT_ID as dummy argument in streamstate_new.c file in the API ENGAPIStreamStateNotifyAVTChange
 *This file needs to be modified as same as streamstate.c file
 */
void ENGAPIStreamStateNotifyAVTChange(CONTEXT_ID context_id,ULONG notification,
        STREAM_TYPE stream_type, ULONG speed, ULONG position)
{

#if ((defined FEATURE_UPNP_MEDIARENDERER) || (defined ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT)|| (defined ENABLE_RNC_REF_SCHEMA_SUPPORT))
    static LOCATOR last_tuned_locator = {0};
    LOCATOR xtv_locator = {0};
    LOCATOR decoder_locator = {0};
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    UBYTE delivery_type = 0;
    UBYTE delivery_sub_type = 0;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateNotifyAVTChange"));
    EPGE_DBG((" ENGAPIStreamStateNotifyAVTChange: notification %ld" \
        "stream tpye %d speed %ld pos %ld ",notification, stream_type, speed,   \
        position));

    STREAM_MODULE_LOCK;
    if ((STREAM_TYPE_LIVE == stream_type) ||
        (STREAM_TYPE_HTTP_PLAYBACK == stream_type))
    {
        decoder_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

        /* static variable 'last_tuned_locator' used here because of UMR-AVT
         * interested to get the service ref. on which STOP_LIVE notification
         * received from engine, but 'streamstate' overwrites the current
         * decoder locator before STOP_LIVE (this is not the case for Playback).
         *
         * So currently tuned service locator cached while giving the response of
         * START_LIVE and used the same for STOP_LIVE notification
         */
        if ((E_XPVR_NOTIFY_START_LIVE == notification) || (E_XPVR_NOTIFY_OFFSET == notification))
        {
            last_tuned_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            last_tuned_locator.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;

            if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&last_tuned_locator, & epg_serv_info))
            {
                delivery_type = epg_serv_info.hybrid_serv_info.delivery_type;
                delivery_sub_type = epg_serv_info.hybrid_serv_info.delivery_sub_type;
            }
        }

        decoder_locator = last_tuned_locator;
        EPGE_DBG(("ENGAPIStreamStateNotifyAVTChange: service id -%d ts id -%d onw id -%d",
                 decoder_locator.loc.srv_ref.service_id,
                 decoder_locator.loc.srv_ref.transport_stream_id,
                 decoder_locator.loc.srv_ref.original_network_id));
    }
    else if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)
    {
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT

        decoder_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        decoder_locator = last_tuned_locator;
#else
        xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_locator.loc.xtv_prog_id = f_streaming_state_ptr->decoder.loc.loc.xtv_prog_id;
        /* For RB playback AVT expects the Service Ref in response, so that the
         * conversion required from xtv evnent id
         */
        XTVSIM_GetServiceLocatorFromXtvLocator( &xtv_locator, &decoder_locator);
#endif
        /* As because AVT starts RB playback by giving the command Set Speed on
         * RB playback stream type.
         * Also XPVR doesn't give the E_XPVR_NOTIFY_SPEED notification for live
         * pause request
         */
        if (E_XPVR_NOTIFY_START_PLAY == notification)
        {
            last_tuned_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
            last_tuned_locator.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;

            if (OK == ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&last_tuned_locator, & epg_serv_info))
            {
                delivery_type = epg_serv_info.hybrid_serv_info.delivery_type;
                delivery_sub_type = epg_serv_info.hybrid_serv_info.delivery_sub_type;
            }

            notification = E_XPVR_NOTIFY_SPEED;
        }
        EPGE_DBG(("ENGAPIStreamStateNotifyAVTChange: service id -%d ts id -%d onw id -%d",
                 decoder_locator.loc.srv_ref.service_id,
                 decoder_locator.loc.srv_ref.transport_stream_id,
                 decoder_locator.loc.srv_ref.original_network_id));
    }
    else if (STREAM_TYPE_PLAYBACK == stream_type)
    {
        memcpy(&decoder_locator, &(f_streaming_state_ptr->decoder.loc), sizeof(LOCATOR));
        EPGE_DBG(("ENGAPIStreamStateNotifyAVTChange: X prog Id -%ld",
                 decoder_locator.loc.xtv_prog_id));
    }

#ifdef FEATURE_UPNP_MEDIARENDERER
    REMOTEAVTACTION_NotifyStreamState(context_id, notification, stream_type, &decoder_locator,
        speed, position, delivery_type,delivery_sub_type);
#endif
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
    VWSS_CCS_SP_NotifyStreamState(notification, stream_type, &decoder_locator,
        speed, position, delivery_type,delivery_sub_type);
#ifdef ENABLE_REF_API_SUPPORT
    VWSS_SP_Ref_NotifyStreamState(notification, stream_type, &decoder_locator,
        speed, position, delivery_type,delivery_sub_type);
#endif
#endif
#ifdef ENABLE_RNC_REF_SCHEMA_SUPPORT
    AppEng_TMS_NotifyStreamState(notification, stream_type, &decoder_locator,
           speed, position, delivery_type,delivery_sub_type);
#endif
    STREAM_MODULE_UNLOCK;
    EPGE_EXIT_DBG(("ENGAPIStreamStateNotifyAVTChange"));
#endif /* FEATURE_UPNP_MEDIARENDERER */
}

#ifdef FEATURE_MEDIA_GATEWAY
XSTATUS ENGAPIStreamStateInitiateStreamFollowMe(_in_ CONTEXT_ID context_id,
                _in_ XCONNECTION xconnection)
{
    XSTATUS  xstatus = XSTATUS_ERROR;
    STATUS  player_status = PLAYER_STATUS_ERROR;
    STREAMING_STATE *streaming_state_ptr = NULL;
    PLAYER_CONFIG_PARAM config = {0};
    PLAYER_RB_RETAINER_CONFIG_PARAM rb_retainer_config_param = {0};
    XLOCATOR xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateInitiateStreamFollowMe"));

    streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if((TRUE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator)) &&
            (IS_STREAM_RUNNING()) &&
            ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) ||
            (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)))
    {
        rb_retainer_config_param.type = PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_FOLLOW_ME;
        config.config_type = PLAYER_CONFIG_TYPE_RB_RETAINER_CONFIG;
        config.plugin_config_param = (void *) &rb_retainer_config_param;

        player_status = PLAYER_SetConfig(streaming_state_ptr->decoder.uplayer_data.session_handle, config);

        EPGE_DBG(("ENGAPIStreamStateInitiateStreamFollowMe::PLAYER_SetConfig::player_status[%d]",player_status));

        xstatus = ConvertPlayerStatusToXstatus(player_status);

        if(xstatus != XSTATUS_OK)
        {
            xstatus = XSTATUS_ERROR;
        }
    }

    STREAM_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIStreamStateInitiateStreamFollowMe return xstatus = %d",xstatus));
    EPGE_EXIT_DBG(("ENGAPIStreamStateInitiateStreamFollowMe"));

    return xstatus;
}

XSTATUS ENGAPIStreamStateGetStreamFollowMeInfo(_in_ CONTEXT_ID context_id,
                _in_ LOCATOR *locator, _out_ XPVR_FOLLOW_ME_INFO *follow_me_info)
{
    XSTATUS  xstatus = XSTATUS_ERROR;
    XLOCATOR src_locator = {{{0}}};

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateGetStreamFollowMeInfo"));

    if((locator != NULL) && (follow_me_info != NULL))
    {
        if((APPBASE_GetSourceLocatorFromServiceRef(&locator->loc.srv_ref, &src_locator, FALSE)) == XSTATUS_OK)
        {
            xstatus = XPVR_GetFollowMeInfo(&src_locator,follow_me_info);

            EPGE_DBG(("ENGAPIStreamStateGetStreamFollowMeInfo:XPVR_GetFollowMeInfo: xstatus [%d], is_follow_me[%d],follow_me_position[%d]",xstatus,follow_me_info->is_follow_me, follow_me_info->follow_me_position));
        }
    }

    STREAM_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIStreamStateGetStreamFollowMeInfo return xstatus[%d]",xstatus));
    EPGE_EXIT_DBG(("ENGAPIStreamStateGetStreamFollowMeInfo"));

    return xstatus;
}
#endif /*FEATURE_MEDIA_GATEWAY*/

/*  Register the Tune Request Handler callback. */
void ENGAPIStreamStateRegisterTuneRequestCallbackHandler(_in_ TuneRequestHandlerEventCallback handler)
{
    EPGE_ENTRY_DBG(("ENGAPIStreamRegisterTuneRequestCallbackHandler"));
    EPGE_DBG(("ENGAPIStreamRegisterTuneRequestCallbackHandler: Parameter: handler = [%p] ", handler));
    f_tune_request_event_callback = handler;
    EPGE_EXIT_DBG(("ENGAPIStreamRegisterTuneRequestCallbackHandler"));
}

XSTATUS ENGAPIStreamStateGetCurrentLiveLocator(
        _out_ LOCATOR *current_live_locator)
{
    XSTATUS  xstatus = XSTATUS_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentLiveLocator"));
    xstatus = STREAMSTATE_GetCurrentLiveLocator(current_live_locator);
    EPGE_EXIT_DBG(("ENGAPIStreamStateGetCurrentLiveLocator"));

    return xstatus;
}

/***********************Functions internal to APPEngine ************************/

XSTATUS
    STREAMSTATE_Init(void)
    {
        XSTATUS  xstatus  =XSTATUS_OK;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("STREAMSTATE_Init"));

        /* initialise the state machine */
        STREAMSTATE_Initialize();

        #ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
            /* register with xdebug */
            STREAMSTATE_RegisterForXDebug();
        #endif
        EPGE_EXIT_DBG(("STREAMSTATE_Init"));

        STREAM_MODULE_UNLOCK;

        return  xstatus;
    }

void
    STREAMSTATE_RegisterForXDebug()
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("STREAMSTATE_RegisterForXDebug"));
        APPDebugRegisterCompXDebug("SMST:EPGE", &g_smst_comp_id);
        EPGE_EXIT_DBG(("STREAMSTATE_RegisterForXDebug"));

        STREAM_MODULE_UNLOCK;
    }

STATUS STREAMSTATE_Handler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;

    STREAM_MODULE_LOCK;

    status = HandleStreamNotifications(event, payload, TRUE);

    STREAM_MODULE_UNLOCK;

    return status;
}

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
void STREAMSTATE_IPCMetadataHandler(void *payload)
{
    BOOLEAN *notify_app = (BOOLEAN *)payload;

    EPGE_DBG(("STREAMSTATE_IPCMetadataHandler calling PendingStartIpClientPlayBack"));
    PendingStartIpClientPlayBack(*notify_app);
}
#endif

STATUS STREAMSTATE_Propagate(_in_ ULONG event, _in_ void* payload)
{
    STATUS status = OK;

    STREAM_MODULE_LOCK;

    status = HandleStreamNotifications(event, payload, FALSE);

    STREAM_MODULE_UNLOCK;

    return status;
}

STATUS STREAMSTATE_TriggerLastStreamStatus(void)
{
    STATUS status = OK;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    UBYTE streaming_state_index = 0;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG((" STREAMSTATE_TriggerLastStreamStatus"));

    status = ENGAPIContextGetPrimaryContextID(&context_id);
    if (OK == status)
    {
        status = GetStreamingStateIndexFromContextID(context_id,&streaming_state_index);
    }
    if ((streamStateChangeCallback != NULL) && (status == OK))
    {
        streamStateChangeCallback(f_last_stream_state_status[streaming_state_index].streamType,
                                f_last_stream_state_status[streaming_state_index].newStreamState,
                                f_last_stream_state_status[streaming_state_index].reason_code);
    }

    EPGE_EXIT_DBG((" STREAMSTATE_TriggerLastStreamStatus"));

    STREAM_MODULE_UNLOCK;

    return status;
}

#ifdef FEATURE_HYBRID_SERVICE_LIST
BOOLEAN STREAMSTATE_IsFirstLiveTuneInitiated()
{
    BOOLEAN first_live_tune_value = FALSE;

    STREAM_MODULE_LOCK;

    EPGE_DBG(("STREAMSTATE_IsFirstLiveTuneInitiated : f_is_first_live_tune_initiated [%d]",
        f_is_first_live_tune_initiated));

    first_live_tune_value = f_is_first_live_tune_initiated;

    STREAM_MODULE_UNLOCK;

    return first_live_tune_value;
}
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

static ERROR_REASON_CODE
    ConvertXTVErrorReasonCodeToEngineCode(ULONG xtv_reason_code)
    {
        STATUS status = ERROR;
        ERROR_REASON_CODE error_reason_code = ERROR_REASON_CODE_OK;
        COMM_LINK_STATE link_state = COMM_LINK_ERROR;

        EPGE_ENTRY_DBG(("ConvertXTVErrorReasonCodeToEngineCode"));
        EPGE_DBG(("ConvertXTVErrorReasonCodeToEngineCode, \
                            xtv_reason_code:[%d]", xtv_reason_code));

        switch(xtv_reason_code)
        {
            case E_XREC_ERR_REASON_OK:
                error_reason_code = ERROR_REASON_CODE_OK;
                break;

            case E_XREC_ERR_REASON_REQUESTED:
                error_reason_code = ERROR_REASON_CODE_USER_REQUESTED;
                break;

            case E_XREC_ERR_REASON_FILE_ERROR:
                error_reason_code = ERROR_REASON_CODE_FILE_ERROR;
                break;

            case E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT:
                error_reason_code = ERROR_REASON_CODE_HTTP_REQUEST_TIMED_OUT;
                break;

            case E_XREC_ERR_IP_NETWORK_DOWN:
                /* MRDVR CLIENT: XTV propagates only E_XREC_ERR_IP_NETWORK_DOWN
                in both server & client network down scenarios. Application
                needs to distinguish whether the client or server went out of
                the network. If the client's return path is CONNECTED, we can
                assume that the server went down. */
                error_reason_code = ERROR_REASON_CODE_IP_SERVER_ERROR;
                status = APIOfsGetCommLinkState(IP_IF_ETHERNET, 0, &link_state);
                if ((COMM_LINK_CONNECTED != link_state) || (ERROR == status))
                {
                    error_reason_code = ERROR_REASON_CODE_IP_NETWORK_DOWN;
                    EPGE_DBG(("ConvertXTVErrorReasonCodeToEngineCode - \
                                        ETH COMM_LINK_NOT_CONNECTED."));
                }
                break;

            case E_XREC_ERR_IP_CONNECT_REQ_FAILED:
                error_reason_code = ERROR_REASON_CODE_IP_CONNECT_REQ_FAILED;
                break;

            case E_XREC_ERR_IP_MAX_SESSION_REACHED:
                error_reason_code = ERROR_REASON_CODE_IP_MAX_SESSION_REACHED;
                break;

            case E_XREC_ERR_IP_ACCESS_DENIED:
                error_reason_code = ERROR_REASON_CODE_IP_ACCESS_DENIED;
                break;

#if defined(FEATURE_DRM_ABR_VOD) || defined(FEATURE_MEDIA_GATEWAY_CLIENT)

            case E_XREC_WARN_REASON_UNDERFLOW:
                error_reason_code = ERROR_REASON_CODE_UNDERFLOW;
                break;

            case E_XREC_WARN_REASON_UNDERFLOW_RECOVERED:
                error_reason_code = ERROR_REASON_CODE_UNDERFLOW_RECOVERED;
                break;

#endif
            default:
                error_reason_code = ERROR_REASON_CODE_OK;
                break;
        }

        EPGE_DBG(("ConvertXTVErrorReasonCodeToEngineCode, \
                                  error_reason_code:[%d]", error_reason_code));
        EPGE_EXIT_DBG(("ConvertXTVErrorReasonCodeToEngineCode"));

        return error_reason_code;
    }

static void ProcessStreamTransition( _in_ TRANSITION_PENDING_MASK pending_tr_mask )
{
    EPGE_DBG(("ProcessStreamTransition: pending transition mask  - 0x%x ",pending_tr_mask));

    if(IS_TRANSITION_PENDING(pending_tr_mask))
    {
        CLEAR_PENDING_TRANSITION(pending_tr_mask);
        if(f_streaming_state_ptr->transition_data.pending_mask == TRANSITION_PENDING_MASK_NONE)
        {
            f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_PROGRESS;
        }
        ProcessPendingAction(TRUE);
    }
}

/* psc notification */
static XSTATUS
    HandleStreamNotifications( _in_ ULONG  event, _in_ void *payload, BOOLEAN is_propagate)
    {
        XSTATUS         xstatus                 = XSTATUS_OK;
        XCONNECTION     xconnection             = XCONNECTION_INVALID;
        XLONG           new_position            = 0;
        EPGE_XNOTIFY_PAYLOAD *params                 = (EPGE_XNOTIFY_PAYLOAD *)payload;
        ERROR_REASON_CODE reason_code           = 0;
        STATUS status = ERROR;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        BOOLEAN     is_primary  = FALSE;
        LOCATOR xtv_locator = {0};
        XPROGRAM_ID prog_id = 0;

        EPGE_ENTRY_DBG((" STREAM_Handler"));
        if (params != NULL)
        {
            xconnection = (XCONNECTION)(params->xnotify_payload.identifier);
            status = UpdateStreamStateReferenceFromContextID(params->context_id);

            EPGE_DBG(("HandleStreamNotifications: context_id[%d] xconnection[%d] params->xnotify_payload.reason[%ld] ",params->context_id, xconnection, params->xnotify_payload.reason));

            if ((OK == status) && (NULL != f_streaming_state_ptr))
            {
                reason_code = ConvertXTVErrorReasonCodeToEngineCode(params->xnotify_payload.result.unsigned_val);

                switch (params->xnotify_payload.reason)
                {
                    case E_XPVR_NOTIFY_ENABLE:
                            EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_ENABLE notified for "
                                "XPVR enable state =%d", params->xnotify_payload.result.unsigned_val));
                            if (f_pvr_enable_info.pending == XTRUE)
                                f_pvr_enable_info.pending = XFALSE;

                            if(params->xnotify_payload.result.unsigned_val)
                            {
                                NotifyJava_StreamStateChange(STREAM_TYPE_ALL, STREAM_STATE_STARTED,
                                                                    reason_code, is_propagate);
                            }
                            else
                            {
                                NotifyJava_StreamStateChange(STREAM_TYPE_ALL, STREAM_STATE_STOPPED,
                                                            reason_code, is_propagate);

                                /* Close all XTV DB's and resets the STB if the thermal state is TEMP_SHUTDOWN */
                                SYSTEM_HandlePVREnableNotifcation();

                            }
                            NetworkSearch_HandlePVRStateChange((BOOLEAN)f_pvr_enable_info.enabled);
                            break;

                    case E_XPVR_NOTIFY_WARN_LIVE:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_LIVE notified for xconn = %ld ",xconnection));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_WARN_LIVE notification for xconn = %ld ",xconnection));
                            if (TRUE == ValidateXconn(xconnection))
                            {
                                EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_LIVE notified for stream_type[%d] stream_state[%d] ",f_streaming_state_ptr->decoder.stream_type, f_streaming_state_ptr->decoder.stream_state));
                                if ((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
                                    (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING))
                                {
                                    status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);
                                    EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_LIVE notified for status[%d] stream_state[%d] ",status, is_primary));
                                    if ((OK == status)
                                    && (TRUE == is_primary))
                                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                                        xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_WARN_LIVE);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                                    }
                                    DumpCurrentStreamState();
                                }
                            }
                            break;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                    case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD notified for xconn = %ld reason = %d",xconnection,params->xnotify_payload.result.unsigned_val));
                            EPGE_IEX_ENG_LOG(("[IEX]-EPGE-XPVR-NOTIFY - RB is started"));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD notification for xconn = %ld ",xconnection));
                            if(params->xnotify_payload.result.unsigned_val != E_XREC_ERR_REASON_RESTARTED)
                            {
                                xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD);
                            }
                            else
                            {
                                EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD notified is supressed in Engine"));
                            }
                            f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_CURR;
                            XTVREVIEWBUFFER_SetRBXconnection(xconnection);

                            /* CQ762335: check if there is any pending LIVE request that needs to be handled */
                            ProcessStreamTransition(TRANSITION_PENDING_MASK_RB_START);
                            break;

                    case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD notified for xconn = %ld reason = %d",xconnection,params->xnotify_payload.result.unsigned_val));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD notification for xconn = %ld ",xconnection));
                #ifdef FEATURE_BISS
                            BISS_ClearBissRecordingServiceState(xconnection);
                #endif /* FEATURE_BISS */
                            if(params->xnotify_payload.result.unsigned_val != E_XREC_ERR_REASON_RESTARTED)
                            {
                                xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD);
                                if(xstatus == XSTATUS_ASYNCHRONOUS && IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_RB_STOP))
                                {
                                    EPGE_DBG(("STREAMSTATE_Handler: TRANSITION_PENDING_MASK_RB_CLEANUP is set on receiving E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD."));
                                    SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_CLEANUP);
                                }
                            }
                            else
                            {
                                EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD notified is supressed in Engine"));
                            }
                            f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;
                            XTVREVIEWBUFFER_SetRBXconnection((XCONNECTION)XCONNECTION_INVALID);
                            if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
                            {
                                CONTEXT_SwapContexts();
                            }
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD xstatus[%d], transition_state[%d], IS_PLAYBACK_STOP_REQUESTED()[%d]  ",
                            xstatus, f_streaming_state_ptr->transition_data.state, IS_PLAYBACK_STOP_REQUESTED()));

                            /* CQ762335: Check added to see if any playback stop is awaited before calling ProcessPendingAction */
                            ProcessStreamTransition(TRANSITION_PENDING_MASK_RB_STOP);
                            break;

                    case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE notification for xconn = %ld ",xconnection));
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE Cleaned up Review Buffer"));
                            xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE);

                            /* CQ762335: Check added to see if any playback stop is awaited before calling ProcessPendingAction */
                            ProcessStreamTransition(TRANSITION_PENDING_MASK_RB_CLEANUP);
                            break;

                    case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
                            /* Will receive this Event in case of disk full and disk deletion mode is AUTO/MANUAL/WARNING */
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_END_REVIEW_BUFFER Stopping the Review Buffer"));
                            xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_END_REVIEW_BUFFER);
                            break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */


                    case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
                            {
                                xstatus = XPVR_GetProgramId(xconnection, &prog_id);
                                xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
                                xtv_locator.origin_type = ORIGIN_TYPE_LOCAL;
                                xtv_locator.loc.xtv_prog_id = prog_id;

                                APPBASE_GetContentIdentifierFromProgramId(prog_id, xtv_locator.content_identifier);
                                EPGE_DBG(("HandleStreamNotifications: E_XPVR_NOTIFY_REACHED_NEW_EVENT xconn: [%d] xprog_id: [%d] content_identifier: [%s]\n",
                                    xconnection, prog_id, xtv_locator.content_identifier));

                                if ((CLIENT_IsParentalRatingNotHandledByCA() == TRUE)
                                    &&(CLIENT_IsParentalCheckingReqdInEventChange() == TRUE))
                                {
                                    PL_PARENTAL_EVENT   parental_payload = {(PARENTAL_EVENT)0,{0}};

                                    parental_payload.evt_ref.loc.xtv_prog_id = prog_id;
                                    if ((xstatus == XSTATUS_OK) && (f_streaming_state_ptr->decoder.loc.loc.xtv_prog_id != parental_payload.evt_ref.loc.xtv_prog_id))
                                    {
                                        parental_payload.event              = PARENTAL_EVENT_EIT_PF_CHANGE;
                                        parental_payload.evt_ref.loc_type   = LOCATOR_TYPE_XTV_EVENT;
                                        parental_payload.private_data = (TAG)(ULONG)context_id;
                                        EPGE_DBG(("STREAMSTATE_Handler:E_XPVR_NOTIFY_REACHED_NEW_EVENT: Evt_Loc[xprog_id %d:]", parental_payload.evt_ref.loc.xtv_prog_id));

                                        VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
                                        f_streaming_state_ptr->decoder.loc.loc.xtv_prog_id = parental_payload.evt_ref.loc.xtv_prog_id;
                                        SetDecoderLocatorToLPS();
                                    }
                                }
                                new_position = STREAM_AdjustPlayPosition (xconnection, params->xnotify_payload.result.signed_val);
                                NotifyJava_PlaybackPosChange (STREAM_PLAYBACK_REACHED_NEW_EVENT, new_position, &xtv_locator);
                            }
                            break;

                    default:
                            break;

                }/* End Switch */
            }
        }
        EPGE_EXIT_DBG((" STREAMSTATE_Handler"));
        return XSTATUS_OK;
    }

TRANSITION_TYPE
    STREAMSTATE_GetTransitonType(void)
    {
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        TRANSITION_TYPE transition_type = TRANSITION_TYPE_NONE;

        STREAM_MODULE_LOCK;
        ENGAPIContextGetPrimaryContextID(&context_id);
        UpdateStreamStateReferenceFromContextID(context_id);
        transition_type = f_streaming_state_ptr->transition_data.type;
        STREAM_MODULE_UNLOCK;

        return  transition_type;
    }

TRANSITION_STATE
    STREAMSTATE_GetTransitonState(CONTEXT_ID context_id)
    {
        TRANSITION_STATE transition_state = TRANSITION_STATE_NONE;

        STREAM_MODULE_LOCK;
        UpdateStreamStateReferenceFromContextID(context_id);
        transition_state = f_streaming_state_ptr->transition_data.state;
        STREAM_MODULE_UNLOCK;

        return transition_state;
    }

STREAM_TYPE  STREAMSTATE_GetPendingStreamType(void)
    {
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        STREAM_TYPE type = STREAM_TYPE_NONE;

        STREAM_MODULE_LOCK;
        ENGAPIContextGetPrimaryContextID(&context_id);
        UpdateStreamStateReferenceFromContextID(context_id);
        type = f_streaming_state_ptr->transition_data.action.type;
        STREAM_MODULE_UNLOCK;

        return type;
    }

BOOLEAN
    STREAMSTATE_IsStreamTypeNONE(CONTEXT_ID context_id)
    {
        BOOLEAN stream_type_none = FALSE;

        STREAM_MODULE_LOCK;
        UpdateStreamStateReferenceFromContextID(context_id);
        /* CQ762335: Stream state also needs to be checked along with stream type.*/
        if((f_streaming_state_ptr->decoder.stream_type  ==  STREAM_TYPE_NONE) ||
            (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPED) ||
            (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_START_FAILED))
        {
            stream_type_none = TRUE;
        }
        STREAM_MODULE_UNLOCK;

        return stream_type_none;
    }

BOOLEAN
    STREAMSTATE_IsAllStreamTypeNONE()
    {
        BOOLEAN stream_type_none = TRUE;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT used_no_contexts = 0;
        USHORT list_index = 0;

        STREAM_MODULE_LOCK;
        if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts))
        {
            for (list_index = 0; list_index < used_no_contexts; list_index++)
            {
                if(STREAMSTATE_IsStreamTypeNONE(context_id_list[list_index]) == FALSE)
                {
                    stream_type_none = FALSE;
                    break;
                }
            }
        }
        STREAM_MODULE_UNLOCK;

        return stream_type_none;
    }

void
    STREAMSTATE_HandleCardRemoval(_in_ XCONNECTION rbXconn)
    {
        LOCATOR service_loc;
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = ERROR;

        STREAM_MODULE_LOCK;

        status = UpdateStreamStateReferenceFromXconn(rbXconn);

        if (OK == status)
        {
            xstatus = ENGAPIStreamStateGetServiceLocator(rbXconn,&service_loc);

            if(xstatus == XSTATUS_OK)
            {
                f_streaming_state_ptr->decoder.loc.loc.srv_ref = service_loc.loc.srv_ref;
                f_streaming_state_ptr->decoder.stream_type = STREAM_TYPE_LIVE;
                SetDecoderLocatorToLPS();
            }
        }

        STREAM_MODULE_UNLOCK;
    }

/* used to retrieve the service Locator for the current showing */
XSTATUS
    STREAMSTATE_GetCurrentDecoderServiceLocator(_out_ LOCATOR *current_service_locator)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR;
        CONTEXT_ID      context_id          = CONTEXT_ID_INVALID;

        STREAM_MODULE_LOCK;

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            xstatus = STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_id, current_service_locator);
        }

        STREAM_MODULE_UNLOCK;
        return xstatus;
    }

XSTATUS
    STREAMSTATE_GetCurrentDecoderServiceLocatorEx(_in_ CONTEXT_ID context_id,
                                                _out_ LOCATOR *current_service_locator)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR;
        LOCATOR             xtv_event_locator   = {0};
        DVB_SERVICE_INFO    serv_info           = {0};
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        MW_EVENT_REF        mw_event_ref        =   {0};
        XBOOL               valid_event_id      =   XFALSE;
        XLOCATOR            xlocator            ;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        STATUS                  status              = ERROR;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG((" STREAMSTATE_GetCurrentDecoderServiceLocatorEx"));

        status = UpdateStreamStateReferenceFromContextID(context_id);
        if ((current_service_locator !=NULL) && (IS_STREAM_ACTIVE()) && (OK == status))
        {
            if (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK)
            {
                xtv_event_locator.loc.xtv_prog_id = f_streaming_state_ptr->decoder.loc.loc.xtv_prog_id;
                xtv_event_locator.origin_type = f_streaming_state_ptr->decoder.loc.origin_type;

                /* For MRDVR cached event will be retrieved */
                xstatus = ENGAPIXtvEimGetXTVEventServiceInfo(&xtv_event_locator,&serv_info);
                if (xstatus == XSTATUS_OK)
                {
                    current_service_locator->loc.srv_ref    = serv_info.serv_ref;
                }
            }
            else if ( (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) ||
                    (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER))
            {
                /* Get the service Ref from the RB XLOCATOR structure*/
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                XTVREVIEWBUFFER_GetRBXLocator(&xlocator);
                xstatus = XMW_LOCATOR_ReadEvent(&xlocator,
                                                &valid_event_id,
                                                &mw_event_ref);
                if (xstatus == XSTATUS_OK)
                {
                    current_service_locator->loc.srv_ref.service_id = mw_event_ref.service_id;
                    current_service_locator->loc.srv_ref.transport_stream_id =   mw_event_ref.transport_stream_id;
                    current_service_locator->loc.srv_ref.original_network_id =   mw_event_ref.original_network_id;
                }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
            }
            else if ((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE)
                    || (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_HTTP_PLAYBACK))
            {
                current_service_locator->loc.srv_ref            = f_streaming_state_ptr->decoder.loc.loc.srv_ref;
                xstatus = XSTATUS_OK;
            }
            current_service_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
            current_service_locator->extra_info.cache_info  = f_streaming_state_ptr->decoder.loc.extra_info.cache_info;
        }

        EPGE_EXIT_DBG((" STREAMSTATE_GetCurrentDecoderServiceLocatorEx "));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

/*used to retrive currently or last decoded LIVE locator */
XSTATUS
    STREAMSTATE_GetCurrentLiveLocator(_out_ LOCATOR *current_live_locator)
    {
        XSTATUS             xstatus             = XSTATUS_ERROR;
        CONTEXT_ID      context_id          = CONTEXT_ID_INVALID;

        STREAM_MODULE_LOCK;

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            xstatus = STREAMSTATE_GetCurrentLiveLocatorEx(context_id, current_live_locator);
        }

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    STREAMSTATE_GetCurrentLiveLocatorEx(_in_ CONTEXT_ID context_id, _out_ LOCATOR *current_live_locator)
    {
        XSTATUS        xstatus = XSTATUS_ERROR;
        XCONNECTION xconnection = XCONNECTION_INVALID;
        /* streaming_state_ptr used to get the get the stream state pointer for given context_id*/
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG((" STREAMSTATE_GetCurrentLiveLocatorEx"));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if (NULL != streaming_state_ptr)
        {
            xconnection = streaming_state_ptr->decoder.xconn;
            if((current_live_locator != NULL) && (IS_STREAMSTATE_ACTIVE(streaming_state_ptr)))
            {
                if((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE)
                    ||(streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER)
                    ||(streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)
                    ||(streaming_state_ptr->decoder.stream_type == STREAM_TYPE_HTTP_PLAYBACK))
                {
                    xstatus = ENGAPIStreamStateGetServiceLocator(xconnection,current_live_locator);
                    current_live_locator->loc_type    = LOCATOR_TYPE_DVB_SERVICE;
                    current_live_locator->extra_info.cache_info = streaming_state_ptr->decoder.loc.extra_info.cache_info;
                    xstatus = XSTATUS_OK;
                }
            }
        }
        EPGE_EXIT_DBG((" STREAMSTATE_GetCurrentLiveLocatorEx "));

        STREAM_MODULE_UNLOCK;
        return xstatus;
    }

/* Enables and disables XPVR functionality and updates the state machine accordingly */
XSTATUS STREAMSTATE_EnablePVR(_in_ XBOOL enabled,_in_ XPVR_ENABLED_INFO *enable_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("STREAMSTATE_EnablePVR"));

    if(enable_info == NULL)
    {
        STREAM_MODULE_UNLOCK;
        return XSTATUS_ERROR;
    }
    EPGE_DBG(("STREAMSTATE_EnablePVR: enabled =%u,Type = %u", enabled, enable_info->enabled_type));

    /*ULive01270094 - Engine need not handle the degraded mode enabling/disabling of PVR henceforth as XTV is supporting it */
    xstatus = HandleForEnablePVR(enabled, enable_info);

    EPGE_DBG(("STREAMSTATE_EnablePVR: xstatus = [%d]",xstatus));
    EPGE_EXIT_DBG((" STREAMSTATE_EnablePVR "));

    STREAM_MODULE_UNLOCK;

    return xstatus;
}

BOOLEAN
    STREAMSTATE_IsTuningAllowedOnGivenService(_in_ LOCATOR *locator)
    {
        BOOLEAN             is_tunning_allowed          = TRUE;
        SERVICE_TYPE        service_type                = 0;
        SERVICE_TYPE_MASK   service_mask                = SERV_TYPE_MASK_UNKNOWN;
        LOCATOR             serv_locator                = {0};
        SERVICE_CACHE_TYPE_MASK service_catch_type_mask = SERVICE_CACHE_TYPE_MASK_UNKNOWN;
        SERVICE_TUNE_BLOCK_PARAMS client_serv_tune_block_param = {0};

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("STREAMSTATE_IsTuningAllowedOnGivenService"));

        if (CLIENT_GetServiceTuneBlockParam(&client_serv_tune_block_param) == OK)
        {
            if(locator->loc_type != LOCATOR_TYPE_DVB_SERVICE)
            {
               APPBASE_GetServiceReferenceFromLocator(locator,&(serv_locator.loc.srv_ref));
               serv_locator.extra_info  =  locator->extra_info;
               serv_locator.loc_type  =  LOCATOR_TYPE_DVB_SERVICE;
            }
            else
            {
               serv_locator = *locator;
            }
            switch(serv_locator.extra_info.cache_info.cache_type )
             {
                case LOCATOR_CACHE_TYPE_DVB_SI:
                      ENGAPIDvbSimGetServiceType(&serv_locator,&service_type);
                    break;
                case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                       EPGE_DBG(("STREAMSTATE_IsTuningAllowedOnGivenService[Third party FTA Service]"));
                     ENGAPIOnSimGetServiceType(&serv_locator,&service_type);
                    break;
             }

            service_mask = DVBSIM_ServTypeMaskFromServType(service_type);
            EPGE_DBG(("STREAM_IsTuningAllowedOnGivenService: service_mask = [0x%x] client_service_mask = [0x%x]",service_mask,client_serv_tune_block_param.service_type_mask));

            if ((service_mask & client_serv_tune_block_param.service_type_mask) == service_mask)
            {
                if (client_serv_tune_block_param.service_cache_type_mask == SERVICE_CACHE_TYPE_MASK_UNKNOWN)
                {
                    is_tunning_allowed  = FALSE;
                }
                else
                {
                    /* Convert locator type to new mask type */
                    if (serv_locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_FTA_STORED)
                    {
                        service_catch_type_mask = SERVICE_CACHE_TYPE_MASK_FTA;
                    }
                    else if (serv_locator.extra_info.cache_info.cache_type == LOCATOR_CACHE_TYPE_DVB_SI)
                    {
                        service_catch_type_mask = SERVICE_CACHE_TYPE_MASK_BROADCASTER;
                    }

                    if ((client_serv_tune_block_param.service_cache_type_mask & service_catch_type_mask) == service_catch_type_mask)
                    {
                        is_tunning_allowed = VIDEOGUARD_IsCAPersonalBitSet(
                                                    client_serv_tune_block_param.region_block_index,
                                                    client_serv_tune_block_param.personal_bit_value);
                    }
                }
            }
        }

        EPGE_DBG(("STREAMSTATE_IsTuningAllowedOnGivenService: TuningAllowed = [%d]",is_tunning_allowed));
        EPGE_EXIT_DBG(("STREAMSTATE_IsTuningAllowedOnGivenService"));

        STREAM_MODULE_UNLOCK;

        return is_tunning_allowed;
    }

/* Tells whether LIVE is in fast zap mode  */
BOOLEAN
    STREAMSTATE_IsLiveInFastZapMode(void)
    {
        BOOLEAN zap_mode = FALSE;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;

        STREAM_MODULE_LOCK;

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            UpdateStreamStateReferenceFromContextID(context_id);
        }
        zap_mode = ( (f_streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP) ? TRUE : FALSE);

        STREAM_MODULE_UNLOCK;

        return zap_mode;
    }

XSTATUS
    STREAMSTATE_TriggerLastStreamSpeedChangeStatus(void)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = ERROR;
        LONG cur_speed = 0;
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;
        XCONNECTION xconnection = XCONNECTION_INVALID;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("STREAMSTATE_TriggerLastStreamSpeedChangeStatus"));

        if(streamSpeedChangeCallback != NULL)
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
            if((xstatus == XSTATUS_OK) &&
            ((stream_type == STREAM_TYPE_PLAYBACK) || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)))
            {
                status = UpdateStreamStateReferenceFromXconn(xconnection);
                if ((OK == status) && (NULL != f_streaming_state_ptr))
                {
                    xstatus = GetSpeed(f_streaming_state_ptr->decoder.uplayer_data.session_handle, &cur_speed);
                    if (xstatus == XSTATUS_OK)
                    {
                        streamSpeedChangeCallback(stream_type, cur_speed);
                    }
                }
            }
        }
        EPGE_EXIT_DBG(("STREAMSTATE_TriggerLastStreamSpeedChangeStatus"));

        STREAM_MODULE_UNLOCK;

        return XSTATUS_OK;
    }

BOOLEAN STREAMSTATE_IsPVRStateChangeCompleted(void)
{
    BOOLEAN pendingstate = FALSE;

    STREAM_MODULE_LOCK;

    pendingstate = !f_pvr_enable_info.pending;

    STREAM_MODULE_UNLOCK;

    return pendingstate;
}

void STREAMSTATE_Initialize(void)
{
    UBYTE streaming_state_index = 0;
    CONTEXT_INFO context_info = {{{{0}}}};

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("STREAMSTATE_Initialize"));

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XTVREVIEWBUFFER_Init();
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        context_info = f_streaming_state[streaming_state_index].decoder.context_info;
        /* Clearing streaming state data */
        memset (&f_streaming_state[streaming_state_index], 0, sizeof(STREAMING_STATE));

        /* Context info is not cleared, as context id can only be created during context initialisation,
            and cannot be created again */
        f_streaming_state[streaming_state_index].decoder.context_info = context_info;

        f_streaming_state[streaming_state_index].decoder.xconn = XCONNECTION_INVALID;
        f_streaming_state[streaming_state_index].decoder.stream_type = STREAM_TYPE_NONE;
        f_streaming_state[streaming_state_index].decoder.stream_state = STREAM_STATE_NONE;
        f_streaming_state[streaming_state_index].decoder.pause_reason = STREAM_PLAYBACK_NONE;
        SET_MP_SESSION_HANDLE(f_streaming_state[streaming_state_index].decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);
        SET_MP_SESSION_HANDLE(f_streaming_state[streaming_state_index].decoder.prev_session_handle = INVALID_PLAYER_SESSION_HANDLE);
        f_streaming_state[streaming_state_index].zapping_state.mode = CHANNEL_ZAP_MODE_NONE;
        f_streaming_state[streaming_state_index].transition_data.type = TRANSITION_TYPE_NONE;
        f_streaming_state[streaming_state_index].transition_data.action.stop_mode = XSTOP_MODE_DEFAULT;
        f_streaming_state[streaming_state_index].transition_data.action.is_stop_mode_overriden = FALSE;
#ifdef FEATURE_DATA_RETRIEVER
        f_streaming_state[streaming_state_index].transition_data.action.dr_request_id = INVALID_DR_REQUEST_ID;
        f_streaming_state[streaming_state_index].decoder.content_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
#endif

        f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle = PLAYER_INVALID_SESSION_HANDLE;

        f_streaming_state[streaming_state_index].transition_data.action.md_req_info.md_req_status = METADATA_REQ_STATUS_NONE;
        f_streaming_state[streaming_state_index].transition_data.action.md_req_info.error_reason_code = ERROR_REASON_CODE_UNDEF;

        SET_MP_SESSION_HANDLE(f_streaming_state[streaming_state_index].transition_data.action.session_handle = INVALID_PLAYER_SESSION_HANDLE);
    }
    f_pvr_enable_info.enabled = XTRUE;
    f_pvr_enable_info.pending = XFALSE;

    memset (&f_playback_config, 0, sizeof(PLAY_CONFIG_PARAM));

    EPGE_EXIT_DBG(("STREAMSTATE_Initialize"));

    STREAM_MODULE_UNLOCK;
}

/*Method to check currently tuned servie is OTT IP or not*/
BOOLEAN STREAMSTATE_ISTunedToIPService(_in_ XCONNECTION xconnection)
{
    BOOLEAN is_tune_to_ip = FALSE;

#if ((defined FEATURE_IP_ABR_STREAMING) && ((defined FEATURE_HYBRID_SERVICE_LIST) || (defined FEATURE_NETWORK_LIVE_PAUSE_SUPPORT)))
    BOOLEAN ch_found = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT serv_index = INVALID_INDEX;
    LOCATOR service_loc = {0};
    EPG_SERVICE_INFO serv_info = {{0}};

    STREAM_MODULE_LOCK;

    xstatus = ENGAPIStreamStateGetServiceLocator(xconnection, &service_loc);
    if(xstatus == XSTATUS_OK)
    {
#ifndef ENABLE_EMD_SUPPORT
        DVBSIM_CheckIfServRefIsInTable(&service_loc, &ch_found, &serv_index);
        if (ch_found == TRUE)
        {
            DVBSIM_GetEPGServiceInfoAtIndex(serv_index, &serv_info);
            if (IS_IP_DELIVERY(serv_info.hybrid_serv_info.delivery_type))
            {
                is_tune_to_ip = TRUE;
            }
        }
#else
        if (OK == SERVICEQUERY_GetEPGServiceInfo(FIND_TYPE_SERVICE_LOCATOR,
                &service_loc, NULL, FALSE, &serv_info) &&
            (IS_IP_DELIVERY(serv_info.hybrid_serv_info.delivery_type)))
        {
            is_tune_to_ip = TRUE;
        }
#endif
    }
    EPGE_DBG(("ISTunedToIPService: is_tune_to_ip = %d",is_tune_to_ip));

    STREAM_MODULE_UNLOCK;
#endif /*(defined FEATURE_IP_ABR_STREAMING) && ((defined FEATURE_HYBRID_SERVICE_LIST) || (defined FEATURE_NETWORK_LIVE_PAUSE_SUPPORT))*/

    return is_tune_to_ip;
}

/* Create context and decoder locator */
STATUS STREAMSTATE_UpdateContextID(_in_ CONTEXT_ID *context_id_list,
                                                    _in_ USHORT number_of_contexts)
{
    LPS_CONFIG_CONTEXT_ID_LIST lps_context_id_list = {0};
    STATUS status = ERROR;
    USHORT loop_index = 0;

    STREAM_MODULE_LOCK;

    /*Initializing the context ID with the default value and then updating the context info*/
    for (loop_index = 0; loop_index < MAX_NUMBER_OF_CONTEXTS; loop_index++)
    {
        f_streaming_state[loop_index].decoder.context_info.destination_locator.type.context.context_id = CONTEXT_ID_INVALID;
    }

    if (NULL != context_id_list)
    {
        status = UpdateContextInfo(context_id_list, number_of_contexts);
    }
    if (OK == status)
    {
        STREAM_UpdateContextID();
        lps_context_id_list.list_ptr = context_id_list;
        lps_context_id_list.num_of_contexts = number_of_contexts;
        XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_CONTEXT_ID_LIST, &lps_context_id_list);
    }

    STREAM_MODULE_UNLOCK;

    EPGE_DBG(("STREAMSTATE_InitContext: status = %d",status));
    return status;
}

STATUS STREAMSTATE_GetDestinationLocator(_in_ CONTEXT_ID context_id, _out_ XLOCATOR *xlocator)
{
    STATUS status = ERROR;

    STREAM_MODULE_LOCK;

    if ((NULL != xlocator) && (CONTEXT_ID_INVALID != context_id))
    {
        status = UpdateStreamStateReferenceFromContextID(context_id);

        if (OK == status)
        {
            memcpy(xlocator, &(f_streaming_state_ptr->decoder.context_info.destination_locator), sizeof(XLOCATOR));
        }
    }

    STREAM_MODULE_UNLOCK;

    return status;
}

STATUS STREAMSTATE_GetContentDeliveryType(_in_ CONTEXT_ID context_id, _out_ ULONG *content_delivery_type)
{
    STATUS status = ERROR;

#ifdef FEATURE_DATA_RETRIEVER

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("STREAMSTATE_GetContentDeliveryType"));

    if (NULL != content_delivery_type)
    {
        status = UpdateStreamStateReferenceFromContextID(context_id);

        if (OK == status)
        {
            *content_delivery_type = f_streaming_state_ptr->decoder.content_delivery_type;
            EPGE_DBG(("STREAMSTATE_GetContentDeliveryType content_delivery_type:%d", *content_delivery_type));
        }
    }
    EPGE_DBG(("STREAMSTATE_GetContentDeliveryType status [%d]", status));
    EPGE_EXIT_DBG(("STREAMSTATE_GetContentDeliveryType"));

    STREAM_MODULE_UNLOCK;
#endif

    return status;
}

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
XULONG STREAMSTATE_GetDecoderSessionHandle(_in_ CONTEXT_ID context_id)
{
    XULONG session_handle = INVALID_PLAYER_SESSION_HANDLE;
    STATUS status = ERROR;

    STREAM_MODULE_LOCK;

    status = UpdateStreamStateReferenceFromContextID(context_id);

    if ((NULL != f_streaming_state_ptr) && (OK == status))
        session_handle = f_streaming_state_ptr->decoder.cur_session_handle;

    STREAM_MODULE_UNLOCK;

    return session_handle;
}

/* Notify player events to MediaPlayer. This will be called from plug-ins. */
STATUS STREAMSTATE_NotifyPlayerEvents(void *payload)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD *mp_notify_pl = (MEDIAPLAYER_NOTIFY_PAYLOAD *)payload;
    BOOLEAN is_consumed = FALSE;

    if (NULL != mp_notify_pl)
    {
        /* Get the content type info from MP. Streamstate will not know IP or Cable VOD */
        if (OK == UpdateContentType(mp_notify_pl))
        {
            switch( mp_notify_pl->content_type )
            {
            case MEDIAPLAYER_CONTENT_TYPE_LIVE:
            case MEDIAPLAYER_CONTENT_TYPE_HDDPLAY:
            case MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY:
                is_consumed = MEDIAPLAYER_Notify(mp_notify_pl);
                break;
#if (defined(FEATURE_CABLE_VOD) || defined (FEATURE_IP_VOD))
            case MEDIAPLAYER_CONTENT_TYPE_CABLEVOD:
            case MEDIAPLAYER_CONTENT_TYPE_IPVOD:
                is_consumed = PLAYERVOD_NotifyEventsToPlugin(mp_notify_pl);
                break;
#endif
            default:
                break;
            }
        }
    }
    /* other content type not handled */

    EPGE_DBG(("STREAMSTATE_NotifyPlayerEvents() returned is_consumed[%d]", is_consumed));
    return (TRUE == is_consumed)? OK : STATUS_CONTINUE;
}

void STREAMSTATE_NotifyLinearAdStatus(XCONNECTION xconn, BOOLEAN is_ad_starting)
{
    STATUS status = ERROR;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl     = {MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE};

    status = GetSessionHandleFromXconn(xconn, &mp_notify_pl.session_handle);
    mp_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_LINEAR_AD_STATUS;
    mp_notify_pl.event_payload.live_to_ad_trans = is_ad_starting;
    STREAMSTATE_NotifyPlayerEvents((void *)&mp_notify_pl);
}

#endif

#ifdef FEATURE_CONTENT_STREAMING
STATUS STREAMSTATE_CoreEventHandler(_in_ ULONG  event, _in_ void *payload)
{
    STATUS status = PLAYER_STATUS_ERROR;

    EPGE_DBG(("STREAMSTATE_CoreEventHandler: event = %d", event));

    if(NULL == payload)
    {
        EPGE_ERROR_DBG(("STREAMSTATE_CoreEventHandler: Payload is NULL"));
        return status;
    }

    switch(event)
    {
        case AP_EV_TRANSCODE_REQUEST_STREAM_START:
            status = ProcessContentStreamingStartRequest((PL_REQUEST_START_CONTENT_STREAMING *)payload);
            break;

        default:
            EPGE_DBG(("STREAMSTATE_CoreEventHandler: In default case"));
            break;
    }
    return status;
}

void STREAMSTATE_SetContentStreamStopCallback(_in_ ContentStreamingStatusCallback callback)
{
    f_stream_status_cb = callback;
}

BOOLEAN STREAMSTATE_IsContentStreamingActive(void)
{
    BOOLEAN is_active = FALSE;
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if ( (f_streaming_state[streaming_state_index].decoder.stream_type == STREAM_TYPE_CONTENT_STREAMING) &&
            (f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle != ILLEGAL_SESSION_HANDLE) )
        {
            is_active = TRUE;
            break;
        }
    }
    EPGE_DBG(("STREAMSTATE_IsContentStreamingActive: is_active = %d", is_active));
    return is_active;
}

void STREAMSTATE_DisableAllContentStreaming(_in_ ULONG stop_reason)
{
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if ( (f_streaming_state[streaming_state_index].decoder.stream_type == STREAM_TYPE_CONTENT_STREAMING) &&
            (f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle != ILLEGAL_SESSION_HANDLE) )
        {
            EPGE_DBG(("STREAMSTATE_DisableAllContentStreaming: Stopping the session with the handle = %d",
                f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle));

            UPLAYERCLIENT_StopSession(f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle,
                (PLAYER_ERROR_REASON)stop_reason);
        }
    }
}
#endif /* FEATURE_CONTENT_STREAMING */


void STREAMSTATE_HandleRBfailure(void *rb_payload)
{
    RB_PAYLOAD* payload = (RB_PAYLOAD*) rb_payload;
    ULONG reason_code = ERROR_REASON_CODE_TUNER_CONFLICT;
    if (OK == UpdateStreamStateReferenceFromContextID(payload->context))
    {
        if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == f_streaming_state_ptr->transition_data.action.type)
        {
            EPGE_DBG(("STREAMSTATE_HandleRBfailure: stream state change due to reason_code[%d]", payload->reason));
            if (XSTATUS_DISK_FULL == payload->reason)
            {
                reason_code = ERROR_REASON_CODE_DISK_FULL;
            }
            /*NotifyEPG as error type*/
            NotifyJava_StreamStateChange (STREAM_TYPE_REVIEWBUFFER_PLAYBACK,
                        STREAM_STATE_START_FAILED, reason_code, TRUE);
            /*Reset streamstates*/
            memset(&f_streaming_state_ptr->transition_data.action, '\0', sizeof(TRANSITION_PARAMS));
            f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
            f_streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
            f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
            f_streaming_state_ptr->transition_data.action.type = STREAM_TYPE_NONE;
            ResetVideoStopMode();
        }
    }
}

STATUS STREAMSTATE_UplayerEventHandler(_in_ ULONG  event, _in_ void *payload)
{
    STATUS status = PLAYER_STATUS_OK;
    PLAYER_NOTIFY_PAYLOAD *player_pl = (PLAYER_NOTIFY_PAYLOAD *)payload;

    EPGE_DBG(("STREAMSTATE_UplayerEventHandler: event = %d", event));

    if(NULL == player_pl)
    {
        EPGE_ERROR_DBG(("STREAMSTATE_UplayerEventHandler: Payload is NULL"));
        return status;
    }

    STREAM_MODULE_LOCK;

    status = HandleUplayerNotifications(player_pl, TRUE);

    STREAM_MODULE_UNLOCK;

    return status;
}

XSTATUS STREAMSTATE_PropogateUplayerEvent(_in_ ULONG  event, _in_ void *payload)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    PLAYER_NOTIFY_PAYLOAD *player_pl = (PLAYER_NOTIFY_PAYLOAD *)payload;

    EPGE_DBG(("STREAMSTATE_UplayerEventHandler: event = %d", event));

    if(NULL == player_pl)
    {
        EPGE_ERROR_DBG(("STREAMSTATE_UplayerEventHandler: Payload is NULL"));
        return xstatus;
    }

    STREAM_MODULE_LOCK;

    xstatus = HandleUplayerNotifications(player_pl, FALSE);

    STREAM_MODULE_UNLOCK;

    return xstatus;
}

XSTATUS STREAMSTATE_HandleServiceTuneRequest(_in_ TUNE_REQUEST_NOTIFICATION_REASON reason)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    if(f_tune_request_event_callback != NULL)
    {
       f_tune_request_event_callback(reason);
       xstatus = XSTATUS_OK;
    }
    return xstatus;
}

/********************* Static methods   ***********************/
static void HandleTimeStamp(_in_ TUNE_STATE *tune_state,_in_ ULONG ticks)
{
    if((*tune_state == TUNE_STATE_PENDING) ||
       (*tune_state == TUNE_STATE_SKIPPED) ||
       (*tune_state == TUNE_STATE_INITIATED))
        {
          f_streaming_state_ptr->zapping_state.time_stamp = ticks;
        }
}
static XSTATUS HandleChannelZap(_in_ BOOLEAN same_service,
                                _out_ BOOLEAN * is_fast_zap_tune,
                                _out_ ULONG * ticks,
                                _in_out_ EPGE_TUNE_PARAM * tune_param)
{
    ULONG           fast_zap_duration       = 0;
    USHORT          convert_to_osticks      = 0;
    XSTATUS         xstatus                 = XSTATUS_OK;
    ULONG           os_ticks       = 0;
    STATUS          status                  = ERROR;
    BOOLEAN is_primary = FALSE;

    if (NULL != f_streaming_state_ptr)
    {
        /* Currently fast channel zap is handked only for primary context */
        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);
    }

    if((OK == status) && (TRUE == is_primary) && (NULL != tune_param) &&
        ((f_streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP) || (! same_service)))
    {
        APIGetOSTime(&os_ticks);
        /* Time stamp difference between 2 channel change to enter the fast zap mode in OS ticks */
        convert_to_osticks = NUMBER_OF_MILLISECONDS_PER_OS_TICK;
        if(convert_to_osticks != 0)
        {
            fast_zap_duration = (CLIENT_DefaultFastZapTimeDuration()/convert_to_osticks);
        }

        EPGE_DBG(("HandleChannelZap: Time stamp diff with previous channel change = [%ld]", \
                                (os_ticks - f_streaming_state_ptr->zapping_state.time_stamp)));
        switch(f_streaming_state_ptr->zapping_state.mode)
        {
            case CHANNEL_ZAP_MODE_NONE:
                f_streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
                break;

            case CHANNEL_ZAP_MODE_WATCH:
                if((os_ticks - f_streaming_state_ptr->zapping_state.time_stamp) <  fast_zap_duration)
                {
                    f_streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_FAST_ZAP;
                    /*STB entered Fast Zap Mode so stop the AV Decoding*/
                    if(CLIENT_IsBlackScreenOnFastZapSupported() == TRUE)
                    {
                        STREAM_HideAVComponents((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                                                AV_BLOCK_REQ_MODULE_STREAM, TRUE);
                    }
                }
                break;

            case CHANNEL_ZAP_MODE_FAST_ZAP_TIMEOUT:
                /* Tune is requested from fast zap mode time out */
                EPGE_DBG(("HandleChannelZap: Live tune is in fast channel zap timeout mode"));
                *is_fast_zap_tune = TRUE;
                f_streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
                /*STB came out of Fast Zap Mode so start the AV Decoding*/
                if(CLIENT_IsBlackScreenOnFastZapSupported() == TRUE)
                {
                    STREAM_HideAVComponents((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                    AV_BLOCK_REQ_MODULE_STREAM, FALSE);
                }
                break;

            default:
                break;
        } /* End Switch */

        if(f_streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP)
        {
            if ((ENGAPIStatesGetApplicationType() == A_ITV)&&
                (CLIENT_IsFastChannelZapInInteractiveEnabled() == FALSE))
            {
                EPGE_DBG(("HandleChannelZap: fast channel mode is rest in iAPP case"));
                f_streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
            }
            else
            {
                EPGE_DBG(("HandleChannelZap: Live tune is in fast channel mode"));
                memcpy(&(f_streaming_state_ptr->zapping_state.locator), &tune_param->locator, sizeof(LOCATOR));
                SET_MP_SESSION_HANDLE(f_streaming_state_ptr->zapping_state.session_handle = tune_param->session_handle);
                /* Start the timer or restart the timer if already running for a duration of CLIENT_DefaultFastZapTimerDelay() */
                StartLiveTuneTimer();
                if((f_streaming_state_ptr->transition_data.state == TRANSITION_STATE_NONE) ||
                  (f_streaming_state_ptr->transition_data.state == TRANSITION_STATE_PROGRESS))
                {
                    EPGE_DBG(("HandleChannelZap: Live tune is skipped "));
                    tune_param->tune_state = TUNE_STATE_SKIPPED;
                }
                else
                {
                    EPGE_DBG(("HandleChannelZap: Live tune is pending "));
                    tune_param->tune_state = TUNE_STATE_PENDING;
                }
            }
        }
        *ticks = os_ticks;
        xstatus = XSTATUS_OK;
    } /* End if(f_streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP || ! same_service) */
    return xstatus;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
/*Live pause state means play back of review buffer*/
static XSTATUS
    StartReviewBufferPlayBack(_in_ XLONG speed, _in_ XPOSITION_OFFSET position_origin, _in_ XLONG position)
    {
        XSTATUS    xstatus = XSTATUS_ERROR;
        TUNE_STATE  tune_state = TUNE_STATE_NONE;

        EPGE_ENTRY_DBG(("StartReviewBufferPlayBack"));

        if ((NULL != f_streaming_state_ptr) &&
            (IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_RB_STOP) == FALSE))
        {
            if(VALID_SPEED(speed) && IS_LIVE_RUNNING())
            {
                f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id = f_streaming_state_ptr->decoder.loc.loc.srv_ref.service_id;
                f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id = f_streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id;
                f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id = f_streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id;

                f_streaming_state_ptr->transition_data.action.type  = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
                f_streaming_state_ptr->transition_data.action.speed = speed;
                f_streaming_state_ptr->transition_data.action.position_origin= position_origin;
                f_streaming_state_ptr->transition_data.action.position = position;
#ifdef FEATURE_BISS
                BISS_ClearBissDecodingServiceState();
#endif /* FEATURE_BISS */
                xstatus = HandleTransition (&tune_state);
                if(xstatus == XSTATUS_ASYNCHRONOUS)
                {
                    xstatus = XSTATUS_OK;
                }
            }
        }
        EPGE_EXIT_DBG((" StartReviewBufferPlayBack returns %u", xstatus));
        return xstatus;
    }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

/* Use-case1 VOD Playback :Playback URL source is CMDC: This function shall always returns true */
/* Use-case2 VOD Playback :Playback URL source is PRM and PRM expects CMDC contentID~contentInstanceID as input. This function returns false
   to get the content play URL from PRM */
/* Use-case3 CDVR Playback:Playback URL source is PRM but PRM expects PPS content play URI as input.
   This function returns true to get the PPS content play URI */
static BOOLEAN IsMetaDataQueryRequired(LOCATOR *locator)
{
    BOOLEAN is_query_required = TRUE;
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
      if ((locator->loc_type    == LOCATOR_TYPE_IP_EVENT) &&
          (locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK)&&
          (FALSE == f_playback_config.is_catchup))
      {
          is_query_required = FALSE;
      }
#endif
    return (is_query_required);
}

/* used to perform stream transitions whenever channel tuning or performing playback */
static XSTATUS HandleTransition(_out_ TUNE_STATE *tune_state)
{
    XSTATUS  xstatus = XSTATUS_OK;
    SERVICE_REF service_ref = {0};
    DVB_EVENT_REF event_ref = {0};
    XBOOL p_valid_event_id = XTRUE;
    BOOLEAN is_same_service = FALSE;
    RB_STATES rb_state = RB_STATE_NONE;
    XLOCATOR xlocator = {{{0}}};
    BOOLEAN is_primary = FALSE;

    EPGE_DBG(("HandleTransition"));

    if (NULL != f_streaming_state_ptr)
    {
        DumpCurrentStreamState();
        if ((OK == ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary))
                        && (TRUE == is_primary))
        {
            EPGE_DBG(("HandleTransition for Primary Context "));
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            rb_state = XTVREVIEWBUFFER_GetRBSTATE();
            XTVREVIEWBUFFER_GetRBXLocator(&xlocator);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        }
        EPGE_DBG(("HandleTransition RB State %u stream_type %u transition %u", rb_state, f_streaming_state_ptr->transition_data.action.type, f_streaming_state_ptr->transition_data.type));

        /* ULive00983068: transition type needs to be updated irrespecitve of whether stream request is processed
                  or kept pending */
        if ((f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_LIVE) &&
            (rb_state  ==  RB_STATE_STARTED))
        {
            if (APIXLocatorReadEvent((const XLOCATOR*)&xlocator,&p_valid_event_id,&event_ref) == XSTATUS_OK)
            {
                service_ref.service_id = event_ref.service_id;
                service_ref.original_network_id = event_ref.original_network_id;
                service_ref.transport_stream_id = event_ref.transport_stream_id;

                is_same_service = APPBASE_CompareDVBServiceRef(&service_ref, &f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref);
                EPGE_DBG(("HandleTransition is same service %u <%u,%u,%u>", is_same_service,service_ref.original_network_id,service_ref.transport_stream_id,service_ref.service_id));
            }
            else
            {
                EPGE_DBG(("HandleTransition APIXLocatorReadEvent failed"));
            }
        }
        UpdateCurrentTransitionType(is_same_service);

        if (IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_METADATA))
        {
            /*Based on metadata  pending state , destroy previous DR request, if any and clear metadata pending bit*/
#ifdef FEATURE_DATA_RETRIEVER
            DestroyPlaybackDRRequest();
#endif
        }

        /* CQ762335: Check if there is any stream transition ongoing.
           If so, the new stream request will be kept pending till then */
        if(IS_STREAM_TRANSITION_PENDING() || rb_state  ==  RB_STATE_STOP_REQUESTED)
        {
            if(rb_state  ==  RB_STATE_STOP_REQUESTED)
            {
                SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_STOP);
            }
            /* In case of MRDVR or ABR VOD playback, extra data needs to be fetched from MDM so creating
                        DR request.Since fetch metadata is asynchronous  so setting metadata pending state
                        TRANSITION_PENDING_MASK_METADATA. */
            if ((f_streaming_state_ptr->transition_data.action.type ==
                                STREAM_TYPE_PLAYBACK) &&(IsNetworkPlayback()))
            {
#ifdef FEATURE_DATA_RETRIEVER
                xstatus = PrepareForNWPlayback();
                if (xstatus == XSTATUS_ASYNCHRONOUS)
                {
                    xstatus = XSTATUS_OK;
                }
#endif
            }
            else
            {
                xstatus = XSTATUS_OK;
            }
            *tune_state = TUNE_STATE_SKIPPED;

            EPGE_DBG(("HandleTransition : Stream request to be kept PENDING, until existing transition completes"));
        }
        else
        {
        if ((f_streaming_state_ptr->transition_data.type != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE) &&
            (f_streaming_state_ptr->transition_data.type != TRANSITION_TYPE_LIVE_TO_RBPLAYBACK))
            {
                STREAM_ResetAVBlockingModulesMask((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
            }

            /* CQ762335: Check for current stream state along with current stream type */
            if(IS_PLAYBACK_RUNNING() || IS_RB_PLAYBACK_RUNNING())
            {
                /* Transitioning from live pause or playback running */
                xstatus = HandleTransitionFromPlayBackOrRBPB(f_streaming_state_ptr->decoder.xconn,
                is_same_service);
            }
            else if(IS_LIVE_RUNNING())
            {
                /* Transition from live running */
                xstatus = HandleTransitionfromLive(f_streaming_state_ptr->decoder.xconn,
                    &f_streaming_state_ptr->transition_data.action);
                /* RB can fail with XSTATUS_TUNER_CONFLICT, in a scenario where a Live Pause is attempted with a Time Based Recording.
                This will occur when FEATURE_TBR_AND_LIVE_WITH_SAME_TUNER is on */
            }
            else if(STREAMSTATE_IsStreamTypeNONE((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id))
            {
                /*During the first live tune bootup when the tranistion is none to live then RB state needs to be intialized to start the RB after live tune */
                xstatus = HandleTransitionfromNone(is_primary);
            }

            /* CQ 2396725. */
            if (xstatus != XSTATUS_ERROR)
            {
                 /* Set Transition Pending Mask as per Transition Type */
                SetTransitionRules(is_primary);
            }
            if ((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
            {
            #ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            SWITCHBACK_HandleTransition((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                            f_streaming_state_ptr->transition_data.action.type);
            #endif

            #ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            TPSVCACQ_HandleStreamTransition(f_streaming_state_ptr->transition_data.action.type);
            #endif
            }
            /*Preparing for DR request, if requested playback is network playback. i.e. MRDVR or ABR VOD*/
            if ((f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_PLAYBACK) && (IsNetworkPlayback()))
            {
#ifdef FEATURE_DATA_RETRIEVER
                xstatus |= PrepareForNWPlayback();
#endif
            }

            if(XSTATUS_OK == xstatus)
            {
                 EPGE_DBG((" HandleTransition: XSTATUS_OK , for Stream type = %u",f_streaming_state_ptr->decoder.stream_type));
                f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_PROGRESS;
                f_streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
                xstatus = ProcessPendingAction(FALSE);
                 if(XSTATUS_OK == xstatus)
                 {
                    *tune_state = TUNE_STATE_INITIATED;
                 }
            }
            else if (XSTATUS_ASYNCHRONOUS == xstatus)
            {
                 EPGE_DBG((" HandleTransition: XSTATUS_ASYNCHRONOUS, for Stream type = %u",f_streaming_state_ptr->decoder.stream_type));
                 *tune_state = TUNE_STATE_PENDING;
                 xstatus = XSTATUS_OK;
            }
            if (XSTATUS_TUNER_CONFLICT == xstatus)
            {
            /*Return asynchronous status if RB failed to start (with TBR). This will be notified to EPG via a callback.*/
            xstatus = XSTATUS_ASYNCHRONOUS;
            }
        }
    }
    EPGE_EXIT_DBG(("HandleTransition returns %u", xstatus));
    return xstatus;
}

static XSTATUS HandleTransitionfromLive(_in_ XCONNECTION xconnection,
    _in_ TRANSITION_PARAMS *action)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG hdd_status = 0;
    BOOLEAN is_primary = FALSE;
    STATUS status = ERROR;
    PLAYER_STOP_MODE video_stop_mode = PLAYER_STOP_MODE_DEFAULT;

    switch(action->type)
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
            /* DON'T stop live - that is done in XPVR_StartPlayReviewBuffer */
            xstatus = XTVREVIEWBUFFER_HandleTranstion( f_streaming_state_ptr->transition_data.type);
            if((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
            {
                ConfigureLiveVideoStopMode(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                            PLAYER_STOP_MODE_FREEZE);
            }
            break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        /* transitioning to live */
        case STREAM_TYPE_LIVE:
            /* stop the review buffer */
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
            xstatus = OK;
#else
#ifdef FEATURE_XTV_TWO_STEP_INIT
            if(SYSTEM_GetEngineState() != ENGINE_SYSTEM_STATE_PVR)
            {
                xstatus = OK;
                hdd_status = DEVICEINFO_DISK_STATE_FAILED;
            }
            else
#endif /* FEATURE_XTV_TWO_STEP_INIT */
            {
                xstatus = XTVSIM_GetHDDState(&hdd_status);
                EPGE_DBG(("HandleTransition : XTVSIM_GetHDDState :status = [%d], hdd_status = [%ld]",
                        xstatus, hdd_status));
            }
#endif
            status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);
            if ((xstatus == OK) && (OK == status) && (TRUE == is_primary))
            {
                if (hdd_status != DEVICEINFO_DISK_STATE_FAILED)
                {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                    xstatus = XTVREVIEWBUFFER_HandleTranstion( f_streaming_state_ptr->transition_data.type);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                }
                else
                {
                    xstatus = OK;
                }
            }
            /* Calling StopLivePlayerSession() is temporary solution.
             * This logic should be handled by uplayer module in future */
            if ((PTT_LIVE_TO_ABRCONTPLAY == f_streaming_state_ptr->transition_data.action.ptt)
                || (PTT_ABRCONTPLAY_TO_LIVE == f_streaming_state_ptr->transition_data.action.ptt)
                || (PTT_ABRCONTPLAY_TO_ABRCONTPLAY == f_streaming_state_ptr->transition_data.action.ptt)
                )
            {
                /* video_stop_mode should be FREEZE while tuning from QAM to ABRLinear */
                if (PTT_LIVE_TO_ABRCONTPLAY == f_streaming_state_ptr->transition_data.action.ptt &&
                    f_streaming_state_ptr->transition_data.action.speed <= PAUSE_SPEED)
                {
                    video_stop_mode = PLAYER_STOP_MODE_FREEZE;
                }
                xstatus |= StopLivePlayerSession(video_stop_mode);
            }
            else
            {
#ifdef FEATURE_ANALYTICS_LOGGER
                NotifyStopSession((ULONG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, FALSE);
#endif
                ConfigureLiveVideoStopMode(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                        video_stop_mode);
            }
            EPGE_DBG(("HandleTransitionfromLive: STREAM_TYPE_LIVE, return status = %u",xstatus));
            break;

        /* transitioning to playback */
        case STREAM_TYPE_PLAYBACK:
#ifdef BLOCKED_PLAYBACK_FIX
                /* While transition from blocked live to PB, start video decoding
                should be called on the present live if decoding is stopped */
                BLOCKED_HideAVComponents((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, FALSE, FALSE);
#endif /* BLOCKED_PLAYBACK_FIX */
            /*CQ#120686 - Live pause stopping confirmation screen displayed if tried to playback the recording events */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                xstatus = XTVREVIEWBUFFER_HandleTranstion( f_streaming_state_ptr->transition_data.type);
#else
                xstatus = XSTATUS_OK;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                xstatus |= StopLivePlayerSession(video_stop_mode);
                EPGE_DBG(("HandleTransitionfromLive: STREAM_TYPE_PLAYBACK, return status = %u",xstatus));
                break;

        default:
                break;

    }
    return xstatus;
}

static XSTATUS StopLivePlayerSession(_in_ PLAYER_STOP_MODE video_stop_mode)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /* XTV Panel FSM is not handling video mode set via PLAYER_StopSession.
     Tempararly calling ConfigureLiveVideoStopMode()to config stop mode.
     Once XTV has code for handling stop mode ConfigureLiveVideoStopMode should be removed*/
    ConfigureLiveVideoStopMode(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                        video_stop_mode);
    xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                    video_stop_mode, PLAYER_ERROR_REASON_OK);
    EPGE_DBG(("StopLivePlayerSession: StopPlayerSession xstatus[%d]",xstatus));
    if(xstatus == XSTATUS_OK)
    {
        /* CQ762335: Live stop is considered to be synchronous */
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
    }
    else if(xstatus == XSTATUS_ASYNCHRONOUS)
    {
        /* CQ762335: Live stop consider to be asynchronous, as RB stop is still pending */
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
    }
    else
    {
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
        EPGE_FATAL_DBG(("StopLivePlayerSession : Stream failed to stop"));
    }

    return xstatus;
}

static XSTATUS HandleTransitionFromPlayBackOrRBPB(_in_ XCONNECTION xconnection,
            _in_ BOOLEAN is_same_service)
{
    XSTATUS         xstatus             = XSTATUS_OK;
    XSTOP_MODE      stop_mode           = XSTOP_MODE_DEFAULT;
    CONTEXT_ID      context_id          = CONTEXT_ID_INVALID;
    TUNING_STATUS   tuning_status       = TUNING_STATUS_NOT_AVAILABLE;

    EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: BEGIN"));

    /* Transitioning to live and the requested service reference is different
       from the review buffer therefore stop the review buffer.  */
    if (f_streaming_state_ptr->transition_data.action.is_stop_mode_overriden == TRUE)
    {
        stop_mode = f_streaming_state_ptr->transition_data.action.stop_mode;
        ResetVideoStopMode();
    }
    else
    {
        STREAM_MODULE_LOCK;
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: Got the context id"));
            xstatus = ENGAPITransportStreamGetContextCurrentTuningStatus(context_id, &tuning_status);
        }
        STREAM_MODULE_UNLOCK;
        EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: TUNING_STATUS: %d",tuning_status));
        if(tuning_status == TUNING_STATUS_LOCKED)
        {
            stop_mode = (is_same_service == XTRUE)? XSTOP_MODE_FREEZE:XSTOP_MODE_DEFAULT;
        }
        /*ELSE The default video stop mode from client configuration will be set*/
    }

#ifdef ENABLE_MR_DVR_CLIENT
    UpdateLastViewedPosition(0);
#endif

    xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                    stop_mode, PLAYER_ERROR_REASON_OK);
    EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: StopPlayerSession status %d",xstatus));

    /*ULive02084198 - if playback was already stopped/Not running, XTV will return PVR_ERR_NOT_RUNNING,
                   which can be treated as XPVR_StopPlay success and further processing can be done*/
    if ((xstatus == XSTATUS_OK) || (xstatus == PVR_ERR_NOT_RUNNING))
    {
        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        xstatus = XTVREVIEWBUFFER_HandleTranstion(f_streaming_state_ptr->transition_data.type);
#endif /*  EPGENGINE_CONFIG_ENABLE_RB_SUPPORT*/
        EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: Playback stopped "));
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
        EnableWatermarkingContent(f_streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
        xstatus = XSTATUS_ASYNCHRONOUS;
    }
    else
    {
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
        EPGE_FATAL_DBG(("HandleTransitionFromPlayBackOrRBPB : Stream failed to stop"));
    }

    EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: Return status = %u",xstatus));
    return xstatus;
}

static XSTATUS HandleTransitionfromNone(_in_ BOOLEAN is_primary)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   hdd_status = 0;

#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
    /*In the two step init feature engine should not query the hard disk state with XTV
    if the mode is not PVR*/
#ifdef FEATURE_XTV_TWO_STEP_INIT
    if(SYSTEM_GetEngineState() != ENGINE_SYSTEM_STATE_PVR)
    {
        xstatus = OK;
        hdd_status = DEVICEINFO_DISK_STATE_FAILED;
    }
    else
#endif /* FEATURE_XTV_TWO_STEP_INIT */
    {
        xstatus = XTVSIM_GetHDDState(&hdd_status);
        EPGE_DBG(("HandleTransitionfromNone : XTVSIM_GetHDDState :status = [%d], hdd_status = [%ld]",
                xstatus, hdd_status));
    }
#endif /*!FEATURE_MEDIA_GATEWAY_CLIENT*/

    switch(f_streaming_state_ptr->transition_data.type)
    {
        case TRANSITION_TYPE_NONE_TO_LIVE:
            if ((xstatus == OK) && (TRUE == is_primary))
            {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                if (hdd_status != DEVICEINFO_DISK_STATE_FAILED)
                {
                    /*During the first live tune bootup when the tranistion is none to live
                    then RB state needs to be intialized to start the RB after live tune */
                    xstatus = XTVREVIEWBUFFER_HandleTranstion(TRANSITION_TYPE_NONE_TO_LIVE);
                }
                else
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                {
                    xstatus = OK;
                }
            }
            break;
        case TRANSITION_TYPE_NONE_TO_PLAYBACK:
            /* Nothing to be done here */
            break;
        default:
            break;
    }

    EPGE_DBG(("HandleTransitionfromNone: Return status = %u",xstatus));
    return xstatus;
}

static void HandleServiceOverrideLanguageInfo(void)
{
    SERVICE_REF                 serv_ref = {0};

    if((f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_LIVE)
        || (f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) ||
            (f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_PLAYBACK))
    {
        if((f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_LIVE) ||
            (f_streaming_state_ptr->transition_data.action.type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
        {
            serv_ref = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref;
            EPGE_DBG(("HandleServiceOverrideLanguageInfo :serv_ref = %u:%u:%u",serv_ref.service_id,serv_ref.transport_stream_id,serv_ref.original_network_id));
        }
        STREAM_HandleServiceOverrideLanguageInfo(f_streaming_state_ptr->decoder.xconn, &(serv_ref));
    }
}

static XSTATUS ProcessPendingAction (_in_ BOOLEAN notify_app)
{
    XSTATUS                     xstatus = XSTATUS_ERROR;
    XLOCATOR                    src_locator = {{{0}}};
    PLAYER_SESSION_START_PARAM  start_param  = {0};
    PLAYER_SESSION_HANDLE       session_handle = ILLEGAL_SESSION_HANDLE;
    PLAYER_STOP_MODE            video_stop_mode = PLAYER_STOP_MODE_DEFAULT;
    XCONNECTION                 xconnection = XCONNECTION_INVALID;
    PL_BLOCKED_EVENT            blocked_event_payload = {{0}};
    LOCATOR                     locator = {0};
    USHORT                      ch_no = 0;
    SERVICE_TYPE                service_type = 0;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    SERVICE_REF                 serv_ref = {0};
    XLONG                       rb_duration = 0;
    XPVR_RB_HANDLE              rbHandler;
    RB_STATES                   rb_state;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    CONTEXT_ID                  primary_context_id = CONTEXT_ID_INVALID;
#ifdef FEATURE_HEP_BILL_ON_VIEW
    VIEW_REPORT_START_PLAY_DATA view_report_pb_data = {{0},};
#endif
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE)
    LOCATOR decoder_locator = {0};
#endif

    EPGE_DBG((" Processing Pending Stream Entry - 0x%x",f_streaming_state_ptr->transition_data.pending_mask));

    if (f_streaming_state_ptr->transition_data.state == TRANSITION_STATE_PROGRESS)
    {
            ENGAPIContextGetPrimaryContextID(&primary_context_id);
            if ((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id == primary_context_id)
            {
                HandleServiceOverrideLanguageInfo();
            }

            switch (f_streaming_state_ptr->transition_data.action.type)
            {
            case STREAM_TYPE_LIVE:
                EPGE_DBG((" processing pending stream STREAM_TYPE_LIVE "));
                if (APPBASE_GetSourceLocatorFromServiceRef(&f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref,
                    &src_locator, FALSE) == XSTATUS_OK)
                {
                    EPGE_DBG((" ProcessPendingAction: transition_type = [%d]", f_streaming_state_ptr->transition_data.type));
                    if(f_streaming_state_ptr->transition_data.type  != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
                    {
                        blocked_event_payload.service_ref = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref;
                        blocked_event_payload.before_tune = TRUE;
                        blocked_event_payload.cache_info = f_streaming_state_ptr->transition_data.action.loc.extra_info.cache_info;
                        blocked_event_payload.private_data = (TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
                        BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE, &blocked_event_payload);
#ifdef FEATURE_TIME_BASED_BLOCK
                 TIMEBASEDBLOCK_EventHandler(TIME_BASED_BLOCK_EV_CHANNEL_CHANGE);
#endif
                    }

#ifdef FEATURE_HEP_BILL_ON_VIEW
                    view_report_pb_data.context_id =
                       (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
                    BILLONVIEW_HandleStreamTransition(STREAM_TYPE_LIVE, &view_report_pb_data);
#endif
                    EPGE_CHANNEL_CHANGE_DBG((" CCA: ProcessPendingAction: Calling StartPlayerSession()"));
                    EPGE_DBG((" ProcessPendingAction: Calling StartPlayerSession()"));

                    PopulatePlayerConfiguration(&start_param);

                    xstatus = StartPlayerSession(&start_param, &session_handle, &xconnection);

                    EPGE_DBG((" ProcessPendingAction: StartPlayerSession(): xstatus = %d, session_handle[%d], xconn[%d]", xstatus, session_handle, xconnection));
                    EPGE_CHANNEL_CHANGE_DBG((" CCA: ProcessPendingAction: StartPlayerSession() return xstatus = %d, session_handle[%d], xconn[%d]", xstatus, session_handle, xconnection));

#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)
                    STATISTICS_ENGINE_HandleChannelChange(&f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref);
#endif
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
                    /* Last viewed service is not getting updated when interactive is tuning to last viewed service on interactive exit
                     * as application type is still A_ITV */
                    APIServiceType(&f_streaming_state_ptr->decoder.loc.loc.srv_ref, &service_type);
                    APIServiceRefToPseudoCh(&f_streaming_state_ptr->decoder.loc.loc.srv_ref, &ch_no, BAT);

                    if((CLIENT_PureInteractiveExitExtension() == TRUE) && (service_type != SRVC_TYPE_PURE_INTERACTIVE && ch_no != 0))
                    {
                        /* Only when tuning from the current service to the next service, the current epg service will be set. If the service
                           transition is from none to live, the last epg service should not be updated. This is done to tune back
                           to the previously tuned service on exit of standby and pressing back key on the current tuned
                           service on itv scenarios.  */
                        if(f_streaming_state_ptr->decoder.loc.loc_type == LOCATOR_TYPE_DVB_SERVICE && f_streaming_state_ptr->transition_data.type != TRANSITION_TYPE_NONE_TO_LIVE)
                        {
                            ENGAPIAppStateSetLastEPGServiceViewed(&f_streaming_state_ptr->decoder.loc);
                        }
                    }
#endif

                    if ((XSTATUS_OK == xstatus) || (XSTATUS_ASYNCHRONOUS == xstatus))
                    {
                        xstatus = XSTATUS_OK;
#if defined(FEATURE_OPEN_APP_SUPPORT) && defined (FEATURE_EPG_ADS)
                        if ( f_is_first_live_tune_initiated == FALSE )
                        {
                            /* Initialize ADS Manager */
                            ENGAPIEPGADSInitializeAdManager();

                            /* Start ADS Acquisition */
                            if ( ENGAPIEPGADSStartAdAcquisition() != OK )
                            {
                                EPGE_ERROR_DBG(("PendingStartPlayBack: ENGAPIEPGADSStartAdAcquisition() has failed"));
                            }
                        }
#endif /* defined(FEATURE_OPEN_APP_SUPPORT) && defined (FEATURE_EPG_ADS) */

#if ((defined FEATURE_HYBRID_SERVICE_LIST) || ((defined FEATURE_OPEN_APP_SUPPORT) && (defined FEATURE_EPG_ADS)))
                        f_is_first_live_tune_initiated = TRUE;
#endif /* #if ((defined FEATURE_HYBRID_SERVICE_LIST) || ((defined FEATURE_OPEN_APP_SUPPORT) && (defined FEATURE_EPG_ADS))) */
                        f_streaming_state_ptr->decoder.stream_type = STREAM_TYPE_LIVE;
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                        /*alert------Need to get x-connection from session handle and update here
                          Below scenario will not valid in case of media gateway client because xconn will not retrived in
                          player start session . It will be populated when player start notification has come*/

                        f_streaming_state_ptr->decoder.xconn = xconnection;
                        f_streaming_state_ptr->decoder.uplayer_data.session_handle = session_handle;
                        f_streaming_state_ptr->decoder.loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        f_streaming_state_ptr->decoder.loc.loc.srv_ref.service_id = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id;
                        f_streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id;
                        f_streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id;
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = f_streaming_state_ptr->transition_data.action.session_handle);

                        /* CQ279109: If transition is happening from RBPB to Same Live (catchup Live).. no need to call chennel change handler*/
                        if (f_streaming_state_ptr->transition_data.type  != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
                        {
                            EPGE_DBG(("ProcessPendingAction:Calling SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
                            SYSTEM_RemoveTransientAspectRatioDisplayFormat();
                            f_streaming_state_ptr->decoder.loc.extra_info.cache_info = f_streaming_state_ptr->transition_data.action.loc.extra_info.cache_info;
                            SetDecoderLocatorToLPS();
                            locator.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;
                            locator.extra_info.cache_info = f_streaming_state_ptr->decoder.loc.extra_info.cache_info;
                            VIDEOGUARD_ChannelChangeHandler((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                                                                         &locator);
                        }
                        else
                        {
                            SetDecoderLocatorToLPS();
                        }

                        if (notify_app == TRUE || f_streaming_state_ptr->transition_data.action.is_fast_zap_tune  == TRUE)
                        {
                            EPGE_DBG(("ProcessPendingAction: Notifying  TUNE_STATE_INITIATED to EPG"));
                            NotifyJava_StreamTuneStateChange (TUNE_STATE_INITIATED);
                        }
                    }
                    else if (TS_NOT_FOUND_IN_NETWORK == xstatus)
                    {
                        /* Clear the current decoder info */
                        EPGE_DBG(("ProcessPendingAction: TS_NOT_FOUND_IN_NETWORK Clearing the current"
                            "decoder info,CA status, blocked and parental probelms"));
                        VIDEOGUARD_HandleStreamStop((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                        BLOCKED_HandleStreamStop((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                        PARENTAL_HandleStreamStop((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                        memset (&f_streaming_state_ptr->decoder, 0, sizeof(f_streaming_state_ptr->decoder));
                        SetDecoderLocatorToLPS();
                        f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;
                        if(notify_app == TRUE || f_streaming_state_ptr->transition_data.action.is_fast_zap_tune == TRUE)
                        {
                            EPGE_DBG(("ProcessPendingAction: Notifying  TUNE_STATE_TS_NOT_FOUND to EPG"));
                            NotifyJava_StreamTuneStateChange(TUNE_STATE_TS_NOT_FOUND);
                        }
#ifdef FEATURE_UPNP_MEDIARENDERER
                            locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                            locator.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;
                            REMOTEAVTACTION_NotifyStreamErrors(
                                &locator, f_streaming_state_ptr->transition_data.action.type, AVT_ERROR_CONTENT_NOT_FOUND);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                    }
                    else
                    {
#ifdef FEATURE_UPNP_MEDIARENDERER
                        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        locator.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;
                        REMOTEAVTACTION_NotifyStreamErrors(
                            &locator, f_streaming_state_ptr->transition_data.action.type, AVT_ERROR_UNSPECIFIED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                        if ((XSTATUS_ERROR == xstatus) || (xstatus == XPVR_ERR_UNKOWN_SERVICE))
                        {
                            EPGE_DBG((" NotifyMP_StreamStateChange with STREAM_STATE_START_FAILED "));
                            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_START_FAILED;
                            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = f_streaming_state_ptr->transition_data.action.session_handle);
                            NotifyMP_StreamStateChange(STREAM_STATE_START_FAILED, (XSTATUS_ERROR == xstatus) ? ERROR_REASON_CODE_OK:ERROR_REASON_CODE_PLAYER_UNKNOWN_SERVICE);
                        }
#endif /*ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */
                    }
                }
                break;

            case STREAM_TYPE_PLAYBACK:
                EPGE_DBG((" processing pending stream STREAM_TYPE_PLAYBACK "));
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
                /*IP Client use case-On playback get xtv event service info from Media Gateway*/
                if(XSTATUS_ASYNCHRONOUS != ENGAPIXtvEimGetXTVEventServiceInfoFromMgw(
                                            &(f_streaming_state_ptr->transition_data.action.loc),
                                            (ULONG)notify_app))
                {
                    EPGE_DBG((" ProcessPendingAction : Calling PendingStartIpClientPlayBack"));
                    xstatus = PendingStartIpClientPlayBack(notify_app);
                }
                else
                {
                    xstatus = XSTATUS_OK;
                }
#else
                xstatus = PendingStartPlayBack(
                            &(f_streaming_state_ptr->transition_data.action.loc),
                            f_streaming_state_ptr->transition_data.action.position,
                            notify_app);
                SetDecoderLocatorToLPS();

                EPGE_DBG(("ProcessPendingAction:Calling SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
                SYSTEM_RemoveTransientAspectRatioDisplayFormat();
#endif

#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE)
                XTVSIM_GetServiceLocatorFromXtvLocator(&(f_streaming_state_ptr->transition_data.action.loc), &decoder_locator);
                STATISTICS_ENGINE_HandleChannelChange(&decoder_locator.loc.srv_ref);
#endif

                break;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                EPGE_DBG((" processing pending stream STREAM_TYPE_REVIEWBUFFER_PLAYBACK "));
                rb_state = XTVREVIEWBUFFER_GetRBSTATE();

                if (rb_state == RB_STATE_STARTED)
                {
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
                    PopulatePlayerConfiguration(&start_param);
                    start_param.start_param.httpPlay.speed = f_streaming_state_ptr->transition_data.action.speed;
                    xstatus = StartPlayerSession(&start_param, &session_handle, &xconnection);
#else
                    XTVREVIEWBUFFER_GetRBHandler(&rbHandler);

                    GetPlayerConfigurationForRBPlayback(&start_param,rbHandler);
                    xstatus = StartPlayerSession(&start_param, &session_handle, &xconnection);
                    EPGE_DBG(("ProcessPendingAction:: RB_PLAYBACK:StartPlayerSession::xstatus[%d]",xstatus));
#endif
                }
                if (XSTATUS_OK == xstatus)
                {
                    f_streaming_state_ptr->decoder.stream_type = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
                    f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                    f_streaming_state_ptr->decoder.xconn = xconnection;
                    f_streaming_state_ptr->decoder.uplayer_data.session_handle = session_handle;
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
                    XPVR_GetProgramId(xconnection, &(f_streaming_state_ptr->decoder.loc.loc.xtv_prog_id));
#endif
                }
                else
                {
                    if ((f_streaming_state_ptr->decoder.xconn != XCONNECTION_INVALID) &&
                        (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE))
                    {
                        ConfigureLiveVideoStopMode(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                                        PLAYER_STOP_MODE_DEFAULT);
                    }

                    if(notify_app == TRUE || f_streaming_state_ptr->transition_data.action.is_fast_zap_tune == TRUE)
                    {
                        NotifyJava_StreamStateChange (STREAM_TYPE_REVIEWBUFFER_PLAYBACK,
                                    STREAM_STATE_START_FAILED, ERROR_REASON_CODE_FILE_ERROR, TRUE);
                        EPGE_DBG(("ProcessPendingAction: Notifying EPG Failed to start playback"));
                    }
#ifdef FEATURE_UPNP_MEDIARENDERER
                        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        locator.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;
                        REMOTEAVTACTION_NotifyStreamErrors(
                            &locator, f_streaming_state_ptr->transition_data.action.type, AVT_ERROR_UNSPECIFIED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                }
                SetDecoderLocatorToLPS();
                break;

            case STREAM_TYPE_REVIEWBUFFER:
                EPGE_DBG((" processing pending stream STREAM_TYPE_REVIEWBUFFER "));
                XTVCONTROL_GetReviewBufferDuration(&rb_duration);
                if (rb_duration>0)
                {
                    serv_ref.service_id = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id;
                    serv_ref.transport_stream_id = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id;
                    serv_ref.original_network_id = f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id;
                }
                break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            case STREAM_TYPE_NONE:
                EPGE_DBG((" processing pending stream STREAM_TYPE_NONE "));
                /* CQ762335: Ensure live is running before calling StopLive */
                if (IS_LIVE_RUNNING())
                {
                    GetLiveVideoStopMode(&video_stop_mode);
                    xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                                    video_stop_mode, PLAYER_ERROR_REASON_OK);
                    EPGE_DBG(("ProcessPendingAction: StopPlayerSession return [%d]",xstatus));

                    if (xstatus == XSTATUS_OK)
                    {
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);

                        f_streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;

                        ClearTransitionData();
                    }
                    else
                    {
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                        EPGE_FATAL_DBG(("ProcessPendingAction : Stream failed to stop"));
                    }
                }
                else if (IS_PLAYBACK_RUNNING() || IS_RB_PLAYBACK_RUNNING())
                {
#ifdef ENABLE_MR_DVR_CLIENT
                    UpdateLastViewedPosition(0);
#endif
                    xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                                f_streaming_state_ptr->transition_data.action.stop_mode,
                                                PLAYER_ERROR_REASON_OK);
                    EPGE_DBG(("ProcessPendingAction: StopPlayerSession status %d",xstatus));

                    ResetVideoStopMode();

                    if(xstatus == XSTATUS_OK)
                    {
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                        SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);

                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                        EnableWatermarkingContent(f_streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
                    }
                    else
                    {
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                        EPGE_FATAL_DBG(("ProcessPendingAction : Stream failed to stop"));
                    }

                }
                else if(f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)
                {
                    xstatus = XSTATUS_OK;
                    EPGE_DBG((" ProcessPendingAction: Stream stop already requested"));
                }
                break;

             default:
                    break;
            }
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        if(f_streaming_state_ptr->transition_data.action.type != STREAM_TYPE_PLAYBACK)
#endif
        {
            memset(&f_streaming_state_ptr->transition_data.action, '\0', sizeof(TRANSITION_PARAMS));
            f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
            f_streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
            f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
            f_streaming_state_ptr->transition_data.action.type = STREAM_TYPE_NONE;
            ResetVideoStopMode();
            DumpCurrentStreamState();
        }
    }
    EPGE_EXIT_DBG(("ProcessPendingAction returns %u",xstatus));
    return xstatus;
}

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static XSTATUS PendingStartIpClientPlayBack(BOOLEAN notify_app)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("PendingStartIpClientPlayBack : Calling PendingStartPlayBack notify_app %d", notify_app));

    xstatus = PendingStartPlayBack( &(f_streaming_state_ptr->transition_data.action.loc),
                                    f_streaming_state_ptr->transition_data.action.position,
                                    notify_app);
    SetDecoderLocatorToLPS();

    EPGE_DBG(("PendingStartIpClientPlayBack:Calling SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
    SYSTEM_RemoveTransientAspectRatioDisplayFormat();

    memset(&f_streaming_state_ptr->transition_data.action, '\0', sizeof(TRANSITION_PARAMS));
    f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
    f_streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
    f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
    f_streaming_state_ptr->transition_data.action.type = STREAM_TYPE_NONE;
    ResetVideoStopMode();
    DumpCurrentStreamState();

    return xstatus;
}
#endif

#ifdef FEATURE_DATA_RETRIEVER

static XSTATUS GetPlaybackURL(_in_ LOCATOR *xtv_locator, _out_ XUCHAR *pb_uri)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
    DR_DATA dr_data = {{{{0}}}};
    CONTENT_ORIGIN_TYPE origin_type = xtv_locator->origin_type;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;
#ifdef FEATURE_DRM_ABR_VOD
    USHORT drm_token_asset_id_len = 0;
#endif /* FEATURE_DRM_ABR_VOD */

    if ((f_streaming_state_ptr->transition_data.action.dr_request_id != INVALID_DR_REQUEST_ID) &&
        (f_streaming_state_ptr->transition_data.action.md_req_info.md_req_status == METADATA_REQ_STATUS_SUCCESS))
    {
        if (DATARETRIEVER_FetchData(f_streaming_state_ptr->transition_data.action.dr_request_id, &dr_data) == OK)
        {
            CU_GetContentSource(xtv_locator->content_identifier, &content_source);
            if(content_source == CU_CONTENT_SOURCE_PPS)
            {
#ifdef FEATURE_DRM_ABR_VOD
                /* PPS is only returning the content playback URL (not completly delivery params) */
                dr_data.playback_data.delivery_detail[0].delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_HLSABR;
#else
                dr_data.playback_data.delivery_detail[0].delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
#endif
            }
            delivery_type = dr_data.playback_data.delivery_detail[0].delivery_type;
            f_streaming_state_ptr->decoder.content_delivery_type = delivery_type;
            if ((delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HOME_NETWORK) &&
                (origin_type == ORIGIN_TYPE_HOME_NETWORK))
            {
#ifdef FEATURE_MR_DVR_CLIENT
                /* copy content to f_streaming_state_ptr->action.nw_event_cache for MR DVR */
                f_streaming_state_ptr->decoder.nw_event_cache.recorded_time =
                                        dr_data.playback_data.content_detail.recorded_time;
                f_streaming_state_ptr->decoder.nw_event_cache.duration =
                                        dr_data.playback_data.content_detail.duration;
                f_streaming_state_ptr->decoder.nw_event_cache.main_genre =
                                        dr_data.playback_data.content_detail.main_genre;
                f_streaming_state_ptr->decoder.nw_event_cache.sub_genre =
                                        dr_data.playback_data.content_detail.sub_genre;
                f_streaming_state_ptr->decoder.nw_event_cache.content_bits =
                                        dr_data.playback_data.content_detail.content_bits;
                f_streaming_state_ptr->decoder.nw_event_cache.parental_rating =
                                        dr_data.playback_data.content_detail.parental_rating;
                f_streaming_state_ptr->decoder.nw_event_cache.content_type =
                                        dr_data.playback_data.content_detail.content_type;
                f_streaming_state_ptr->decoder.nw_event_cache.channel_number =
                                        dr_data.playback_data.content_detail.channel_number;
                memcpy(&f_streaming_state_ptr->decoder.nw_event_cache.service_ref,
                        &dr_data.playback_data.content_detail.service_ref,
                        sizeof(SERVICE_REF));
#ifdef FEATURE_HEP_BILL_ON_VIEW
                f_streaming_state_ptr->decoder.nw_event_cache.report_status =
                                        dr_data.playback_data.content_detail.view_report.report.report_status;
                f_streaming_state_ptr->decoder.nw_event_cache.prog_id =
                                        dr_data.playback_data.content_detail.view_report.report.prog_id;
                f_streaming_state_ptr->decoder.nw_event_cache.offer_id =
                                        dr_data.playback_data.content_detail.view_report.report.offer_id;
                f_streaming_state_ptr->decoder.nw_event_cache.is_hep =
                                        dr_data.playback_data.content_detail.view_report.is_hep;
                EPGE_DBG(("GetPlaybackURL : View Report Data --> is_hep = %d, "\
                    "report status = %d, prog_id = %d, offer_id = %d",
                f_streaming_state_ptr->decoder.nw_event_cache.is_hep,
                f_streaming_state_ptr->decoder.nw_event_cache.report_status,
                f_streaming_state_ptr->decoder.nw_event_cache.prog_id,
                f_streaming_state_ptr->decoder.nw_event_cache.offer_id));
#endif
                f_streaming_state_ptr->decoder.nw_event_cache.is_valid = TRUE;

                EPGE_DBG((" GetPlaybackURL : XPVR_PLAY_PROGRAM_TYPE_MRDVR"));
                if ((APIStrnCpy(pb_uri,dr_data.playback_data.delivery_detail[0].pb_uri,
                        (MAX_EVENT_FILE_NAME))) == OK)
                {
                    xstatus = XSTATUS_OK;
                }
#endif
            }
             else if ((((delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_NDSABR) || (delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HLSABR)) &&
                (origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
#ifdef FEATURE_MS_SMOOTH_STREAMING
                ||
                (delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_SMOOTHABR) &&
                (origin_type == ORIGIN_TYPE_REMOTE_NETWORK)
#endif /* FEATURE_MS_SMOOTH_STREAMING */
                )
            {
                EPGE_DBG((" GetPlaybackURL : XPVR_PLAY_PROGRAM_TYPE_ABR_VOD"));

                if ((APIStrnCpy(pb_uri,dr_data.playback_data.delivery_detail[0].pb_uri,
                      (MAX_URI_LEN))) == OK)
                {
                    xstatus = XSTATUS_OK;
                }
#ifdef FEATURE_DRM_ABR_VOD
                EPGE_DBG(("ABR VOD PLAYBACK f_playback_config.extra_pb_info.encryption_scheme = %d",
                                            f_playback_config.extra_pb_info.encryption_scheme));
                if(f_playback_config.extra_pb_info.encryption_scheme == DRM)
                {
                    if (f_playback_config.extra_pb_info.fecm.data != NULL)
                    {
                        APIFree(f_playback_config.extra_pb_info.fecm.data);
                        f_playback_config.extra_pb_info.fecm.data = NULL;
                    }

                    f_playback_config.extra_pb_info.fecm.data = APIMalloc(CASM_MAX_PURCHASE_BUNDLE_SIZE);
                    if (f_playback_config.extra_pb_info.fecm.data != NULL)
                    {
                        memset(f_playback_config.extra_pb_info.fecm.data, 0, CASM_MAX_PURCHASE_BUNDLE_SIZE);
                        xstatus = APIStrLen((const UBYTE *) dr_data.playback_data.delivery_detail[0].drm_token,
                                                            &drm_token_asset_id_len);

                        if ((xstatus == XSTATUS_OK) &&
                            (APIStrnCpy(f_playback_config.extra_pb_info.fecm.data,
                            dr_data.playback_data.delivery_detail[0].drm_token, drm_token_asset_id_len)) == OK)
                        {
                            EPGE_DBG(("GetPlaybackURL Copied DRM token length - %d", drm_token_asset_id_len));
                            f_playback_config.extra_pb_info.fecm.length = drm_token_asset_id_len;
                            xstatus = XSTATUS_OK;
                            f_playback_config.config_mask = f_playback_config.config_mask | PB_CONFIG_FECM_MASK;
                        }
                    }

                    if (f_playback_config.extra_pb_info.asset_id.physical_content_identifier != NULL)
                    {
                        APIFree(f_playback_config.extra_pb_info.asset_id.physical_content_identifier);
                        f_playback_config.extra_pb_info.asset_id.physical_content_identifier = NULL;
                    }
                    f_playback_config.extra_pb_info.asset_id.physical_content_identifier =
                                                                        APIMalloc(MAX_PHYSICAL_CONTENT_ID_LEN);
                    if (f_playback_config.extra_pb_info.asset_id.physical_content_identifier != NULL)
                    {
                        memset(f_playback_config.extra_pb_info.asset_id.physical_content_identifier, 0,
                                                                                MAX_PHYSICAL_CONTENT_ID_LEN);
                        xstatus = APIStrLen((const UBYTE *)
                                            dr_data.playback_data.delivery_detail[0].physical_content_id,
                                            &drm_token_asset_id_len);
                        if ((xstatus == XSTATUS_OK) &&
                            (APIStrnCpy(f_playback_config.extra_pb_info.asset_id.physical_content_identifier,
                            dr_data.playback_data.delivery_detail[0].physical_content_id, drm_token_asset_id_len)) == OK)
                        {
                            EPGE_DBG(("GetPlaybackURL copied Asset Id length - %d", drm_token_asset_id_len));
                            f_playback_config.extra_pb_info.fecm.length = drm_token_asset_id_len;
                            xstatus = XSTATUS_OK;
                            f_playback_config.config_mask =
                                f_playback_config.config_mask | PB_CONFIG_PHYSICAL_ASSET_ID_MASK;
                        }
                    }
                }
#endif /* FEATURE_DRM_ABR_VOD */
            }
        }
        /*Destroy the DR request */
        DestroyPlaybackDRRequest();
    }
    return xstatus;
}
#endif /*FEATURE_DATA_RETRIEVER*/


static XSTATUS
    PendingStartPlayBack(_in_ LOCATOR *xtv_locator, _in_ XULONG position, _in_ BOOLEAN notify_app)
    {
        /*CQ#120686 - Live pause stopping confirmation screen displayed if tried to playback the recording events */
        XSTATUS xstatus = XSTATUS_ERROR;
        PLAYER_SESSION_START_PARAM player_start_param = {0};
        ULONG reason_code = ERROR_REASON_CODE_OK;
        METADATA_REQ_STATUS md_req_status = f_streaming_state_ptr->transition_data.action.md_req_info.md_req_status;


#ifdef FEATURE_DRM_ABR_VOD
        PDATA_TYPE fecm;
        PDATA_TYPE physical_content_id;
#endif /* FEATURE_DRM_ABR_VOD */

        EPGE_DBG(("PendingStartPlayBack: xprogram_id = %u",xtv_locator->loc.xtv_prog_id));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        EPGE_DBG(("PendingStartPlayBack: content_identifier = %s",xtv_locator->content_identifier));
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

        if(IsValidPlaybackRequest(xtv_locator) == FALSE)
        {
            EPGE_DBG(("PendingStartPlayBack: Invalid locator for playback!!!"));
            return xstatus;
        }

        f_streaming_state_ptr->decoder.stream_type = STREAM_TYPE_PLAYBACK;

        /* In case of VOD playback content identifer is enough to startplayback().
           In case of CDVR plyabck this component will request data retriver component for playback URL.
           So md_req_status will be METADATA_REQ_STATUS_NONE in case of VOD play &
           it should be METADATA_REQ_STATUS_SUCCESS in case of CDVR playback.
        */
        if (md_req_status != METADATA_REQ_STATUS_FAILED)
        {

#ifdef FEATURE_DRM_ABR_VOD
            player_start_param.start_param.abrcontent.phfecm = &fecm;
            player_start_param.start_param.abrcontent.physicalContentID = &physical_content_id;
#endif /* FEATURE_DRM_ABR_VOD */

            xstatus = GetPlayerConfigurationForPlayback(&player_start_param, position, xtv_locator);

            f_playback_config.valid_session = FALSE;
            memset(&(f_playback_config.pb_locator), 0, sizeof(LOCATOR));

            if (xstatus == XSTATUS_OK)
            {
                /* ULive00902876: Allow PDL trailer playback(FTA content) based on client
                        configuration CA waive of should be set before playback xconn created*/
                if (CLIENT_OverrideCAClearModeOnTrailerPlayback() == TRUE)
                {
                    /* For MRDVR, the content type will be reterived from cached event info */
                    if (XTVEIM_GetCurrentXTVEventContentType(xtv_locator) == CONTENT_TYPE_TRAILERS)
                    {
                        VIDEOGUARD_CaOverrideClearModePermission(TRUE);
                    }
                }
                /* Starting the playback */
                xstatus = StartPlayBack(&player_start_param, xtv_locator);
#ifdef FEATURE_DRM_ABR_VOD
                /* After setting fecm data with core ,free memory allocated for it.*/
                if (f_playback_config.extra_pb_info.fecm.data != NULL)
                {
                    APIFree(f_playback_config.extra_pb_info.fecm.data);
                    f_playback_config.extra_pb_info.fecm.data = NULL;
                }
                if(f_playback_config.extra_pb_info.asset_id.physical_content_identifier != NULL)
                {
                     APIFree(f_playback_config.extra_pb_info.asset_id.physical_content_identifier);
                    f_playback_config.extra_pb_info.asset_id.physical_content_identifier = NULL;
                }
#endif
             }
        }

        if (xstatus != XSTATUS_OK)
        {
            /* ULive00902876: Reset the ca override permission if it is set */
            VIDEOGUARD_CaOverrideClearModePermission(FALSE);

            EPGE_ERROR_DBG(("PendingStartPlayBack: Failed to start playback"));
            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_START_FAILED;
            EPGE_DBG(("PendingStartPlayBack: notify_app:%d", notify_app));

            if(notify_app == TRUE)
            {
                if (md_req_status != METADATA_REQ_STATUS_FAILED)
                {
                    reason_code = GetErrorReasonCodeFromXstatus(xstatus);
                }
                else /* METADATA_REQ_STATUS_FAILED indicates fetching plyaback URL from server failed for CDVR PB request */
                {
                   reason_code = f_streaming_state_ptr->transition_data.action.md_req_info.error_reason_code;
                }

                NotifyJava_StreamStateChange(f_streaming_state_ptr->decoder.stream_type,
                 f_streaming_state_ptr->decoder.stream_state, reason_code, TRUE);
                EPGE_DBG(("PendingStartPlayBack: Notifying EPG. Failed to start playback"));
            }
#ifdef FEATURE_UPNP_MEDIARENDERER
            REMOTEAVTACTION_NotifyStreamErrors(
                xtv_locator, f_streaming_state_ptr->transition_data.action.type, AVT_ERROR_UNSPECIFIED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
        }

        EPGE_DBG(("PendingStartPlayBack: Return status = %u",xstatus));

        return xstatus;
    }

static void GetPlayerConfigurationForRBPlayback(_in_out_ PLAYER_SESSION_START_PARAM *param,
                                                         _in_ XPVR_RB_HANDLE rb_handle)
{
    param->play_type = PLAYER_TYPE_LOCAL;
    param->context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
    param->start_param.hddplay.rb_handle = rb_handle;

    param->start_param.hddplay.speed = f_streaming_state_ptr->transition_data.action.speed;
    param->start_param.hddplay.position_in_ms = f_streaming_state_ptr->transition_data.action.position;
    param->start_param.hddplay.offset = f_streaming_state_ptr->transition_data.action.position_origin;
}


static XSTATUS GetPlayerConfigurationForRemotePlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                        _in_ XULONG position, _in_ LOCATOR *xtv_locator)
    {
       XSTATUS xstatus = XSTATUS_ERROR;

#ifdef FEATURE_DRM_ABR_VOD
       UBYTE *temp_drm = NULL;
       ULONG drm_len = 0;
       ULONG temp_count = 0;


       if (f_playback_config.valid_session == TRUE)
       {
           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_SPEED_MASK))
           {
               param->start_param.abrcontent.speed = f_playback_config.speed;
               EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: speed:[%d]", f_playback_config.speed));
           }

           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_POSITION_MASK))
           {
               param->start_param.abrcontent.position_in_ms = position;
               param->start_param.abrcontent.offset = f_playback_config.offset;

               EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: offset : [%d] position: [%d] ",
                             f_playback_config.offset, position));
           }

           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_LED_MODE_MASK))
           {
               param->start_param.abrcontent.led_mode = f_playback_config.led_mode;

               EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: led_mode :[%d]", f_playback_config.led_mode));
           }


           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_ENCRYPTION_SCHEME_MASK))
           {
                param->start_param.abrcontent.drmFlags = f_playback_config.extra_pb_info.encryption_scheme;

                EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: encryption_scheme :[%d]",
                        f_playback_config.extra_pb_info.encryption_scheme));
           }

           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_OFFER_ID_MASK))
           {
                param->start_param.abrcontent.offer_id = f_playback_config.extra_pb_info.offer_id;

                EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: offer Id :[%d]",
                        f_playback_config.extra_pb_info.offer_id));
           }
           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_CATCHUP_MASK))
           {
                param->start_param.abrcontent.isCatchUp = f_playback_config.is_catchup;
                EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: is_catchup :[%d]",
                f_playback_config.is_catchup));
           }

       }
       else
       {
           param->start_param.abrcontent.speed = PVR_SPEED_PLAY;
           param->start_param.abrcontent.position_in_ms = position;
           param->start_param.abrcontent.offset = XPOSITION_OFFSET_START;
           param->start_param.abrcontent.led_mode = E_XLED_MODE_NORMAL;
       }

       EPGE_DBG((" GetPlayerConfigurationForRemotePlayback : XPVR_PLAY_PROGRAM_TYPE_ABR_VOD"));

       if(IsMetaDataQueryRequired(&f_streaming_state_ptr->transition_data.action.loc))
       {
           xstatus = GetPlaybackURL(xtv_locator, param->start_param.abrcontent.content_url);
       }
       else
       {
/* The delivery type has to be given by CMDC. But when PRM is used, for certain cases CMDC is not queried, instead the PRM query is used.  */
/* Currently PRM server is not provisioned to provide the delivery type, till the PRM server is provisioned, below code serves the purpose */
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
           f_streaming_state_ptr->decoder.content_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_HLSABR;
#endif
           xstatus  = XSTATUS_OK;
       }

       EPGE_DBG(("f_playback_config.extra_pb_info.encryption_scheme = %d",
                                                    f_playback_config.extra_pb_info.encryption_scheme));

       if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_FECM_MASK))
       {
           APIStrLen((const UBYTE*) f_playback_config.extra_pb_info.fecm.data,
                                                (USHORT*) &f_playback_config.extra_pb_info.fecm.length);
           if (f_playback_config.extra_pb_info.encryption_scheme == DRM)
           {
               temp_drm = APIMalloc(f_playback_config.extra_pb_info.fecm.length + 1);

               drm_len = hfecm_base64_decode(temp_drm,
                                         f_playback_config.extra_pb_info.fecm.data,
                                         f_playback_config.extra_pb_info.fecm.length);

               /* After setting fecm data with core ,free memory allocated for it.*/
               if (f_playback_config.extra_pb_info.fecm.data != NULL)
               {
                   APIFree(f_playback_config.extra_pb_info.fecm.data);
               }

                   f_playback_config.extra_pb_info.fecm.data = temp_drm;
                   f_playback_config.extra_pb_info.fecm.length = (XUSHORT)drm_len;
           }

           param->start_param.abrcontent.phfecm->data = f_playback_config.extra_pb_info.fecm.data;
           param->start_param.abrcontent.phfecm->length = f_playback_config.extra_pb_info.fecm.length;
       }

       if (f_playback_config.extra_pb_info.encryption_scheme == DRM)
       {
           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_PHYSICAL_ASSET_ID_MASK))
           {
             APIStrLen((const UBYTE *) f_playback_config.extra_pb_info.asset_id.physical_content_identifier,
                                      (USHORT *) &f_playback_config.extra_pb_info.asset_id.length);

             param->start_param.abrcontent.physicalContentID->data = f_playback_config.extra_pb_info.asset_id.physical_content_identifier;
             param->start_param.abrcontent.physicalContentID->length = f_playback_config.extra_pb_info.asset_id.length;
           }
#ifdef ABR_DRM_VOD_DEBUG
           for(temp_count = 0; temp_count< drm_len ; temp_count++)
           {
               EPGE_DBG(("%x ", temp_drm[temp_count]));
           }

           for(temp_count = 0; temp_count < f_playback_config.extra_pb_info.asset_id.length; temp_count++)
           {
               EPGE_DBG(("%x ", f_playback_config.extra_pb_info.asset_id.physical_content_identifier[temp_count]));
           }
#endif /* ABR_DRM_VOD_DEBUG */

       }
#else
          xstatus = XSTATUS_ERROR;
#endif
          EPGE_DBG(("GetPlayerConfigurationForRemotePlayback: xstatus:[%d]", xstatus));
          return xstatus;
    }


static XSTATUS GetPlayerConfigurationForLocalAndHomeNetworkPlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                        _in_ XULONG position, _in_ LOCATOR *xtv_locator)
    {
       XSTATUS xstatus = XSTATUS_ERROR;
       param->start_param.hddplay.rb_handle = XPVR_RB_HANDLE_ILLEGAL;

       if (f_playback_config.valid_session == TRUE)
       {
           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_SPEED_MASK))
           {
               param->start_param.hddplay.speed = f_playback_config.speed;
               EPGE_DBG(("GetPlayerConfigurationForLocalAndHomeNetworkPlayback: speed:[%d]", f_playback_config.speed));
           }

           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_POSITION_MASK))
           {
               param->start_param.hddplay.position_in_ms = position;
               param->start_param.hddplay.offset = f_playback_config.offset;

               EPGE_DBG(("GetPlayerConfigurationForLocalAndHomeNetworkPlayback: offset : [%d] position: [%d] ",
                    f_playback_config.offset, position));
           }

           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_PREVIEW_MODE_MASK))
           {
               param->start_param.hddplay.is_preview = f_playback_config.preview_mode;
               EPGE_DBG(("GetPlayerConfigurationForLocalAndHomeNetworkPlayback: preview_mode:[%d]", f_playback_config.preview_mode));
           }

           if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_LED_MODE_MASK))
           {
               param->start_param.hddplay.led_mode = f_playback_config.led_mode;
               EPGE_DBG(("GetPlayerConfigurationForLocalAndHomeNetworkPlayback: led_mode :[%d]", f_playback_config.led_mode));
           }

       }
       else
       {
           param->start_param.hddplay.speed = PVR_SPEED_PLAY;
           param->start_param.hddplay.position_in_ms = position;
           param->start_param.hddplay.offset = XPOSITION_OFFSET_START;
           param->start_param.hddplay.is_preview = XFALSE;
           param->start_param.hddplay.led_mode = E_PLED_MODE_NORMAL;
       }

       if(xtv_locator->origin_type == ORIGIN_TYPE_LOCAL)
       {
           EPGE_DBG((" GetPlayerConfigurationForLocalAndHomeNetworkPlayback : XPVR_PLAY_PROGRAM_TYPE_LOCAL"));
           xstatus = XSTATUS_OK;
       }
       else if (xtv_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
       {
#ifdef FEATURE_MR_DVR_CLIENT
           EPGE_DBG((" GetPlayerConfigurationForLocalAndHomeNetworkPlayback : XPVR_PLAY_PROGRAM_TYPE_MRDVR"));

           xstatus = GetPlaybackURL(xtv_locator, param->start_param.hddplay.content_url);
           EPGE_DBG((" PendingStartPlayBack : Call XPVR_StartPlayProgramEx with URI \"%s\"", param->start_param.hddplay.content_url));
#else
           xstatus = XSTATUS_ERROR;
#endif
       }
       else
       {
           xstatus = XSTATUS_ERROR;
       }

       EPGE_DBG(("GetPlayerConfigurationForLocalAndHomeNetworkPlayback: xstatus:[%d]", xstatus));
       return xstatus;
    }

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
static XSTATUS GetPlayerConfigurationForIPClientPlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                                            _in_ LOCATOR *xtv_locator)
{

    STATUS status = ERROR;
    CU_PS_CONTENT_REF cu_ps_content_ref = {0};
    MEDIASERVER_SETTINGS media_server_settings = {0};

    /*Dont pass the rb value in case of playback */
    param->start_param.httpPlay.speed = PVR_SPEED_PLAY;
    param->sourceDevType = PLAYER_SOURCE_DEVICE_TYPE_VERICAL_WITHOUT_TRANSCODING;

    cu_ps_content_ref.program_id = xtv_locator->loc.xtv_prog_id;

    status = MGWCLIENT_GetMediaServerSettings(&media_server_settings);
    if( OK == status)
    {
        cu_ps_content_ref.udn = media_server_settings.device_udn;
    }
    EPGE_DBG(("GetPlayerConfigurationForIPClientPlayback: content_id[%s]", xtv_locator->content_identifier));

    status |= CU_CreateContentIdentifier(CU_CONTENT_SOURCE_HN,
                 CU_CONTENT_TYPE_PVR, &cu_ps_content_ref, param->content_id,
                 EPGE_MAX_LOCATOR_URI_LENGTH);
    EPGE_DBG(("GetPlayerConfigurationForIPClientPlayback: status:[%d],content_id[%s]", status, param->content_id));

    return (status == OK) ? XSTATUS_OK : XSTATUS_ERROR;

}
#endif
static XSTATUS GetPlayerConfigurationForPlayback(_in_ PLAYER_SESSION_START_PARAM *param,
                                                        _in_ XULONG position, _in_ LOCATOR *xtv_locator)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        param->play_type = PLAYER_TYPE_LOCAL;
        param->context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        param->start_param.httpPlay.position = position;
        xstatus = GetPlayerConfigurationForIPClientPlayback(param, xtv_locator);
#else
        memcpy(param->content_id, xtv_locator->content_identifier,EPGE_MAX_LOCATOR_URI_LENGTH);

        if (xtv_locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK)
        {
            xstatus=GetPlayerConfigurationForRemotePlayback(param, position, xtv_locator);
        }
        else
        {
            xstatus=GetPlayerConfigurationForLocalAndHomeNetworkPlayback(param, position, xtv_locator);
        }
#endif
        EPGE_DBG(("GetPlayerConfigurationForPlayback: xstatus:[%d]", xstatus));
        return xstatus;
    }

static XSTATUS
    StartPlayBack(_in_ PLAYER_SESSION_START_PARAM *param,
    _in_ LOCATOR *xtv_locator)
    {
        XSTATUS          xstatus = XSTATUS_OK;
        XCONNECTION  xconnection = XCONNECTION_INVALID;
        PLAYER_SESSION_HANDLE session_handle = ILLEGAL_SESSION_HANDLE;
        DVB_SERVICE_INFO serv_info   = {0};
        LOCATOR          service_locator = {0};
#ifdef FEATURE_HEP_BILL_ON_VIEW
        VIEW_REPORT_START_PLAY_DATA view_report_pb_data = {{0},};
#endif

        EPGE_DBG((" StartPlayBack : XPVR_PlayParamsSetProgID called for xprogram_id = %ld ",
                               xtv_locator->loc.xtv_prog_id));
#ifdef FEATURE_HEP_BILL_ON_VIEW
#ifdef ENABLE_MR_DVR_CLIENT
        if (xtv_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
            memcpy(&(view_report_pb_data.nw_event_cache),
                &(f_streaming_state_ptr->decoder.nw_event_cache), sizeof(NW_EVENT_CACHE));
        }
#endif
        memcpy(&(view_report_pb_data.xtv_locator), xtv_locator, sizeof(LOCATOR));
        view_report_pb_data.context_id =
            (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
        view_report_pb_data.position = f_streaming_state_ptr->transition_data.action.position;

        /* The reason why this function is called before start play is that,
                   incase retrieve HEP info for the event failed, playback should not be allowed! */
        xstatus = BILLONVIEW_HandleStreamTransition(STREAM_TYPE_PLAYBACK, &view_report_pb_data);
        EPGE_DBG((" StartPlayBack: BILLONVIEW_HandleStreamTransition returns status = %d", xstatus));
#endif /* FEATURE_HEP_BILL_ON_VIEW */

        if (XSTATUS_OK == xstatus)
        {
            xstatus = StartPlayerSession(param, &session_handle, &xconnection);

            EPGE_DBG((" StartPlayBack: StartPlayerSession(): xstatus = %d, session_handle[%d], xconn[%d]", xstatus, session_handle, xconnection));

            if ( xstatus == XSTATUS_OK)
            {
                ENGAPIXtvEimGetXTVEventServiceInfo(xtv_locator,&serv_info);

                SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle=
                    f_streaming_state_ptr->decoder.cur_session_handle);
                SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle =
                    f_streaming_state_ptr->transition_data.action.session_handle);
                f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                f_streaming_state_ptr->decoder.xconn = xconnection;
                f_streaming_state_ptr->decoder.uplayer_data.session_handle = session_handle;
                memcpy(&(f_streaming_state_ptr->decoder.loc),
                               xtv_locator, sizeof(LOCATOR));

                if (xtv_locator->origin_type == ORIGIN_TYPE_LOCAL)
                {
                    EPGE_DBG((" StartPlayBack: XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID"));
                    XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID(xtv_locator->loc.xtv_prog_id, FALSE);
                }
#ifdef ENABLE_MR_DVR_CLIENT
                else if (xtv_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
                {
                    UpdateRemoteEventFullyViewedStatus(FALSE);
                }
#endif
                service_locator.loc.srv_ref = serv_info.serv_ref;
                service_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;

                VIDEOGUARD_ChannelChangeHandler(
                    (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                    &service_locator);
            }
        }

        EPGE_DBG(("StartPlayBack: Return status = %u",xstatus));
        return xstatus;
    }

/* Start Timer for processing Live tune request */
static STATUS
    StartLiveTuneTimer(void)
    {
        ULONG   delay   = 0;

        delay = CLIENT_DefaultFastZapTimerDelay();
        if (delay > 0)
        {
            PARENTAL_ClearParentalTimer();
            if(f_fastZapTimerId != INVALID_TIMER_ID)
            {
                /* Clear the current timer if it is not expired */
                TIMERUTIL_StopTimer(f_fastZapTimerId);
                f_fastZapTimerId = INVALID_TIMER_ID;
            }
            TIMERUTIL_StartTimer(&f_fastZapTimerId, delay, (TIMER_CALLBACK)ProcessTuneTimerProc, NULL);
            if (NULL != f_streaming_state_ptr)
            {
                f_fast_zap_tune_context_id = (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
            }
        }

        return(OK);
    }

/* Process the pending tune request after timeout */
static STATUS
    ProcessTuneTimerProc (_in_ TAG user_data)
    {
        XSTATUS     xstatus        = XSTATUS_ERROR;
        STATUS status = ERROR;
        EPGE_TUNE_PARAM tune_param = {{0},0};

        f_fastZapTimerId = INVALID_TIMER_ID;

        status = UpdateStreamStateReferenceFromContextID(f_fast_zap_tune_context_id);
        if ((OK == status) && (NULL != f_streaming_state_ptr))
        {
            f_streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_FAST_ZAP_TIMEOUT;

            EPGE_DBG(("ProcessTuneTimerProc: Live tune called from fast zap mode time out"));
            memcpy(&tune_param.locator, &(f_streaming_state_ptr->zapping_state.locator), sizeof(LOCATOR));
            tune_param.force_tune = XTRUE;
            tune_param.context_id = f_fast_zap_tune_context_id;
            tune_param.is_conversion_required = TRUE;
            tune_param.speed = PLAYER_IP_LIVE_SPEED_ILLEGAL;
            SET_MP_SESSION_HANDLE(tune_param.session_handle = f_streaming_state_ptr->zapping_state.session_handle);
            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->zapping_state.session_handle = INVALID_PLAYER_SESSION_HANDLE);

            /* Process the pending Tune request */
            xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);

            if(xstatus == ILLEGAL_FEATURE)
            {
                EPGE_DBG(("ProcessTuneTimerProc: Notifying  TUNE_STATE_NOT_SUPPORTED to EPG"));
                NotifyJava_StreamTuneStateChange (TUNE_STATE_NOT_SUPPORTED);
            }
        }
        return(OK);
    }

/**Debug function to show the current stream state**/
static void
DumpCurrentStreamState()
{
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    RB_STATES   rb_state;
    XCONNECTION rbXconn;

    rb_state = XTVREVIEWBUFFER_GetRBSTATE();
    XTVREVIEWBUFFER_GetRBXconnection(& rbXconn);
    EPGE_DBG(("CurrentStreamState: DecStreamType[%d] DecStreamState[%d] TrActionStreamType[%d] TrState[%d] TrPendingInfo[0x%x] DecXCON[%d] RBState[%d] RBXCON[%d] context_id[%d]",
            f_streaming_state_ptr->decoder.stream_type,
            f_streaming_state_ptr->decoder.stream_state,
            f_streaming_state_ptr->transition_data.action.type,
            f_streaming_state_ptr->transition_data.state,
            f_streaming_state_ptr->transition_data.pending_mask,
            f_streaming_state_ptr->decoder.xconn,
            rb_state,
            rbXconn,
            (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id));
#else
    EPGE_DBG(("CurrentStreamState: DecStreamType[%d] DecStreamState[%d] TrActionStreamType[%d] TrState[%d] DecXCON[%d] context_id[%d]",
            f_streaming_state_ptr->decoder.stream_type, f_streaming_state_ptr->decoder.stream_state, f_streaming_state_ptr->transition_data.action.type,
            f_streaming_state_ptr->transition_data.state,f_streaming_state_ptr->decoder.xconn,
            (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id));
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
}

static void HandlePreLiveTuneSetup()
{
    #ifdef FEATURE_THIRD_PARTY_SERVICES
    if(TRANSPORTSTREAM_GetEntryPointType() == SATELLITE_DELIVERY_TAG)
    {
        ENGAPIOnSimChangeNetworkDomain(PRESENT_NETWORK_DOMAIN_HOME);
    }
    #endif /* FEATURE_THIRD_PARTY_SERVICES */
    #ifdef FEATURE_IVG
    if(CLIENT_GetIVGEnableStatus() == TRUE)
    {
        APICloseIvg();
    }
    #endif /* FEATURE_IVG */

    /*For Media Gateway Client -
        PF subtable shall be created via add supplementary section on PF response from GW
        On xconn destroy it shall be removed.
        Enable/disable service for EIT PF not required*/
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
    DVBSIM_DisableEitService(&f_streaming_state_ptr->decoder.loc.loc.srv_ref, EIT_PF);
#endif

#ifdef FEATURE_BISS
    BISS_ClearBissDecodingServiceState();
#endif /* FEATURE_BISS */

}

static BOOLEAN  CheckTunerConflict(XLOCATOR *src_locator,_in_ LOCATOR * locator,XULONG  *conflict_handle)
{
#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
    XSTATUS     xstatus         = XSTATUS_ERROR;
#else
    STATUS status = ERROR;
#endif
    XBOOL       conflict_exists = FALSE;

    EPGE_CHANNEL_CHANGE_DBG((" CCA: CheckTunerConflict: Calling ENGAPIXtvRcmCheckTunerImmediateConflict() "));

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    status = ENGAPIURCMCheckAndNotifyTunerImmediateConflict(locator, (BOOLEAN *)&conflict_exists);
    if ((OK == status) && (TRUE == conflict_exists))
    {
        /* With URCM application won't be getting 'conflict_handle' so to follow
         * the Live tune as it is, conflict handle modified to valid one if conflict
         * exists.
         */
        *conflict_handle = XRCM_CONFLICT_HANDLE_ILLEGAL + 1;
    }
#else
    xstatus = ENGAPIXtvRcmCheckTunerImmediateConflict(src_locator,&(f_streaming_state_ptr->decoder.context_info.destination_locator),
                        (XRCM_CONFLICT_HANDLE*)conflict_handle, &conflict_exists);
    EPGE_DBG(("CheckTunerConflict: ENGAPIXtvRcmCheckTunerImmediateConflict : return status = [%d]", xstatus));
    EPGE_CHANNEL_CHANGE_DBG((" CCA: CheckTunerConflict: ENGAPIXtvRcmCheckTunerImmediateConflict : return status = [%d]", xstatus));

    if((xstatus == XSTATUS_OK) && (conflict_exists == XTRUE))
    {
        EPGE_DBG(("CheckTunerConflict: Tuner not available- Conflict exists conflict_handle = %ld",*conflict_handle));
        NotifyConflict(*conflict_handle);
        /* Updating the live conflict info only if there is conflict*/
        XTVRCM_SetConflictLiveInfo(locator, *conflict_handle,
                        (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
    }
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */
    return conflict_exists;

}

/* Set the new LIVE transition information in f_streaming_state_ptr->transition_data.action  */
static void
    UpdateLiveTransitionstateData(_in_ SERVICE_REF  service_ref ,_in_ LOCATOR *locator, _in_ BOOLEAN is_fast_zap_tune, _in_ EPGE_TUNE_PARAM *tune_param)
    {
        TRANSITION_PARAMS *transition_action = &f_streaming_state_ptr->transition_data.action;
        transition_action->type  = STREAM_TYPE_LIVE;
        transition_action->loc.loc.srv_ref.service_id   = service_ref.service_id;
        transition_action->loc.loc.srv_ref.transport_stream_id = service_ref.transport_stream_id;
        transition_action->loc.loc.srv_ref.original_network_id = service_ref.original_network_id;
        transition_action->loc.extra_info.cache_info = locator->extra_info.cache_info;
        memcpy(transition_action->loc.content_identifier, locator->content_identifier,
               EPGE_MAX_LOCATOR_URI_LENGTH);
        transition_action->is_fast_zap_tune  = is_fast_zap_tune;
        SET_MP_SESSION_HANDLE(transition_action->session_handle = tune_param->session_handle);
        /*For restart service, offset type and offset value needs to be filled */
        transition_action->position = tune_param->offset_value;
        transition_action->position_origin = tune_param->offset_type;
        transition_action->position_mask = tune_param->offset_mask;
        transition_action->speed = tune_param->speed;
        transition_action->ptt = PTT_NONE;
#if defined(FEATURE_NETWORK_LIVE_PAUSE_SUPPORT) || defined(FEATURE_DASH_LINEAR)
        UpdatePluginTransitionType(&f_streaming_state_ptr->decoder.loc, &tune_param->locator, &transition_action->ptt);
#endif
    }

/* clears the transition data and CA related problems on stop decoder */
static void
    ClearTransitionData(void)
    {
        memset (&f_streaming_state_ptr->transition_data.action, 0, sizeof(TRANSITION_PARAMS));
        f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
        f_streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
        f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;

        /*Based on metadata  pending state , destroy previous DR request,
                if any and clear metadata pending bit*/
        CleanNWPbConfigData();
#ifdef FEATURE_DATA_RETRIEVER
        DestroyPlaybackDRRequest();
#endif

        /* CQ: ULive00656581.
        * On stream stop clear CA problems other wise this will lead into holding wrong CA data.
        * In case of SD box if user tunes to HD service (which is not supported) then EPG will show
        * HD alert screen to user. If engine is not clearing CA problem on stream stop then EPG will
        * endup in getting wrong CA status on call to ENGAPIVideoguardGetCAStatus().
        */
        EPGE_DBG(("ClearTransitionData: Calling VIDEOGUARD_HandleStreamStop"));
        VIDEOGUARD_HandleStreamStop((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
        EPGE_DBG(("ClearTransitionData: Calling BLOCKED_HandleStreamStop"));
        BLOCKED_HandleStreamStop((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
        EPGE_DBG(("ClearTransitionData: Calling PARENTAL_HandleStreamStop"));
        PARENTAL_HandleStreamStop((TAG)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
       SWITCHBACK_HandleStreamStop((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
#endif
    }

static BOOLEAN
    ValidateXconn(_in_ XCONNECTION xconnection)
    {
        XPVR_XCON_INFO   xconn_info = {0};

        return ((XSTATUS_OK == XPVR_GetXconnInfo(xconnection,&xconn_info))?TRUE:FALSE);
    }

static void UpdateCurrentTransitionType(_in_ BOOLEAN same_service)
{
    /* CQ762335: current decoder stream state needs to be considered in all cases where
        stream type is being checked while setting the transition_type*/

    if (NULL != f_streaming_state_ptr)
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        if(IS_RB_PLAYBACK_RUNNING())
        {
            switch(f_streaming_state_ptr->transition_data.action.type)
            {
                case STREAM_TYPE_LIVE:
                    if(same_service == TRUE)
                    {
                        f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE;
                    }
                    else
                    {
                        f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE;
                    }
                    break;

                case STREAM_TYPE_PLAYBACK:
                    f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK;
                    break;

                default:
                    break;
            }
        }
        else
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        if(IS_PLAYBACK_RUNNING())
        {
            switch(f_streaming_state_ptr->transition_data.action.type)
            {
                case STREAM_TYPE_LIVE:
                    f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_PLAYBACK_TO_LIVE;
                    break;

                case STREAM_TYPE_PLAYBACK:
                    f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK;
                    break;

                default:
                    break;
            }
        }
        else if (IS_LIVE_RUNNING())
        {
            switch (f_streaming_state_ptr->transition_data.action.type)
            {
            case STREAM_TYPE_LIVE:
                f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_LIVE_TO_LIVE;
                break;

            case STREAM_TYPE_PLAYBACK:
                f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_LIVE_TO_PLAYBACK;
                break;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_LIVE_TO_RBPLAYBACK;
                break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            default:
                break;
            }
        }
        else if(STREAMSTATE_IsStreamTypeNONE((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id) ||
                f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)
        {
            /* CQ983068: transition request when stream state is STREAM_STATE_STOPPING
            needs to be considered as transition from NONE to new transition */
              switch(f_streaming_state_ptr->transition_data.action.type)
                {
                    case STREAM_TYPE_LIVE:
                        f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE_TO_LIVE;
                        break;

                case STREAM_TYPE_PLAYBACK:
                    f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE_TO_PLAYBACK;
                        break;

                    default:
                        break;
                }
        }
    }
    DumpCurrentStreamState();
    EPGE_DBG(("UpdateCurrentTransitionType : Transition Type = %d",f_streaming_state_ptr->transition_data.type));
}

static void SetTransitionRules(_in_ BOOLEAN is_primary)
{
    RB_STATES rb_state = RB_STATE_NONE;
    XLONG rb_depth = 0;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    rb_state = XTVREVIEWBUFFER_GetRBSTATE();
    XTVCONTROL_GetReviewBufferDuration(&rb_depth);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    EPGE_DBG(("SetTransitionRules: rb_depth- %ld ,rb_state- %d ",rb_depth,rb_state));

    /* Clear transition state and previous pending transition state */
    f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
    f_streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;

    switch(f_streaming_state_ptr->transition_data.type)
    {

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        case TRANSITION_TYPE_LIVE_TO_LIVE:
        case TRANSITION_TYPE_LIVE_TO_PLAYBACK:
            if (rb_state == RB_STATE_STOP_REQUESTED && is_primary == TRUE)
            {
                SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_STOP);
            }
            else if (rb_state == RB_STATE_CLEANUP_REQUESTED && is_primary == TRUE)
            {
                SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_CLEANUP);
            }
            else if (f_streaming_state_ptr->transition_data.action.ptt == PTT_ABRCONTPLAY_TO_ABRCONTPLAY)
            {
                 SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_LINEAR_OTT_STOP);
            }
            else if ((f_streaming_state_ptr->transition_data.action.ptt == PTT_ABRCONTPLAY_TO_LIVE) &&
                      (f_streaming_state_ptr->transition_data.type   == TRANSITION_TYPE_LIVE_TO_LIVE) )
            {
                 SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_LINEAR_OTT_STOP);
            }
            else if ( (f_streaming_state_ptr->transition_data.action.ptt == PTT_ABRCONTPLAY_TO_PLAYBACK) &&
                      (f_streaming_state_ptr->transition_data.type   == TRANSITION_TYPE_LIVE_TO_PLAYBACK) )
            {
                 SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_LINEAR_OTT_STOP);
            }
            break;

        case TRANSITION_TYPE_LIVE_TO_RBPLAYBACK:
            if (rb_state != RB_STATE_STARTED && is_primary == TRUE)
            {
                SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_START);
            }
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE:
            SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_PLAYBACK_STOP);
            if (rb_depth == 0)
            {
                SET_PENDING_TRANSITION(GetPendingStatesForRBTransitions());
            }
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
        case TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK:
            SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_PLAYBACK_STOP);
            SET_PENDING_TRANSITION(GetPendingStatesForRBTransitions());
            break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        case TRANSITION_TYPE_PLAYBACK_TO_LIVE:
        case TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK:
            SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_PLAYBACK_STOP);
            break;

        default:
            break;
    }

    EPGE_DBG(("SetTransitionRules : Transition Type = %d Transition Pending Mask - 0x%x",
        f_streaming_state_ptr->transition_data.type,
        f_streaming_state_ptr->transition_data.pending_mask));

}

static PLAY_ERR_STATE GetPlayErrorStateFromCardErrorState(_in_ VIDEOGUARD_CARD_ERR_STATE sc_status)
{
    PLAY_ERR_STATE play_err_state = PLAY_ERR_STATE_NONE;

    switch(sc_status)
    {
        case VIDEOGUARD_CARD_ERR_STATE_NOT_INSERTED:
        play_err_state = CARD_NOT_INSERTED;
        break;

        case VIDEOGUARD_CARD_ERR_STATE_NOT_PAIRED:
        play_err_state = CARD_NOT_PAIRED;
        break;

        case VIDEOGUARD_CARD_ERR_STATE_XTV_NOT_SUPPORTED:
        play_err_state = CARD_XTV_NOT_SUPPORTED;
        break;

        default:
        play_err_state = PLAY_ERR_STATE_NONE;
        break;
    }
     EPGE_DBG(("GetPlayErrorStateFromCardErrorState   play_err_state = [%d]",play_err_state));
    return play_err_state;
}

static BOOLEAN
    IsSameServiceTuned(_in_ SERVICE_REF* service_ref, _in_ BOOLEAN force_tune)
    {

        BOOLEAN same_service = FALSE;

        if ((NULL != f_streaming_state_ptr) &&
            (IS_LIVE_RUNNING()) &&
            (IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_RB_STOP) == FALSE) &&
            (IS_TRANSITION_PENDING(TRANSITION_PENDING_MASK_RB_CLEANUP) == FALSE) &&
            (force_tune == FALSE))
        {
            same_service = APPBASE_CompareDVBServiceRef(&f_streaming_state_ptr->decoder.loc.loc.srv_ref, service_ref);
        }
        return same_service;
    }

static BOOLEAN IsCurrentlyPlaying(_in_ LOCATOR *xtv_event_locator)
{
    BOOLEAN is_playing = FALSE;
    XPVR_XCON_INFO xconn_info = {0};
    STATUS status = ERROR;
    BOOLEAN is_same_loc = FALSE;

    if (IS_PLAYBACK_RUNNING())
    {
        /* Check if we're trying to playback the same remote content */
        if (xtv_event_locator->origin_type == ORIGIN_TYPE_LOCAL)
        {
            /*check if playback is requested for the same event or not */
            if (XPVR_GetXconnInfo(f_streaming_state_ptr->decoder.xconn, &xconn_info) == XSTATUS_OK)
            {
                 /* a playback request is considered as a request for the same event if:
                  - the prog id matches &&
                  - if the stream is running */
                 if (xtv_event_locator->loc.xtv_prog_id == xconn_info.prog_id)
                 {
                     is_playing =  TRUE;
                     EPGE_ERROR_DBG(("ENGAPIStreamStateStartPlayBack: Playback requested for same event"));
                 }
            }
            else
            {
               EPGE_ERROR_DBG(("ENGAPIStreamStateStartPlayBack: Failed to get Xconnection info for xconn = %d", f_streaming_state_ptr->decoder.xconn));
            }
        }
        else if (xtv_event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
            status = ENGAPIAppBaseEqualLocator(&(f_streaming_state_ptr->decoder.loc),
                xtv_event_locator, &is_same_loc);
            if ((status == OK) && (TRUE == is_same_loc))
            {
                is_playing = TRUE;
                EPGE_ERROR_DBG(("ENGAPIStreamStateStartPlayBack: Playback requested for same event"));
            }
        }
    }

    EPGE_DBG(("IsCurrentlyPlaying is_playing = [%d]",is_playing));
    return is_playing;
}

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
static void EnableWatermarkingContent(_in_ XCONNECTION xconnection, _in_ BOOLEAN enable)
{
    STATUS          status                  = ERROR;
    LOCATOR         locator                 = {0};
    BOOLEAN         is_download             = FALSE;

    EPGE_DBG(("EnableWatermarkingContent: Enable=[%d]",enable));
    if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderLocator(&locator))
    {
        if (XSTATUS_OK == (ENGAPIXtvEimIsDownloadEvent(&locator,&is_download)))
        {
            if (TRUE == is_download)
            {
                status = APIEnableWatermarking(xconnection, enable);
                EPGE_DBG(("EnableWatermarkingContent: APIEnableWatermarking returned. status=[%d]",status));
            }
        }
        else
        {
            EPGE_DBG(("EnableWatermarkingContent: ENGAPIXtvEimIsDownloadEvent status ERROR"));
        }
    }
    else
    {
        EPGE_DBG(("EnableWatermarkingContent: ENGAPIStreamStateGetCurrentDecoderLocator Failed to get "
                  "current decoder locator"));
    }
}
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/

#if 0
/* The following piece of code is kept pending until it is decided that Engine
should be notified with E_XPVR_NOTIFY_CREATED_LIVE when xconn is created and
not when xconn is connected.
Further investigation on the impact on Core and XTV needs to be done.*/

/* HandlePendingTransition:
    Handles the new stream requests that were kept pending during an ongoing transition
*/
static XSTATUS
    HandlePendingTransition(void)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        BOOLEAN same_service = FALSE;
        XPVR_XCON_INFO   xconn_info = {0};
        TUNE_STATE tune_state = TUNE_STATE_NONE;

        /*check if the tune is requested to same service or not */
        same_service = IsSameServiceTuned(&f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref, FALSE);

        /* Update the transition state and the transition type
           Transition action is already updated during the start live request */
        f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
        UpdateCurrentTransitionType(same_service);

        HandleTransition (&tune_state);
        EPGE_DBG((" HandlePendingTransition Done"));

        return xstatus;
    }
#endif
/****************************** EPG Notification function ******************/

XSTATUS STREAMSTATE_CheckAndStopLive(void)
{
    XSTATUS xstatus = XSTATUS_OK;
    if (STREAMSTATE_IsAllStreamTypeNONE() == FALSE)
    {
        xstatus = ENGAPIStreamStateStopDecoder();
        if (xstatus == XSTATUS_OK)
        {
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            EPGE_DBG(("STREAMSTATE_CheckAndStopLive: Stop deocoder not completed [%d]",xstatus));
        }
    }
    return xstatus;
}

/* Notifies the application when there is a change in stream state */
static void
    NotifyJava_StreamStateChange ( _in_ STREAM_TYPE streamType, _in_ STREAM_STATE newStreamState,
                                            _in_ ULONG reason_code, BOOLEAN is_propagate)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;
        void* temp_stream_state_ptr = NULL;

        EPGE_DBG(("NotifyJava_StreamStateChange: stream Type %u Stream State %u reason code %u",
                                    streamType, newStreamState, reason_code));

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if ((is_propagate == TRUE) && (OK == status) && (TRUE == is_primary))
        {
            temp_stream_state_ptr = f_streaming_state_ptr;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            if (STATUS_CONTINUE == NotifyMP_StreamStateChange(newStreamState,(ERROR_REASON_CODE) reason_code))
#endif
            {
                if (streamStateChangeCallback != NULL)
                    streamStateChangeCallback( streamType, newStreamState, reason_code);
            }
            f_streaming_state_ptr = (STREAMING_STATE *)temp_stream_state_ptr;
        }

        UpdateLastStreamStateStatus(streamType, newStreamState, reason_code);

        if (TRUE == is_propagate)
        {
            CONTEXT_NotifyApplicationStatusChange((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, EVENT_TYPE_STREAM_STATE);
        }
    }

/* Notifies the application when there is a change in stream state */
static void
    NotifyJava_PlaybackPosChange (_in_ PLAYBACK_POSITION newPositionOffset, _in_ XLONG newPosition, _in_ LOCATOR *xtv_locator)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if (OK == status)
        {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            if (STATUS_CONTINUE == NotifyMP_PlaybackPosChange(newPositionOffset,newPosition, xtv_locator))
#endif
            {
                if((streamPosChangeCallback != NULL) && (TRUE == is_primary))
                {
                    streamPosChangeCallback( newPositionOffset, newPosition);
                }
            }
        }
    }


/* Notifies the application when there is a change in stream speed*/
static void
    NotifyJava_StreamSpeedChange( _in_ STREAM_TYPE stream_type, _in_ LONG newSpeed)
    {
        BOOLEAN is_primary = FALSE;

        if (OK == ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary))
        {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            if (STATUS_CONTINUE == NotifyMP_StreamSpeedChange(newSpeed))
#endif
            {
                if((streamSpeedChangeCallback != NULL) && (TRUE == is_primary))
                {
                    streamSpeedChangeCallback(stream_type, newSpeed);
                }
            }
        }
    }

/* Notifies the application when live tune is initiated */
static void
    NotifyJava_StreamTuneStateChange(_in_ TUNE_STATE tune_state)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;
        void* temp_stream_state_ptr = NULL;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if ((OK == status) && (TRUE == is_primary))
        {
            temp_stream_state_ptr = f_streaming_state_ptr;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            if (STATUS_CONTINUE == NotifyMP_StreamTuneStateChange(tune_state))
#endif
            {
                if (streamTuneStateCallback != NULL)
                    streamTuneStateCallback(tune_state);
            }
            f_streaming_state_ptr = (STREAMING_STATE *)temp_stream_state_ptr;
        }
        CONTEXT_NotifyApplicationStatusChange((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, EVENT_TYPE_TUNE_STATUS);

    }

/* Notifies the application when there is an update in the stream like network timeout. */
static void
    NotifyJava_StreamUpdate(_in_ STREAM_TYPE stream_type, _in_ ULONG reason_code, BOOLEAN is_propagate)
    {
        if(((is_propagate == TRUE)) && (streamUpdateCallback != NULL))
        {
            streamUpdateCallback(stream_type, reason_code);
        }
    }

#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
static STATUS
    NotifyConflict(XRCM_CONFLICT_HANDLE  conflict_handle)
    {
        STATUS status = ERROR;
        status = XTVRCM_SelfNotifyTunerImmediateConflict(conflict_handle);
        return status;
    }
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */

static BOOLEAN IsValidPlaybackRequest(_in_ LOCATOR *xtv_event_locator)
    {
        BOOLEAN is_valid_play_request = FALSE;

        if (xtv_event_locator != NULL)
        {
            /* For MRDVR playback program id will be not be valid and the guard
             time of the server is not available for the validity check */
            if (xtv_event_locator->origin_type == ORIGIN_TYPE_LOCAL)
            {
                if (XPROGRAM_ID_ILLEGAL != xtv_event_locator->loc.xtv_prog_id)
                {
                    /*  If event is in start guard time and part of review buffer,
                        xtv will fail to playback that event. In this case,Engine should
                        validate and throw the error to application.*/
                    if(IsValidPlaybackEvent(xtv_event_locator->loc.xtv_prog_id) == TRUE)
                    {
                        is_valid_play_request = TRUE;
                    }
                }
            }
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            else if ((xtv_event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)||
            (xtv_event_locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
            {
                if (xtv_event_locator->content_identifier[0] != '\0')
                {
                    is_valid_play_request = TRUE;
                }
            }
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
        }

        EPGE_DBG(("IsValidPlaybackRequest is_valid_play_request:[%d] ", is_valid_play_request));

        return is_valid_play_request;
    }

/* This API will check as this event is in start guard time and part of review buffer */
static BOOLEAN IsValidPlaybackEvent(XPROGRAM_ID xprogram_id)
{
      XSTATUS xstatus = XSTATUS_ERROR;
      LOCATOR rb_evt_locator = {0};
      XLONG  evt_sg_time = 0;
      ULONG curr_ansi_time = 0;
      USHORT xtv_evt_loop_cnt = 0;
      BOOLEAN  is_valid_play_event = TRUE;
      XTV_EVENT_FILTER xtv_evt_filter = {0};
      XTV_EVENT_LIST xtv_evt_list = {0};
      XULONG  evt_start_time = 0;

      rb_evt_locator.loc.xtv_prog_id = xprogram_id;

      xstatus = XTVEIM_GetXTVEventStartTime(&rb_evt_locator, &evt_start_time);

      ENGAPIAppBaseGetCurrentUTCTimeAsLong(&curr_ansi_time);
      xstatus |= XTVCONTROL_GetRecordGuardTime(START_EXTENSION, &evt_sg_time);

      /* converting into seconds */
      evt_sg_time = (evt_sg_time  / 1000);

      EPGE_DBG(("IsValidPlaybackEvent: XTVCONTROL_GetRecordGuardTime status[%d] SGT[%d] CT[%u] EvtST[%u]",
               xstatus,
               evt_sg_time,
               curr_ansi_time,
               evt_start_time));

      if (xstatus == XSTATUS_OK)
      {
         if ( ((evt_start_time - evt_sg_time) <= curr_ansi_time) &&  ( evt_start_time >= curr_ansi_time))
         {
            xtv_evt_filter.xtv_evt_filter_mask = XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK;
            xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_REVIEW_BUFFER_BODY_AND_GUARD_TIME;
            xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;
            xstatus |= ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_evt_list);

            EPGE_DBG(("IsValidPlaybackEvent: ENGAPIXtvEimGetEventList size[%d]",
                  xtv_evt_list.xtv_event_id_list_size));

            if(xstatus == XSTATUS_OK && xtv_evt_list.xtv_event_id_list_size > 0)
            {
               for (xtv_evt_loop_cnt = 0; xtv_evt_loop_cnt < xtv_evt_list.xtv_event_id_list_size; ++xtv_evt_loop_cnt)
               {
                  EPGE_DBG(("IsValidPlaybackEvent: loop[%d] xtv_pgr_id[0x%x]",
                        xtv_evt_loop_cnt ,
                        xtv_evt_list.xtv_event_id_list[xtv_evt_loop_cnt]));

                  if (xtv_evt_list.xtv_event_id_list[xtv_evt_loop_cnt] ==  xprogram_id)
                  {
                     EPGE_DBG(("IsValidPlaybackEvent: Matched"));
                     is_valid_play_event = FALSE;
                     break;
                  }
               }
            }
            xstatus= ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
         }
      }

      EPGE_DBG(("IsValidPlaybackEvent: status[%d]",
            is_valid_play_event));
      return is_valid_play_event;
}

static void UpdateLastStreamStateStatus(STREAM_TYPE streamType, STREAM_STATE newStreamState,
                                                 ULONG reason_code)
{
    UBYTE streaming_state_index = 0;
    STATUS status = ERROR;

    status = GetStreamingStateIndexFromContextID((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &streaming_state_index);
    if (OK == status)
    {
        f_last_stream_state_status[streaming_state_index].newStreamState = newStreamState;
        f_last_stream_state_status[streaming_state_index].streamType = streamType;
        f_last_stream_state_status[streaming_state_index].reason_code = reason_code;
    }

}

#ifdef ENABLE_MR_DVR_CLIENT
/* Updates last viewed position for MRDVR assets. LVP should be in milliseconds*/
static STATUS UpdateLastViewedPosition(LONG lvp)
{
    STATUS status = OK;

    if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        EPGE_DBG(("UpdateLastViewedPosition: lvp[%d]", lvp));
        if(lvp == 0)
        {
            status = ENGAPIStreamStateGetPlayPosition(f_streaming_state_ptr->decoder.xconn, &lvp);
        }

        if (status == OK)
        {
            status = DLNA_UpdateObjectProperties(DLNA_PROPERRTY_TYPE_LVP,
               f_streaming_state_ptr->decoder.loc.content_identifier, &lvp);
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("UpdateLastViewedPosition: status[%d]", status));
    return status;
}

static STATUS UpdateRemoteEventViewedStatus(BOOLEAN is_viewed)
{
    STATUS status = ERROR;

    if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        status = DLNA_UpdateObjectProperties(DLNA_PROPERRTY_TYPE_IS_VIEWED,
                      f_streaming_state_ptr->decoder.loc.content_identifier, &is_viewed);
    }

    EPGE_DBG(("UpdateRemoteEventViewedStatus: status[%d]", status));
    return status;
}

/* In case of remote event check for whether the events is currently being
   recodred or downloaded is not done. this is because currently there is no
   infrastructure in Engine to query the server for this status. Also ARA
   module does not support playback of currently recording/downloaded assests */
static STATUS UpdateRemoteEventFullyViewedStatus(BOOLEAN is_fully_viewed)
{
    STATUS status = OK;
    /* Currently this property update is not supported by navigator. Hence
       returning OK. */
#if 0
    if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        status = DLNA_UpdateObjectProperties(DLNA_PROPERRTY_TYPE_IS_FULLY_VIEWED,
                   f_streaming_state_ptr->decoder.loc.content_identifier, &is_fully_viewed);
    }
    EPGE_DBG(("UpdateRemoteEventFullyViewedStatus: status[%d]", status));
#endif
    return status;
}
#endif

static XSTATUS HandleForEnablePVR(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *enable_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XBOOL xpvr_enabled = TRUE;
    XPVR_ENABLED_INFO xpvr_enable_info = {0};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT list_index = 0;
    USHORT used_no_contexts = 0;

    xstatus = XPVR_GetEnabled(&xpvr_enabled, &xpvr_enable_info);
    EPGE_DBG(("STREAMSTATE_EnablePVR: XPVR_GetEnabled xstatus = %u",xstatus));

    /*ULive00754551 - XPVR_GetEnabled() does not update enable_reason.
      So removing the check for (enable_info->enable_reason == xpvr_enable_info.enable_reason).*/

    if (xstatus == XSTATUS_OK && xpvr_enabled == enabled &&
        (enable_info->enabled_type == xpvr_enable_info.enabled_type))
    {
        EPGE_DBG(("STREAMSTATE_EnablePVR: XTV already %s.", enabled?"Enabled":"Disabled"));
        return (XSTATUS)PVR_IN_SAME_STATE;
        /*ULive00982778 - Engine needs to add new exception id's in enableStream API
          we are replacing XSTATUS_ERROR with PVR_IN_SAME_STATE to handle it in
          enableStream() API*/
    }

    /*ULive00754551 - Updating f_pvr_enable_info only on successful calls to
      XPVR_StopPlay() and XPVR_SetEnabled().*/

    if (enabled == XFALSE)
    {   /*CQ#625560: If stream type is playback stop the playback and wait till E_XPVR_NOTIFY_STOP_PLAY
            is notified to call XPVR_SetEnabled()*/
        ENGAPIContextGetPrimaryContextID(&context_id);
        UpdateStreamStateReferenceFromContextID(context_id);
        if (IS_PLAYBACK_RUNNING() || IS_RB_PLAYBACK_RUNNING())
        {
#ifdef ENABLE_MR_DVR_CLIENT
            UpdateLastViewedPosition(0);
#endif

            xstatus = StopPlayerSession(f_streaming_state_ptr->decoder.uplayer_data.session_handle,
                                            PLAYER_STOP_MODE_DEFAULT,PLAYER_ERROR_REASON_OK);
            EPGE_DBG(("HandleForEnablePVR: StopPlayerSession status %d",xstatus));

            if ( xstatus == XSTATUS_OK )
            {
                SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
                SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);

                f_pvr_enable_info.pending = XTRUE;
                f_pvr_enable_info.enabled = enabled;
                memcpy(&(f_pvr_enable_info.enable_info), enable_info, sizeof(XPVR_ENABLED_INFO));
                f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                EnableWatermarkingContent(f_streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
            }
            else
            {
                f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                EPGE_FATAL_DBG(("STREAMSTATE_EnablePVR : Stream failed to stop"));
            }
        }
        /* Handling RB states if live notification is not recieved before disabling PVR */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        XTVREVIEWBUFFER_HandleDisablePVR();
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    }
    if (xstatus == XSTATUS_OK)
    {
        xstatus = XPVR_SetEnabled(enabled, enable_info);
        EPGE_DBG(("STREAMSTATE_EnablePVR:  XPVR_SetEnabled() return status = [%d]  enabled = [%d]", xstatus, enabled));
        if (xstatus == XSTATUS_OK)
        {
            f_pvr_enable_info.pending = XTRUE;
            f_pvr_enable_info.enabled = enabled;
            memcpy(&(f_pvr_enable_info.enable_info), enable_info, sizeof(XPVR_ENABLED_INFO));

            if(enabled == XFALSE)
            {
                /*  stream state needs to be set to STREAM_STATE_STOPPING
                    only if live is running */
                if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts))
                {
                    for (list_index= 0; list_index < EPGE_MAX_NUMBER_OF_CONTEXTS; list_index++)
                    {
                        if (FALSE == ENGAPIStreamStateIsContextActive(context_id_list[list_index]))
                        {
                            continue;
                        }
                        if ((enable_info->enabled_type == XPVR_ENABLED_TYPE_ALL) &&
                            IS_LIVE_RUNNING())
                        {
                            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
                            f_streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                        }
                    }
                }
            }
        }
    }

    return xstatus;
}

static void GetLiveVideoStopMode(PLAYER_STOP_MODE *video_stop_mode)
{
    if (f_streaming_state_ptr->transition_data.action.is_stop_mode_overriden == TRUE)
    {
        *video_stop_mode = f_streaming_state_ptr->transition_data.action.stop_mode;
    }
    ResetVideoStopMode();
}

static void ConfigureLiveVideoStopMode( PLAYER_SESSION_HANDLE handler,
                                                    PLAYER_STOP_MODE stop_mode)
{
    STATUS status = PLAYER_STATUS_OK;
    PLAYER_STOP_MODE video_stop_mode = stop_mode;
    PLAYER_CONFIG_PARAM pl_config = {0};
    PLUGIN_LIVE_CONFIG_PARAM pl_live_config = {0};

    GetLiveVideoStopMode(&video_stop_mode);
    pl_live_config.stop_mode = video_stop_mode;

    pl_config.config_type = PLAYER_CONFIG_TYPE_LIVE_CONFIG;
    pl_config.plugin_config_param = (void*) &pl_live_config;

    status = PLAYER_SetConfig (handler,pl_config );

    EPGE_DBG(("ConfigureLiveVideoStopMode:PLAYER_SetConfig: status = %d",status));
}

static void ResetVideoStopMode()
{
    f_streaming_state_ptr->transition_data.action.is_stop_mode_overriden = FALSE;
    f_streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_DEFAULT;
}

static void SetDecoderLocatorToLPS(void)
{
    LPS_CONFIG_CURRENT_CONTEXT_INFO context_info = {{0},0};

    context_info.stream_type     = f_streaming_state_ptr->decoder.stream_type;
    context_info.context_id      =
        f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

  STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_info.context_id,&(context_info.decoder_locator));

    XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_CURRENT_DECODER_INFO, &context_info);

    return;
}

/*ULive01280835*/
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
BOOLEAN STREAMSTATE_HandleServiceSuspended(_in_ SERVICE_STATUS service_status)
{
    BOOLEAN is_notified = FALSE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    STREAM_MODULE_LOCK;

    ENGAPIContextGetPrimaryContextID(&context_id);
    UpdateStreamStateReferenceFromContextID(context_id);
    DumpCurrentStreamState();
    if (((service_status == SS_AWAITING_SIGNAL_LOCK) || (service_status == SS_SERVICE_UNAVAILABLE)) &&
        (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
        ((f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING) ||
        (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_CREATED)))
    {
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_PAUSED;
        NotifyJava_StreamStateChange(f_streaming_state_ptr->decoder.stream_type,STREAM_STATE_PAUSED,
            ERROR_REASON_CODE_OK, TRUE);
        is_notified = TRUE;
    }
    else if ((service_status == SS_SERVICE_RUNNING) &&
            (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
            (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED))
    {
        is_notified = FALSE;
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_CREATED;
        /* STARTED Notification will send in HandleStreamNotifications() in START_PLAY */
    }
    DumpCurrentStreamState();
    EPGE_DBG(("STREAMSTATE_HandleServiceSuspended: is_notified = %d",is_notified));

    STREAM_MODULE_UNLOCK;

    return is_notified;
}
#endif

static STATUS UpdateContextInfo(_in_ CONTEXT_ID *context_id_list,
                                                    _in_ USHORT number_of_contexts)
{
    STATUS status = OK;
    USHORT loop_index = 0;

    for (loop_index = 0; (loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS)
                                    && (loop_index < number_of_contexts); loop_index++)
    {
        status |= APIXLocatorMakeContext(*(context_id_list + loop_index),
                                &(f_streaming_state[loop_index].decoder.context_info.destination_locator));
    }

    return status;
}
static STATUS UpdateStreamStateReferenceFromContextID(_in_ CONTEXT_ID context_id)
{
    STATUS status = ERROR;
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (context_id == (CONTEXT_ID)f_streaming_state[streaming_state_index].decoder.context_info.destination_locator.type.context.context_id)
        {
            f_streaming_state_ptr = &f_streaming_state[streaming_state_index];
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS UpdateStreamStateReferenceFromXconn(_in_ XCONNECTION xconn)
{
    STATUS status = ERROR;
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (xconn == f_streaming_state[streaming_state_index].decoder.xconn)
        {
            f_streaming_state_ptr = &f_streaming_state[streaming_state_index];
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS GetStreamingStateIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ UBYTE *streaming_state_index)
{
    STATUS status = ERROR;

    if (NULL != streaming_state_index)
    {
        for (*streaming_state_index = 0; *streaming_state_index < MAX_NUMBER_OF_CONTEXTS; (*streaming_state_index)++)
        {
            if (context_id == (CONTEXT_ID)f_streaming_state[*streaming_state_index].decoder.context_info.destination_locator.type.context.context_id)
            {
                status = OK;
                break;
            }
        }
    }

    return status;
}
static ULONG GetErrorReasonCodeFromXstatus(_in_ XSTATUS xstatus)
{
    ULONG reason_code = ERROR_REASON_CODE_OK;

    switch(xstatus)
    {
        case XSTATUS_EHDD_NOT_ENABLED:
            reason_code = ERROR_REASON_CODE_EHDD_NOT_ENABLED;
            break;

        default:
            reason_code = ERROR_REASON_CODE_FILE_ERROR;
            break;
    }

    EPGE_DBG(("GetErrorReasonCodeFromXstatus: Returns reason_code = %d",reason_code));
    return reason_code;
}

static XSTATUS SetLvpUpdateTriggerOffset(XCONNECTION play_xconn)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG interval = 0;
    EPGE_ENTRY_DBG(("SetLvpUpdateTriggerOffset"));

    EPGE_DBG(("SetLvpUpdateTriggerOffset: play_handle = %lu", \
                      play_xconn));

    interval = CLIENT_GetLVPUpdateInterval(f_streaming_state_ptr->decoder.loc.origin_type);

    if (interval)
    {
        xstatus = XPVR_PlaySetTriggerOffset(play_xconn, interval,
                              XPOSITION_OFFSET_START, LVP_TRIGGER_OFFSET_HANDLE,
                              XPVR_OFFSET_NOTIFICATION_TYPE_TIME_INTERVAL);
    }

    EPGE_EXIT_DBG(("SetLvpUpdateTriggerOffset: Return status = %d", xstatus));
    return xstatus;
}

static STATUS UpdateLVPOnXTVTrigger(_in_ ULONG lvp)
{
    STATUS status = ERROR;

    EPGE_DBG(("UpdateLVPOnXTVTrigger: xtv_param = 0X%x", lvp));

    if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
#ifdef ENABLE_MR_DVR_CLIENT
        status = UpdateLastViewedPosition(lvp);
#endif
    }
    else if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
    {
        status = ENGAPIXtvEimSetXTVLastPlaybackPosition(&(f_streaming_state_ptr->decoder.loc),
                                          (XULONG)lvp);
    }

    EPGE_DBG(("UpdateLVPOnXTVTrigger: status = %d", status));

    return status;
}

static STATUS HandleNotifyOffsetReachedEvent(_in_ ULONG handle ,_in_ XCONNECTION xconn,_in_ ULONG xtv_event)
{
   STATUS status = OK;
   USHORT offset_handle = 0;
   LONG lvp= 0;

   offset_handle = (handle>>16) & 0xFFFF;

   EPGE_DBG(("HandleNotifyOffsetReachedEvent: offset_handle = 0X%x", offset_handle));

   switch(offset_handle)
   {
#ifdef FEATURE_HEP_BILL_ON_VIEW
     case BILL_ON_VIEW_TRIGGER_OFFSET_HANDLE:
         BILLONVIEW_HandleStreamNotifications(xtv_event, xconn,
             (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
             &(f_streaming_state_ptr->decoder.loc));
          break;
#endif

     case LVP_TRIGGER_OFFSET_HANDLE:
         /* MSB 16 bit : User parameter, 16 bit LSB time offset Seconds */
          lvp = ((handle & 0x0000FFFF)) * 1000; /*converting to millisecond*/
          UpdateLVPOnXTVTrigger(lvp);
          break;

     default:
        status = ERROR;
        break;
   }

   return status;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT

static TRANSITION_PENDING_MASK GetPendingStatesForRBTransitions(void)
{
    RB_STATES rb_state = RB_STATE_NONE;
    TRANSITION_PENDING_MASK trans_mask = TRANSITION_PENDING_MASK_NONE;

    rb_state = XTVREVIEWBUFFER_GetRBSTATE();

    /* Ref: ULive01500313 - To handle Disk Full, RB file split with RB depth '0' scenarios,
            don't pend for RB_STOP notification when it had been already stopped by XTV.  */
    if ((rb_state == RB_STATE_STARTED) || (rb_state == RB_STATE_START_REQUESTED) ||
        (rb_state == RB_STATE_STOP_REQUESTED))
    {
        trans_mask = TRANSITION_PENDING_MASK_RB_STOP;
    }
    return trans_mask;
}

#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

static BOOLEAN IsNetworkPlayback(void)
{
    BOOLEAN is_nw_playback = FALSE;

    if ((f_streaming_state_ptr->transition_data.action.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK) ||
        (f_streaming_state_ptr->transition_data.action.loc.origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
    {
        is_nw_playback = TRUE;
    }

    return is_nw_playback;
}

static void CleanNWPbConfigData(void)
{
#ifdef FEATURE_DRM_ABR_VOD
    if (f_playback_config.extra_pb_info.fecm.data != NULL)
    {
        APIFree(f_playback_config.extra_pb_info.fecm.data);
    }
    memset(&f_playback_config.extra_pb_info,0,sizeof(EXTRA_PB_INFO));
#endif
}

#ifdef FEATURE_DATA_RETRIEVER
static XSTATUS PrepareForNWPlayback(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("PrepareForNWPlayback: locator origin type [%d]",
               f_streaming_state_ptr->transition_data.action.loc.origin_type));

    if(IsMetaDataQueryRequired(&f_streaming_state_ptr->transition_data.action.loc))
    {
        /* set metadata pending state ir-respective of request is sucess or failure.*/
        SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_METADATA);
        /*In case of MRDVR or ABR VOD playback, intiate request to retrieve addtional information from DR module */
        if (CreateDRRequestForPlaybackData(&f_streaming_state_ptr->transition_data.action.loc) == OK)
        {
            xstatus = XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            /* if failed , then dont clear metadata pending state but notify EPG about failure*/
            EPGE_ERROR_DBG(("PrepareForNWPlayback:Create DR request failed!!"));
        }
    }
    else
    {
        xstatus = XSTATUS_OK;
    }
    EPGE_DBG(("PrepareForNWPlayback: pending mask [0x%x] return status [%d]",
                f_streaming_state_ptr->transition_data.pending_mask, xstatus));
    return xstatus;

}

static STATUS GetContextIdFromDRRequestId(_in_ DR_REQUEST_ID dr_request_id, _out_ CONTEXT_ID* context_id)
{
    STATUS status = ERROR;
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (f_streaming_state[streaming_state_index].transition_data.action.dr_request_id == dr_request_id)
        {
            *context_id =
             (CONTEXT_ID)f_streaming_state[streaming_state_index].decoder.context_info.destination_locator.type.context.context_id;
            status = OK;
            break;
        }
    }

    return status;
}

static void STREAMSTATE_PlayBackResponseHandler(_in_ DR_RESPONSE *response)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    STREAM_MODULE_LOCK;

    EPGE_DBG(("STREAMSTATE_PlayBackResponseHandler: DR RequestId [%d] DR request type[%d] response status [%d] ",
        response->request_id, response->request_type,response->response_status));

    status = GetContextIdFromDRRequestId(response->request_id,&context_id);

    if (status == OK)
    {
        status = UpdateStreamStateReferenceFromContextID(context_id);
        /*Updating metadata request status.*/

        f_streaming_state_ptr->transition_data.action.md_req_info.md_req_status =
                (response->response_status == DR_RESPONSE_STATUS_SUCCESS)?
                        METADATA_REQ_STATUS_SUCCESS : METADATA_REQ_STATUS_FAILED;

        if (response->response_status != DR_RESPONSE_STATUS_SUCCESS)
        {
            MapDRResponeToMDRequestErrorCode(response->response_status, &f_streaming_state_ptr->transition_data.action.md_req_info.error_reason_code);
        }

        ProcessStreamTransition(TRANSITION_PENDING_MASK_METADATA);
    }
    else
    {
        /*This error should not occur in any use case!!!!*/
        EPGE_ERROR_DBG(("STREAMSTATE_PlayBackResponseHandler: Invalid response!!"));
    }

    STREAM_MODULE_UNLOCK;
}

static void MapDRResponeToMDRequestErrorCode(_in_ DR_RESPONSE_STATUS response_status,
                                             _out_ ERROR_REASON_CODE *reason_code)
{
    switch(response_status)
    {
        case DP_RESPONSE_STATUS_PPSC_INTERNAL_ERROR:
            *reason_code = ERROR_REASON_CODE_PPSC_INTERNAL_ERROR;
            break;

        case DP_RESPONSE_STATUS_PPS_COMMUNICATION_ERROR:
            *reason_code = ERROR_REASON_CODE_PPS_COMMUNICATION_ERROR;

        case DP_RESPONSE_STATUS_PPS_INTERNAL_SERVER_ERROR:
            *reason_code = ERROR_REASON_CODE_PPS_INTERNAL_SERVER_ERROR;
            break;

        case DP_RESPONSE_STATUS_PPS_SERVER_NOT_IMPLEMENTED:
            *reason_code = ERROR_REASON_CODE_PPS_SERVER_NOT_IMPLEMENTED;
            break;

        case DP_RESPONSE_STATUS_PPS_SERVICE_UNAVAILABLE:
            *reason_code = ERROR_REASON_CODE_PPS_SERVICE_UNAVAILABLE;
            break;

        case DP_RESPONSE_STATUS_PPS_BAD_REQUEST:
            *reason_code = ERROR_REASON_CODE_PPS_BAD_REQUEST;
            break;

        case DP_RESPONSE_STATUS_PPS_RESOURCE_DOES_NOT_EXIST:
            *reason_code = ERROR_REASON_CODE_PPS_RESOURCE_DOES_NOT_EXIST;
            break;

        case DP_RESPONSE_STATUS_PPS_INVALID_ACCEPT_HEADER:
            *reason_code = ERROR_REASON_CODE_PPS_INVALID_ACCEPT_HEADER;
            break;

        case DP_RESPONSE_STATUS_PPS_TRANSACTION_TIMEOUT:
            *reason_code = ERROR_REASON_CODE_PPS_TRANSACTION_TIMEOUT;
            break;

        case DP_RESPONSE_STATUS_PPS_MISSING_METADATA:
            *reason_code = ERROR_REASON_CODE_PPS_MISSING_METADATA;
            break;

        case DP_RESPONSE_STATUS_PPS_NOT_AUTHORIZED:
            *reason_code = ERROR_REASON_CODE_PPS_NOT_AUTHORIZED;
            break;

        case DP_RESPONSE_STATUS_PPS_UNKNOWN_ERROR:
        default:
            *reason_code = ERROR_REASON_CODE_PPS_UNKNOWN;
            break;
    }
}

static void DestroyPlaybackDRRequest(void)
{
    STATUS status = ERROR;

    status = DATARETRIEVER_DestroyRequest(f_streaming_state_ptr->transition_data.action.dr_request_id);
    f_streaming_state_ptr->transition_data.action.dr_request_id = INVALID_DR_REQUEST_ID;

    /* Clearing metadata pendng bit as the request is cancelled */
    CLEAR_PENDING_TRANSITION(TRANSITION_PENDING_MASK_METADATA);

    if(f_streaming_state_ptr->transition_data.pending_mask == TRANSITION_PENDING_MASK_NONE)
    {
        f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
    }
}

/* AI: Return Error status from here. to throw exception*/

static STATUS CreateDRRequestForPlaybackData(_in_ LOCATOR *locator)
{
    STATUS status = ERROR;
    DR_REQUEST request = {0};
    DR_FILTER dr_filter[3] = {{0}};
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;

#ifdef FEATURE_MR_DVR_CLIENT
    if ((locator->loc_type == LOCATOR_TYPE_XTV_EVENT) && (locator->origin_type == ORIGIN_TYPE_HOME_NETWORK))
    {
        /*In case of MRDVR only locator is given as a filter to retrieve metadata.*/
        request.num_filters = 1;
        request.sub_req_type = DR_SUB_REQ_TYPE_MRDVR_PB_DATA;
        dr_filter[0].filter_type = DR_FILTER_TYPE_LOCATOR;
        dr_filter[0].filter_data = (void *)locator;
        status = OK;
    }
#endif
#ifdef FEATURE_DRM_ABR_VOD
    if ((locator->loc_type == LOCATOR_TYPE_IP_EVENT) && (locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
    {
        /*In case of ABR VOD , locator and offerId both will be given as input filter*/
        request.sub_req_type = DR_SUB_REQ_TYPE_ABR_PB_DATA;
        if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_CATALOG_ID_MASK)) {
            request.num_filters = 3;
        }else{
        request.num_filters = 2;
        }
        dr_filter[0].filter_type = DR_FILTER_TYPE_LOCATOR;
        dr_filter[0].filter_data = (void *)locator;
        dr_filter[1].filter_type = DR_FILTER_TYPE_OFFER_ID;
        dr_filter[1].filter_data = (void *)&f_playback_config.extra_pb_info.offer_id;
        if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_CATALOG_ID_MASK)) {
            dr_filter[2].filter_type = DR_FILTER_TYPE_CATALOG_ID;
            dr_filter[2].filter_data = (void *)&f_playback_config.extra_pb_info.catalog_id;
        }
        status = OK;
    }
    if ((locator->loc_type    == LOCATOR_TYPE_XTV_EVENT) &&
        (locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
    {
        (void)CU_GetContentSource(locator->content_identifier,
                                  &content_source);
        if (content_source == CU_CONTENT_SOURCE_PPS)
        {
            /* CDVR playback, Playback URL has to be queried form data retriever */
            request.num_filters      = 1;
            request.sub_req_type     = DR_SUB_REQ_TYPE_ABR_PB_DATA;
            dr_filter[0].filter_type = DR_FILTER_TYPE_LOCATOR;
            dr_filter[0].filter_data = (void *)locator;
            status = OK;
        }
    }
#endif
    if (status == OK)
    {
        request.request_type = DR_REQ_TYPE_PLAYBACK_DATA;
        request.filter_array = dr_filter;
        /* create DR Request for playback data */
        status = DATARETRIEVER_RequestData(&request,0,
         STREAMSTATE_PlayBackResponseHandler,&f_streaming_state_ptr->transition_data.action.dr_request_id);
    }

    return status;
}
#endif /*FEATURE_DATA_RETRIEVER*/

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
static STATUS NotifyMP_StreamStateChange(_in_ STREAM_STATE streamState, _in_ ERROR_REASON_CODE reason_code)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl     = {MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE};
    MEDIAPLAYER_SESSION_HANDLE session_handle   = INVALID_PLAYER_SESSION_HANDLE;
    STATUS status       = STATUS_CONTINUE;
    BOOLEAN is_valid    = TRUE;

    session_handle = (streamState == STREAM_STATE_STOPPED) ? \
                        f_streaming_state_ptr->decoder.prev_session_handle : \
                        f_streaming_state_ptr->decoder.cur_session_handle;

    if (INVALID_PLAYER_SESSION_HANDLE != session_handle)
    {
        EPGE_DBG(("NotifyMP_StreamStateChange: streamState [%d] session_handle[0x%x] reason_code [0x%x]",
                        streamState, session_handle, reason_code));

        /* Only primary context id is support in appEngine */
        mp_notify_pl.session_handle = session_handle;
        mp_notify_pl.context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

        switch(streamState)
        {
        case STREAM_STATE_PAUSED:
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PAUSE;
            break;

        case STREAM_STATE_STARTED:
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STARTED;
            break;

        case STREAM_STATE_STOPPED:
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STOPPED;

            if(reason_code == ERROR_REASON_CODE_MGW_COMMUNICATION_ERROR)
            {
                mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_MGW_COMMUNICATION_ERROR;
            }
            else if(reason_code == ERROR_REASON_CODE_MGW_READ_DELAY_ERROR)
            {
                mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_MGW_READ_DELAY_ERROR;
            }
            break;

        case STREAM_STATE_START_FAILED:
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
            if(reason_code == ERROR_REASON_CODE_PLAYER_UNKNOWN_SERVICE)
            {
                mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_PLAYER_ERROR_UNKNOWN_SERVICE;
            }
            else
            {
                mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE;
            }
            break;

        default:
            is_valid = FALSE;
            break;
        }

        if (TRUE == is_valid)
        {
            status = STREAMSTATE_NotifyPlayerEvents((void *)&mp_notify_pl);
            EPGE_DBG(("NotifyMP_StreamStateChange: STREAMSTATE_NotifyPlayerEvents() returned status [%d]", status));
        }

        if (STREAM_STATE_STOPPED == streamState)
        {
            /* Prev handle is not valid in MP, if stop is requested by MP.
             * MP Will return STATUS_CONTINUE which shouldnt be notified to EPG.
             * Incase of MP starts live and JEPG stops live then Previous handle
             * will be valid which will be consumed by MP.
             */
            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = INVALID_PLAYER_SESSION_HANDLE);
            status = OK;
        }
    }

    EPGE_DBG(("NotifyMP_StreamStateChange: Exit status [%d]", status));

    return status;
}

/* Inform current playback position events to MediaPlayer, including BOF/EOF reached events */
static STATUS NotifyMP_PlaybackPosChange(
    MEDIAPLAYER_POSITION new_position_offset,
    LONG new_position, _in_ LOCATOR *xtv_locator)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl = {MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE};

    if (INVALID_PLAYER_SESSION_HANDLE != f_streaming_state_ptr->decoder.cur_session_handle)
    {
        mp_notify_pl.session_handle = f_streaming_state_ptr->decoder.cur_session_handle;

        mp_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE;
        mp_notify_pl.event_payload.position_change_data.position_offset = new_position_offset;
        mp_notify_pl.event_payload.position_change_data.position = new_position;
        if (xtv_locator != NULL)
        {
            mp_notify_pl.event_payload.position_change_data.new_event_locator = *xtv_locator;
        }
    }
    return STREAMSTATE_NotifyPlayerEvents((void *)&mp_notify_pl);
}

static STATUS NotifyMP_StreamSpeedChange(_in_ LONG new_speed)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl = {MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE};

    if (INVALID_PLAYER_SESSION_HANDLE != f_streaming_state_ptr->decoder.cur_session_handle)
    {
        mp_notify_pl.session_handle = f_streaming_state_ptr->decoder.cur_session_handle;
        mp_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE;
        mp_notify_pl.event_payload.speed_change_data.speed = new_speed;
    }
    return STREAMSTATE_NotifyPlayerEvents((void *)&mp_notify_pl);
}

/* Fast channel zap to Tune, this API is triggered */
static STATUS NotifyMP_StreamTuneStateChange(_in_ TUNE_STATE tune_state)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl = {MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE};
    STATUS status = STATUS_CONTINUE;
    BOOLEAN is_valid = TRUE;

    EPGE_DBG(("NotifyMP_StreamTuneStateChange: tune_state [%d] session_handle[0x%x]",
                        tune_state, f_streaming_state_ptr->zapping_state.session_handle));

    if (INVALID_PLAYER_SESSION_HANDLE != f_streaming_state_ptr->zapping_state.session_handle)
    {
        mp_notify_pl.session_handle = f_streaming_state_ptr->zapping_state.session_handle;
        mp_notify_pl.context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
        /* Only primary context id is support in appEngine */

        switch(tune_state)
        {
        case TUNE_STATE_INITIATED:
            /* MEDIAPLAYER_STATE_PLAY_STARTING is not notified in STREAM_STATE_CREATED since
             * MEDIAPLAYER_STATE_PLAY_STARTED is also notified immediately is sufficient to proceed.
             * MEDIAPLAYER_STATE_PLAY_STARTING is notified when Tune is initiated in Fast channel zap.
             */
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STARTING;
            break;

        case TUNE_STATE_TS_NOT_FOUND:
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
            mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND;
            break;

        case TUNE_STATE_NOT_SUPPORTED:
            mp_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
            mp_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE;
            break;

        default:
            is_valid = FALSE;
            break;
        }

        if (TRUE == is_valid)
        {
            status = STREAMSTATE_NotifyPlayerEvents((void *)&mp_notify_pl);
        }
    }

    EPGE_DBG(("NotifyMP_StreamTuneStateChange: Exit status [%d]", status));
    return status;
}

static STATUS UpdateContentType(MEDIAPLAYER_NOTIFY_PAYLOAD *mp_notify_pl)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STREAMING_INFO streaming_info = {0};

    if ((OK == ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(mp_notify_pl->context_id, &streaming_info)) &&
        (streaming_info.session_handle == mp_notify_pl->session_handle))
    {
        mp_notify_pl->content_type = streaming_info.content_type;
        status = OK;
    }

    return status;
}

static STATUS GetSessionHandleFromXconn(_in_ XCONNECTION xconn, _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle)
{
    STATUS status = ERROR;
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (f_streaming_state[streaming_state_index].decoder.xconn == xconn)
        {
            status = OK;
            *session_handle = f_streaming_state[streaming_state_index].decoder.cur_session_handle;
            break;
        }
    }

    EPGE_DBG(("GetSessionHandleFromXconn returns status = %d, session_handle = %d",
        status, *session_handle));
    return status;
}
#endif

#ifdef FEATURE_CONTENT_STREAMING
static STATUS GetContextIDFromSessionHandle(_in_ PLAYER_SESSION_HANDLE session_handle,
    _out_ CONTEXT_ID *context_id)
{
    STATUS status = ERROR;
    UBYTE streaming_state_index = 0;

    if (NULL != context_id)
    {
        for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
        {
            if (session_handle == f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle)
            {
                status = OK;
                *context_id = f_streaming_state[streaming_state_index].decoder.context_info.destination_locator.type.context.context_id;
                break;
            }
        }
        EPGE_DBG(("GetContextIDFromSessionHandle returns status = %d, context_id = %d",
        status, *context_id));
    }
    return status;
}

static STATUS GetSessionHandleFromIPAddress(_in_ UBYTE *ip_address,
    _out_ PLAYER_SESSION_HANDLE *session_handle)
{
    STATUS status = ERROR;
    UBYTE streaming_state_index = 0;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (strcmp((char *)ip_address,
            (char *)f_streaming_state[streaming_state_index].decoder.dev_ip_address) == 0)
        {
            status = OK;
            *session_handle = f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle;
            break;
        }
    }
    EPGE_DBG(("GetSessionHandleFromIPAddress returns status = %d, session_handle = %d",
        status, *session_handle));
    return status;
}

static STATUS GetRemoteDeviceInfoFromContextID(_in_ CONTEXT_ID context_id,
    _out_ REMOTE_CLIENT_INFO *remote_client_info)
{
    STATUS status = ERROR;
    CONTEXT context = {0};

    if (context_id != CONTEXT_ID_INVALID)
    {
        status = APIGetContext(context_id, CONTEXT_TYPE_PLAYER, &context);

        if (status == OK)
        {
            status = APIGetRemoteClientInfo(context.player_context.param.streaming.client_id,
                                            remote_client_info);
        }
    }
    EPGE_DBG(("GetRemoteDeviceInfoFromContextID returns %d", status));
    return status;
}

static BOOLEAN IsStreamingActive(_in_ UBYTE *dev_ip)
{
    UBYTE streaming_state_index = 0;
    BOOLEAN is_streaming_active = FALSE;

    for (streaming_state_index = 0;
        streaming_state_index < MAX_NUMBER_OF_CONTEXTS;
        streaming_state_index++)
    {
        if (strcmp((char *)dev_ip,
            (char *)f_streaming_state[streaming_state_index].decoder.dev_ip_address) == 0)
        {
            is_streaming_active = TRUE;
            break;
        }
    }
    EPGE_DBG(("IsStreamingActive: is_streaming_active = %d", is_streaming_active));
    return is_streaming_active;
}

static void UpdateTransitionData(_in_ PLAYER_SESSION_HANDLE session_handle,
    _in_ PL_REQUEST_START_CONTENT_STREAMING *payload)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    status = GetContextIDFromSessionHandle(session_handle, &context_id);

    if (status == OK)
    {
        status = UpdateStreamStateReferenceFromContextID(context_id);

        if (status == OK)
        {
            /* Update the transition params */
            f_streaming_state_ptr->transition_data.action.context_id =
                payload->context_id;
            memcpy((UBYTE *)f_streaming_state_ptr->transition_data.action.loc.content_identifier,
                (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
            if (f_streaming_state_ptr->transition_data.state != TRANSITION_STATE_PENDING)
            {
                f_streaming_state_ptr->transition_data.state = TRANSITION_STATE_PENDING;
                f_streaming_state_ptr->transition_data.type = TRANSITION_TYPE_STREAMING_TO_STREAMING;
            }
        }
    }
}

static STATUS ProcessContentStreamingStartRequest(_in_ PL_REQUEST_START_CONTENT_STREAMING *payload)
{
    STATUS status = PLAYER_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    PLAYER_SESSION_HANDLE session_handle = ILLEGAL_SESSION_HANDLE;
    PLAYER_SESSION_START_PARAM start_params = {0};
    BOOLEAN is_authorized = FALSE;
    USHORT loop_index = 0;
    BOOLEAN is_ppv_event_viewed = TRUE;
    REMOTE_ACTION_IDENTIFIER remote_action_identifier = {0};
    REMOTE_CLIENT_INFO remote_client_info = {{0}};
    LOCATOR locator = {0};
    PURCHASE_INFO ppv_info = {0};
    REMOTE_ACTION_ERROR remote_action_error_code = 0;

    is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_CONTENT_STREAMING);
    EPGE_DBG(("ProcessContentStreamingStartRequest: SYSTEM_IsFeatureAuthorized returns = %d", is_authorized));

    remote_action_identifier.context_id = payload->context_id;

    if(is_authorized == TRUE)
    {
        /* For PPV events, if it is not CA viewed we should not allow the
        streaming */
        if (APPBASE_GetLocatorFromCU(payload->content_id, &locator) == OK)
        {
            ppv_info.xtv_event_locator = locator;
            xstatus = ENGAPIXtvEimGetXTVEventPpvInfo(&ppv_info);
            if (xstatus == XSTATUS_OK)
            {
                if ( ( (ppv_info.ppv_type == PPV_TYPE_IPPV) || (ppv_info.ppv_type == PPV_TYPE_MIPPV) ) &&
                    (ppv_info.purchase_id_data.viewed == XFALSE) )
                {
                    is_ppv_event_viewed = FALSE;
                    EPGE_DBG(("ProcessStreamingStartRequest: CA viewed is FALSE for PPV event"));
                    APIRemoteActionUpdateError(FEATURE_ID_CONTENT_STREAMING, &remote_action_identifier,
                        REMOTE_ACTION_ERROR_CONTENT_UNAUTHORIZED);
                }
            }
        }
        /* Get the IP address of the companion device which is requesting for streaming
        If one streaming is already active from the same device, then stop the previous
        streaming and start the new streaming */
        status = GetRemoteDeviceInfoFromContextID(payload->context_id, &remote_client_info);

        if ( (status == OK) && (remote_client_info.dev_ip != NULL) && (is_ppv_event_viewed == TRUE) )
        {
            if (IsStreamingActive((UBYTE *)remote_client_info.dev_ip) == TRUE)
            {
                /* Get the session handle to stop the streaming */
                status = GetSessionHandleFromIPAddress((UBYTE *)remote_client_info.dev_ip,
                    &session_handle);
                if (status == OK)
                {
                    UpdateTransitionData(session_handle, payload);
                    status = UPLAYERCLIENT_StopSession(session_handle, PLAYER_ERROR_REASON_OK);
                    EPGE_DBG(("ProcessContentStreamingStartRequest: UPLAYERCLIENT_StopSession returns %d", status));
                }
            }
            else
            {
                start_params.play_type = PLAYER_TYPE_STREAMING;
                start_params.context_id = payload->context_id;
                start_params.destnDevType = PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITH_TRANSCODING;

                memcpy((UBYTE *)start_params.content_id,
                (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);

                EPGE_DBG(("ProcessContentStreamingStartRequest: Calling UPLAYERCLIENT_StartSession with context id = %d",
                    payload->context_id));

                status = UPLAYERCLIENT_StartSession(&start_params, &session_handle);

                EPGE_DBG(("ProcessContentStreamingStartRequest: UPLAYERCLIENT_StartSession returns status = %d, "
                    "session_handle = %d", status, session_handle));

                if (status == PLAYER_STATUS_OK)
                {
                    for (loop_index = 0; loop_index < MAX_NUMBER_OF_CONTEXTS; loop_index++)
                    {
                        if (f_streaming_state[loop_index].decoder.context_info.destination_locator.type.context.context_id == CONTEXT_ID_INVALID)
                        {
                            f_streaming_state[loop_index].decoder.context_info.destination_locator.type.context.context_id = payload->context_id;
                            break;
                        }
                    }
                    status = UpdateStreamStateReferenceFromContextID(payload->context_id);

                    EPGE_DBG(("ProcessContentStreamingStartRequest: UpdateStreamStateReferenceFromContextID returns = %d", status));
                    if(status == OK)
                    {
                        f_streaming_state_ptr->decoder.uplayer_data.session_handle = session_handle;
                        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                        f_streaming_state_ptr->decoder.stream_type = STREAM_TYPE_CONTENT_STREAMING;
                        memcpy((UBYTE *)f_streaming_state_ptr->decoder.loc.content_identifier,
                            (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
                                memcpy((UBYTE *)f_streaming_state_ptr->decoder.dev_ip_address,
                                    (UBYTE *)remote_client_info.dev_ip, REMOTE_DEVICE_IP_MAX_LENGTH);
                    }
                }
                else
                {
                    remote_action_error_code = MapUplayerErrorToCoreError(status);
                    EPGE_DBG(("ProcessStreamingStartRequest: UPLAYERCLIENT_StartSession FAILED"));
                    APIRemoteActionUpdateError(FEATURE_ID_CONTENT_STREAMING, &remote_action_identifier,
                        remote_action_error_code);
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("ProcessContentStreamingStartRequest: feature is not enabled"));
        APIRemoteActionUpdateError(FEATURE_ID_CONTENT_STREAMING, &remote_action_identifier,
            REMOTE_ACTION_ERROR_FEATURE_DISABLED);
    }
    return status;
}

static REMOTE_ACTION_ERROR MapUplayerErrorToCoreError(_in_ STATUS status)
{
    REMOTE_ACTION_ERROR remote_action_error = 0;

    switch(status)
    {
        case PLAYER_ERROR_MAX_LIMIT_REACHED:
            remote_action_error = REMOTE_ACTION_ERROR_RESOURCE_NOT_AVAILABLE;
            break;

        case PLAYER_ERROR_PROG_NOT_FOUND:
            remote_action_error = REMOTE_ACTION_ERROR_CONTENT_NOT_FOUND;
            break;

        case PLAYER_ERROR_NOT_ENTITLED:
            remote_action_error = REMOTE_ACTION_ERROR_CONTENT_UNAUTHORIZED;
            break;

        default:
            break;
    }
    EPGE_DBG(("MapUplayerErrorToCoreError: remote_action_error = %d", remote_action_error));
    return remote_action_error;
}

static XSTATUS HandleSessionStartForContentStreaming(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    PL_REQUEST_START_CONTENT_STREAMING streaming_start_payload = {0};

    EPGE_DBG(("HandleSessionStartForContentStreaming: event = %d, session_handle = %d, context_id = %d",
        payload->notification, payload->handle, payload->context_id));

    f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;

    return XSTATUS_OK;
}

static XSTATUS HandleSessionStopForContentStreaming(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    PL_REQUEST_START_CONTENT_STREAMING streaming_start_payload = {0};

    f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
    f_streaming_state_ptr->decoder.uplayer_data.session_handle = ILLEGAL_SESSION_HANDLE;
    f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id = CONTEXT_ID_INVALID;
    memset(f_streaming_state_ptr->decoder.dev_ip_address, 0, REMOTE_DEVICE_IP_MAX_LENGTH);

    if (f_streaming_state_ptr->transition_data.state == TRANSITION_STATE_PENDING)
    {
        streaming_start_payload.context_id =
            f_streaming_state_ptr->transition_data.action.context_id;
        memcpy((UBYTE *)streaming_start_payload.content_id,
            (UBYTE *)f_streaming_state_ptr->transition_data.action.loc.content_identifier,
            EPGE_MAX_LOCATOR_URI_LENGTH);
        EPGE_DBG(("HandleSessionStopForContentStreaming: Starting the pending streaming"));
        ProcessContentStreamingStartRequest(&streaming_start_payload);
        ClearTransitionData();
    }
    /* Notify PMM that content streaming is stopped */
    if( (STREAMSTATE_IsContentStreamingActive() == FALSE) &&
        (f_stream_status_cb != NULL) )
    {
        f_stream_status_cb();
    }
    return XSTATUS_OK;
}

#endif /* FEATURE_CONTENT_STREAMING */


static XSTATUS HandleUplayerNotifications(_in_ PLAYER_NOTIFY_PAYLOAD *payload, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    EPGE_DBG(("HandleUplayerNotifications: notification[%d],context_id[%d]", payload->notification, payload->context_id));

    xstatus = UpdateStreamStateReferenceFromContextID(payload->context_id);
    GetXconnFromPlayerSessionHandle(payload->handle,&xconnection);

    if( xstatus == XSTATUS_OK)
    {
        switch(payload->notification)
        {
            case PLAYER_NOTIFY_SESSION_STARTED:
                xstatus = HandleSessionStart(payload, &xconnection, is_propagate);
                break;

            case PLAYER_NOTIFY_SESSION_CONFIGURED:
                xstatus = HandleSessionConfigured(payload, &xconnection, is_propagate);
                break;

            case PLAYER_NOTIFY_SESSION_STOPPED:
                xstatus = HandleSessionStop(payload, &xconnection, is_propagate);
                break;

            case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            case PLAYER_NOTIFY_SESSION_START_ERROR:
                xstatus = HandleSessionError(payload);
                break;


            case PLAYER_NOTIFY_SESSION_POSITION:
                xstatus = HandleSessionPosition(payload, &xconnection);
                break;

            case PLAYER_NOTIFY_SESSION_SPEED:
                xstatus = HandleSessionSpeed(payload, &xconnection);
                break;

            case PLAYER_NOTIFY_SESSION_WARNING:
                xstatus = HandleSessionWarning(payload, &xconnection, is_propagate);
                break;

            case PLAYER_NOTIFY_SESSION_OFFSET_REACHED:
                xstatus = HandleSessionOffsetReached(payload, &xconnection);
                break;

            case PLAYER_NOTIFY_SESSION_BUFFER_DEPTH_EXPIRED:
                xstatus = HandleSessionBufferDepthExpired(payload, &xconnection);
                break;

            default:
                EPGE_DBG(("HandleUplayerNotifications: In default case"));
                break;
        }
    }
    return PLAYER_STATUS_OK;
}

static XSTATUS GetXconnFromPlayerSessionHandle(_in_ PLAYER_SESSION_HANDLE player_session_handle,
                                                                _out_ XCONNECTION *xconn)
{
    STATUS player_status = PLAYER_STATUS_ERROR;
    PLAYER_XCON_INFO xconn_info = {0};
    PLAYER_CONFIG_PARAM player_config = {0};

    player_config.config_type = PLAYER_CONFIG_TYPE_XCONN_INFO;
    player_config.plugin_config_param = (void*)&xconn_info;

    player_status = PLAYER_GetConfig(player_session_handle, &player_config);

    EPGE_DBG(("GetXconnFromPlayerSessionHandle:PLAYER_GetConfig: player_status:[%d],player_session_handle[%d]",player_status,player_session_handle));

    if(player_status == PLAYER_STATUS_OK)
    {
        *xconn = xconn_info.conn;
        EPGE_DBG(("GetXconnFromPlayerSessionHandle:*xconn:[%d]",*xconn));
    }
    return ConvertPlayerStatusToXstatus(player_status);
}

static XSTATUS StartPlayerSession(_in_ PLAYER_SESSION_START_PARAM *start_param,
                                        PLAYER_SESSION_HANDLE *session_handle, XCONNECTION *xconnection)
{
    STATUS  player_status = PLAYER_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    player_status = PLAYER_StartSession(*start_param, session_handle);

    EPGE_DBG(("StartPlayerSession::PLAYER_StartSession return player_status = %d &"
        "session_handle = %ld ",player_status, *session_handle));

    xstatus = ConvertPlayerStatusToXstatus(player_status);

    if ((XSTATUS_OK == xstatus) || (XSTATUS_ASYNCHRONOUS == xstatus))
    {

        xstatus = GetXconnFromPlayerSessionHandle(*session_handle, xconnection);
        EPGE_DBG(("GetXconnFromPlayerSessionHandle: status = %d & new xconnection = %ld ",xstatus, *xconnection));

#if (defined(FEATURE_MEDIA_GATEWAY_CLIENT) || defined(ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT))
    if (XSTATUS_ERROR == xstatus)
    {
        /*In media Gateway client , xconn will not available during start session .
         Engine need to wait till start notification */
        xstatus = XSTATUS_OK;
    }
#endif
    }
    EPGE_DBG(("StartPlayerSession: exit status = %d ",xstatus));
    return xstatus;
}


static XSTATUS ConvertPlayerStatusToXstatus(_in_ STATUS player_status)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    switch(player_status)
    {
        case PLAYER_STATUS_OK:
            xstatus = XSTATUS_OK;
            break;

        case PLAYER_STATUS_ASYNCHRONOUS:
            xstatus = XSTATUS_ASYNCHRONOUS;
            break;

        case PLAYER_STATUS_ERROR:
            xstatus = XSTATUS_ERROR;
            break;

        case PLAYER_ERROR_TS_NOT_FOUND_IN_NETWORK:
            xstatus = TS_NOT_FOUND_IN_NETWORK;
            break;

        case PLAYER_ERROR_UNKNOWN_SERVICE:
            xstatus = XPVR_ERR_UNKOWN_SERVICE;
            break;

        default:
            break;
    }

    EPGE_DBG(("ConvertPlayerStatusToXstatus: player_status:[%d],xstatus:[%d] ", player_status, xstatus));

    return xstatus;
}

static void GetPlayerConfigurationForLive(_out_ PLAYER_SESSION_START_PARAM  *config_params)
{
    STATUS status = ERROR;

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        CU_LS_CONTENT_REF cu_ls_content_ref = {0};
        MEDIASERVER_SETTINGS media_server_settings = {0};

        if(f_streaming_state_ptr->transition_data.type == TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
        {
            config_params->start_param.httpPlay.speed = PLUGIN_CATCHUP_TO_LIVE_SPEED;
        }
        else
        {
            config_params->start_param.httpPlay.speed = PVR_SPEED_PLAY;
            config_params->start_param.httpPlay.delay_to_start_rb = CLIENT_GetRBStartTime();
        }
        config_params->sourceDevType = PLAYER_SOURCE_DEVICE_TYPE_VERICAL_WITHOUT_TRANSCODING;

        cu_ls_content_ref.service_ref = (CU_SERVICE_REF *)&f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref;

        status = MGWCLIENT_GetMediaServerSettings(&media_server_settings);
        if( OK == status)
        {
            cu_ls_content_ref.udn = media_server_settings.device_udn;
        }

        /*Note : Currently content indentifier is taken not from locator . Since Service lits is retrived
          from CMDC and content identifier should be created with media gateway device UDN.
          Once the service list is acquired from server device then below code is not required .
          it will be filled by the core itself */

        status |= CU_CreateContentIdentifier(CU_CONTENT_SOURCE_HN,
                     CU_CONTENT_TYPE_SERVICE, &cu_ls_content_ref, config_params->content_id,
                     EPGE_MAX_LOCATOR_URI_LENGTH);
        EPGE_DBG(("GetPlayerConfigurationForLive: status:[%d]", status));
#else

    LOCATOR_TYPE loc_type = LOCATOR_TYPE_UNKNOWN;

    /* ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT is dependent on FEATURE_UNIFIED_CONTENT_IDENTIFIER
     * Make sure proper content identifier is passed to Unified player for Live Tune
     */

    /* Find the type of the content from the given URL */
    status = APPBASE_GetLocatorTypeFromCU(f_streaming_state_ptr->transition_data.action.loc.content_identifier,
        &loc_type);

    if (OK != status)
    {
        /* Passed content identifier is not a proper content identifier, generate one */
        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_SERVICE,
            (void*)&f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref, config_params->content_id,
            EPGE_MAX_LOCATOR_URI_LENGTH);
        EPGE_DBG(("GetPlayerConfigurationForLive: Created ContentId:[%s], status:%d",
            config_params->content_id, status));
    }
    else
    {
        memcpy(config_params->content_id,
            f_streaming_state_ptr->transition_data.action.loc.content_identifier,
            EPGE_MAX_LOCATOR_URI_LENGTH);
    }

    config_params->start_param.live.action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_RUN;
    config_params->start_param.live.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;
    config_params->start_param.live.priority = E_XPRIORITY_MID;
    config_params->start_param.live.running_priority = E_JOB_PRIORITY_INVALID;
    config_params->start_param.live.specific_physical_tuner = 0;
    config_params->start_param.live.stop_mode = PLAYER_STOP_MODE_DEFAULT;
    config_params->start_param.live.speed = PLAYER_IP_LIVE_SPEED_ILLEGAL;
    if (f_streaming_state_ptr->transition_data.action.position_mask == OFFSET_VALUE_MASK)
    {
        config_params->start_param.live.origin = f_streaming_state_ptr->transition_data.action.position_origin;
        config_params->start_param.live.position_in_ms = f_streaming_state_ptr->transition_data.action.position;
    }
    else
    {
        config_params->start_param.live.origin = PLAYER_IP_LIVE_OFFSET_ILLEGAL;
        config_params->start_param.live.position_in_ms = PLAYER_IP_LIVE_ORIGIN_ILLEGAL;
    }
#endif

    config_params->play_type = PLAYER_TYPE_LOCAL;
    config_params->context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

    EPGE_DBG(("GetPlayerConfigurationForLive: content_id:[%s],context_id:[%d] ", config_params->content_id, config_params->context_id));
}

static ERROR_REASON_CODE ConvertPlayerErrorCodeToEngineCode(_in_ PLAYER_ERROR_REASON    pl_reason)
{
    STATUS status = ERROR;
    ERROR_REASON_CODE error_reason_code = ERROR_REASON_CODE_OK;
    COMM_LINK_STATE link_state = COMM_LINK_ERROR;

    EPGE_DBG(("ConvertPlayerErrorCodeToEngineCode, \
                        pl_reason:[%ld]", pl_reason));

    switch(pl_reason)
    {
        case PLAYER_ERROR_REASON_OK:
            error_reason_code = ERROR_REASON_CODE_OK;
            break;

        case PLAYER_ERROR_REASON_USER_REQUESTED:
            error_reason_code = ERROR_REASON_CODE_USER_REQUESTED;
            break;

        case PLAYER_ERROR_REASON_MGW_NOT_RESPONDING:
            error_reason_code = ERROR_REASON_CODE_MGW_NOT_RESPONDING;
            break;

        case PLAYER_ERROR_REASON_MGW_MAX_CONNECTIONS_REACHED:
            error_reason_code = ERROR_REASON_CODE_MGW_MAX_CONNECTIONS_REACHED;
            break;

        case PLAYER_ERROR_REASON_MGW_COMMUNICATION_ERROR:
            error_reason_code = ERROR_REASON_CODE_MGW_COMMUNICATION_ERROR;
            break;

        case PLAYER_ERROR_REASON_FILE_READ_FAILED:
        case PLAYER_ERROR_REASON_FILE_WRITE_FAILED:
            error_reason_code = ERROR_REASON_CODE_FILE_ERROR;
            break;

        case PLAYER_ERROR_REASON_IP_HTTP_REQUEST_TIMED_OUT:
            error_reason_code = ERROR_REASON_CODE_HTTP_REQUEST_TIMED_OUT;
            break;

        case PLAYER_ERROR_REASON_MGW_READ_DELAY_ERROR:
            error_reason_code = ERROR_REASON_CODE_MGW_READ_DELAY_ERROR;
            break;

        case PLAYER_ERROR_REASON_IP_NETWORK_DOWN:
            /* MRDVR CLIENT: XTV propagates only E_XREC_ERR_IP_NETWORK_DOWN
            in both server & client network down scenarios. Application
            needs to distinguish whether the client or server went out of
            the network. If the client's return path is CONNECTED, we can
            assume that the server went down. */
            error_reason_code = ERROR_REASON_CODE_IP_SERVER_ERROR;
            status = APIOfsGetCommLinkState(IP_IF_ETHERNET, 0, &link_state);
            if ((COMM_LINK_CONNECTED != link_state) || (ERROR == status))
            {
                error_reason_code = ERROR_REASON_CODE_IP_NETWORK_DOWN;
                EPGE_DBG(("ConvertXTVErrorReasonCodeToEngineCode - \
                                    ETH COMM_LINK_NOT_CONNECTED."));
            }
            break;

        case PLAYER_ERROR_REASON_IP_CONNECT_REQ_FAILED:
            error_reason_code = ERROR_REASON_CODE_IP_CONNECT_REQ_FAILED;
            break;

        case PLAYER_ERROR_REASON_IP_MAX_SESSION_REACHED:
            error_reason_code = ERROR_REASON_CODE_IP_MAX_SESSION_REACHED;
            break;

        case PLAYER_ERROR_REASON_IP_ACCESS_DENIED:
            error_reason_code = ERROR_REASON_CODE_IP_ACCESS_DENIED;
            break;

#if defined (FEATURE_DRM_ABR_VOD)|| defined (FEATURE_MEDIA_GATEWAY_CLIENT)
        case PLAYER_ERROR_REASON_UNDERFLOW:
            error_reason_code = ERROR_REASON_CODE_UNDERFLOW;
            break;

        case PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED:
            error_reason_code = ERROR_REASON_CODE_UNDERFLOW_RECOVERED;
            break;
#endif
        case PLAYER_ERROR_REASON_PRM_RESPONSE_PARAM_ERROR:
            error_reason_code = ERROR_REASON_CODE_PRM_RESPONSE_PARAM_ERROR;
            break;

        case PLAYER_ERROR_REASON_CONTENT_NOT_AVAILABLE:
            error_reason_code = ERROR_REASON_CODE_CONTENT_NOT_AVAILABLE;
            break;

        case PLAYER_ERROR_REASON_RECOVERED_CONTENT_NOT_AVAILABLE:
            error_reason_code = ERROR_REASON_CODE_RECOVERED_CONTENT_NOT_AVAILABLE;
            break;

        default:
            error_reason_code = ERROR_REASON_CODE_OK;
            break;
    }

    EPGE_DBG(("ConvertPlayerErrorCodeToEngineCode, \
                  error_reason_code:[%d]", error_reason_code));


    return error_reason_code;
}

static XSTATUS HandleSessionConfigured(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((f_streaming_state_ptr != NULL) &&
    (payload->handle == f_streaming_state_ptr->decoder.uplayer_data.session_handle))
    {
        switch(f_streaming_state_ptr->decoder.stream_type)
        {
            case STREAM_TYPE_LIVE:
                xstatus = HandleSessionConfiguredForLive(payload, xconn, is_propagate);
                break;

            default:
                break;
        }
    }

    EPGE_DBG(("HandleSessionConfigured xconn[%d] is_propagate[%d] xstatus[%d]", *xconn, is_propagate, xstatus));
    return xstatus;
}
static XSTATUS HandleSessionStart(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((f_streaming_state_ptr != NULL) &&
    (payload->handle == f_streaming_state_ptr->decoder.uplayer_data.session_handle))
    {
        switch(f_streaming_state_ptr->decoder.stream_type)
        {
            case STREAM_TYPE_LIVE:
                xstatus = HandleSessionStartForLive(payload, xconn, is_propagate);
                break;

            case STREAM_TYPE_PLAYBACK:
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                xstatus = HandleSessionStartForPlayback(payload, xconn, is_propagate);
                break;

#ifdef FEATURE_CONTENT_STREAMING
            case STREAM_TYPE_CONTENT_STREAMING:
                xstatus = HandleSessionStartForContentStreaming(payload, xconn, is_propagate);
                break;
#endif /* FEATURE_CONTENT_STREAMING */

            default:
                break;
        }
    }
    return xstatus;
}

static XSTATUS HandleSessionStartForLive(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR serv_loc = {0};
    ERROR_REASON_CODE reason_code = 0;
    BOOLEAN is_primary  = FALSE;

    EPGE_DBG(("HandleSessionStartForLive: notified for xconn = %ld ",*xconn));
    EPGE_CHANNEL_CHANGE_DBG((" CCA: HandleSessionStartForLive: notified for xconn = %ld ",*xconn));

    if ((f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED)||
        (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING))
    {

        f_streaming_state_ptr->decoder.xconn = *xconn;
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;

        /*For Media Gateway Client -
                 PF subtable shall be created via add supplementary section on PF response from GW
                 On xconn destroy it shall be removed.
                 Enable/disable service for EIT PF not required*/
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
        DVBSIM_EnableEitService(&f_streaming_state_ptr->decoder.loc.loc.srv_ref, EIT_PF);
#endif

        serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        serv_loc.loc.srv_ref = f_streaming_state_ptr->decoder.loc.loc.srv_ref;
        ENGAPIDvbSimStartBroadcasterNetworkTuneTimer(&serv_loc);

        reason_code = ConvertPlayerErrorCodeToEngineCode(payload->reason);
        NotifyJava_StreamStateChange (f_streaming_state_ptr->decoder.stream_type,
        f_streaming_state_ptr->decoder.stream_state, reason_code, is_propagate);

        ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_START_LIVE,
        STREAM_TYPE_LIVE, 0, 0);

        if ((OK == ENGAPIContextIsPrimaryContext((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary))
        && (TRUE == is_primary))
        {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_START_LIVE);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        }
        DumpCurrentStreamState();
#ifdef ENGINE_AIT_SUPPORT_ENABLED
        AITHANDLER_StreamStateChanged(f_streaming_state_ptr->decoder.stream_type, f_streaming_state_ptr->decoder.stream_state);
#endif
        xstatus = XSTATUS_OK;
    }
#ifdef FEATURE_AMS
   if(xstatus == XSTATUS_OK && IS_LIVE_RUNNING())
   {
      StartAMSLiveTuneInfoTimer();
   }
#endif /*FEATURE_AMS*/
    return xstatus;
}

static XSTATUS HandleSessionStartForPlayback(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                    _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS  pl_status = PLAYER_STATUS_ERROR;
    ERROR_REASON_CODE reason_code = 0;
    LONG speed = 0;

    EPGE_DBG(("HandleSessionStartForPlayback: notified for xconn = %ld ",*xconn));

    f_streaming_state_ptr->decoder.xconn = *xconn;
    f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;

#ifdef ENABLE_MR_DVR_CLIENT
    if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        /* For remote event Engine need to update the viewed status
        whenever play is successfully started. For local this will
        be updated by XTV itself */
        UpdateRemoteEventViewedStatus(TRUE);
    }
#endif /* #ifdef ENABLE_MR_DVR_CLIENT */
    SetLvpUpdateTriggerOffset(*xconn);

    reason_code = ConvertPlayerErrorCodeToEngineCode(payload->reason);

    NotifyJava_StreamStateChange (f_streaming_state_ptr->decoder.stream_type,
    f_streaming_state_ptr->decoder.stream_state, reason_code, is_propagate);

    pl_status = PLAYER_GetSpeed(payload->handle, &speed);
    xstatus = ConvertPlayerStatusToXstatus(pl_status);

    NotifyJava_StreamSpeedChange(f_streaming_state_ptr->decoder.stream_type, speed);

    ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_START_PLAY,
    f_streaming_state_ptr->decoder.stream_type, speed, 0);

    USERMONITORING_HandleStreamType(f_streaming_state_ptr->decoder.stream_type);

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
    EnableWatermarkingContent(f_streaming_state_ptr->decoder.xconn, TRUE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
#ifdef FEATURE_HEP_BILL_ON_VIEW
    BILLONVIEW_HandleStreamNotifications(E_XPVR_NOTIFY_START_PLAY, *xconn,
    (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
    &(f_streaming_state_ptr->decoder.loc));
#endif
    DumpCurrentStreamState();
    return xstatus;
}

static XSTATUS HandleSessionStop(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                        _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((f_streaming_state_ptr != NULL) &&
    (payload->handle == f_streaming_state_ptr->decoder.uplayer_data.session_handle))
    {
        switch(f_streaming_state_ptr->decoder.stream_type)
        {
            case STREAM_TYPE_LIVE:
                xstatus = HandleSessionStopForLive(payload, xconn, is_propagate);
                break;

            case STREAM_TYPE_PLAYBACK:
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                xstatus = HandleSessionStopForPlayback(payload, xconn, is_propagate);
                break;

#ifdef FEATURE_CONTENT_STREAMING
            case STREAM_TYPE_CONTENT_STREAMING:
                xstatus = HandleSessionStopForContentStreaming(payload, xconn, is_propagate);
                break;
#endif /* FEATURE_CONTENT_STREAMING */

            default:
                break;
        }
    }

    EPGE_DBG(("HandleSessionStop: xconn = %ld status %d stream_type %d",
        *xconn, xstatus, f_streaming_state_ptr->decoder.stream_type));
    return xstatus;
}

static XSTATUS HandleSessionConfiguredForLive(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_OK;
    ERROR_REASON_CODE reason_code = 0;

    EPGE_DBG(("HandleSessionConfiguredForLive: notified for xconn = %ld",*xconn));

    CONTEXT_NotifyApplicationStatusChange((CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, EVENT_TYPE_CONFIGURED_STATUS);

    return xstatus;
}
static XSTATUS HandleSessionStopForLive(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_OK;
    ERROR_REASON_CODE reason_code = 0;

    EPGE_DBG(("HandleSessionStopForLive: notified for xconn = %ld ",*xconn));
    EPGE_CHANNEL_CHANGE_DBG((" CCA: HandleSessionStopForLive notification for xconn = %ld ",*xconn));

    /* CQ762335: In case of LIVE to LIVE transition, stream state is already made as START_REQUESTED.
    So, no need to update the stream state during LIVE-LIVE transition. But, update for the rest*/
    if((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
    (f_streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING))
    {
        f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
        f_streaming_state_ptr->decoder.uplayer_data.session_handle= PLAYER_INVALID_SESSION_HANDLE;
    }


    NetworkSearch_HandleStreamStop();

    reason_code = ConvertPlayerErrorCodeToEngineCode(payload->reason);

    NotifyJava_StreamStateChange (STREAM_TYPE_LIVE, STREAM_STATE_STOPPED,
    reason_code, is_propagate);

    ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_STOP_LIVE,
    STREAM_TYPE_LIVE, 0, 0);


#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#if defined(ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
    MPHTTPAGENT_HandleStreamStopped();
#else
    PLAYER_HandleStreamStopped();
#endif
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#ifdef ENGINE_AIT_SUPPORT_ENABLED
    AITHANDLER_StreamStateChanged(f_streaming_state_ptr->decoder.stream_type, f_streaming_state_ptr->decoder.stream_state);
#endif

#if defined(FEATURE_NETWORK_LIVE_PAUSE_SUPPORT) || defined(ENABLE_MPEG_DASH)
    ProcessStreamTransition(TRANSITION_PENDING_MASK_LINEAR_OTT_STOP);
#endif
    return xstatus;
}

static XSTATUS HandleSessionStopForPlayback(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                    _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_OK;
    ERROR_REASON_CODE reason_code = 0;
    USHORT notify_stream_type      = 0;

    EPGE_DBG(("HandleSessionStopForPlayback: notified for xconn = %ld ",*xconn));

#ifdef FEATURE_HEP_BILL_ON_VIEW
    BILLONVIEW_HandleStreamNotifications(E_XPVR_NOTIFY_STOP_PLAY, *xconn,
    (CONTEXT_ID)f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
    &(f_streaming_state_ptr->decoder.loc));
#endif

    /* CA waive off should reset before new xconnection is created */
    VIDEOGUARD_CaOverrideClearModePermission(FALSE); /* CA waive off should reset before new xconnection is created */

    notify_stream_type = f_streaming_state_ptr->decoder.stream_type;
    f_streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
    f_streaming_state_ptr->decoder.uplayer_data.session_handle= PLAYER_INVALID_SESSION_HANDLE;
    f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;

    /*On Safe Removal of HardDisk In DVR Lite Scenario the Notifcation of Stop Play is Coming frm XTV
    Hence initializing the Content Delivery type Value to Default in Stop Play Callback*/
#ifdef FEATURE_DATA_RETRIEVER
    f_streaming_state_ptr->decoder.content_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
#endif
    if (XTRUE == f_pvr_enable_info.pending)
    {
        xstatus = XPVR_SetEnabled(XFALSE, &f_pvr_enable_info.enable_info);
        EPGE_DBG((" STREAMSTATE_Handler: XPVR_SetEnabled xstatus = [%d] ", xstatus));
    }

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_STOP_PLAY);
    if((xstatus == XSTATUS_ASYNCHRONOUS) && (XTVREVIEWBUFFER_GetRBSTATE() == RB_STATE_CLEANUP_REQUESTED))
    {
        EPGE_DBG(("STREAMSTATE_Handler: TRANSITION_PENDING_MASK_RB_CLEANUP is set on receiving E_XPVR_NOTIFY_STOP_PLAY."));
        SET_PENDING_TRANSITION(TRANSITION_PENDING_MASK_RB_CLEANUP);
    }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
    ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_STOP_PLAY,
                    notify_stream_type, 0, 0);

    EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_PLAY "
    "NotifyJava_StreamStateChange notify_stream_type = %d", notify_stream_type));

    reason_code = ConvertPlayerErrorCodeToEngineCode(payload->reason);

    f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;


    NotifyJava_StreamStateChange(notify_stream_type, STREAM_STATE_STOPPED,
                                                reason_code, is_propagate);

    ProcessStreamTransition(TRANSITION_PENDING_MASK_PLAYBACK_STOP);

    DumpCurrentStreamState();
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    PLAYER_HandleStreamStopped();
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return xstatus;
}

static XSTATUS HandleSessionSpeed(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                    _in_ XCONNECTION *xconn)
{
    EPGE_DBG(("HandleSessionSpeed::speed[%d] ", payload->param.s_long[0]));

    if ((f_streaming_state_ptr != NULL) &&
        (payload->handle == f_streaming_state_ptr->decoder.uplayer_data.session_handle
        && (XCONNECTION_INVALID == f_streaming_state_ptr->decoder.xconn)))
    {
        f_streaming_state_ptr->decoder.xconn = *xconn;
    }
    if(payload->param.s_long[0] !=0)
    {
        f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_CURR;
    }
    /*ULive00259316 */
    if(ENGAPIStatesGetApplicationType() == A_ITV)
    {
        APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTIFY_SPEED,&(payload->param.s_long[0]));
    }
    else
    {
        NotifyJava_StreamSpeedChange (f_streaming_state_ptr->decoder.stream_type, payload->param.s_long[0]);
    }

    ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_SPEED,
    f_streaming_state_ptr->decoder.stream_type, payload->param.s_long[0], 0);

    return XSTATUS_OK;
}

static XSTATUS HandleSessionPosition(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn)
{
    XSTATUS xstatus = XSTATUS_ERROR;


    switch(payload->param.s_long[0])
    {
        case PLAYER_OFFSET_BEGINNING:
            xstatus = HandleSessionPositionBeginning(payload, xconn);
            break;

        case PLAYER_OFFSET_END:
            xstatus = HandleSessionPositionEnd(payload, xconn);
            break;

        case PLAYER_OFFSET_CURRENT:
            xstatus = HandleSessionPositionCurrent(payload, xconn);
            break;

        default:
            break;
    }
    return xstatus;
}

static XSTATUS HandleSessionPositionBeginning(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconn)
{
    XLONG           speed                   = 0;
    XLONG           new_position            = 0;

    EPGE_DBG(("STREAMSTATE_Handler: Got E_XPVR_NOTIFY_REACHED_BEGIN notification for xconn = %ld ",*xconn));

    /* Engine should ignore the BOF notification if the current speed is >= PVR_SPEED_PAUSE */
    /*CQ1001275 :For IP case stream type should be STREAM_TYPE_LIVE hence checking stream type,No need to check speed for IP service*/
    if((!((f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK)||
    (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))) ||
    ((PLAYER_GetSpeed(payload->handle, &speed) == PLAYER_STATUS_OK) && (speed < PVR_SPEED_PAUSE)))
    {
        EPGE_DBG(("STREAM_Handler: STREAM_PLAYBACK_BOF notified"));
        f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_BOF;
        /*ULive00259316 */
        if(ENGAPIStatesGetApplicationType() == A_ITV)
        {
            APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTIFY_BOF, NULL);
        }
        else
        {
            new_position = STREAM_AdjustPlayPosition (*xconn, payload->param.s_long[1]);
            NotifyJava_PlaybackPosChange (STREAM_PLAYBACK_BOF, 0, NULL);
        }
        ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_REACHED_BEGIN,
        f_streaming_state_ptr->decoder.stream_type, 0, 0);
    }
#ifdef FEATURE_DATA_RETRIEVER
    else if ( (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK) &&
              ((f_streaming_state_ptr->decoder.content_delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_NDSABR) ||
              (f_streaming_state_ptr->decoder.content_delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HLSABR)) )
    {
        f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_BOF;
        NotifyJava_PlaybackPosChange (STREAM_PLAYBACK_BOF, 0, NULL);
    }
#endif

    return XSTATUS_OK;
}

static XSTATUS HandleSessionPositionEnd(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconn)
{
    XLONG speed = 0;
    XLONG new_position = 0;
    XPVR_XCON_INFO xconn_info = {0};


    EPGE_DBG(("HandleSessionPositionEnd: notification for xconn = %ld ",*xconn));
    /* Engine should ignore the EOF notification if the current speed is <= PVR_SPEED_PAUSE */
    if((PLAYER_GetSpeed(payload->handle,&speed) == PLAYER_STATUS_OK) && (speed > PVR_SPEED_PAUSE))
    {
        /* For remote content playback no need to update fully viewed status */
        if (f_streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK)
        {
            if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
            {
                if (XPVR_GetXconnInfo(*xconn, &xconn_info) == XSTATUS_OK )
                {
                    EPGE_DBG(("STREAMSTATE_Handler:XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID"));
                    XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID(xconn_info.prog_id,TRUE);
                }
            }
#ifdef ENABLE_MR_DVR_CLIENT
            else if (f_streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
            {
                UpdateRemoteEventFullyViewedStatus(TRUE);
            }
#endif
        }

        f_streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_EOF;

        EPGE_DBG(("STREAMSTATE_Handler: STREAM_PLAYBACK_EOF notified"));
        /*
                While playing back recorded interactive service, once EOF comes and the event is
                not consumed by iApp, it is expected that it will shut down interactive and launch EPG.
                To avoid this, iApp should implement iXTVEventListener.endOfFile() and consume the event.
            */
        if(ENGAPIStatesGetApplicationType() == A_ITV)
        {
            /*ULive00259316 */
            if( APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTYFY_EOF, NULL) == APPMGR_STATUS_EVENT_NOT_HANDLED )
            {
                /* ITV is running, exit it and reload EPG */
                ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_RECORDED_EOF);
                ApplicationExitInteractive();
            }
        }
        else
        {
            new_position = STREAM_AdjustPlayPosition (*xconn, payload->param.s_long[1]);
            NotifyJava_PlaybackPosChange (STREAM_PLAYBACK_EOF, new_position, NULL);
        }
        ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_REACHED_END,
            f_streaming_state_ptr->decoder.stream_type, 0, new_position);
    }
    return XSTATUS_OK;
}

static XSTATUS HandleSessionPositionCurrent(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                    _in_ XCONNECTION *xconn)
{
    XLONG new_position = 0;

    EPGE_DBG(("HandleSessionPositionCurrent: notified for xconn = %ld ",*xconn));

    /*ULive00259316 */
    if(ENGAPIStatesGetApplicationType() == A_ITV)
    {
        APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTYFY_POSITION,&(payload->param.s_long[1]));
    }
    else
    {
        new_position = STREAM_AdjustPlayPosition (*xconn, payload->param.s_long[1]);
        NotifyJava_PlaybackPosChange (STREAM_PLAYBACK_CURR, new_position, NULL);
    }
    ENGAPIStreamStateNotifyAVTChange(0,E_XPVR_NOTIFY_OFFSET,
                                        f_streaming_state_ptr->decoder.stream_type, 0, new_position);

    return XSTATUS_OK;
}

static XSTATUS HandleSessionWarning(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                            _in_ XCONNECTION *xconn, BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if((f_streaming_state_ptr != NULL) &&
    (payload->handle == f_streaming_state_ptr->decoder.uplayer_data.session_handle))
    {
        switch(f_streaming_state_ptr->decoder.stream_type)
        {
            case STREAM_TYPE_PLAYBACK:
            case STREAM_TYPE_LIVE:
                xstatus = HandleSessionWarningForStream(payload, xconn, is_propagate);
                break;

            default:
                break;
        }
    }
    return xstatus;
}

static STATUS HandleSessionWarningForStream(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconn, _in_ BOOLEAN is_propagate)
{
    XSTATUS xstatus = XSTATUS_OK;
    ERROR_REASON_CODE reason_code = 0;

    EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_PLAY notified for xconn = %ld, payload->reason = %ld ",
    *xconn, payload->reason));

    reason_code = ConvertPlayerErrorCodeToEngineCode(payload->reason);
    NotifyJava_StreamUpdate(f_streaming_state_ptr->decoder.stream_type, reason_code, is_propagate);


    EPGE_DBG(("HandleSessionWarningForPlayback xstatus[%d]", xstatus));
    return xstatus;
}


static STATUS HandleSessionOffsetReached(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                _in_ XCONNECTION *xconnection)
{
    XSTATUS xstatus = XSTATUS_OK;

    EPGE_DBG(("HandleSessionOffsetReached: *xconnection = %d",*xconnection));

    HandleNotifyOffsetReachedEvent(payload->param.u_long[0], *xconnection,
                                    E_XPVR_NOTIFY_OFFSET_REACHED);

    EPGE_DBG(("HandleSessionOffsetReached xstatus[%d]", xstatus));
    return xstatus;
}

static STATUS HandleSessionBufferDepthExpired(_in_ PLAYER_NOTIFY_PAYLOAD *payload,
                                                        _in_ XCONNECTION *xconnection)
{
    XSTATUS xstatus = XSTATUS_OK;

    EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED notified for *xconnection[%ld] ",*xconnection));
    NotifyJava_PlaybackPosChange (STREAM_PLAYBACK_SERVER_BUFFER_DEPTH_EXPIRED, 0, NULL);

    EPGE_DBG(("HandleSessionBufferDepthExpired returns %d", xstatus));
    return xstatus;
}

static STATUS HandleSessionError(_in_ PLAYER_NOTIFY_PAYLOAD *payload)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = StopPlayerSession(payload->handle, PLAYER_STOP_MODE_DEFAULT, payload->reason);
    EPGE_DBG(("HandleSessionError: StopPlayerSession: xstatus[%d] ",xstatus));

    if(xstatus == XSTATUS_OK)
    {
        xstatus = UpdateStreamStateReferenceFromContextID(payload->context_id);
        if(xstatus == OK)
        {
            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.prev_session_handle = f_streaming_state_ptr->decoder.cur_session_handle);
            SET_MP_SESSION_HANDLE(f_streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);

            f_streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
        }
    }
    return xstatus;
}

static XSTATUS SetSpeed(_in_ PLAYER_SESSION_HANDLE session_handle, _in_ XLONG speed)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS pl_status = PLAYER_STATUS_ERROR;

    pl_status = PLAYER_SetSpeed(session_handle, speed);
    EPGE_DBG(("SetSpeed: PLAYER_SetSpeed: pl_status[%d]", pl_status));

    xstatus = ConvertPlayerStatusToXstatus(pl_status);

    EPGE_DBG(("SetSpeed returns xstatus[%d]", xstatus));
    return xstatus;
}

static XSTATUS GetSpeed(_in_ PLAYER_SESSION_HANDLE session_handle, _out_ XLONG *speed)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS pl_status = PLAYER_STATUS_ERROR;

    pl_status = PLAYER_GetSpeed (session_handle, speed);
    EPGE_DBG(("GetSpeed: PLAYER_GetSpeed: session_handle[%d],pl_status[%d] speed[%d]", session_handle, pl_status, *speed));

    xstatus = ConvertPlayerStatusToXstatus(pl_status);

    EPGE_DBG(("GetSpeed returns xstatus[%d]", xstatus));
    return xstatus;
}

static XSTATUS SetPosition(_in_ PLAYER_SESSION_HANDLE session_handle, _in_ XPOSITION_OFFSET origin,
                        _in_ XLONG position_in_ms)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS pl_status = PLAYER_STATUS_ERROR;

    pl_status = PLAYER_SetPosition(session_handle, origin, position_in_ms);
    EPGE_DBG(("SetPosition: PLAYER_SetPosition: pl_status[%d]", pl_status));

    xstatus = ConvertPlayerStatusToXstatus(pl_status);

    EPGE_DBG(("SetSpeed returns xstatus[%d]", xstatus));
    return xstatus;
}

static XSTATUS GetPosition(_in_ PLAYER_SESSION_HANDLE session_handle,
                                _in_ PLAYER_OFFSET offset, _out_ XLONG *position)

{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS pl_status = PLAYER_STATUS_ERROR;

    pl_status = PLAYER_GetPosition (session_handle, offset, position);
    EPGE_DBG(("GetPosition: PLAYER_GetPosition: pl_status[%d] position[%d]", pl_status, *position));

    xstatus = ConvertPlayerStatusToXstatus(pl_status);

    EPGE_DBG(("GetPosition returns xstatus[%d]", xstatus));
    return xstatus;
}

static XSTATUS StopPlayerSession(_in_ PLAYER_SESSION_HANDLE handle,
                                        _in_ PLAYER_STOP_MODE stop_mode, _in_ LONG stop_reason)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS pl_status = PLAYER_STATUS_ERROR;

    EPGE_DBG(("StopPlayerSession :handle[%d], stop_mode[%d]", handle, stop_mode));

    pl_status = PLAYER_StopSession( handle, stop_mode, stop_reason);
    EPGE_DBG(("StopPlayerSession: PLAYER_StopSession: pl_status[%d]", pl_status));

    xstatus = ConvertPlayerStatusToXstatus(pl_status);

    EPGE_DBG(("StopPlayerSession returns xstatus[%d]", xstatus));

    return xstatus;
}

XSTATUS STREAMSTATE_GetXConnInfo(XCONNECTION xconn, STREAM_XCONN_INFO *xconn_info)
{
    STATUS player_status = PLAYER_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    PLAYER_XCON_INFO pxconn_info = {0};
    PLAYER_CONFIG_PARAM player_config = {0};
    /*streaming_state_ptr used to get the stream state pointer for given xconnection*/
    STREAMING_STATE *streaming_state_ptr = NULL;

    if(xconn_info != NULL)
    {
        streaming_state_ptr = GetStreamStateReferenceFromXconn(xconn);
    }

    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if(NULL != streaming_state_ptr)
    {
        player_config.config_type = PLAYER_CONFIG_TYPE_XCONN_INFO;
        player_config.plugin_config_param = (void*)&pxconn_info;

        player_status = PLAYER_GetConfig(streaming_state_ptr->decoder.uplayer_data.session_handle, &player_config);

        EPGE_DBG(("STREAMSTATE_GetXConnInfo:PLAYER_GetConfig: player_status:[%d],player_session_handle[%d]",player_status,streaming_state_ptr->decoder.uplayer_data.session_handle));

        if(player_status == PLAYER_STATUS_OK)
        {
            xconn_info->con_type = pxconn_info.con_type;
            xconn_info->conn = pxconn_info.conn;
            xconn_info->stream_status = pxconn_info.stream_status;
            xconn_info->prog_id = pxconn_info.prog_id;
            xconn_info->conn_id = pxconn_info.conn_id;
            xconn_info->file_duration = pxconn_info.file_duration;
            xconn_info->file_cut_position = pxconn_info.file_cut_position;
        }
        xstatus = ConvertPlayerStatusToXstatus(player_status);
    }
    return xstatus;
}

static STATUS GetServiceDeliveryFromServiceLocator(_in_ LOCATOR *ser_loc, _out_ HYBRID_SERVICE_INFO *delivery_info)
{
    STATUS status = ERROR;
    EPG_SERVICE_INFO epg_serv_info = {{0}};

    if ((NULL != ser_loc) && (NULL != delivery_info))
    {
        status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(
            ser_loc, &epg_serv_info);
        memcpy(delivery_info,&epg_serv_info.hybrid_serv_info,sizeof(HYBRID_SERVICE_INFO));
    }

    EPGE_DBG(("GetServiceDeliveryFromServiceLocator: status = %d, delivery_type = %d",status, delivery_info->delivery_type));

    return status;
}

static void PopulatePlayerConfiguration(_in_out_ PLAYER_SESSION_START_PARAM *start_param)
{
    HYBRID_SERVICE_INFO delivery_info = {{0}};

    EPGE_DBG(("PopulatePlayerConfiguration: ptt = %d",f_streaming_state_ptr->transition_data.action.ptt));

    if ((PTT_LIVE_TO_ABRCONTPLAY == f_streaming_state_ptr->transition_data.action.ptt)
         || (PTT_ABRCONTPLAY_TO_ABRCONTPLAY == f_streaming_state_ptr->transition_data.action.ptt)
         || (PTT_PLAYBACK_TO_ABRCONTPLAY == f_streaming_state_ptr->transition_data.action.ptt)
         )
    {
#ifdef FEATURE_DASH_LINEAR
        GetServiceDeliveryFromServiceLocator(&f_streaming_state_ptr->transition_data.action.loc, &delivery_info);
        if(IS_DASH_ABR(delivery_info))
        {
            GetPlayerConfigurationForDASHLinear(start_param);
        }
        else
#endif
        {
            GetPlayerConfigurationForABRLinear(start_param);
        }
    }
    else
    {
        GetPlayerConfigurationForLive(start_param);
    }
}

static void GetPlayerConfigurationForABRLinear(_out_ PLAYER_SESSION_START_PARAM *param)
{
    param->play_type = PLAYER_TYPE_LOCAL;
    param->context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
    param->sourceDevType = PLAYER_SOURCE_DEVICE_TYPE_NETWORK_ABR;
    memcpy(param->content_id, f_streaming_state_ptr->transition_data.action.loc.content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);
    param->start_param.abrcontent.speed = f_streaming_state_ptr->transition_data.action.speed;
    param->start_param.abrcontent.position_in_ms = f_streaming_state_ptr->transition_data.action.position;
    param->start_param.abrcontent.offset = f_streaming_state_ptr->transition_data.action.position_origin;
    param->start_param.abrcontent.led_mode = E_XLED_MODE_NORMAL;
}

#ifdef FEATURE_DASH_LINEAR
static void GetPlayerConfigurationForDASHLinear(_out_ PLAYER_SESSION_START_PARAM *param)
{
    SHORT numerator = 0;
    USHORT denominator = 0;
    IP_DELIVERY_DESC_EX ip_delivery_desc = {0};
    STATUS status = ERROR;

    status = ENGAPIDvbSimGetIPServiceDeliveryInfo(&f_streaming_state_ptr->transition_data.action.loc.loc.srv_ref,&ip_delivery_desc);
    if (OK == status)
    {
        if (ip_delivery_desc.del_type == HTTP_NONTS_PLAYBACK)
        {
            param->play_type = PLAYER_TYPE_NON_TS_STREAMING;
            param->sourceDevType = PLAYER_SOURCE_DEVICE_TYPE_NONE;
            param->context_id = f_streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
            memcpy(param->content_id, f_streaming_state_ptr->transition_data.action.loc.content_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);

            memcpy(param->start_param.http_nonts_play.content_url,
                        ip_delivery_desc.delivery_prop.http_nts_property.url,
                            MAX_CONTENT_URL_STRING_SIZE);

            PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
                &numerator,
                &denominator,
                f_streaming_state_ptr->transition_data.action.speed);

            param->start_param.http_nonts_play.speed_num = numerator;
            param->start_param.http_nonts_play.speed_den = denominator;

            param->start_param.http_nonts_play.start_position = f_streaming_state_ptr->transition_data.action.position;
            param->start_param.http_nonts_play.stop_position = END_POSITION;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetPlayerConfigurationForDASHLinear: Unable to determine PLAYER type"));
    }
}
#endif

#if defined(FEATURE_NETWORK_LIVE_PAUSE_SUPPORT)||defined(FEATURE_DASH_LINEAR)

/* PVR use cases(Local XTV event & RB events) not handled */
static void UpdatePluginTransitionType(_in_ LOCATOR *cur_loc,
    _in_ LOCATOR *new_loc, _out_ PLUGIN_TRANSITION_TYPE *ptt)
{
    STATUS status = ERROR;
    HYBRID_SERVICE_INFO cur_delivery_info = {{0}};
    HYBRID_SERVICE_INFO new_delivery_info = {{0}};

    *ptt = PTT_NONE;
    if (cur_loc->loc_type != LOCATOR_TYPE_UNKNOWN)
    {
        if ((cur_loc->loc_type == new_loc->loc_type) && (LOCATOR_TYPE_DVB_SERVICE == cur_loc->loc_type))
        {
            /* Live streaming. Sceanrio's are
               1. LIVE to LIVE
               2. OTT linear to LIVE
               3. LIVE to OTT linear */
            status = GetServiceDeliveryFromServiceLocator(cur_loc, &cur_delivery_info);
            status |= GetServiceDeliveryFromServiceLocator(new_loc, &new_delivery_info);
            EPGE_DBG(("UpdatePluginTransitionType: GetServiceDeliveryFromServiceLocator: status = %d",status));

            if (OK == status)
            {
                if(IS_HLS_ABR(cur_delivery_info)|| IS_DASH_ABR(cur_delivery_info))
                {
                    if(IS_HLS_ABR(new_delivery_info)|| IS_DASH_ABR(new_delivery_info))
                    {
                        *ptt = PTT_ABRCONTPLAY_TO_ABRCONTPLAY;
                    }
                    else
                    {
                        *ptt = PTT_ABRCONTPLAY_TO_LIVE;
                    }
                }
                else
                {
                    if(IS_HLS_ABR(new_delivery_info)|| IS_DASH_ABR(new_delivery_info))
                    {
                        *ptt = PTT_LIVE_TO_ABRCONTPLAY;
                    }
                    else
                    {
                        *ptt = PTT_LIVE_TO_LIVE;
                    }
                }
            }
        }
        else
        {
            if  (LOCATOR_TYPE_DVB_SERVICE == cur_loc->loc_type)
            {
                status = GetServiceDeliveryFromServiceLocator(cur_loc, &cur_delivery_info);
                if((OK == status) && IS_HLS_ABR(cur_delivery_info))
                {
                    /* OTT Live to Playback  */
                    *ptt = PTT_ABRCONTPLAY_TO_ABRCONTPLAY;
                }
                else  if((OK == status) && IS_DASH_ABR(cur_delivery_info))
                {
                    if  (LOCATOR_TYPE_XTV_EVENT == new_loc->loc_type)
                    {
                        /* OTT DASH to Playback  */
                        *ptt = PTT_ABRCONTPLAY_TO_PLAYBACK;
                    }
                }
                else
                {
                    *ptt = PTT_NONE;
                }
            }
            else if (LOCATOR_TYPE_DVB_SERVICE == new_loc->loc_type)
            {
                status = GetServiceDeliveryFromServiceLocator(new_loc, &new_delivery_info);
                if((OK == status) && IS_HLS_ABR(new_delivery_info))
                {
                    /* Playback to OTT Linear */
                    *ptt = PTT_ABRCONTPLAY_TO_ABRCONTPLAY;
                }
                else  if((OK == status) && IS_DASH_ABR(new_delivery_info))
                {
                    if  (LOCATOR_TYPE_XTV_EVENT == cur_loc->loc_type)
                    {
                        /* Playback to OTT DASH */
                        *ptt = PTT_PLAYBACK_TO_ABRCONTPLAY;
                    }
                }
                else
                {
                    if  (LOCATOR_TYPE_XTV_EVENT == cur_loc->loc_type)
                    {
                        *ptt = PTT_NONE;
                    }
                    else
                    {
                        /* Playback to Live */
                        *ptt = PTT_ABRCONTPLAY_TO_LIVE;
                    }
                }
            }
        }
     }

    EPGE_DBG(("UpdatePluginTransitionType: ptt = %d",*ptt));
}
#endif

#ifdef FEATURE_NETWORK_LIVE_PAUSE_SUPPORT

static XSTATUS StartNetworkPlayBack(_in_ XCONNECTION xconnection, _in_ XLONG new_speed)
{
    STATUS status = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR service_loc = {0};
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    EPGE_TUNE_PARAM tune_param = {{0},0};

    EPGE_DBG(("StartNetworkPlayBack: xconnection = %d, new_speed = %d",xconnection,new_speed));

    if (XSTATUS_OK == ENGAPIStreamStateGetServiceLocator(xconnection, &service_loc))
    {
        /* Get alternate service locator using SERVICE_QUERY_FILTER_TYPE_SERV_EQU_KEY filter*/
        status = SERVICEQUERY_GetAlternateServiceLocator(SERVICE_QUERY_FILTER_TYPE_SERV_EQU_KEY, &service_loc);
        EPGE_DBG(("StartNetworkPlayBack: SERVICEQUERY_GetAlternateServiceLocator : status = %d",status));
        /* Get content Identifier */
        status |= APPBASE_GetContentIdentifierFromLocator(&service_loc, service_loc.content_identifier);
        EPGE_DBG(("StartNetworkPlayBack: fetched alternate service loc and contnetId : status = %d",status));
        /* Get context ID */
        status |= ENGAPIContextGetPrimaryContextID(&context_id);
        if (OK == status)
        {
            memcpy(&tune_param.locator, &service_loc, sizeof(LOCATOR));
            tune_param.context_id = context_id;
            tune_param.speed = new_speed;
            tune_param.offset_type = XPOSITION_OFFSET_END;
            tune_param.offset_value = 0;
            tune_param.force_tune = FALSE;
            tune_param.is_conversion_required = FALSE;
            xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);
        }
    }
    EPGE_DBG(("StartNetworkPlayBack: xstatus = %d, tune_state = %d",xstatus,tune_param.tune_state));
    return xstatus;
}
#endif /* FEATURE_NETWORK_LIVE_PAUSE_SUPPORT */

void STREAMSTATE_GetLiveType(_in_ CONTEXT_ID context_id, _out_ XPVR_LIVE_TYPE  *live_type)
{
    /* TODO: Formalise the changes
     * This function is used for new XTV API for swapping contexts.
     * This will be implemented later, as this info is required only
     * for FEATURE_CONTENT_PREDICTION now.
     */
    if (NULL != live_type)
    {
        *live_type = XPVR_LIVE_TYPE_UNDEF;
    }
}

STATUS ENGAPIStreamStateGetAppContextsList(_out_ CONTEXT_ID *context_id_list,
                    _out_ USHORT *used_no_contexts)
{
    /* Will be implemented later for FEATURE_CONTENT_PREDICTION. */
     return ENGAPIStreamStateGetContextIDList(context_id_list, used_no_contexts);
}

XSTATUS STREAMSTATE_SwapProperty(_in_ CONTEXT_ID context_id1, _in_  CONTEXT_ID context_id2 , STREAMSTATE_PROPERTY  property )
{
	/* Will be implemented later for FEATURE_CONTENT_PREDICTION. */
     return XSTATUS_OK;
}

static STREAMING_STATE* GetStreamStateReferenceFromXconn(_in_ XCONNECTION xconn)
{
    UBYTE streaming_state_index = 0;
    STREAMING_STATE *streaming_state_ptr = NULL;

    for (streaming_state_index = 0; streaming_state_index < MAX_NUMBER_OF_CONTEXTS; streaming_state_index++)
    {
        if (xconn == f_streaming_state[streaming_state_index].decoder.xconn)
        {
            streaming_state_ptr = &f_streaming_state[streaming_state_index];
            break;
        }
    }
    return streaming_state_ptr;
}

void STREAMSTATE_StartRB(CONTEXT_ID context_id)
{
    STATUS  status;

    status = UpdateStreamStateReferenceFromContextID(context_id);
    EPGE_DBG(("STREAMSTATE_StartRB: UpdateStreamStateReferenceFromContextID(context_id %u) returned status = %d",context_id, status));
    if (status == OK)
    {
        PLAYER_Execute (f_streaming_state_ptr->decoder.uplayer_data.session_handle,PLAYER_COMMAND_START_RB,NULL);
    }
}

void STREAMSTATE_StopRB(CONTEXT_ID context_id)
{
    STATUS  status;

    status = UpdateStreamStateReferenceFromContextID(context_id);
    EPGE_DBG(("STREAMSTATE_StopRB: UpdateStreamStateReferenceFromContextID(context_id %u) returned status = %d",context_id, status));
    if (status == OK)
    {
        PLAYER_Execute (f_streaming_state_ptr->decoder.cur_session_handle,PLAYER_COMMAND_STOP_RB,NULL);
    }
}

XSTATUS STREAMSTATE_GetStreamType(_in_ XCONNECTION xconnection, _out_ STREAM_TYPE *stream_type)
{
    XSTATUS         xstatus              = XSTATUS_ERROR;
    STREAMING_STATE *streaming_state_ptr = NULL;

    if ((NULL != stream_type) && (XCONNECTION_INVALID != xconnection))
    {
        STREAM_MODULE_LOCK;
        streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

        if((NULL != streaming_state_ptr) && (IS_STREAMSTATE_ACTIVE(streaming_state_ptr)))
        {
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
            *stream_type = streaming_state_ptr->decoder.stream_type;
#else
            *stream_type = STREAM_GetStreamType(xconnection);
#endif /*FEATURE_MEDIA_GATEWAY_CLIENT*/
            xstatus = XSTATUS_OK;
        }
        STREAM_MODULE_UNLOCK;
    }
    return xstatus;

}

#ifdef FEATURE_AMS
UBYTE STREAMSTATE_MapAPIToDVBDescriptorTag(UBYTE tag)
{
    UBYTE descp_tag = 0;

    switch(tag)
    {
        case CABLE_DELIVERY_TAG:
            descp_tag = (UBYTE)CABLE_DELIVERY_SYSTEM;
            break;
        case TERRESTRIAL_DELIVERY_TAG:
            descp_tag = (UBYTE)TERRESTRIAL_DELIVERY_SYSTEM;
            break;
        case SATELLITE_DELIVERY_TAG:
        default:
            descp_tag = (UBYTE)SAT_DELIVERY_SYSTEM;
            break;

        /* DVB _SC extensions YTI
            case SC_SATELLITE_DELIVERY_TAG:
            case SC_CABLE_DELIVERY_TAG:
            case IP_DELIVERY_TAG:
            case T2_TERRESTRIAL_DELIVERY_TAG:
        */
    }
     return descp_tag;
}

/* Start Timer for processing Live tune request */
static STATUS StartAMSLiveTuneInfoTimer(void)
{
    LONG delay = CLIENT_GetAMSLiveTuneInitiateTimerDelay();

    /* Never */
    if (-1 != delay)
    {
        /* Delayed */
        if (delay > 0)
        {
            /* Clear the current timer if it is not expired */
            if (INVALID_TIMER_ID != f_AMSLiveTuneTimerId)
            {
                TIMERUTIL_StopTimer(f_AMSLiveTuneTimerId);
                f_AMSLiveTuneTimerId = INVALID_TIMER_ID;
            }
            TIMERUTIL_StartTimer(&f_AMSLiveTuneTimerId, delay, (TIMER_CALLBACK)ProcessAMSLiveTuneInfoTimerProc, NULL);
        }
        /* Else YTI, since serv_ref is based on transition not on decoding */
    }

    return(OK);
}

static STATUS ProcessAMSLiveTuneInfoTimerProc(_in_ TAG user_data)
{
    STATUS          status          = ERROR;
    DELIVERY_DESC   del_desc        = {0};
    USHORT          entry_point     = SATELLITE_DELIVERY_TAG;
    CONTEXT_ID      context_id      = CONTEXT_ID_INVALID;
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
    }

    /* After client duration timer expires, check IS_LIVE_RUNNING() */
    if ((NULL != streaming_state_ptr) && (IS_LIVE_RUNNING()))
    {
        entry_point = ENGAPITransportStreamGetEntryPointType();
        del_desc.tag = STREAMSTATE_MapAPIToDVBDescriptorTag((UBYTE)entry_point);
        status = ENGAPITransportStreamGetDeliveryDescriptorFromServiceRef(&streaming_state_ptr->decoder.loc.loc.srv_ref, &del_desc);

        if (OK == status)
        {
            AMSDATA_PostLiveTuneData(&streaming_state_ptr->decoder.loc.loc.srv_ref, &del_desc);
        }

        EPGE_DBG(("entry_point[%d] del_desc.tag[%d] status[%u] srv_id[%d] Ori_id[%d] TS_id[%d]\n",
            entry_point, del_desc.tag, status,
            streaming_state_ptr->decoder.loc.loc.srv_ref.service_id,
            streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id,
            streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id));
    }

    f_AMSLiveTuneTimerId = INVALID_TIMER_ID;
    STREAM_MODULE_UNLOCK;
    return (status);
}
#endif /*FEATURE_AMS*/




