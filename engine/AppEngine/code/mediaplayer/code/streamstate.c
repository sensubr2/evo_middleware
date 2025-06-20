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
#ifdef FEATURE_CONTENT_STREAMING
#include "uplayer.h"
#endif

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
#include "timebasedblock.h"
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
#include "swdownload.h"
#ifdef FEATURE_CONTENT_STREAMING
#include "uplayerclient.h"
#endif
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
#include "applog.h"
#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif
#include "prediction.h"
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "vwss_sp_ccs_notification.h"

#ifdef ENABLE_REF_API_SUPPORT
/*PPM include*/
#include "apippm.h"
#include "vwss_sp_ref_notification.h"
#endif

#endif

#if defined(FEATURE_DATA_RETRIEVER) || defined(FEATURE_MR_DVR_CLIENT)
#include "ucos.h"
#include "ams.h"
#include "amsRemotePBLogging.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_tuning_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

UBYTE   g_smst_comp_id = INVALID_COMP_ID;
#include "pmm.h"

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#include "player.h"
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#if (defined(FEATURE_CABLE_VOD) || defined (FEATURE_IP_VOD))
#include "playervod.h"
#endif /* FEATURE_CABLE_VOD || FEATURE_IP_VOD */
#ifdef FEATURE_CHANNEL_SEGMENTATION
#include "channelsegmentation.h"
#include "csacquisition.h"
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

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
#define IS_STREAM_RUNNING(streaming_state_ptr)  \
         ((streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING)|| \
          (streaming_state_ptr->decoder.stream_state == STREAM_STATE_CREATED) || \
            (streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED) || \
          (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTED))


/* Checks if IS_STREAM_RUNNING (as above) or STOPPING */
#define IS_STREAM_ACTIVE(streaming_state_ptr)  \
         ((IS_STREAM_RUNNING(streaming_state_ptr) || \
           (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)) && \
           (streaming_state_ptr->decoder.stream_type != STREAM_TYPE_NONE))

/* Playback is considered to be running if STREAM_TYPE_PLAYBACK is in either of the states:
   STREAM_STATE_STARTING, STREAM_STATE_CREATED or STREAM_STATE_STARTED */
#define IS_PLAYBACK_RUNNING(streaming_state_ptr)       \
        ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK) &&   \
         IS_STREAM_RUNNING(streaming_state_ptr))

/* RB Playback is considered to be running if STREAM_TYPE_REVIEWBUFFER_PLAYBACK is in either:
   STREAM_STATE_STARTING, STREAM_STATE_CREATED or STREAM_STATE_STARTED */
#define IS_RB_PLAYBACK_RUNNING(streaming_state_ptr)    \
        ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)  &&   \
         IS_STREAM_RUNNING(streaming_state_ptr))

/* live is considered to be running if STREAM_TYPE_LIVE is in either of the states:
   STREAM_STATE_STARTING, STREAM_STATE_CREATED or STREAM_STATE_STARTED */
#define IS_LIVE_RUNNING(streaming_state_ptr)           \
        ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE)                &&  \
         IS_STREAM_RUNNING(streaming_state_ptr))

/* Playback stop is considered to be pending if the stream type is STREAM_TYPE_REVIEWBUFFER_PLAYBACK or
    STREAM_TYPE_PLAYBACK and the stream state is STREAM_STATE_STOPPING */
#define IS_PLAYBACK_STOP_REQUESTED(streaming_state_ptr)  \
        (((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)  ||  \
        (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK))                &&  \
        (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING))

/* Set Transition Pending Bit Mask */
#define SET_PENDING_TRANSITION(streaming_state_ptr,t_state)   \
        (streaming_state_ptr->transition_data.pending_mask |= t_state);     \
        (streaming_state_ptr->transition_data.state = TRANSITION_STATE_PENDING)

/* Check if any transition is pending through transition mask  */
#define IS_TRANSITION_PENDING(streaming_state_ptr,t_state)      \
        ((streaming_state_ptr->transition_data.pending_mask & t_state) == t_state)

/* Clear Transition Pending Bit Mask */
#define CLEAR_PENDING_TRANSITION(streaming_state_ptr,t_state)   \
        (streaming_state_ptr->transition_data.pending_mask &= ~(t_state))

/* Check if any stream transition is pending */
#define IS_STREAM_TRANSITION_PENDING(streaming_state_ptr)        \
        (IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP) || \
            IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_CLEANUP) || \
                IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_PLAYBACK_STOP))

#define IS_VALID_PLAYBACK_CONFIG(pb_config_mask)   \
        ((f_playback_config.config_mask & pb_config_mask) == pb_config_mask)

#define FETCH_OFFSET(_hndl_)    (_hndl_ & 0x0000FFFF)

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
#define SET_MP_SESSION_HANDLE(VALIDAION) (VALIDAION)
#else
#define SET_MP_SESSION_HANDLE(VALIDAION)
#endif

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

/* Structure definitions */

/* Context info structure */
typedef struct
    _CONTEXT_INFO {
        XLOCATOR        destination_locator;
    } CONTEXT_INFO;

#ifdef FEATURE_CONTENT_STREAMING
/*xplayer related information*/
typedef struct
    _UPLAYER_DATA
    {
        PLAYER_SESSION_HANDLE session_handle;
    }UPLAYER_DATA;
#endif

/* Decoder info structure */
typedef struct
    _DECODER_DATA
    {
        XCONNECTION xconn;
        STREAM_STATE stream_state;
        STREAM_TYPE stream_type;
        XPVR_LIVE_TYPE live_type;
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

#ifdef FEATURE_CONTENT_STREAMING
        UPLAYER_DATA   uplayer_data;
        UBYTE          dev_ip_address[REMOTE_DEVICE_IP_MAX_LENGTH];
#endif /* FEATURE_CONTENT_STREAMING */
        BOOLEAN  is_decoding_via_cam;
    }DECODER_DATA;
/* Pending action structure */
typedef struct
    _PENDING_ACTION
    {
        STREAM_TYPE type;
        XPVR_LIVE_TYPE live_type;
        LOCATOR loc;
        XLONG speed;
        XPOSITION_OFFSET position_origin;
        XLONG position; /*this position is always with respect to beginning of the file*/
        ULONG position_mask;
#ifdef FEATURE_DATA_RETRIEVER
        DR_REQUEST_ID dr_request_id;
#endif
        METADATA_REQ_STATUS md_req_status;
        XSTOP_MODE stop_mode;
        BOOLEAN is_fast_zap_tune;   /*@brief Tells if the new live tune is on fast channel zapping time out */
        BOOLEAN is_stop_mode_overriden;
        XULONG session_handle;      /* Current Tune requested handle. For MP use */
        CONTEXT_ID context_id;
        BOOLEAN  is_decoding_via_cam;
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
#ifdef FEATURE_HYBRID_SERVICE_LIST
static BOOLEAN f_is_first_live_tune_initiated = FALSE;
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

static STREAMING_STATE  f_streaming_state[MAX_NUMBER_OF_CONTEXTS];

static TuneRequestHandlerEventCallback f_tune_request_event_callback = NULL;

static  PLAY_CONFIG_PARAM  f_playback_config;

static XTV_PVR_ENABLE_INFO f_pvr_enable_info = {0};

/* This the timer started when entered fast channel zapping mode */
static ULONG f_fastZapTimerId = INVALID_TIMER_ID;
/*Timer used to tune to home tp service during sofwatre download pre processing*/
static ULONG f_download_timerId = INVALID_TIMER_ID;


static STREAM_EVENT f_last_stream_state_status[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};

static CONTEXT_ID f_fast_zap_tune_context_id = CONTEXT_ID_INVALID;

#ifdef FEATURE_CONTENT_STREAMING
static ContentStreamingStatusCallback f_stream_status_cb = NULL;
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_AMS
/* This the timer started when do channel zap to log Tuned Satellite info */
static ULONG f_AMSLiveTuneTimerId = INVALID_TIMER_ID;
#endif /*FEATURE_AMS*/

#ifdef FEATURE_CHANNEL_SEGMENTATION
/*Flag to identify the first live completed*/
static BOOLEAN f_is_first_live_tune_completed = FALSE;
#endif /*FEATURE_CHANNEL_SEGMENTATION*/

/* Internal function prototypes */

/* Get Streaming state Reference from Context Id */
static STREAMING_STATE* GetStreamStateReferenceFromContextID(_in_ CONTEXT_ID context_id);
static STREAMING_STATE* GetStreamStateReferenceFromXconn(_in_ XCONNECTION xconn);

static void UpdateLastStreamStateStatus(STREAMING_STATE *streaming_state_ptr,STREAM_TYPE streamType,
                        STREAM_STATE newStreamState, ULONG reason_code);

static XSTATUS HandleForEnablePVR(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *enable_info);

static void ProcessStreamTransition( _in_ TRANSITION_PENDING_MASK pending_tr_mask,_in_ STREAMING_STATE *streaming_state_ptr );

static XSTATUS
    HandleStreamNotifications( _in_ ULONG  event, _in_ void *payload, BOOLEAN is_propagate);

static XSTATUS
    ProcessPendingAction (_in_ BOOLEAN notify_app, _in_ STREAMING_STATE *streaming_state_ptr);

static XSTATUS
    PendingStartPlayBack(LOCATOR *xtv_locator, XULONG position, _in_ STREAMING_STATE *streaming_state_ptr, BOOLEAN notify_app);

static XSTATUS StartPlayBack(_in_ XPVR_PLAY_PARAMS_HANDLE play_params,
    _in_ LOCATOR *xtv_locator,_in_ STREAMING_STATE *streaming_state_ptr, XLOCATOR *src_locator);

static void
    UpdateLiveTransitionstateData(_in_ SERVICE_REF  service_ref ,_in_ LOCATOR  *locator,_in_ BOOLEAN is_fast_zap_tune, _in_ EPGE_TUNE_PARAM *tune_param,STREAMING_STATE *streaming_state_ptr);

static void
    HandleTimeStamp(_in_ TUNE_STATE *tune_state,_in_ ULONG ticks, _in_ STREAMING_STATE *streaming_state_ptr);

static XSTATUS
    HandleChannelZap(_in_ BOOLEAN same_service,_out_ BOOLEAN *is_fast_zap_tune,_out_ ULONG *ticks,_in_out_ EPGE_TUNE_PARAM *tune_param);

static void HandlePreLiveTuneSetup(_in_ STREAMING_STATE *streaming_state_ptr);

static BOOLEAN  CheckTunerConflict(_in_ STREAMING_STATE *streaming_state_ptr, XLOCATOR *src_locator,_in_ LOCATOR * locator,XULONG  * conflict_exists);

static XSTATUS
    HandleTransition(_in_ STREAMING_STATE *streaming_state_ptr,_out_ TUNE_STATE *tune_state);

static XSTATUS
    HandleTransitionfromLive(_in_ XCONNECTION xconnection,_in_ STREAMING_STATE *streaming_state_ptr, _in_ TRANSITION_PARAMS *action);

static XSTATUS
    HandleTransitionFromPlayBackOrRBPB(_in_ XCONNECTION xconnection,_in_ STREAMING_STATE *streaming_state_ptr,_in_ BOOLEAN is_same_service);

static XSTATUS
    HandleTransitionfromNone(_in_ BOOLEAN is_primary, _in_ STREAMING_STATE * streaming_state_ptr);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static XSTATUS
 StartReviewBufferPlayBack(_in_ XLONG speed, _in_ XPOSITION_OFFSET position_origin, _in_ XLONG position, _in_ STREAMING_STATE *streaming_state_ptr);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifndef FEATURE_UNIFIED_CONFLICT_HANDLING
static STATUS
    NotifyConflict(XRCM_CONFLICT_HANDLE  conflict_handle);
#endif

static void
    DumpCurrentStreamState(_in_ STREAMING_STATE *streaming_state_ptr);

static BOOLEAN
    ValidateXconn( _in_ XCONNECTION xconnection);

static void
    UpdateCurrentTransitionType(_in_ STREAMING_STATE *streaming_state_ptr, _in_ BOOLEAN same_service);

static void
    SetTransitionRules(_in_ STREAMING_STATE *streaming_state_ptr, _in_ BOOLEAN is_primary);

static BOOLEAN IsValidPlaybackEvent(XPROGRAM_ID xprogram_id);

static PLAY_ERR_STATE GetPlayErrorStateFromCardErrorState(_in_ VIDEOGUARD_CARD_ERR_STATE sc_status);

/* Checks if the new service request to be tuned to is to be considered as the same service or not*/
static BOOLEAN
    IsSameServiceTuned(_in_ SERVICE_REF* service_ref, _in_ BOOLEAN force_tune, STREAMING_STATE *streaming_state_ptr );

/* Clear the transition data and CA related problems on stop decoder */

static void
    CleanNWPbConfigData(void);

static void
    ClearTransitionData(_in_ STREAMING_STATE *streaming_state_ptr);

#if defined(FEATURE_DATA_RETRIEVER) || defined(FEATURE_MR_DVR_CLIENT)
static XSTATUS GetPlaybackURL(_in_ STREAMING_STATE *streaming_state_ptr,_in_ CONTENT_ORIGIN_TYPE origin_type, _out_ XUCHAR *pb_uri,
                              _out_ AMS_REMOTE_CONTENT_LOGGING_DETAILS *remote_content_logging_details_ptr);
#endif

static XSTATUS
    SetLiveConfigToXtvAndStartLive(_in_ XLOCATOR *src_locator, _in_ STREAMING_STATE *streaming_state_ptr, _out_ XCONNECTION *xconnection);
#ifdef FEATURE_USB_CAM
static XSTATUS HandleStopLive(_in_out_ STREAMING_STATE *streaming_state_ptr);
static XSTATUS HandleThirdPartyService (_in_out_ STREAMING_STATE *streaming_state_ptr);
#endif /*FEATURE_USB_CAM*/

/* prototypes for callback functions */
StreamPosHandler streamPosChangeCallback;

StreamStateHandler streamStateChangeCallback;

StreamSpeedHandler streamSpeedChangeCallback;

StreamTuneStateHandler streamTuneStateCallback;

StreamUpdateHandler streamUpdateCallback;

StreamOffsetReachedHandler streamOffsetReachedCallback = NULL;

/* Start Timer for processing Live tune request */
static STATUS
    StartLiveTuneTimer(_in_ STREAMING_STATE *streaming_state_ptr);

/* Process the pending tune request after timeout */
static STATUS
    ProcessTuneTimerProc (_in_ TAG user_data);

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
static STATUS
    StartLiveTuneTimerDL(void);

/* Process the pending tune request after timeout during sotware download pre processing */
static STATUS
    ProcessSoftwareDownLoadTimerProc (_in_ TAG user_data);
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */

/* Notifies the application when there is a change in stream state */
static void NotifyJava_StreamStateChange (_in_ STREAM_TYPE streamType,
    _in_ STREAM_STATE newStreamState,  _in_ ULONG reason_code, _in_ STREAMING_STATE *streaming_state_ptr,BOOLEAN is_propagate);

/* Notifies the application when there is a change in stream state */
static void
    NotifyJava_PlaybackPosChange (_in_ STREAMING_STATE *streaming_state_ptr,_in_ PLAYBACK_POSITION newPositionOffset, _in_ XLONG newPosition);

static void SetDecoderLocatorToLPS(STREAMING_STATE *streaming_state_ptr);

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
/* Notifies the Mediaplayer when there is a change in stream state */
static STATUS NotifyMP_StreamStateChange(_in_ STREAMING_STATE *streaming_state_ptr, _in_ STREAM_STATE newStreamState);

/* Notifies the Mediaplayer when there is a change in Tune state */
static STATUS NotifyMP_StreamTuneStateChange(_in_ STREAMING_STATE *streaming_state_ptr, TUNE_STATE tune_state);

static STATUS UpdateContentType(MEDIAPLAYER_NOTIFY_PAYLOAD *mp_notify_pl);

static STATUS GetSessionHandleFromXconn(_in_ XCONNECTION xconn, _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle);
#endif

/* Notifies the application when there is a change in stream speed*/
static void
    NotifyJava_StreamSpeedChange(_in_ STREAMING_STATE *streaming_state_ptr,_in_ STREAM_TYPE stream_type, _in_ LONG newSpeed);

/* Notifies the application when live tune is initiated */
static void
    NotifyJava_StreamTuneStateChange(_in_ STREAMING_STATE * streaming_state_ptr,_in_ TUNE_STATE tune_state);

/* Notifies the application when there is an update in the stream. */
static void
    NotifyJava_StreamUpdate( _in_ STREAM_TYPE stream_type, _in_ ULONG reason_code, BOOLEAN is_propagate);

/* Notifies the application when required stream offset is reached. */
static void NotifyJava_StreamOffsetReached(_in_ STREAM_TYPE stream_type,_in_ USHORT offset_type,_in_ ULONG offset_value);

static void ConfigureLiveVideoStopMode(STREAMING_STATE *streaming_state_ptr,XSTOP_MODE video_stop_mode);

static void ResetVideoStopMode(STREAMING_STATE *streaming_state_ptr);

static BOOLEAN IsValidPlaybackRequest(_in_ LOCATOR *xtv_event_locator);

static XSTATUS
    SetPlaybackConfigToXtv(_in_ XPVR_PLAY_PARAMS_HANDLE play_params_handle,
                               _in_ XULONG position, _in_ LOCATOR *xtv_locator, _in_ XLOCATOR *src_locator, _in_ STREAMING_STATE *streaming_state_ptr);


/* Checks if the given xtv event is currently being played. */
static BOOLEAN IsCurrentlyPlaying(_in_ STREAMING_STATE *streaming_state_ptr, _in_ LOCATOR *xtv_event_locator);

static ERROR_REASON_CODE
    ConvertXTVErrorReasonCodeToEngineCode(ULONG xtv_reason_code);

#ifdef ENABLE_MR_DVR_CLIENT
/* Used to update the last viewed position in MRDVR server for the
   current decoding content */
static STATUS UpdateLastViewedPosition(STREAMING_STATE *streaming_state_ptr,LONG lvp);

/* Used to update the event viewed status in MRDVR server for the
   current decoding content */
static STATUS UpdateRemoteEventViewedStatus(STREAMING_STATE *streaming_state_ptr,BOOLEAN is_viewed);

/* Used to update the event fully viewed status in MRDVR server for the
   current decoding content */
static STATUS UpdateRemoteEventFullyViewedStatus(BOOLEAN is_fully_viewed);
#endif

#ifdef FEATURE_DATA_RETRIEVER
static XSTATUS PrepareForNWPlayback(STREAMING_STATE *streaming_state_ptr);

static STATUS CreateDRRequestForPlaybackData(_in_ STREAMING_STATE *streaming_state_ptr,_in_ LOCATOR *locator);

static void DestroyPlaybackDRRequest(STREAMING_STATE *streaming_state_ptr);

static void STREAMSTATE_PlayBackResponseHandler(_in_ DR_RESPONSE *response);

static STATUS GetContextIdFromDRRequestId(_in_ DR_REQUEST_ID dr_request_id,
                                                _out_ CONTEXT_ID* context_id);
#endif

static BOOLEAN IsNetworkPlayback(STREAMING_STATE *streaming_state_ptr);

static STATUS UpdateContextInfo(_in_ CONTEXT_ID *context_id_list,
                                                    _in_ USHORT number_of_contexts);

static STATUS GetStreamingStateIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ UBYTE *streaming_state_index);

static ULONG GetErrorReasonCodeFromXstatus(_in_ XSTATUS xstatus);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static TRANSITION_PENDING_MASK GetPendingStatesForRBTransitions(void);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
static void EnableWatermarkingContent(_in_ XCONNECTION xconnection, _in_ BOOLEAN enable);
#endif /* FEATURE_CIVOLUTION_WATERMARKING_SUPPORT */

static XSTATUS SetLvpUpdateTriggerOffset(STREAMING_STATE *streaming_state_ptr,XCONNECTION play_xconn);


static STATUS UpdateLVPOnXTVTrigger(_in_ ULONG lvp, _in_ STREAMING_STATE *streaming_state_ptr);

static STATUS HandleNotifyOffsetReachedEvent(_in_ ULONG handle, _in_ XCONNECTION xconn, _in_ ULONG xtv_event,_in_ STREAMING_STATE *streaming_state_ptr);

#ifdef FEATURE_CONTENT_STREAMING
static STATUS GetSessionHandleFromIPAddress(_in_ UBYTE *ip_address,
    _out_ PLAYER_SESSION_HANDLE *session_handle);

static STATUS GetRemoteDeviceInfoFromContextID(_in_ CONTEXT_ID context_id,
    _out_ REMOTE_CLIENT_INFO *remote_client_info);

static BOOLEAN IsStreamingActive(_in_ UBYTE *dev_ip);

static void UpdateTransitionData(_in_ PLAYER_SESSION_HANDLE session_handle,
    _in_ PL_REQUEST_START_CONTENT_STREAMING *payload);

static STATUS ProcessContentStreamingStartRequest(_in_ PL_REQUEST_START_CONTENT_STREAMING *payload);

static STATUS ProcessSessionNotification(_in_ PLAYER_NOTIFY_PAYLOAD *payload);

static STATUS ProcessStreamError(_in_ PLAYER_NOTIFY_PAYLOAD *payload);

static STATUS GetContextIDFromSessionHandle(_in_ PLAYER_SESSION_HANDLE session_handle,
        _out_ CONTEXT_ID *context_id);

static REMOTE_ACTION_ERROR MapUplayerErrorToCoreError(_in_ STATUS status);
#endif /* FEATURE_CONTENT_STREAMING */

#ifdef FEATURE_AMS
/* Common API to be moved out if required */
UBYTE STREAMSTATE_MapAPIToDVBDescriptorTag(UBYTE tag);

static STATUS StartAMSLiveTuneInfoTimer(void);

static STATUS ProcessAMSLiveTuneInfoTimerProc(_in_ TAG user_data);

extern void AMSDATA_PostLiveTuneData(_in_ SERVICE_REF *srv_ref,_in_ DELIVERY_DESC *del_desc);
#endif /*FEATURE_AMS*/

static XSTATUS SetContentTriggerOffsets(_in_ STREAMING_STATE *streaming_state_ptr,
                                        _in_ XCONNECTION play_xconn);
static XSTATUS UpdateOffsetReachedHandle(_in_ OFFSET_HANDLE offset_handle,
                 _in_ STREAMING_STATE *streaming_state_ptr, _in_ ULONG offset_value);

/*********************External Functions exposed*****************************/

/* Notification Registration Functions */

/* Registers the application for notification of change in playback position */
void
    ENGAPIStreamStateRegisterStreamPosHandler(_in_ StreamPosHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamPosHandler"));
        EPGE_DBG(("ENGAPIStreamGetSpeed handler = %u",handler));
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
        EPGE_DBG(("ENGAPIStreamGetSpeed handler = %u",handler));
        streamStateChangeCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIStreamStateRegisterStreamStateHandler"));

        STREAM_MODULE_UNLOCK;
    }

/*  Register the Tune Request Handler callback. */
void ENGAPIStreamStateRegisterTuneRequestCallbackHandler(_in_ TuneRequestHandlerEventCallback handler)
{
    EPGE_ENTRY_DBG(("ENGAPIStreamRegisterTuneRequestCallbackHandler"));
    EPGE_DBG(("ENGAPIStreamRegisterTuneRequestCallbackHandler: Parameter: handler = [%p] ", handler));
    f_tune_request_event_callback = handler;
    EPGE_EXIT_DBG(("ENGAPIStreamRegisterTuneRequestCallbackHandler"));
}

/* Registers the application for notification of change in playback speed */
void
    ENGAPIStreamStateRegisterStreamSpeedHandler(_in_ StreamSpeedHandler handler)
    {
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateRegisterStreamSpeedHandler"));
        EPGE_DBG(("ENGAPIStreamGetSpeed handler = %u",handler));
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
    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamOffsetReachedHandler"));
    EPGE_DBG(("ENGAPIStreamOffsetReachedHandler handler = %u",handler));
    streamOffsetReachedCallback =  handler;
    EPGE_EXIT_DBG(("ENGAPIStreamOffsetReachedHandler"));

    STREAM_MODULE_UNLOCK;
}

XSTATUS ENGAPIStreamStateLiveTune(_in_ LOCATOR *locator,
    _out_ XULONG  *conflict_handle, _in_ BOOLEAN force_tune,
    _out_ TUNE_STATE *tune_state, _in_ BOOLEAN is_conversion_required, _in_ CONTEXT_ID context_id)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    EPGE_TUNE_PARAM tune_param = {{0},0};
    EPGE_ENTRY_DBG(("ENGAPIStreamStateLiveTune() is called  "));

    if ((locator != NULL) && (conflict_handle != NULL) && (tune_state != NULL))
    {
        memcpy(&tune_param.locator, locator, sizeof(LOCATOR));
        SET_MP_SESSION_HANDLE(tune_param.session_handle = INVALID_PLAYER_SESSION_HANDLE);
        tune_param.context_id = context_id;
        tune_param.force_tune = force_tune;
        tune_param.is_conversion_required = is_conversion_required;

        xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);

        *tune_state = tune_param.tune_state;
        *conflict_handle = tune_param.conflict_handle;

        EPGE_DBG(("ENGAPIStreamStateLiveTune : tune_state[%d] conflict_handle[%d]", *tune_state, *conflict_handle));
    }

    return xstatus;
}

XSTATUS ENGAPIStreamStateCheckTunerConflicts(_in_ EPGE_CONFLICT_PARAM * conflict_param)
{
    EPGE_DBG(("ENGAPIStreamStateCheckTunerConflicts NOT SUPPORTED"));
    return XSTATUS_ERROR;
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
    XPVR_LIVE_TYPE current_live_type;
    BOOLEAN  is_main_context;
    STREAMING_STATE *streaming_state_ptr = NULL;
#ifdef FEATURE_CONTENT_PREDICTION
    BOOLEAN is_prediction_context;
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateLiveTuneEx"));

    if (NULL != tune_param)
    {
        EPGE_DBG(("ENGAPIStreamStateLiveTuneEx() is called on context %d ", tune_param->context_id));
        locator = &tune_param->locator;
        conflict_handle = &tune_param->conflict_handle;
        force_tune = tune_param->force_tune;
        tune_state = &tune_param->tune_state;
        context_id = tune_param->context_id;
        is_conversion_required = tune_param->is_conversion_required;

        EPGE_DBG(("ENGAPIStreamStateLiveTuneEx: Live tune called for [service id ,ts id,network id]"
            "[%d %d %d ]  force_tune = %d ", locator->loc.srv_ref.service_id,
        locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.original_network_id,force_tune));
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
        {
            EPGE_DBG((" Swap in progress hence quitting "));
            xstatus = SWAP_IN_PROGRESS;
            /* If swap is in progress, no tune request is entertained */
        }
        else if ((locator != NULL) && (conflict_handle != NULL) && (tune_state != NULL) && (NULL != streaming_state_ptr))
        {
            EPGE_CHANNEL_CHANGE_DBG(("CCA: ENGAPIStreamStateLiveTuneEx: Live tune called for service id = %d",
                locator->loc.srv_ref.service_id));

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

#ifdef FEATURE_CONTENT_PREDICTION
            is_prediction_context = PREDICTION_IsPredictionContext(tune_param->context_id);
            if (TRUE == is_prediction_context)
            {
                current_live_type = XPVR_LIVE_TYPE_FCZ;
            }
            else
#endif
            {
                status = ENGAPIContextIsPrimaryContext(tune_param->context_id, & is_main_context);
                if(OK == status)
                {
                    if(TRUE ==  is_main_context)
                        current_live_type = XPVR_LIVE_TYPE_MAIN;
                    else
                        current_live_type = XPVR_LIVE_TYPE_PIP;
                }
                else
                {
                    EPGE_DBG(("Failed to find out context information"));
                }
            }

            EPGE_DBG(("ENGAPIStreamStateLiveTuneEx: Live type detected is %d", current_live_type));
            streaming_state_ptr->transition_data.action.live_type = current_live_type;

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

            if (status == OK)
            {
                if (IS_IP_DELIVERY(epg_serv_info.hybrid_serv_info.delivery_type))
                {
                    fe_type = IP_FRONTEND;
#ifdef FEATURE_IP_ABR_STREAMING
                    fe_sub_type = FRONTEND_SUB_TYPE_ABR;

                    if (epg_serv_info.hybrid_serv_info.delivery_sub_type == SERVICE_DEL_SUB_TYPE_MULITCAST)
                    {
                        fe_sub_type = FRONTEND_SUB_TYPE_IP_STREAMING;
                    }
#endif
                }
#ifdef FEATURE_AUTO_STANDBY_REBOOT
                PMM_CachePseudoTunedChannel(epg_serv_info.actual_channel_num);
#endif

#ifdef FEATURE_PERIODIC_REBOOT /* Cache channel number*/
                PeriodicReboot_CachePseudoTunedChannel(epg_serv_info.actual_channel_num);
#endif
            }

            /*Reset the No signal timer on each tune call */
            TRANSPORTSTREAM_HandleLiveTune(fe_type, fe_sub_type, context_id);


            if (OK == APPBASE_GetSourceLocatorFromServiceRef(&service_ref, &src_locator,FALSE))
            {
                /*check if the tune is requested to same service or not */
                same_service = IsSameServiceTuned(&service_ref, force_tune,streaming_state_ptr);
                if (same_service == XTRUE)
                {
                    EPGE_ERROR_DBG(("ENGAPIStreamStateLiveTuneEx: Live tune requested to the same service"));
                }

                /* Handle fast channel zap for tunning to the different channel */
                xstatus = HandleChannelZap(same_service,&is_fast_zap_tune,&ticks,tune_param);

                /* we're requesting a different service, let's attempt a channel tune */
                if ((!same_service) && (streaming_state_ptr->zapping_state.mode != CHANNEL_ZAP_MODE_FAST_ZAP))
                {
                    if (TRUE == STREAMSTATE_IsTuningAllowedOnGivenService(locator))
                    {
                        /* Check imediate live tuner conflict only for Live requests */
                        if ((fe_sub_type != FRONTEND_SUB_TYPE_ABR && fe_sub_type != FRONTEND_SUB_TYPE_IP_STREAMING) || (tune_param->offset_value == 0))
                        {
                            conflict_exists = CheckTunerConflict(streaming_state_ptr,&src_locator,locator,conflict_handle);
                        }
                        else
                        {
                            /* For restart/catch-up, Tuner Conflict is not checked */
                            conflict_exists = FALSE;
                        }

                        if (conflict_exists == XTRUE)
                        {
                            /* Clears the timer, if tune fails due to tuner conflict
                               during, live tune scenario */
                            TRANSPORTSTREAM_ClearSignalLockTimer(context_id);
                            /* tuner is not available */
                            xstatus = XSTATUS_NOT_AVAILABLE;

#ifdef FEATURE_UPNP_MEDIARENDERER
                            REMOTEAVTACTION_NotifyStreamErrors(
                                locator, STREAM_TYPE_LIVE, AVT_ERROR_TRANSPORT_LOCKED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                        }
                        else
                        {
#ifdef FEATURE_CHANNEL_SEGMENTATION
                            /* Notify CS for stream handle LIVE Tune event */
                            CS_HandleStreamEvent();
#endif /* FEATURE_CHANNEL_SEGMENTATION */

                            /* Intialize the setting for the other modules before live tune init  */
                            HandlePreLiveTuneSetup(streaming_state_ptr);

                            /* Set the new LIVE transition information in streaming_state_ptr->transition_data.action  */
                            UpdateLiveTransitionstateData(service_ref ,locator,is_fast_zap_tune, tune_param,streaming_state_ptr);

                            xstatus = HandleTransition (streaming_state_ptr,tune_state);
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
                else if ((streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP) &&
                            (tune_param->tune_state == TUNE_STATE_PENDING))
                {
                    UpdateLiveTransitionstateData(service_ref ,locator,is_fast_zap_tune, tune_param,streaming_state_ptr);
                }

                /*CQ-ULive00991702: Update the time stamp only when the tune state is initiated, pending or skipped*/
                HandleTimeStamp(tune_state,ticks, streaming_state_ptr);
            }
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (IsEMSRequestedTuneToChannel())
            {
                EPGE_DBG(("Sending Message to EMS"));
                memset(&msg, 0, sizeof(EMS_SRV_MSG));
                msg.msg_class =E_EMS_SRV_CLASS_TUNE_TO_CHANNEL;
                msg.type = E_EMS_SRV_MSG_CLASS_TYPE_TUNE_EX_COMPLETE;
                msg.info.ems_tune_info.stream_type= streaming_state_ptr->decoder.stream_type;
                msg.info.ems_tune_info.stream_state = streaming_state_ptr->decoder.stream_state;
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

    EPGE_CHANNEL_CHANGE_DBG((" CCA:  End of function ENGAPIStreamLiveTune status = %d ", xstatus));
    EPGE_DBG((" ENGAPIStreamStateLiveTuneEx return status = %d ", xstatus));
    DumpCurrentStreamState(streaming_state_ptr);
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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateStartPlayBackEx"));

    if (NULL != playback_param)
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(playback_param->context_id);
    }

    if ( streaming_state_ptr != NULL )
    {
        if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
        {
            xstatus = SWAP_IN_PROGRESS;
            /* If swap is in progress, no playback request is entertained */
        }
        else if (IsValidPlaybackRequest(&playback_param->xtv_event_locator) == TRUE)
        {
            EPGE_DBG((" ENGAPIStreamStateStartPlayBackEx for prog id = [%ld],\
                position = %ld ",playback_param->xtv_event_locator.loc.xtv_prog_id,playback_param->position));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            EPGE_DBG((" ENGAPIStreamStateStartPlayBackEx for content_identifier = [%s] \
                origin type: [%d]",playback_param->xtv_event_locator.content_identifier,
                playback_param->xtv_event_locator.origin_type));
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */
            EPGE_DBG((" ENGAPIStreamStateStartPlayBackEx for origin type: [%d]",playback_param->xtv_event_locator.origin_type));

            same_event = IsCurrentlyPlaying(streaming_state_ptr, &playback_param->xtv_event_locator);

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
                    /* Update transition action */
                    SET_MP_SESSION_HANDLE(streaming_state_ptr->transition_data.action.session_handle = playback_param->session_handle);
                    streaming_state_ptr->transition_data.action.type = STREAM_TYPE_PLAYBACK;
                    memcpy(&(streaming_state_ptr->transition_data.action.loc),
                                      &playback_param->xtv_event_locator, sizeof(LOCATOR));
                    streaming_state_ptr->transition_data.action.position = playback_param->position;

                #ifdef FEATURE_BISS
                        BISS_ClearBissDecodingServiceState();
                #endif /* FEATURE_BISS */

                    /* first trigger live transition */
                    xstatus = HandleTransition(streaming_state_ptr, &tune_state);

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
#ifdef FEATURE_CHANNEL_SEGMENTATION
                    if (xstatus == XSTATUS_OK)
                    {
                        CS_HandleStreamEvent();
                    }
#endif /* FEATURE_CHANNEL_SEGMENTATION */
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
        EPGE_DBG(("ENGAPIStreamStateStartPlayBackEx: Return Status = %u",xstatus));
        EPGE_EXIT_DBG((" ENGAPIStreamStateStartPlayBackEx"));
        DumpCurrentStreamState(streaming_state_ptr);
    }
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
        STREAMING_STATE *streaming_state_ptr = NULL;
#endif
        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCachedNWEventInfo  "));

#ifdef FEATURE_MR_DVR_CLIENT

        if (locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
            status = ENGAPIContextGetPrimaryContextID(&context_id);
            if (OK == status)
            {
                streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
            }
            if ((event_info != NULL) && (locator != NULL) )
            {
                status = ENGAPIAppBaseEqualLocator(locator,&(streaming_state_ptr->decoder.loc), &same_loc);

                if ((status == OK) && (same_loc == TRUE) &&
                        (streaming_state_ptr->decoder.nw_event_cache.is_valid == TRUE))
                {
                    EPGE_DBG(("ENGAPIStreamStateGetCachedNWEventInfo Getting from decoder data"));
                        memcpy(event_info,&streaming_state_ptr->decoder.nw_event_cache,sizeof(NW_EVENT_CACHE));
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
    XSTATUS     xstatus     = XSTATUS_ERROR;
    LOCATOR     locator     = {0};
    TUNE_STATE  tune_state  = 0;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateCatchLive"));

    streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if (NULL != streaming_state_ptr)
    {
        EPGE_DBG(("ENGAPIStreamStateCatchLive: current decoder stream_type = [%d]"
                "transition_type = [%d]",streaming_state_ptr->decoder.stream_type,
            streaming_state_ptr->transition_data.type));

        xconnection = streaming_state_ptr->decoder.xconn;

        if(IS_RB_PLAYBACK_RUNNING(streaming_state_ptr))
        {
        if (streaming_state_ptr->transition_data.type != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
            {
                xstatus = ENGAPIStreamStateGetServiceLocator(xconnection, &locator);
                if (xstatus == XSTATUS_OK)
                    xstatus = ENGAPIStreamStateLiveTune(&locator, conflict_handle, FALSE,
                                        &tune_state, FALSE, context_id);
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateStopDecoderUpdateMPInfo"));

        xstatus = ENGAPIStreamStateStopDecoderEx(context_id);
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if ((NULL != streaming_state_ptr) &&
            (streaming_state_ptr->decoder.prev_session_handle == INVALID_PLAYER_SESSION_HANDLE))
        {
            SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.prev_session_handle = session_handle);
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
            STREAMING_STATE *streaming_state_ptr = NULL;

            STREAM_MODULE_LOCK;

            EPGE_ENTRY_DBG(("ENGAPIStreamStateStopDecoderEx"));

            streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

            if (NULL != streaming_state_ptr)
            {
                stream_type = streaming_state_ptr->decoder.stream_type;

                EPGE_DBG(("ENGAPIStreamStateStopDecoderEx: stopping the current stream type = %d",stream_type));

                /*Stop the fast channel zapping timer and reset the fast channel mode to none.
                If the timer is not cleared on timer expiry it will tune to the cached fast channel zap channel.*/
                memset (&streaming_state_ptr->zapping_state, 0, sizeof(ZAPPING_STATE));
                streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_NONE;

                status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary );

                if(f_fastZapTimerId != INVALID_TIMER_ID)
                {
                    if ((OK == status ) && (TRUE == is_primary))
                    {
                    /* Clear the current timer if it is not expired */
                        TIMERUTIL_StopTimer(f_fastZapTimerId);
                        f_fastZapTimerId = INVALID_TIMER_ID;
                    }
                }

                /* CQ762335: Process stop request only if the stream is running */
                if(IS_LIVE_RUNNING(streaming_state_ptr))
                {
                    xstatus = XSTATUS_OK;
                    if ((OK == status ) && (TRUE == is_primary))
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
                        DVBSIM_DisableEitService(&streaming_state_ptr->decoder.loc.loc.srv_ref, EIT_PF);
                        memset (&streaming_state_ptr->transition_data.action, 0, sizeof(TRANSITION_PARAMS));
                        SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP);
                        streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
                        xstatus = XSTATUS_OK;
                    }
                    else if (XSTATUS_OK == xstatus)
                    {
                        ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_DEFAULT);
                        xstatus = XPVR_StopLiveViewing (streaming_state_ptr->decoder.xconn);
                        EPGE_DBG(("ENGAPIStreamStateStopDecoderEx: XPVR_StopLiveViewing status %d",xstatus));
                        if(xstatus == XSTATUS_OK)
                        {
                          /* Clear the current decoder info */
                          streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                          streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
                          SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.prev_session_handle = streaming_state_ptr->decoder.cur_session_handle);
                          SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);
                          ClearTransitionData(streaming_state_ptr);
                        }
                        else
                        {
                            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                            EPGE_FATAL_DBG(("ENGAPIStreamStateStopDecoderEx : Stream failed to stop"));
                        }
                    }
                }
                else if(IS_PLAYBACK_RUNNING(streaming_state_ptr) || IS_RB_PLAYBACK_RUNNING(streaming_state_ptr))
                {
#ifdef ENABLE_MR_DVR_CLIENT
                    UpdateLastViewedPosition(streaming_state_ptr,0);
                    /*Clearing network cache information*/
                    memset(&streaming_state_ptr->decoder.nw_event_cache,0,sizeof(NW_EVENT_CACHE));
#endif
                    xstatus = XPVR_StopPlay (streaming_state_ptr->decoder.xconn, streaming_state_ptr->transition_data.action.stop_mode);
                    EPGE_DBG(("ENGAPIStreamStateStopDecoder: XPVR_StopPlay status %d",xstatus));

                    if( xstatus == XSTATUS_OK)
                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                        xstatus = XTVREVIEWBUFFER_HandleStopDecoding(stream_type);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                        ClearTransitionData(streaming_state_ptr);
                        SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_PLAYBACK_STOP);
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                        if (XSTATUS_ASYNCHRONOUS == xstatus)
                        {
                          SET_PENDING_TRANSITION(streaming_state_ptr,GetPendingStatesForRBTransitions());
                          xstatus = XSTATUS_OK;
                        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                        EnableWatermarkingContent(streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
                    }
                    else
                    {
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                        EPGE_FATAL_DBG(("ENGAPIStreamStateStopDecoderEx : Stream failed to stop"));
                    }
                    ResetVideoStopMode(streaming_state_ptr);
                }
                else
                {
                    /* CQ762335: If stream stop request is already made.
                       xstatus is set to XSTATUS_OK, to avoid throwing exception to application*/
                    ClearTransitionData(streaming_state_ptr);
                    xstatus = XSTATUS_OK;
                }

                EPGE_DBG(("ENGAPIStreamStateStopDecoder: return status = %d , streaming_state_ptr->transition_data.state = %d transition_pending_mask = 0x%x ",
                    xstatus, streaming_state_ptr->transition_data.state, streaming_state_ptr->transition_data.pending_mask));

#ifdef FEATURE_CHANNEL_SEGMENTATION
                CS_HandleStreamEvent();
#endif /* FEATURE_CHANNEL_SEGMENTATION */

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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateSetVideoStopMode"));
    EPGE_DBG(("ENGAPIStreamStateSetVideoStopMode mode = %ld",mode));

    streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

    if ((NULL != streaming_state_ptr) && (streaming_state_ptr->decoder.xconn != XCONNECTION_INVALID))
    {
        if(mode == FZ_DEFAULT)
        {
           mode = (ULONG)CLIENT_GetVideoStopMode();
        }
        streaming_state_ptr->transition_data.action.is_stop_mode_overriden = TRUE;
        switch(mode)
        {
              case FZ_FRAME:
                streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_FREEZE;
                break;

              case FZ_BLACK:
                streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_BLACK;
                break;

              case FZ_DEFAULT:
                streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_DEFAULT;
                break;

              default:
                streaming_state_ptr->transition_data.action.is_stop_mode_overriden = FALSE;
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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateSetSpeed"));

    streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);
    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if(VALID_SPEED(new_speed) && (play_err_state != NULL) && (NULL != streaming_state_ptr))
    {
        stream_type = streaming_state_ptr->decoder.stream_type;
        *play_err_state = PLAY_ERR_STATE_NONE;
        if(CLIENT_IsXtvSupportReqInCardlessOp() == TRUE)
        {
            VIDEOGUARD_GetCardErrorStatus(&card_err_status);
            *play_err_state = GetPlayErrorStateFromCardErrorState(card_err_status);
        }

        EPGE_DBG(("ENGAPIStreamStateSetSpeed: play_err_state = %d",*play_err_state));

        if((*play_err_state == PLAY_ERR_STATE_NONE) && IS_STREAM_RUNNING(streaming_state_ptr))
        {
            EPGE_DBG(("ENGAPIStreamStateSetSpeed: new_speed = %ld,xconnection = %ld ",new_speed,xconnection));
            if ((stream_type == STREAM_TYPE_PLAYBACK) || ( stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                xstatus = XPVR_SetSpeed(xconnection, (XLONG)new_speed);

               if(xstatus == XSTATUS_OK && VALID_REWIND_SPEED(new_speed) && (stream_type == STREAM_TYPE_PLAYBACK))
               {
                 /* Update fully viewed status for both remote and local content. */
                 if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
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
                 else if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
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
                      xstatus = XPVR_SetSpeed(xconnection, (XLONG)new_speed);
                      EPGE_DBG(("ENGAPIStreamStateSetSpeed: new_speed = %ld,xconnection = %ld,Status = %d",new_speed,xconnection,xstatus));
                 }
                 else
                 {
                     /* For NON OTT service RB should start normally */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                      xstatus = StartReviewBufferPlayBack( new_speed, XPOSITION_OFFSET_END, 0, streaming_state_ptr);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateSetPlayPosition"));

        EPGE_DBG(("ENGAPIStreamStateSetPlayPosition position = %ld,position_offset= %d",position,position_offset));

        streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

        if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
        {
            xstatus = SWAP_IN_PROGRESS;
        }
        else if (streaming_state_ptr != NULL )
        {
            if (IS_STREAM_RUNNING(streaming_state_ptr))
            {
                stream_type = streaming_state_ptr->decoder.stream_type;
                if (stream_type & (STREAM_TYPE_PLAYBACK | STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                {
                    /* ULive00885522 : 15 minute jump was not happening during RB Playback.
                position has to be adjusted for RB Playback. */
                    /* In MRDVR file cut wont happen as its playing the streaming content */
                    if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
                    {
                        xstatus = XPVR_GetXconnInfo (xconnection, &xconn_info);
                        if (( xstatus == XSTATUS_OK) && (position_offset == XPOSITION_OFFSET_START))
                        {
                             position += xconn_info.file_cut_position ;
                        }
                    }
                    xstatus = XPVR_SetPosition(xconnection, position_offset, position);
                }
                else if (stream_type & STREAM_TYPE_LIVE)
                {
                    /* ULive01302286: There is no Recording support for OTT service,
                    Engine is not expected to start RB on OTT service instead should be using live set position APIs of XTV*/
                    if (STREAMSTATE_ISTunedToIPService(xconnection))
                     {
                          xstatus = XPVR_SetPosition(xconnection, position_offset, position);
                          EPGE_DBG(("ENGAPIStreamStateSetPlayPosition: position = %ld,position_offset = %d,xconnection = %ld,Status = %d",position,position_offset,xconnection,xstatus));
                     }
                     else
                     {
                         /* For NON OTT service RB should start normally */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                         xstatus = StartReviewBufferPlayBack(PVR_SPEED_PLAY, position_offset, position,streaming_state_ptr);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                         EPGE_DBG(("ENGAPIStreamStateSetPlayPosition: position = %ld,position_offset = %d,Status = %d",position,position_offset,xstatus));
                     }
                }
            }
        }

        EPGE_DBG(("ENGAPIStreamStateSetPlayPosition return Status = %d",xstatus));
        EPGE_EXIT_DBG(("ENGAPIStreamStateSetPlayPosition"));

        STREAM_MODULE_UNLOCK;

        return xstatus;
    }

XSTATUS
    ENGAPIStreamStateGetSpeed(_in_ XCONNECTION xconnection, _out_ LONG *speed)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetSpeed"));
        EPGE_DBG(("ENGAPIStreamStateGetSpeed xconn = %ld",xconnection));

#if defined (FEATURE_XTV_TWO_STEP_INIT) && !defined (FEATURE_MR_DVR_CLIENT)
        if(SYSTEM_GetEngineState() == ENGINE_SYSTEM_STATE_PVR)
#endif /* FEATURE_XTV_TWO_STEP_INIT */
        {
            xstatus = XPVR_GetSpeed(xconnection, speed);
        }

        EPGE_DBG(("ENGAPIStreamStateGetSpeed return Status = %d,speed = %ld",xstatus,*speed));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetSpeed"));

        return xstatus;
    }

XSTATUS
    ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection, _out_ LONG *position)
    {
        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetPlayPosition"));
        EPGE_DBG(("ENGAPIStreamStateGetPlayPosition xconn = %ld",xconnection));

        if( XPVR_GetPosition(xconnection,position) == XSTATUS_OK)
        {
            *position = STREAM_AdjustPlayPosition(xconnection, *position);
        }
        EPGE_DBG(("ENGAPIStreamStateGetPlayPosition position = %ld",*position));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetPlayPosition "));
        return XSTATUS_OK;
    }

XSTATUS
    ENGAPIStreamStateGetPlayPositionEX(_in_ XCONNECTION xconnection,_in_ XPOSITION_OFFSET position_offset, _out_ LONG *position)
    {
        EPGE_ENTRY_DBG(("ENGAPIStreamGetPlayPositionEX"));
        EPGE_DBG(("ENGAPIStreamStateGetPlayPositionEX xconn = %ld offset=%ld",xconnection,position_offset));

        if( XPVR_GetOffsetBasedPosition(xconnection,position_offset,position) == XSTATUS_OK)
        {
        *position = STREAM_AdjustPlayPosition(xconnection, *position);
        }
        EPGE_DBG(("ENGAPIStreamGetPlayPositionEX position = %ld",*position));
        EPGE_EXIT_DBG((" ENGAPIStreamGetPlayPositionEX "));
        return XSTATUS_OK;
    }

XSTATUS
    ENGAPIStreamStateGetPausedReason(_in_ CONTEXT_ID context_id, _out_ PLAYBACK_POSITION * reason)
    {

        XSTATUS   xstatus = XSTATUS_ERROR;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetPausedReason"));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if((NULL != streaming_state_ptr) && (NULL != reason))
        {
            if((IS_PLAYBACK_RUNNING(streaming_state_ptr) || IS_RB_PLAYBACK_RUNNING(streaming_state_ptr)))
            {
                    *reason = streaming_state_ptr->decoder.pause_reason;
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;
        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentDecoderLocatorEx> context_id = %d", context_id));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if((NULL != streaming_state_ptr) && IS_STREAM_ACTIVE(streaming_state_ptr))
        {
                xconnection = streaming_state_ptr->decoder.xconn;
                stream_type = streaming_state_ptr->decoder.stream_type;
            if((STREAM_TYPE_PLAYBACK == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type))
            {
                locator->loc_type = LOCATOR_TYPE_XTV_EVENT;

                /* Check for MRDVR playback. If a origin is n/w then the playback is for MRDVR event */
                if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
                {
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
                }
                else if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
                {
                    /* Remote content playback */
                    memcpy(locator, &(streaming_state_ptr->decoder.loc), sizeof(LOCATOR));
                    xstatus = OK;
                }
            }
            else
            {
                xstatus = ENGAPIStreamStateGetServiceLocator(xconnection,locator);
                EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator: locator->loc.srv_ref.service_id = %d",locator->loc.srv_ref.service_id));
            }
        }
        DumpCurrentStreamState(streaming_state_ptr);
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

XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfoEx ( _in_ CONTEXT_ID context_id,
                _out_ XCONNECTION * xconnection, _out_ STREAM_TYPE * stream_type)
    {
        XSTATUS   xstatus = XSTATUS_ERROR;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo "));
        EPGE_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: context_id [%d]", context_id));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if((NULL != streaming_state_ptr) && (IS_STREAM_ACTIVE(streaming_state_ptr)))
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetServiceLocator"));
        EPGE_DBG(("ENGAPIStreamStateGetServiceLocator xconn = %ld",xconnection));

        streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

        if((NULL != streaming_state_ptr) && (service_loc != NULL) && IS_STREAM_ACTIVE(streaming_state_ptr))
        {
            stream_type = STREAM_GetStreamType(xconnection);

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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateGetLastTuneRequestedServiceLocator"));
    EPGE_DBG(("ENGAPIStreamStateGetLastTuneRequestedServiceLocator xconn = %ld",xconnection));

    if (service_loc != NULL)
    {
        /* Get the Current service ref from the LIVE Xconnection */
        if (STREAMSTATE_IsLiveInFastZapMode())
        {
            streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);
            if (NULL != streaming_state_ptr)
            {
                memcpy(service_loc,&(streaming_state_ptr->zapping_state.locator),sizeof(LOCATOR));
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetSourceLocAndDestLoc"));
        /* get the Source Locator */
        if( (pSrcLocator != NULL) && (service != NULL ))
        {
            status = APPBASE_GetSourceLocatorFromServiceRef(service,  pSrcLocator, FALSE);
        }
        /* get the Destination Locator */

        streaming_state_ptr= GetStreamStateReferenceFromContextID(context_id);
        if((pDestLocator != NULL) && (streaming_state_ptr != NULL ))
        {
            memcpy(pDestLocator, &(streaming_state_ptr->decoder.context_info.destination_locator), sizeof(XLOCATOR));
        }
        EPGE_DBG((" ENGAPIStreamStateGetSourceLocAndDestLoc: return status = %d", status));
        EPGE_EXIT_DBG((" ENGAPIStreamStateGetSourceLocAndDestLoc: "));

        STREAM_MODULE_UNLOCK;

        return status;
    }

STATUS
     ENGAPIStreamStateGetTuneStatus(_in_ CONTEXT_ID context_id, TUNE_STATE* tune_state)
    {
        STATUS status = OK;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetTuneStatus"));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if ((NULL != streaming_state_ptr) && (tune_state != NULL))
        {
            *tune_state = TUNE_STATE_NONE;

            if (streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP)
            {
                *tune_state = TUNE_STATE_SKIPPED;
            }
            else if(streaming_state_ptr->transition_data.state == TRANSITION_STATE_PENDING)
            {
                *tune_state = TUNE_STATE_PENDING;
            }
            else if(IS_STREAM_ACTIVE(streaming_state_ptr))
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
    STREAMING_STATE *streaming_state_ptr = NULL;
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
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
    }
    if (NULL != streaming_state_ptr)
    {
        if ((is_playback_starting == TRUE) && (service_ref != NULL) &&
            (STREAMSTATE_IsStreamTypeNONE(context_id) == TRUE))
        {
            streaming_state_ptr->decoder.xconn = xconn;
            streaming_state_ptr->decoder.stream_type = STREAM_TYPE_HTTP_PLAYBACK;
            streaming_state_ptr->decoder.loc.loc.srv_ref = *service_ref;
            streaming_state_ptr->decoder.loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
            streaming_state_ptr->decoder.loc.extra_info.cache_info.cache_index = 0;
            streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;

            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;

            /* As core has created a new xcon for HTTP playback, Engine needs to start AV decoding here,
               as Engine could have stoped last AV decoding to handle blocked channel etc.*/
            /* Clear existing block on AV decoding and Start Video decoding for HTTP playback.*/
            STREAM_ResetAVBlockingModulesMask((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
            status = STREAM_HideAVComponents((TAG)(ULONG)context_id, AV_BLOCK_REQ_MODULE_STREAM, FALSE);
            SetDecoderLocatorToLPS(streaming_state_ptr);
#ifdef FEATURE_BISS
            /* Clear the Biss Info cached for the tuned service on starting playback */
            BISS_ClearBissDecodingServiceState();
#endif
        }
        else if ((is_playback_starting == FALSE) &&
                (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_HTTP_PLAYBACK))
        {
            /* Clear the current decoder info and stream transition data. */
            context_info = streaming_state_ptr->decoder.context_info;
            memset (&streaming_state_ptr->decoder, 0, sizeof(DECODER_DATA));
            streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
            streaming_state_ptr->decoder.context_info = context_info;
            streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;
            SetDecoderLocatorToLPS(streaming_state_ptr);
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG(("ENGAPIStreamStateGetCurrentDecoderStreamState"));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if ((NULL != streaming_state_ptr) && (current_stream_state != NULL))
        {
           *current_stream_state = streaming_state_ptr->decoder.stream_state;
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
        EPGE_DBG(( "  ENGAPIStreamStateGetNumberOfContextsEx  used_no_contexts = %d ",*used_no_contexts));
        if (OK == status)
        {
            for (context_index = 0; context_index < *used_no_contexts;context_index++)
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
    STREAMING_STATE *streaming_state_ptr = NULL;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateNotifyAVTChange"));
    EPGE_DBG((" ENGAPIStreamStateNotifyAVTChange: notification %ld" \
        "stream tpye %d speed %ld pos %ld ",notification, stream_type, speed,   \
        position));

    STREAM_MODULE_LOCK;

    if ( CONTEXT_ID_INVALID != context_id )
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
    }
    if ( NULL != streaming_state_ptr )
    {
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
            if ( (E_XPVR_NOTIFY_START_LIVE == notification) || (E_XPVR_NOTIFY_OFFSET == notification))
            {
                last_tuned_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                last_tuned_locator.loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;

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
            xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator.loc.xtv_prog_id = streaming_state_ptr->decoder.loc.loc.xtv_prog_id;
            /* For RB playback AVT expects the Service Ref in response, so that the
             * conversion required from xtv evnent id
             */
            XTVSIM_GetServiceLocatorFromXtvLocator( &xtv_locator, &decoder_locator);

            /* As because AVT starts RB playback by giving the command Set Speed on
             * RB playback stream type.
             * Also XPVR doesn't give the E_XPVR_NOTIFY_SPEED notification for live
             * pause request
             */
            if (E_XPVR_NOTIFY_START_PLAY == notification)
            {
                notification = E_XPVR_NOTIFY_SPEED;
            }
            EPGE_DBG(("ENGAPIStreamStateNotifyAVTChange: service id -%d ts id -%d onw id -%d",
                     decoder_locator.loc.srv_ref.service_id,
                     decoder_locator.loc.srv_ref.transport_stream_id,
                     decoder_locator.loc.srv_ref.original_network_id));
        }

        else if (STREAM_TYPE_PLAYBACK == stream_type)
        {
            memcpy(&decoder_locator, &(streaming_state_ptr->decoder.loc), sizeof(LOCATOR));
            EPGE_DBG(("ENGAPIStreamStateNotifyAVTChange: X prog Id -%ld",
                     decoder_locator.loc.xtv_prog_id));
        }
    }
#ifdef FEATURE_UPNP_MEDIARENDERER
    REMOTEAVTACTION_NotifyStreamState(context_id, notification, stream_type, &decoder_locator,
        speed, position, delivery_type, delivery_sub_type);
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
    STREAMING_STATE *streaming_state_ptr = NULL;
    XLOCATOR xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("ENGAPIStreamStateInitiateStreamFollowMe"));

    streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

    if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
    {
        xstatus = SWAP_IN_PROGRESS;
    }
    else if((TRUE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))&&
            (IS_STREAM_RUNNING(streaming_state_ptr))&&
            ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE)||
            (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK)))
    {
        xstatus = XPVR_InitiateFollowMe(xconnection);
        EPGE_DBG(("ENGAPIStreamStateInitiateStreamFollowMe::XPVR_InitiateFollowMe::xstatus[%d],xconnection[%d]",xstatus,xconnection));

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

#ifdef FEATURE_USB_CAM
BOOLEAN ENGAPIIsCAMserviceTuned(_in_ CONTEXT_ID context_id)
{
    BOOLEAN cam_decoding = FALSE;
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
    if ( streaming_state_ptr != NULL )
    {
        cam_decoding = streaming_state_ptr->decoder.is_decoding_via_cam;
    }

    STREAM_MODULE_UNLOCK;

    return cam_decoding;
}
#endif /*FEATURE_USB_CAM*/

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
#ifndef FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT
        COMM_LINK_STATE link_state = COMM_LINK_ERROR;
#endif /* FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT */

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
#ifndef FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT
                status = APIOfsGetCommLinkState(IP_IF_ETHERNET, 0, &link_state);
                if ((COMM_LINK_CONNECTED != link_state) || (ERROR == status))
                {
                    error_reason_code = ERROR_REASON_CODE_IP_NETWORK_DOWN;
                    EPGE_DBG(("ConvertXTVErrorReasonCodeToEngineCode - \
                                        ETH COMM_LINK_NOT_CONNECTED."));
                }
#else
                //TODO: Use NCM Interfaces.
#endif /* FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT */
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

#ifdef FEATURE_DRM_ABR_VOD
            case E_XREC_WARN_REASON_UNDERFLOW:
                error_reason_code = ERROR_REASON_CODE_UNDERFLOW;
                break;

            case E_XREC_WARN_REASON_UNDERFLOW_RECOVERED:
                error_reason_code = ERROR_REASON_CODE_UNDERFLOW_RECOVERED;
                break;
#endif
#ifdef FEATURE_USB_CAM
            case E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE:
                error_reason_code = ERROR_REASON_CODE_THIRD_PARTY_SCRAMBLED_SERVICE_CAM;
                break;
            case E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE:
                error_reason_code = ERROR_REASON_CODE_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE;
                break;
#endif /*FEATURE_USB_CAM*/
            default:
                error_reason_code = ERROR_REASON_CODE_OK;
                break;
        }

        EPGE_DBG(("ConvertXTVErrorReasonCodeToEngineCode, \
                      error_reason_code:[%d]", error_reason_code));
        EPGE_EXIT_DBG(("ConvertXTVErrorReasonCodeToEngineCode"));

        return error_reason_code;
    }

static void ProcessStreamTransition( _in_ TRANSITION_PENDING_MASK pending_tr_mask, _in_ STREAMING_STATE *streaming_state_ptr )
{
    EPGE_DBG(("ProcessStreamTransition: pending transition mask  - 0x%x ",pending_tr_mask));

    if (IS_TRANSITION_PENDING(streaming_state_ptr,pending_tr_mask))
    {
        CLEAR_PENDING_TRANSITION(streaming_state_ptr,pending_tr_mask);
        if(streaming_state_ptr->transition_data.pending_mask == TRANSITION_PENDING_MASK_NONE)
        {
            streaming_state_ptr->transition_data.state = TRANSITION_STATE_PROGRESS;
        }
        ProcessPendingAction(TRUE, streaming_state_ptr);
    }
}

/* psc notification */
static XSTATUS
    HandleStreamNotifications( _in_ ULONG  event, _in_ void *payload, BOOLEAN is_propagate)
    {
        XSTATUS         xstatus                 = XSTATUS_OK;
        XCONNECTION     xconnection             = XCONNECTION_INVALID;
        XLONG           speed                   = 0;
        XLONG           new_position            = 0;
        EPGE_XNOTIFY_PAYLOAD *params                 = (EPGE_XNOTIFY_PAYLOAD *)payload;
        LOCATOR         serv_loc                = {0};
        USHORT          notify_stream_type      = 0;
        XPVR_XCON_INFO  xconn_info              = {0};
        ERROR_REASON_CODE reason_code           = 0;
        STATUS status = ERROR;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        BOOLEAN     is_primary  = FALSE;
        STREAMING_STATE *streaming_state_ptr = NULL;

        EPGE_ENTRY_DBG((" STREAM_Handler"));
        if (params != NULL)
        {
            xconnection = (XCONNECTION)(params->xnotify_payload.identifier);
            streaming_state_ptr = GetStreamStateReferenceFromContextID(params->context_id);

            if (NULL != streaming_state_ptr)
            {
                reason_code = ConvertXTVErrorReasonCodeToEngineCode(params->xnotify_payload.result.unsigned_val);

                switch (params->xnotify_payload.reason)
                {
                    case E_XPVR_NOTIFY_CREATED_LIVE:
                            EPGE_DBG((" STREAMSTATE_Handler:E_XPVR_NOTIFY_CREATED_LIVE notified for xconn = %ld",xconnection));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_CREATED_LIVE notification for xconn = %ld ",xconnection));

                            if (TRUE == ValidateXconn(xconnection))
                            {
                                if(((streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING) ||
                                    (streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED)) &&
                                    (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE))
                                {
                                    streaming_state_ptr->decoder.xconn = xconnection;
                                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_CREATED;
                                    DVBSIM_EnableEitService(&streaming_state_ptr->decoder.loc.loc.srv_ref, EIT_PF);
                                    serv_loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                                    serv_loc.loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                                    ENGAPIDvbSimStartBroadcasterNetworkTuneTimer(&serv_loc);
                                    DumpCurrentStreamState(streaming_state_ptr);
                                }
                            }
#if 0
                            /* The following piece of code is kept pending until it is decided that Engine
                            should be notified with E_XPVR_NOTIFY_CREATED_LIVE when xconn is created and
                            not when xconn is connected.
                            Further investigation on the impact on Core and XTV needs to be done.*/
                            if(f_streaming_state.transition_state == TRANSITION_STATE_START_PENDING)
                            {
                                HandlePendingTransition();
                            }
#endif
                            break;

                    case E_XPVR_NOTIFY_ENABLE:
                            EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_ENABLE notified for "
                                "XPVR enable state =%d", params->xnotify_payload.result.unsigned_val));
                            if (f_pvr_enable_info.pending == XTRUE)
                                f_pvr_enable_info.pending = XFALSE;

                            if(params->xnotify_payload.result.unsigned_val)
                            {
                                NotifyJava_StreamStateChange(STREAM_TYPE_ALL, STREAM_STATE_STARTED,
                                                                    reason_code, streaming_state_ptr,is_propagate);
                            }
                            else
                            {
                                NotifyJava_StreamStateChange(STREAM_TYPE_ALL, STREAM_STATE_STOPPED,
                                                            reason_code, streaming_state_ptr,is_propagate);

                                /* Close all XTV DB's and resets the STB if the thermal state is TEMP_SHUTDOWN */
                                SYSTEM_HandlePVREnableNotifcation();

                            }
                            NetworkSearch_HandlePVRStateChange((BOOLEAN)f_pvr_enable_info.enabled);
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
                            if (HOMETP_TUNE_STATE_FIRST_TUNE == SWDOWNLOAD_GetHomeTpTuneState())
                            {
                                EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_ENABLE StartLiveTuneTimerDL"));
                                StartLiveTuneTimerDL();
                            }
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
                            break;

                    case E_XPVR_NOTIFY_CREATED_PLAY:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_CREATED_PLAY notified for xconn = %ld ",xconnection));
                            streaming_state_ptr->decoder.xconn = xconnection;
                            streaming_state_ptr->decoder.stream_state = STREAM_STATE_CREATED;
                            break;

                    case E_XPVR_NOTIFY_DESTROYED_LIVE:
                    case E_XPVR_NOTIFY_DESTROYED_PLAY:
                    case E_XPVR_NOTIFY_DESTROYED_RECORD:
                    case E_XPVR_NOTIFY_LIVE_SNATCHED:
                    case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT:
                            break;

                    case E_XPVR_NOTIFY_START_LIVE:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_START_LIVE notified for xconn = %ld ",xconnection));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_START_LIVE notification for xconn = %ld ",xconnection));
                            if (TRUE == ValidateXconn(xconnection))
                            {
                                if ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
                                    ((streaming_state_ptr->decoder.stream_state == STREAM_STATE_CREATED)||
                                    (streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED)||
                                    (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING)))
                                {
                                    streaming_state_ptr->decoder.xconn = xconnection;
                                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;
                                    NotifyJava_StreamStateChange (streaming_state_ptr->decoder.stream_type,
                                        streaming_state_ptr->decoder.stream_state, reason_code, streaming_state_ptr,is_propagate);
                                    ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_START_LIVE,
                                                            STREAM_TYPE_LIVE, 0, 0);
                                    if ((OK == ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary))
                                                    && (TRUE == is_primary))
                                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                                        xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_START_LIVE);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                                    }
                                    DumpCurrentStreamState(streaming_state_ptr);
#ifdef ENGINE_AIT_SUPPORT_ENABLED
                                    AITHANDLER_StreamStateChanged(streaming_state_ptr->decoder.stream_type, streaming_state_ptr->decoder.stream_state);
#endif
#ifdef FEATURE_CHANNEL_SEGMENTATION
                                /*Register with MHCclient for channel segmentation*/
                                   if(f_is_first_live_tune_completed == FALSE)
                                   {
                                       CS_HandleStartLive();
                                       f_is_first_live_tune_completed = TRUE;
                                   }
#endif
                                }
                            }
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
                            if (HOMETP_TUNE_STATE_SECOND_TUNE == SWDOWNLOAD_GetHomeTpTuneState())
                            {
                                SWDOWNLOAD_SoftwareDownLoadPreProcessing();
                            }
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
                            break;

                /* cq 2381319 - in LIVE suspended cases, to cleanup the RB of previous service,
                                WARN_LIVE is also notified to EPGEngine from XTV.
                                For more details refer to CQ details */
                    case E_XPVR_NOTIFY_WARN_LIVE:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_LIVE notified for xconn = %ld ",xconnection));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_WARN_LIVE notification for xconn = %ld ",xconnection));
                            if (TRUE == ValidateXconn(xconnection))
                            {
                                EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_LIVE notified for stream_type[%d] stream_state[%d] ",streaming_state_ptr->decoder.stream_type, streaming_state_ptr->decoder.stream_state));
                                if ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
                                    (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING))
                                {
                                    status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);
                                    EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_LIVE notified for status[%d] stream_state[%d] ",status, is_primary));
                                    if ((OK == status)
                                    && (TRUE == is_primary))
                                    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                                        xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_WARN_LIVE);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                                    }
                                    DumpCurrentStreamState(streaming_state_ptr);
                                }
                            }
                            break;

                    case E_XPVR_NOTIFY_STOP_LIVE:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_LIVE notified for xconn = %ld ",xconnection));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_STOP_LIVE notification for xconn = %ld ",xconnection));
                            EPGE_DBG(("STREAMSTATE_Handler: stream_type = %d\n",streaming_state_ptr->decoder.stream_type ));
#ifdef FEATURE_USB_CAM
                            if ((reason_code == ERROR_REASON_CODE_THIRD_PARTY_SCRAMBLED_SERVICE_CAM)||\
                                (reason_code == ERROR_REASON_CODE_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE))
                            {
                                EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_STOP_LIVE:Stop LIVE and tune Third party service for CAM"));
                                xstatus = HandleStopLive(streaming_state_ptr);
                                if(xstatus == XSTATUS_OK)
                                {
                                    xstatus = HandleThirdPartyService(streaming_state_ptr);
                                }
                                break;
                            }
#endif /*FEATURE_USB_CAM*/
                            /* CQ762335: In case of LIVE to LIVE transition, stream state is already made as START_REQUESTED.
                                So, no need to update the stream state during LIVE-LIVE transition. But, update for the rest*/
                            if((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
                                (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING))
                            {
                                streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
                            }

                            NetworkSearch_HandleStreamStop();

                            NotifyJava_StreamStateChange (STREAM_TYPE_LIVE, STREAM_STATE_STOPPED,
                                                                    reason_code, streaming_state_ptr,is_propagate);

                            ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_STOP_LIVE,
                                STREAM_TYPE_LIVE, 0, 0);

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
                            PLAYER_HandleStreamStopped();
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#ifdef ENGINE_AIT_SUPPORT_ENABLED
                            AITHANDLER_StreamStateChanged(streaming_state_ptr->decoder.stream_type, streaming_state_ptr->decoder.stream_state);
#endif
                            if(streaming_state_ptr->decoder.is_decoding_via_cam == TRUE)
                            {
                                ProcessStreamTransition(TRANSITION_PENDING_MASK_USB_CAM_LIVE, streaming_state_ptr);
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
                            streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_CURR;

                            XTVREVIEWBUFFER_SetRBXconnection(xconnection);

                            /* CQ762335: check if there is any pending LIVE request that needs to be handled */
                            ProcessStreamTransition(TRANSITION_PENDING_MASK_RB_START,streaming_state_ptr);
                            break;

                    case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD notified for xconn = %ld reason = %d",xconnection,params->xnotify_payload.result.unsigned_val));
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD notification for xconn = %ld ",xconnection));
                #ifdef FEATURE_BISS
                            BISS_ClearBissRecordingServiceState(xconnection);
                #endif /* FEATURE_BISS */
                            if(params->xnotify_payload.result.unsigned_val != E_XREC_ERR_REASON_RESTARTED)
                            {
                                EPGE_DBG(("STREAMSTATE_Handler: streaming_state_ptr [0x%x] Before API Call pending_mask = %d",streaming_state_ptr,streaming_state_ptr->transition_data.pending_mask));
                                xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD);

                                if(xstatus == XSTATUS_ASYNCHRONOUS && IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP))
                                {
                                    EPGE_DBG(("STREAMSTATE_Handler: TRANSITION_PENDING_MASK_RB_CLEANUP is set on receiving E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD."));
                                    SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_CLEANUP);
                                }
                                EPGE_DBG(("STREAMSTATE_Handler: streaming_state_ptr [0x%x] After API Call pending_mask = %d",streaming_state_ptr,streaming_state_ptr->transition_data.pending_mask));

                            }
                            else
                            {
                                EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD notified is supressed in Engine"));
                            }
                            streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;
                            XTVREVIEWBUFFER_SetRBXconnection((XCONNECTION)XCONNECTION_INVALID);
                            if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
                            {
                                CONTEXT_SwapContexts();
                            }
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD xstatus[%d], transition_state[%d], IS_PLAYBACK_STOP_REQUESTED()[%d]  ",
                            xstatus, streaming_state_ptr->transition_data.state, IS_PLAYBACK_STOP_REQUESTED(streaming_state_ptr)));

                            /* CQ762335: Check added to see if any playback stop is awaited before calling ProcessPendingAction */
                            ProcessStreamTransition(TRANSITION_PENDING_MASK_RB_STOP,streaming_state_ptr);
                            break;

                    case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
                            EPGE_CHANNEL_CHANGE_DBG((" CCA: Got E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE notification for xconn = %ld ",xconnection));
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE Cleaned up Review Buffer"));
                            xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE);

                            /* CQ762335: Check added to see if any playback stop is awaited before calling ProcessPendingAction */
                            ProcessStreamTransition(TRANSITION_PENDING_MASK_RB_CLEANUP,streaming_state_ptr);
                            if (SWAP_STATE_PENDING == CONTEXT_GetContextSwapState())
                            {
                                CONTEXT_SwapContexts();
                            }
                            break;

                    case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
                            /* Will receive this Event in case of disk full and disk deletion mode is AUTO/MANUAL/WARNING */
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_END_REVIEW_BUFFER Stopping the Review Buffer"));
                            xstatus = XTVREVIEWBUFFER_HandleStreamState(E_XPVR_NOTIFY_END_REVIEW_BUFFER);
                            break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

                    case E_XPVR_NOTIFY_START_PLAY:
#ifdef ENABLE_MR_DVR_CLIENT
                        if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
                        {
                            /* For remote event Engine need to update the viewed status
                               whenever play is successfully started. For local this will
                               be updated by XTV itself */
                            UpdateRemoteEventViewedStatus(streaming_state_ptr,TRUE);
                        }
#endif /* #ifdef ENABLE_MR_DVR_CLIENT */
                            streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_CURR;

                            SetLvpUpdateTriggerOffset(streaming_state_ptr,xconnection);

                            /* sets content offset trigger points for skip window */
                            SetContentTriggerOffsets(streaming_state_ptr, xconnection);

                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_START_PLAY notified for xconn = %ld ",xconnection));
                            streaming_state_ptr->decoder.xconn = xconnection;
                            /* CQ762335: No need to update stream type here as stream type was already updated
                                during the request of start PB or start RBPB */
                            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;

                            NotifyJava_StreamStateChange (streaming_state_ptr->decoder.stream_type,
                                streaming_state_ptr->decoder.stream_state, reason_code, streaming_state_ptr,is_propagate);
                            xstatus = XPVR_GetSpeed(xconnection,&speed);
                            NotifyJava_StreamSpeedChange(streaming_state_ptr,streaming_state_ptr->decoder.stream_type, speed);
                            ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_START_PLAY,
                            streaming_state_ptr->decoder.stream_type, speed, 0);
                            USERMONITORING_HandleStreamType(streaming_state_ptr->decoder.stream_type);
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                            EnableWatermarkingContent(streaming_state_ptr->decoder.xconn, TRUE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
#ifdef FEATURE_HEP_BILL_ON_VIEW
                            BILLONVIEW_HandleStreamNotifications(params->xnotify_payload.reason, xconnection,
                                (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                &(streaming_state_ptr->decoder.loc));
#endif
                            DumpCurrentStreamState(streaming_state_ptr);
                            break;

                    case E_XPVR_NOTIFY_STOP_PLAY:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_PLAY notified for xconn = %ld ",
                                xconnection));
#ifdef FEATURE_HEP_BILL_ON_VIEW
                            BILLONVIEW_HandleStreamNotifications(params->xnotify_payload.reason, xconnection,
                                (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                &(streaming_state_ptr->decoder.loc));
#endif

                            /* CA waive off should reset before new xconnection is created */
                            VIDEOGUARD_CaOverrideClearModePermission(FALSE); /* CA waive off should reset before new xconnection is created */
                            notify_stream_type = streaming_state_ptr->decoder.stream_type;
                            streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
/*On Safe Removal of HardDisk In DVR Lite Scenario the Notifcation of Stop Play is Coming frm XTV
Hence initializing the Content Delivery type Value to Default in Stop Play Callback*/
#ifdef FEATURE_DATA_RETRIEVER
                            streaming_state_ptr->decoder.content_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
#endif

                            streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;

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
                                SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_CLEANUP);
                            }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                            ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_STOP_PLAY,
                                                        notify_stream_type, 0, 0);

                            ProcessStreamTransition(TRANSITION_PENDING_MASK_PLAYBACK_STOP,streaming_state_ptr);

                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_STOP_PLAY "
                                "NotifyJava_StreamStateChange notify_stream_type = %d", notify_stream_type));
                            NotifyJava_StreamStateChange(notify_stream_type, STREAM_STATE_STOPPED,
                                                                                    reason_code, streaming_state_ptr,is_propagate);
                            DumpCurrentStreamState(streaming_state_ptr);
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
                            PLAYER_HandleStreamStopped();
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
                            break;

                    case E_XPVR_NOTIFY_WARN_PLAY:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_WARN_PLAY notified for xconn = %ld, reason_code = %ld ",
                                xconnection, reason_code));
                            NotifyJava_StreamUpdate(streaming_state_ptr->decoder.stream_type, reason_code, is_propagate);
                            break;

                    case E_XPVR_NOTIFY_REACHED_BEGIN:
                            EPGE_DBG(("STREAMSTATE_Handler: Got E_XPVR_NOTIFY_REACHED_BEGIN notification for xconn = %ld ",xconnection));
                            /* Engine should ignore the BOF notification if the current speed is >= PVR_SPEED_PAUSE */
                            /*CQ1001275 :For IP case stream type should be STREAM_TYPE_LIVE hence checking stream type,No need to check speed for IP service*/
                            if((!((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK)||
                                (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))) ||
                                    ((XPVR_GetSpeed(xconnection,&speed) == XSTATUS_OK) && (speed < PVR_SPEED_PAUSE)))
                            {
                                EPGE_DBG(("STREAM_Handler: STREAM_PLAYBACK_BOF notified"));
                                streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_BOF;
                               /*ULive00259316 */
                               if(ENGAPIStatesGetApplicationType() == A_ITV)
                               {
                                APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTIFY_BOF, &(params->xnotify_payload));
                               }
                               else
                               {
                                    new_position = STREAM_AdjustPlayPosition (xconnection, params->xnotify_payload.result.signed_val);
                                    NotifyJava_PlaybackPosChange (streaming_state_ptr,STREAM_PLAYBACK_BOF, 0);
                                }
                                ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_REACHED_BEGIN,
                                     streaming_state_ptr->decoder.stream_type, 0, 0);
                            }
#ifdef FEATURE_DATA_RETRIEVER
                            else if ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK) &&
                                ((streaming_state_ptr->decoder.content_delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_NDSABR) ||
                                 (streaming_state_ptr->decoder.content_delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HLSABR)))
                            {
                                streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_BOF;
                                NotifyJava_PlaybackPosChange (streaming_state_ptr,STREAM_PLAYBACK_BOF, 0);
                            }
#endif
                            break;

                    case E_XPVR_NOTIFY_REACHED_END:
                            EPGE_DBG(("STREAMSTATE_Handler: Got E_XPVR_NOTIFY_REACHED_END notification for xconn = %ld ",xconnection));
                            /* Engine should ignore the EOF notification if the current speed is <= PVR_SPEED_PAUSE */
                            if((XPVR_GetSpeed(xconnection,&speed) == XSTATUS_OK) && (speed > PVR_SPEED_PAUSE))
                            {
                                /* For remote content playback no need to update fully viewed status */
                                if (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK)
                                {
                                    if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
                                    {
                                        if (XPVR_GetXconnInfo(xconnection, &xconn_info) == XSTATUS_OK )
                                        {
                                            EPGE_DBG(("STREAMSTATE_Handler:XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID"));
                                            XTVEIM_CheckAndUpdateFullyViewedStatusFromProgID(xconn_info.prog_id,TRUE);
                                        }
                                    }
#ifdef ENABLE_MR_DVR_CLIENT
                                    else if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
                                    {
                                        UpdateRemoteEventFullyViewedStatus(TRUE);
                                    }
#endif
                               }

                               EPGE_DBG(("STREAMSTATE_Handler: STREAM_PLAYBACK_EOF notified"));
                                streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_EOF;
                                /*
                                    While playing back recorded interactive service, once EOF comes and the event is
                                    not consumed by iApp, it is expected that it will shut down interactive and launch EPG.
                                    To avoid this, iApp should implement iXTVEventListener.endOfFile() and consume the event.
                                */
                                if(ENGAPIStatesGetApplicationType() == A_ITV)
                                {
                                    /*ULive00259316 */
                                    if( APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTYFY_EOF, &(params->xnotify_payload)) == APPMGR_STATUS_EVENT_NOT_HANDLED )
                                    {
                                        /* ITV is running, exit it and reload EPG */
                                        ENGAPIAppStateSetLastITVExitEvent(AP_EV_ITV_RECORDED_EOF);
                                        ApplicationExitInteractive();
                                    }
                                }
                                else
                                {
                                    new_position = STREAM_AdjustPlayPosition (xconnection, params->xnotify_payload.result.signed_val);
                                    NotifyJava_PlaybackPosChange (streaming_state_ptr,STREAM_PLAYBACK_EOF, new_position);
                                }
                                ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_REACHED_END,
                                        streaming_state_ptr->decoder.stream_type, 0, new_position);
                            }
                            break;

                    case E_XPVR_NOTIFY_OFFSET:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_OFFSET notified for xconn = %ld ",xconnection));
                            /*ULive00259316 */
                            if(ENGAPIStatesGetApplicationType() == A_ITV)
                            {
                                APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTYFY_POSITION,&(params->xnotify_payload.result.signed_val));
                            }
                            else
                            {
                                new_position = STREAM_AdjustPlayPosition (xconnection, params->xnotify_payload.result.signed_val);
                                NotifyJava_PlaybackPosChange (streaming_state_ptr,STREAM_PLAYBACK_CURR, new_position);
                            }
                            ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_OFFSET,
                                    streaming_state_ptr->decoder.stream_type, 0, new_position);
                            break;

                    case E_XPVR_NOTIFY_OFFSET_REACHED:
                            HandleNotifyOffsetReachedEvent(params->xnotify_payload.result.unsigned_val,xconnection,
                                params->xnotify_payload.reason,streaming_state_ptr);
                            break;

                    case E_XPVR_NOTIFY_SPEED:
                            EPGE_DBG(("STREAMSTATE_Handler: E_XPVR_NOTIFY_SPEED notified "));
                            if(params->xnotify_payload.result.signed_val !=0)
                            {
                                streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_CURR;
                            }
                            /*ULive00259316 */
                            if(ENGAPIStatesGetApplicationType() == A_ITV)
                            {
                                APPMGRInvokeOperation(APPMGR_CB_IXTV_NOTIFY_SPEED,&(params->xnotify_payload.result.signed_val));
                            }
                            else
                            {
                                NotifyJava_StreamSpeedChange (streaming_state_ptr,streaming_state_ptr->decoder.stream_type, params->xnotify_payload.result.signed_val);
                            }
                            ENGAPIStreamStateNotifyAVTChange(params->context_id,E_XPVR_NOTIFY_SPEED,
                                    streaming_state_ptr->decoder.stream_type, params->xnotify_payload.result.signed_val, 0);
                            break;

                    case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
                            {
                                if ((CLIENT_IsParentalRatingNotHandledByCA() == TRUE) &&
                                    (CLIENT_IsParentalCheckingReqdInEventChange() == TRUE))
                                {
                                    PL_PARENTAL_EVENT   parental_payload = {(PARENTAL_EVENT)0,{0}};

                                    xstatus = XPVR_GetProgramId(xconnection, (XPROGRAM_ID*)&(parental_payload.evt_ref.loc.xtv_prog_id));
                                if ((xstatus == XSTATUS_OK) && (streaming_state_ptr->decoder.loc.loc.xtv_prog_id != parental_payload.evt_ref.loc.xtv_prog_id))
                                    {
                                        parental_payload.event              = PARENTAL_EVENT_EIT_PF_CHANGE;
                                        parental_payload.evt_ref.loc_type   = LOCATOR_TYPE_XTV_EVENT;
                                        parental_payload.private_data = (TAG)(ULONG)context_id;
                                        EPGE_DBG(("STREAMSTATE_Handler:E_XPVR_NOTIFY_REACHED_NEW_EVENT: Evt_Loc[xprog_id %d:]", parental_payload.evt_ref.loc.xtv_prog_id));

                                        VIDEOGUARD_HandleParentalRatingEvent(&parental_payload);
                                        streaming_state_ptr->decoder.loc.loc.xtv_prog_id = parental_payload.evt_ref.loc.xtv_prog_id;
                                        SetDecoderLocatorToLPS(streaming_state_ptr);
                                    }
                                }
                                new_position = STREAM_AdjustPlayPosition (xconnection, params->xnotify_payload.result.signed_val);
                                NotifyJava_PlaybackPosChange (streaming_state_ptr,STREAM_PLAYBACK_REACHED_NEW_EVENT, new_position);
                            }
                            break;

                    case E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED:
                            EPGE_DBG(("STREAM_Handler: E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED notified for xconn = %ld ",xconnection));
                            NotifyJava_PlaybackPosChange (streaming_state_ptr,STREAM_PLAYBACK_SERVER_BUFFER_DEPTH_EXPIRED, 0);
                            break;

#ifdef FEATURE_CONTENT_PREDICTION
                    case E_XPVR_NOTIFY_END_LIVE:
                            if( (TRUE == PREDICTION_IsPredictionContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id)))
                            {
                                /* Note: This event is notified when RCM snatches resources from Prediction job for processing any other jobs
                                         and it need not be notified to Application. */
                                PREDICTION_EndLive((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                            }
                            break;
#endif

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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        }
        if (streaming_state_ptr != NULL )
        {
            transition_type = streaming_state_ptr->transition_data.type;
        }
        STREAM_MODULE_UNLOCK;

        return  transition_type;
    }

TRANSITION_STATE
    STREAMSTATE_GetTransitonState(CONTEXT_ID context_id)
    {
        TRANSITION_STATE transition_state = TRANSITION_STATE_NONE;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        if (NULL != streaming_state_ptr)
            transition_state = streaming_state_ptr->transition_data.state;
        STREAM_MODULE_UNLOCK;

        return transition_state;
    }

STREAM_TYPE  STREAMSTATE_GetPendingStreamType(void)
    {
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        STREAM_TYPE type = STREAM_TYPE_NONE;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;
        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        }
        if ( NULL != streaming_state_ptr)
        {
            type = streaming_state_ptr->transition_data.action.type;
        }
        STREAM_MODULE_UNLOCK;

        return type;
    }

BOOLEAN
    STREAMSTATE_IsStreamTypeNONE(CONTEXT_ID context_id)
    {
        BOOLEAN stream_type_none = FALSE;
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;
         streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        if ( NULL != streaming_state_ptr )
        {
            /* CQ762335: Stream state also needs to be checked along with stream type.*/
            if((streaming_state_ptr->decoder.stream_type  ==  STREAM_TYPE_NONE) ||
                (streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPED) ||
                (streaming_state_ptr->decoder.stream_state == STREAM_STATE_START_FAILED))
            {
                stream_type_none = TRUE;
            }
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

        STREAM_MODULE_LOCK;

        xstatus = ENGAPIStreamStateGetServiceLocator(rbXconn,&service_loc);

        if(xstatus == XSTATUS_OK)
        {
            STREAMING_STATE *streaming_state_ptr = NULL;
            streaming_state_ptr = GetStreamStateReferenceFromXconn(rbXconn);
            if ( NULL != streaming_state_ptr )
            {
                streaming_state_ptr->decoder.loc.loc.srv_ref = service_loc.loc.srv_ref;
                streaming_state_ptr->decoder.stream_type = STREAM_TYPE_LIVE;
            }
            SetDecoderLocatorToLPS(streaming_state_ptr);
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG((" STREAMSTATE_GetCurrentDecoderServiceLocatorEx"));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        if ((current_service_locator !=NULL) && (NULL != streaming_state_ptr) &&(IS_STREAM_ACTIVE(streaming_state_ptr)))
        {
            if (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_PLAYBACK)
            {
                xtv_event_locator.loc.xtv_prog_id = streaming_state_ptr->decoder.loc.loc.xtv_prog_id;
                xtv_event_locator.origin_type = streaming_state_ptr->decoder.loc.origin_type;

                /* For MRDVR cached event will be retrieved */
                xstatus = ENGAPIXtvEimGetXTVEventServiceInfo(&xtv_event_locator,&serv_info);
                if (xstatus == XSTATUS_OK)
                {
                    current_service_locator->loc.srv_ref    = serv_info.serv_ref;
                }
            }
            else if ( (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) ||
                    (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_REVIEWBUFFER))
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
            else if ((streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE)
                    || (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_HTTP_PLAYBACK))
            {
                current_service_locator->loc.srv_ref            = streaming_state_ptr->decoder.loc.loc.srv_ref;
                xstatus = XSTATUS_OK;
            }
            current_service_locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
            current_service_locator->extra_info.cache_info  = streaming_state_ptr->decoder.loc.extra_info.cache_info;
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        EPGE_ENTRY_DBG((" STREAMSTATE_GetCurrentLiveLocatorEx"));

        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if (NULL != streaming_state_ptr )
        {
            xconnection = streaming_state_ptr->decoder.xconn;
            if((current_live_locator != NULL) && IS_STREAM_ACTIVE(streaming_state_ptr))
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
        STREAMING_STATE *streaming_state_ptr = NULL;

        STREAM_MODULE_LOCK;

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        }
        if ( NULL != streaming_state_ptr )
        {
            zap_mode = ( (streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP) ? TRUE : FALSE);
        }
        STREAM_MODULE_UNLOCK;

        return zap_mode;
    }

XSTATUS
    STREAMSTATE_TriggerLastStreamSpeedChangeStatus(void)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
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
                xstatus = XPVR_GetSpeed(xconnection, &cur_speed);
                if (xstatus == XSTATUS_OK)
                {
                    streamSpeedChangeCallback(stream_type, cur_speed);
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
#ifdef FEATURE_USB_CAM
       f_streaming_state[streaming_state_index].decoder.is_decoding_via_cam = FALSE;
       f_streaming_state[streaming_state_index].transition_data.action.is_decoding_via_cam = FALSE;
#endif
#ifdef FEATURE_CONTENT_STREAMING
        f_streaming_state[streaming_state_index].decoder.uplayer_data.session_handle = ILLEGAL_SESSION_HANDLE;
#endif /* FEATURE_CONTENT_STREAMING */
        f_streaming_state[streaming_state_index].transition_data.action.md_req_status = METADATA_REQ_STATUS_NONE;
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
#if defined (FEATURE_UNIFIED_PROFILE_SUPPORT)
    USHORT installation_mode = INVALID_MODE;
#endif

#if ((defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST))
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
        /* To check if the tuned service is a OTT service by checking delivery_sub_type*/
            if((serv_info.hybrid_serv_info.delivery_sub_type) == SERVICE_DEL_SUB_TYPE_ABR)
            {
                is_tune_to_ip = TRUE;
            }
        }
#endif
    }
    EPGE_DBG(("ISTunedToIPService: is_tune_to_ip = %d",is_tune_to_ip));

    STREAM_MODULE_UNLOCK;
#endif /*(defined FEATURE_IP_ABR_STREAMING) && (defined FEATURE_HYBRID_SERVICE_LIST)*/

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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    if ((NULL != xlocator) && (CONTEXT_ID_INVALID != context_id))
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if (NULL != streaming_state_ptr)
        {
            memcpy(xlocator, &(streaming_state_ptr->decoder.context_info.destination_locator), sizeof(XLOCATOR));
            status = OK;
        }
    }

    STREAM_MODULE_UNLOCK;

    return status;
}

STATUS STREAMSTATE_GetContentDeliveryType(_in_ CONTEXT_ID context_id, _out_ ULONG *content_delivery_type)
{
    STATUS status = ERROR;

#ifdef FEATURE_DATA_RETRIEVER
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_ENTRY_DBG(("STREAMSTATE_GetContentDeliveryType"));

    if (NULL != content_delivery_type)
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if (NULL != streaming_state_ptr)
        {
            *content_delivery_type = streaming_state_ptr->decoder.content_delivery_type;
            EPGE_DBG(("STREAMSTATE_GetContentDeliveryType content_delivery_type:%d", *content_delivery_type));
            status = OK;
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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

    if (NULL != streaming_state_ptr)
        session_handle = streaming_state_ptr->decoder.cur_session_handle;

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

    EPGE_ENTRY_DBG(("STREAMSTATE_CoreEventHandler: event = %d", event));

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
    STREAMING_STATE *streaming_state_ptr = NULL;

    streaming_state_ptr = GetStreamStateReferenceFromContextID(payload->context);

    if (NULL != streaming_state_ptr)
    {
        if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == streaming_state_ptr->transition_data.action.type)
        {
            EPGE_DBG(("STREAMSTATE_HandleRBfailure: stream state change due to reason_code[%d]", payload->reason));
            if (XSTATUS_DISK_FULL == payload->reason)
            {
                reason_code = ERROR_REASON_CODE_DISK_FULL;
            }
            /*NotifyEPG as error type*/
            NotifyJava_StreamStateChange (STREAM_TYPE_REVIEWBUFFER_PLAYBACK,
                        STREAM_STATE_START_FAILED, reason_code, streaming_state_ptr,TRUE);
            /*Reset streamstates*/
            memset(&streaming_state_ptr->transition_data.action, '\0', sizeof(TRANSITION_PARAMS));
            streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
            streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
            streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
            streaming_state_ptr->transition_data.action.type = STREAM_TYPE_NONE;
            ResetVideoStopMode(streaming_state_ptr);
        }
    }
}

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
XSTATUS STREAMSTATE_HandleTune(SERVICE_REF *srv_ref)
{
    EPGE_TUNE_PARAM tune_param_dl = {{0},0};

    EPGE_DBG(("STREAMSTATE_LiveTune"));
    tune_param_dl.force_tune = TRUE;
    tune_param_dl.locator.loc_type =LOCATOR_TYPE_DVB_SERVICE;
    tune_param_dl.locator.loc.srv_ref.service_id = srv_ref->service_id;
    tune_param_dl.locator.loc.srv_ref.transport_stream_id = srv_ref->transport_stream_id;
    tune_param_dl.locator.loc.srv_ref.original_network_id = srv_ref->original_network_id;
    tune_param_dl.is_conversion_required = FALSE;

    ENGAPIContextGetPrimaryContextID(&(tune_param_dl.context_id));

    return ENGAPIStreamStateLiveTuneEx(&tune_param_dl);
}
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
/********************* Static methods   ***********************/
static void HandleTimeStamp(_in_ TUNE_STATE *tune_state,_in_ ULONG ticks, _in_ STREAMING_STATE * streaming_state_ptr)
{
    if((*tune_state == TUNE_STATE_PENDING) ||
       (*tune_state == TUNE_STATE_SKIPPED) ||
       (*tune_state == TUNE_STATE_INITIATED))
        {
          streaming_state_ptr->zapping_state.time_stamp = ticks;
        }
}

static XSTATUS HandleChannelZap(_in_ BOOLEAN same_service,
                                _out_ BOOLEAN * is_fast_zap_tune,
                                _out_ ULONG * ticks,
                                _in_out_ EPGE_TUNE_PARAM * tune_param)
{
    ULONG           fast_zap_duration       = 0;
    USHORT          convert_to_osticks      = 0;
    XSTATUS         xstatus                 = XSTATUS_ERROR;
    ULONG           os_ticks       = 0;
    STATUS          status                  = ERROR;
    BOOLEAN is_primary = FALSE;
    STREAMING_STATE* streaming_state_ptr = NULL;

    streaming_state_ptr = GetStreamStateReferenceFromContextID(tune_param->context_id);

    if (NULL != streaming_state_ptr)
    {
        /* Currently fast channel zap is handked only for primary context */
        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);
    }

    if((OK == status) && (TRUE == is_primary) && (NULL != tune_param) &&
        ((streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP) || (! same_service)))
    {
        APIGetOSTime(&os_ticks);
        /* Time stamp difference between 2 channel change to enter the fast zap mode in OS ticks */
        convert_to_osticks = NUMBER_OF_MILLISECONDS_PER_OS_TICK;
        if(convert_to_osticks != 0)
        {
            fast_zap_duration = (CLIENT_DefaultFastZapTimeDuration()/convert_to_osticks);
        }

        EPGE_DBG(("HandleChannelZap: Time stamp diff with previous channel change = [%ld]", \
                                (os_ticks - streaming_state_ptr->zapping_state.time_stamp)));
        switch(streaming_state_ptr->zapping_state.mode)
        {
            case CHANNEL_ZAP_MODE_NONE:
                streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
                break;

            case CHANNEL_ZAP_MODE_WATCH:
                if((os_ticks - streaming_state_ptr->zapping_state.time_stamp) <  fast_zap_duration)
                {
                    streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_FAST_ZAP;
                    /*STB entered Fast Zap Mode so stop the AV Decoding*/
                    if(CLIENT_IsBlackScreenOnFastZapSupported() == TRUE)
                    {
                        STREAM_HideAVComponents((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                                                AV_BLOCK_REQ_MODULE_STREAM, TRUE);
                    }
                }
                break;

            case CHANNEL_ZAP_MODE_FAST_ZAP_TIMEOUT:
                /* Tune is requested from fast zap mode time out */
                EPGE_DBG(("HandleChannelZap: Live tune is in fast channel zap timeout mode"));
                *is_fast_zap_tune = TRUE;
                streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
                /*STB came out of Fast Zap Mode so start the AV Decoding*/
                if(CLIENT_IsBlackScreenOnFastZapSupported() == TRUE)
                {
                        STREAM_HideAVComponents((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                    AV_BLOCK_REQ_MODULE_STREAM, FALSE);
                }
                break;

            default:
                break;
        } /* End Switch */

        if(streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP)
        {
            if ((ENGAPIStatesGetApplicationType() == A_ITV)&&
                (CLIENT_IsFastChannelZapInInteractiveEnabled() == FALSE))
            {
                EPGE_DBG(("HandleChannelZap: fast channel mode is rest in iAPP case"));
                streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
            }
            else
            {
                EPGE_DBG(("HandleChannelZap: Live tune is in fast channel mode"));
                memcpy(&(streaming_state_ptr->zapping_state.locator), &tune_param->locator, sizeof(LOCATOR));
                SET_MP_SESSION_HANDLE(streaming_state_ptr->zapping_state.session_handle = tune_param->session_handle);
                /* Start the timer or restart the timer if already running for a duration of CLIENT_DefaultFastZapTimerDelay() */
                StartLiveTuneTimer(streaming_state_ptr);
                if((streaming_state_ptr->transition_data.state == TRANSITION_STATE_NONE) ||
                  (streaming_state_ptr->transition_data.state == TRANSITION_STATE_PROGRESS))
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
    } /* End if(streaming_state_ptr->zapping_state.mode == CHANNEL_ZAP_MODE_FAST_ZAP || ! same_service) */

#ifdef FEATURE_CONTENT_PREDICTION
    else if((OK == status) && (NULL != tune_param) && (PREDICTION_IsPredictionContext(tune_param->context_id)))
    {
        streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_WATCH;
    }
#endif

    return xstatus;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
/*Live pause state means play back of review buffer*/
static XSTATUS
    StartReviewBufferPlayBack(_in_ XLONG speed, _in_ XPOSITION_OFFSET position_origin, _in_ XLONG position, _in_ STREAMING_STATE *streaming_state_ptr)
    {
        XSTATUS    xstatus = XSTATUS_ERROR;
        TUNE_STATE  tune_state = TUNE_STATE_NONE;

        EPGE_ENTRY_DBG(("StartReviewBufferPlayBack"));

        if ((NULL != streaming_state_ptr) &&
            (IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP) == FALSE))
        {
            if(VALID_SPEED(speed) && IS_LIVE_RUNNING(streaming_state_ptr))
            {
                streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id = streaming_state_ptr->decoder.loc.loc.srv_ref.service_id;
                streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id = streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id;
                streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id = streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id;

                streaming_state_ptr->transition_data.action.type  = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
                streaming_state_ptr->transition_data.action.speed = speed;
                streaming_state_ptr->transition_data.action.position_origin= position_origin;
                streaming_state_ptr->transition_data.action.position = position;
#ifdef FEATURE_BISS
                BISS_ClearBissDecodingServiceState();
#endif /* FEATURE_BISS */
                xstatus = HandleTransition (streaming_state_ptr,&tune_state);
                if(xstatus == XSTATUS_ASYNCHRONOUS)
                {
                    xstatus = XSTATUS_OK;
                }
            }
        }
        EPGE_EXIT_DBG((" StartReviewBufferPlayBack"));
        return xstatus;
    }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

/* used to perform stream transitions whenever channel tuning or performing playback */
static XSTATUS HandleTransition(_in_ STREAMING_STATE *streaming_state_ptr, _out_ TUNE_STATE *tune_state)
{
    XSTATUS  xstatus = XSTATUS_OK;
    SERVICE_REF service_ref = {0};
    DVB_EVENT_REF event_ref = {0};
    XBOOL p_valid_event_id = XTRUE;
    BOOLEAN is_same_service = FALSE;
    RB_STATES rb_state = RB_STATE_NONE;
    XLOCATOR xlocator = {{{0}}};
    BOOLEAN is_primary = FALSE;

    EPGE_ENTRY_DBG(("HandleTransition"));

    if (NULL != streaming_state_ptr)
    {
        DumpCurrentStreamState(streaming_state_ptr);
        if ((OK == ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary))
                        && (TRUE == is_primary))
        {
            EPGE_DBG(("HandleTransition for Primary Context "));
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            rb_state = XTVREVIEWBUFFER_GetRBSTATE();
            XTVREVIEWBUFFER_GetRBXLocator(&xlocator);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        }

        EPGE_DBG(("rb_state = %d\n", rb_state));

        /* ULive00983068: transition type needs to be updated irrespecitve of whether stream request is processed
                  or kept pending */
        if ((streaming_state_ptr->transition_data.action.type == STREAM_TYPE_LIVE) &&
            (rb_state  ==  RB_STATE_STARTED))
        {
            if (APIXLocatorReadEvent((const XLOCATOR*)&xlocator,&p_valid_event_id,&event_ref) == XSTATUS_OK)
            {
                service_ref.service_id = event_ref.service_id;
                service_ref.original_network_id = event_ref.original_network_id;
                service_ref.transport_stream_id = event_ref.transport_stream_id;

                is_same_service = APPBASE_CompareDVBServiceRef(&service_ref, &streaming_state_ptr->transition_data.action.loc.loc.srv_ref);
            }
        }
        EPGE_DBG(("is_same_service = %d\n", is_same_service));

        UpdateCurrentTransitionType(streaming_state_ptr, is_same_service);

        if (IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_METADATA))
        {
            /*Based on metadata  pending state , destroy previous DR request, if any and clear metadata pending bit*/
#ifdef FEATURE_DATA_RETRIEVER
            DestroyPlaybackDRRequest(streaming_state_ptr);
#endif
        }

        /* CQ762335: Check if there is any stream transition ongoing.
           If so, the new stream request will be kept pending till then */
        if(IS_STREAM_TRANSITION_PENDING(streaming_state_ptr) || rb_state  ==  RB_STATE_STOP_REQUESTED)
        {
            if(rb_state  ==  RB_STATE_STOP_REQUESTED)
            {
                SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP);
            }
            /* In case of MRDVR or ABR VOD playback, extra data needs to be fetched from MDM so creating
                        DR request.Since fetch metadata is asynchronous  so setting metadata pending state
                        TRANSITION_PENDING_MASK_METADATA. */
            if ((streaming_state_ptr->transition_data.action.type ==
                                STREAM_TYPE_PLAYBACK) &&(IsNetworkPlayback(streaming_state_ptr)))
            {
#ifdef FEATURE_DATA_RETRIEVER
                xstatus = PrepareForNWPlayback(streaming_state_ptr);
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
	        if ((streaming_state_ptr->transition_data.type != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE) &&
	            (streaming_state_ptr->transition_data.type != TRANSITION_TYPE_LIVE_TO_RBPLAYBACK))
            {
                STREAM_ResetAVBlockingModulesMask((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
            }

            /* CQ762335: Check for current stream state along with current stream type */
            if(IS_PLAYBACK_RUNNING(streaming_state_ptr) || IS_RB_PLAYBACK_RUNNING(streaming_state_ptr))
            {
                /* Transitioning from live pause or playback running */
                xstatus = HandleTransitionFromPlayBackOrRBPB(streaming_state_ptr->decoder.xconn,streaming_state_ptr,
                is_same_service);
            }
            else if(IS_LIVE_RUNNING(streaming_state_ptr))
            {
                EPGE_DBG(("IS_LIVE_RUNNING() = %d\n", IS_LIVE_RUNNING(streaming_state_ptr)));
                /* Transition from live running */
                xstatus = HandleTransitionfromLive(streaming_state_ptr->decoder.xconn,streaming_state_ptr,
                    &streaming_state_ptr->transition_data.action);
                /* RB can fail with XSTATUS_TUNER_CONFLICT, in a scenario where a Live Pause is attempted with a Time Based Recording.
                This will occur when FEATURE_TBR_AND_LIVE_WITH_SAME_TUNER is on */
            }
            else if(STREAMSTATE_IsStreamTypeNONE((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id))
            {
                /*During the first live tune bootup when the tranistion is none to live then RB state needs to be intialized to start the RB after live tune */
                xstatus = HandleTransitionfromNone(is_primary, streaming_state_ptr);
            }

            /* CQ 2396725. */
            if ((xstatus != XSTATUS_ERROR) && (streaming_state_ptr->decoder.is_decoding_via_cam == FALSE))
            {
                 /* Set Transition Pending Mask as per Transition Type */
                SetTransitionRules(streaming_state_ptr,is_primary);
            }

            if ((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
            {
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
            SWITCHBACK_HandleTransition((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                            streaming_state_ptr->transition_data.action.type);
#endif

#ifdef FEATURE_DSMCC_TP_SERV_LIST_ACQUISITION
            TPSVCACQ_HandleStreamTransition(streaming_state_ptr->transition_data.action.type);
#endif
            }

            /*Preparing for DR request, if requested playback is network playback. i.e. MRDVR or ABR VOD*/
            if ((streaming_state_ptr->transition_data.action.type == STREAM_TYPE_PLAYBACK) && (IsNetworkPlayback(streaming_state_ptr)))
            {
#ifdef FEATURE_DATA_RETRIEVER
                xstatus |= PrepareForNWPlayback(streaming_state_ptr);
#endif
            }

            if(XSTATUS_OK == xstatus)
            {
                 EPGE_DBG((" HandleTransition: XSTATUS_OK , for Stream type = %u",streaming_state_ptr->decoder.stream_type));
                streaming_state_ptr->transition_data.state = TRANSITION_STATE_PROGRESS;
                streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
                xstatus = ProcessPendingAction(FALSE, streaming_state_ptr);
                 if(XSTATUS_OK == xstatus)
                 {
                    *tune_state = TUNE_STATE_INITIATED;
                 }
            }
            else if (XSTATUS_ASYNCHRONOUS == xstatus)
            {
                 EPGE_DBG((" HandleTransition: XSTATUS_ASYNCHRONOUS, for Stream type = %u",streaming_state_ptr->decoder.stream_type));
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
    return xstatus;
}

static XSTATUS HandleTransitionfromLive(_in_ XCONNECTION xconnection,_in_ STREAMING_STATE *streaming_state_ptr,
    _in_ TRANSITION_PARAMS *action)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG hdd_status = 0;
    BOOLEAN is_primary = FALSE;
    STATUS status = ERROR;

    EPGE_DBG(("action->type = %d\n", action->type));

    switch(action->type)
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
            /* DON'T stop live - that is done in XPVR_StartPlayReviewBuffer */
            xstatus = XTVREVIEWBUFFER_HandleTranstion( streaming_state_ptr->transition_data.type);
            if((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
            {
                ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_FREEZE);
            }
            break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        /* transitioning to live */
        case STREAM_TYPE_LIVE:
            /* stop the review buffer */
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
            status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);
            if ((xstatus == OK) && (OK == status) && (TRUE == is_primary))
            {
                if (hdd_status != DEVICEINFO_DISK_STATE_FAILED)
                {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                    xstatus = XTVREVIEWBUFFER_HandleTranstion( streaming_state_ptr->transition_data.type);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                }
                else
                {
                    xstatus = OK;
                }
            }
            ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_DEFAULT);
            if(streaming_state_ptr->decoder.is_decoding_via_cam == TRUE)
            {
                xstatus = XPVR_StopLiveViewing(streaming_state_ptr->decoder.xconn);
                if(xstatus == XSTATUS_OK)
                {
                    SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_USB_CAM_LIVE);
                    xstatus = XSTATUS_ASYNCHRONOUS;
                }
            }
            EPGE_DBG(("HandleTransitionfromLive: STREAM_TYPE_LIVE, return status = %u",xstatus));
            break;

        /* transitioning to playback */
        case STREAM_TYPE_PLAYBACK:
#ifdef BLOCKED_PLAYBACK_FIX
                /* While transition from blocked live to PB, start video decoding
                should be called on the present live if decoding is stopped */
                BLOCKED_HideAVComponents((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, FALSE, FALSE);
#endif /* BLOCKED_PLAYBACK_FIX */
            /*CQ#120686 - Live pause stopping confirmation screen displayed if tried to playback the recording events */
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
                xstatus = XTVREVIEWBUFFER_HandleTranstion( streaming_state_ptr->transition_data.type);
#else
                xstatus = XSTATUS_OK;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
                ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_DEFAULT);
                xstatus |= XPVR_StopLiveViewing (streaming_state_ptr->decoder.xconn);
                if(xstatus == XSTATUS_OK)
                {
                    /* CQ762335: Live stop is considered to be synchronous */
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
                }
                else if(xstatus == XSTATUS_ASYNCHRONOUS)
                {
                    /* CQ762335: Live stop consider to be asynchronous, as RB stop is still pending */
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
                }
                else
                {
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                    EPGE_FATAL_DBG(("HandleTransitionfromLive : Stream failed to stop"));
                }
                EPGE_DBG(("HandleTransitionfromLive: STREAM_TYPE_PLAYBACK, return status = %u",xstatus));
                break;

        default:
                break;

    }
    return xstatus;
}

static XSTATUS HandleTransitionFromPlayBackOrRBPB(_in_ XCONNECTION xconnection,_in_ STREAMING_STATE *streaming_state_ptr,
            _in_ BOOLEAN is_same_service)
{
    XSTATUS         xstatus             = XSTATUS_OK;
    XSTOP_MODE      stop_mode           = XSTOP_MODE_DEFAULT;

    EPGE_ENTRY_DBG(("HandleTransitionFromPlayBackOrRBPB: BEGIN"));

    /* Transitioning to live and the requested service reference is different
       from the review buffer therefore stop the review buffer.  */
    if (streaming_state_ptr->transition_data.action.is_stop_mode_overriden == TRUE)
    {
        stop_mode = streaming_state_ptr->transition_data.action.stop_mode;
        ResetVideoStopMode(streaming_state_ptr);
    }
    else
    {
        stop_mode = (is_same_service == XTRUE)? XSTOP_MODE_FREEZE:XSTOP_MODE_DEFAULT;
    }

#ifdef ENABLE_MR_DVR_CLIENT
    UpdateLastViewedPosition(streaming_state_ptr,0);
#endif

    xstatus = XPVR_StopPlay(xconnection, stop_mode);

    /*ULive02084198 - if playback was already stopped/Not running, XTV will return PVR_ERR_NOT_RUNNING,
                   which can be treated as XPVR_StopPlay success and further processing can be done*/
    if ((xstatus == XSTATUS_OK) || (xstatus == PVR_ERR_NOT_RUNNING))
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        xstatus = XTVREVIEWBUFFER_HandleTranstion(streaming_state_ptr->transition_data.type);
#endif /*  EPGENGINE_CONFIG_ENABLE_RB_SUPPORT*/
        EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: Playback stopped "));
        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
        EnableWatermarkingContent(streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
        xstatus = XSTATUS_ASYNCHRONOUS;
    }
    else
    {
        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
        EPGE_FATAL_DBG(("HandleTransitionFromPlayBackOrRBPB : Stream failed to stop"));
    }

    EPGE_DBG(("HandleTransitionFromPlayBackOrRBPB: Return status = %u",xstatus));
    return xstatus;
}

static XSTATUS HandleTransitionfromNone(_in_ BOOLEAN is_primary, _in_ STREAMING_STATE *streaming_state_ptr)
{
    XSTATUS xstatus = XSTATUS_OK;
    ULONG   hdd_status = 0;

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

    switch(streaming_state_ptr->transition_data.type)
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

static void HandleServiceOverrideLanguageInfo(STREAMING_STATE *streaming_state_ptr)
{
    SERVICE_REF                 serv_ref = {0};

    if((streaming_state_ptr->transition_data.action.type == STREAM_TYPE_LIVE)
        || (streaming_state_ptr->transition_data.action.type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) ||
            (streaming_state_ptr->transition_data.action.type == STREAM_TYPE_PLAYBACK))
    {
        if((streaming_state_ptr->transition_data.action.type == STREAM_TYPE_LIVE) ||
            (streaming_state_ptr->transition_data.action.type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
        {
            serv_ref = streaming_state_ptr->transition_data.action.loc.loc.srv_ref;
            EPGE_DBG(("HandleServiceOverrideLanguageInfo :serv_ref = %u:%u:%u",serv_ref.service_id,serv_ref.transport_stream_id,serv_ref.original_network_id));
        }
        STREAM_HandleServiceOverrideLanguageInfo(streaming_state_ptr->decoder.xconn, &(serv_ref));
    }
}

static XSTATUS SetLiveConfigToXtvAndStartLive(_in_ XLOCATOR *src_locator, _in_ STREAMING_STATE *streaming_state_ptr, _out_ XCONNECTION *xconnection)
{
    XSTATUS                     xstatus = XSTATUS_ERROR;
    XPVR_LIVE_PARAMS_HANDLE live_params_handle = XPVR_LIVE_PARAMS_HANDLE_ILLEGAL;
    SERVICE_TYPE        service_type                = 0;
    XDECODER_TYPE decoder_type = XDECODER_TYPE_DEFAULT;
    SERVICE_COMP_TYPE component_type = SERVICE_COMP_TYPE_NONE;

    xstatus = XPVR_LiveParamsCreate(&live_params_handle);
    if (XSTATUS_OK == xstatus)
    {
        xstatus |= XPVR_LiveParamsSetAction(live_params_handle,
            F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_RUN);
        xstatus |= XPVR_LiveParamsSetStrategy(live_params_handle,
            F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION);
        xstatus |= XPVR_LiveParamsSetPriority(live_params_handle, E_XPRIORITY_MID);

        /*Before Setting check for mask whether postion and offset type is being set or not*/
        if (streaming_state_ptr->transition_data.action.position_mask == OFFSET_VALUE_MASK)
        {
            xstatus |= XPVR_LiveParamsSetPosition(live_params_handle,
                streaming_state_ptr->transition_data.action.position_origin,
                streaming_state_ptr->transition_data.action.position);
        }
#if defined (FEATURE_CONTENT_PREDICTION) || defined (FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING) || defined (FEATURE_USB_CAM)
        /* Set Live type ie MAIN/PIP/FCZ before live tune */
        xstatus |= XPVR_LiveParamsSetLiveType(live_params_handle,(XLONG)streaming_state_ptr->transition_data.action.live_type);
#endif
        /* Check the service and Component type for 4K Channel */
        if((OK == APIServiceType(&streaming_state_ptr->transition_data.action.loc.loc.srv_ref,&service_type)) &&
            (OK == ENGAPIDvbSimGetStreamCompType(&streaming_state_ptr->transition_data.action.loc, NULL, &component_type)))
        {
            if ((service_type == SRVC_TYPE_HEVC_DIGITAL_TV &&
                 component_type == SERVICE_COMP_TYPE_HEVC_UHD_VIDEO) ||
                (service_type == SRVC_TYPE_HEVC_HDR_DIGITAL_TV &&
                 (component_type == SERVICE_COMP_TYPE_HEVC_UHD_HDR_HLG_100_FPS_VIDEO ||
                  component_type == SERVICE_COMP_TYPE_HEVC_UHD_HDR_HLG_120_FPS_VIDEO ||
                  component_type == SERVICE_COMP_TYPE_HEVC_UHD_HDR_PQ_120_FPS_VIDEO ||
                  component_type == SERVICE_COMP_TYPE_HEVC_UHD_HDR_PQ_60_FPS_VIDEO)))
            {
                decoder_type = XDECODER_TYPE_4K;
                xstatus = XPVR_LiveParamsSetDecoderType(live_params_handle,decoder_type);
            }
        }
        if (xstatus == XSTATUS_OK)
        {
            EPGE_CHANNEL_CHANGE_DBG((" CCA: SetLiveConfigToXtvAndStartLive: Calling XPVR_StartLiveEx()"));
            EPGE_DBG((" SetLiveConfigToXtvAndStartLive: Calling XPVR_StartLiveEx()"));
            xstatus = XPVR_StartLiveEx(src_locator, &streaming_state_ptr->decoder.context_info.destination_locator,
                live_params_handle, xconnection);
            EPGE_DBG(("XPVR_StartLiveEx return status = %d & new xconnection = %ld ",xstatus,*xconnection));
            EPGE_CHANNEL_CHANGE_DBG((" CCA: XPVR_StartLiveEx return status = %d & new xconnection = %ld ",xstatus,*xconnection));

#ifdef FEATURE_AMS
            if ((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
            {
                StartAMSLiveTuneInfoTimer();
            }
#endif /*FEATURE_AMS*/

        }
        XPVR_LiveParamsDestroy(live_params_handle);
    }
    EPGE_DBG((" SetLiveConfigToXtvAndStartLive: return status [%d]", xstatus));
    return xstatus;
}

static XSTATUS ProcessPendingAction (_in_ BOOLEAN notify_app, _in_ STREAMING_STATE *streaming_state_ptr)
{
    XSTATUS                     xstatus = XSTATUS_ERROR;
    XLOCATOR                    src_locator = {{{0}}};
    XCONNECTION                 xconnection = XCONNECTION_INVALID;
    PL_BLOCKED_EVENT            blocked_event_payload = {{0}};
    LOCATOR                     locator = {0};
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
    BOOLEAN is_tune_handled_by_prediction = FALSE;
#ifdef FEATURE_CONTENT_PREDICTION
    CONTEXT context = {0};
#endif
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE)
    LOCATOR decoder_locator = {0};
#endif

    EPGE_DBG((" Processing Pending Stream Entry - 0x%x",streaming_state_ptr->transition_data.pending_mask));

    if (streaming_state_ptr->transition_data.state == TRANSITION_STATE_PROGRESS)
    {
            if ( OK == ENGAPIContextGetPrimaryContextID(&primary_context_id))
            {
                if ((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id == primary_context_id)
                {
                    HandleServiceOverrideLanguageInfo(streaming_state_ptr);
                }
            }
            switch (streaming_state_ptr->transition_data.action.type)
            {
            case STREAM_TYPE_LIVE:
                EPGE_DBG((" processing pending stream STREAM_TYPE_LIVE "));
#ifdef FEATURE_CONTENT_PREDICTION
                /* Updated the component context to handle when the */
                /* requested service is already predicted in background */
                xstatus = APIGetContext(streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, CONTEXT_TYPE_COMPONENT, &context);
                if (OK == xstatus)
                {
                    context.component_context.comp_enable = COMPONENT_ENABLED;
                    xstatus = APIUpdateContext(streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &context, CONTEXT_TYPE_COMPONENT);
                }

                EPGE_TUNE_PARAM tune_param = {0};
                tune_param.locator.loc.srv_ref = streaming_state_ptr->transition_data.action.loc.loc.srv_ref;
                tune_param.context_id = streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

                if (streaming_state_ptr->transition_data.action.live_type ==  XPVR_LIVE_TYPE_MAIN)
                {
                    streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
                    if (PREDICTION_HandleLiveTune(&tune_param) == OK)
                    {
                        is_tune_handled_by_prediction = TRUE;
                        xstatus = XSTATUS_OK;
                        if (notify_app == TRUE || streaming_state_ptr->transition_data.action.is_fast_zap_tune  == TRUE)
                        {
                            EPGE_DBG(("ProcessPendingAction: Notifying  TUNE_STATE_INITIATED to EPG"));
                            /* StrStateRef would have been updated by Swap() call. So, update it once again appropriately. */
                            NotifyJava_StreamTuneStateChange (streaming_state_ptr,TUNE_STATE_INITIATED);
                        }
                    }
                }
#endif /* FEATURE_CONTENT_PREDICTION */

                if ((FALSE == is_tune_handled_by_prediction) && (APPBASE_GetSourceLocatorFromServiceRef(&streaming_state_ptr->transition_data.action.loc.loc.srv_ref,
                    &src_locator, FALSE) == XSTATUS_OK))
                {
                    streaming_state_ptr->transition_data.state = TRANSITION_STATE_PROGRESS;
                    EPGE_DBG((" ProcessPendingAction: transition_type = [%d]", streaming_state_ptr->transition_data.type));
                    if(streaming_state_ptr->transition_data.type  != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
                    {
                        blocked_event_payload.service_ref = streaming_state_ptr->transition_data.action.loc.loc.srv_ref;
                        blocked_event_payload.before_tune = TRUE;
                        blocked_event_payload.cache_info = streaming_state_ptr->transition_data.action.loc.extra_info.cache_info;
                        blocked_event_payload.private_data = (TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
                        BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE, &blocked_event_payload);
                    }
#ifdef FEATURE_HEP_BILL_ON_VIEW
                    view_report_pb_data.context_id =
                       (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
                    BILLONVIEW_HandleStreamTransition(STREAM_TYPE_LIVE, &view_report_pb_data);
#endif
                    xstatus = SetLiveConfigToXtvAndStartLive(&src_locator, streaming_state_ptr, &xconnection );
                    EPGE_DBG((" ProcessPendingAction: SetLiveConfigToXtvAndStartLive status [%d] xconnection [%d]",
                        xstatus, xconnection));

#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE) || defined(FEATURE_AUTO_FAVOURITES)

                    STATISTICS_ENGINE_HandleChannelChange(&streaming_state_ptr->transition_data.action.loc.loc.srv_ref);
#endif

                    if ((XSTATUS_OK == xstatus) || (XSTATUS_ASYNCHRONOUS == xstatus))
                    {
                        xstatus = XSTATUS_OK;
#ifdef FEATURE_HYBRID_SERVICE_LIST
                        f_is_first_live_tune_initiated = TRUE;
#endif
                        streaming_state_ptr->decoder.live_type = streaming_state_ptr->transition_data.action.live_type;
                        streaming_state_ptr->decoder.stream_type = STREAM_TYPE_LIVE;
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                        streaming_state_ptr->decoder.xconn = xconnection;
                        streaming_state_ptr->decoder.loc.loc.srv_ref.service_id = streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id;
                        streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id = streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id;
                        streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id = streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id;
                        SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.prev_session_handle = streaming_state_ptr->decoder.cur_session_handle);
                        SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.cur_session_handle = streaming_state_ptr->transition_data.action.session_handle);
                        /*Set the decoder CAM as TRUE*/
                        streaming_state_ptr->decoder.is_decoding_via_cam = streaming_state_ptr->transition_data.action.is_decoding_via_cam;

                        /* CQ279109: If transition is happening from RBPB to Same Live (catchup Live).. no need to call chennel change handler*/
                        if (streaming_state_ptr->transition_data.type  != TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE)
                        {
                            EPGE_DBG(("ProcessPendingAction:Calling SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
                            SYSTEM_RemoveTransientAspectRatioDisplayFormat();
                            streaming_state_ptr->decoder.loc.extra_info.cache_info = streaming_state_ptr->transition_data.action.loc.extra_info.cache_info;
                            SetDecoderLocatorToLPS(streaming_state_ptr);
                            locator.loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                            locator.extra_info.cache_info = streaming_state_ptr->decoder.loc.extra_info.cache_info;
                            VIDEOGUARD_ChannelChangeHandler((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                                                                                         &locator);
                        }
                        else
                        {
                            SetDecoderLocatorToLPS(streaming_state_ptr);
                        }

                        if (notify_app == TRUE || streaming_state_ptr->transition_data.action.is_fast_zap_tune  == TRUE)
                        {
                            EPGE_DBG(("ProcessPendingAction: Notifying  TUNE_STATE_INITIATED to EPG"));
                            NotifyJava_StreamTuneStateChange (streaming_state_ptr,TUNE_STATE_INITIATED);
                        }
                    }
                    else if (TS_NOT_FOUND_IN_NETWORK == xstatus)
                    {
                        /* Clear the current decoder info */
                        EPGE_DBG(("ProcessPendingAction: TS_NOT_FOUND_IN_NETWORK Clearing the current"
                            "decoder info,CA status, blocked and parental probelms"));
                        VIDEOGUARD_HandleStreamStop((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                        BLOCKED_HandleStreamStop((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                        PARENTAL_HandleStreamStop((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
                        memset (&streaming_state_ptr->decoder, 0, sizeof(streaming_state_ptr->decoder));
                        SetDecoderLocatorToLPS(streaming_state_ptr);
                        streaming_state_ptr->decoder.pause_reason = STREAM_PLAYBACK_NONE;
                        if(notify_app == TRUE || streaming_state_ptr->transition_data.action.is_fast_zap_tune == TRUE)
                        {
                            EPGE_DBG(("ProcessPendingAction: Notifying  TUNE_STATE_TS_NOT_FOUND to EPG"));
                            NotifyJava_StreamTuneStateChange(streaming_state_ptr,TUNE_STATE_TS_NOT_FOUND);
                        }
#ifdef FEATURE_UPNP_MEDIARENDERER
                            locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                            locator.loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                            REMOTEAVTACTION_NotifyStreamErrors(
                                &locator, streaming_state_ptr->transition_data.action.type, AVT_ERROR_CONTENT_NOT_FOUND);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                    }
                    else
                    {
#ifdef FEATURE_UPNP_MEDIARENDERER
                        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        locator.loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                        REMOTEAVTACTION_NotifyStreamErrors(
                            &locator, streaming_state_ptr->transition_data.action.type, AVT_ERROR_UNSPECIFIED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                    }
                }
                break;

            case STREAM_TYPE_PLAYBACK:
                EPGE_DBG((" processing pending stream STREAM_TYPE_PLAYBACK "));
                xstatus = PendingStartPlayBack(
                            &(streaming_state_ptr->transition_data.action.loc),
                            streaming_state_ptr->transition_data.action.position,
                            streaming_state_ptr,
                            notify_app);
                SetDecoderLocatorToLPS(streaming_state_ptr);

                EPGE_DBG(("ProcessPendingAction:Calling SYSTEM_RemoveTransientAspectRatioDisplayFormat"));
                SYSTEM_RemoveTransientAspectRatioDisplayFormat();
#if defined(EPGENGINE_CONFIG_STATISTIC_ENGINE)
                XTVSIM_GetServiceLocatorFromXtvLocator(&(streaming_state_ptr->transition_data.action.loc), &decoder_locator);
                STATISTICS_ENGINE_HandleChannelChange(&decoder_locator.loc.srv_ref);
#endif
                break;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                EPGE_DBG((" processing pending stream STREAM_TYPE_REVIEWBUFFER_PLAYBACK "));
                rb_state = XTVREVIEWBUFFER_GetRBSTATE();

                if (rb_state == RB_STATE_STARTED)
                {
                    XTVREVIEWBUFFER_GetRBHandler(&rbHandler);
                    /* made code generic to start RB for given position and offset */
                    xstatus = XPVR_RB_StartPlayReviewBuffer (rbHandler,
                                                &streaming_state_ptr->decoder.context_info.destination_locator,
                                                streaming_state_ptr->transition_data.action.speed,
                                               streaming_state_ptr->transition_data.action.position_origin,
                                               streaming_state_ptr->transition_data.action.position,  &xconnection);
                }
                if (XSTATUS_OK == xstatus)
                {
                    streaming_state_ptr->decoder.stream_type = STREAM_TYPE_REVIEWBUFFER_PLAYBACK;
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                    streaming_state_ptr->decoder.xconn = xconnection;
                    XPVR_GetProgramId(xconnection, &(streaming_state_ptr->decoder.loc.loc.xtv_prog_id));
                }
                else
                {
                    if ((streaming_state_ptr->decoder.xconn != XCONNECTION_INVALID) &&
                        (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE))
                    {
                        ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_DEFAULT);
                    }

                    if(notify_app == TRUE || streaming_state_ptr->transition_data.action.is_fast_zap_tune == TRUE)
                    {
                        NotifyJava_StreamStateChange (STREAM_TYPE_REVIEWBUFFER_PLAYBACK,
                                    STREAM_STATE_START_FAILED, ERROR_REASON_CODE_FILE_ERROR,streaming_state_ptr, TRUE);
                        EPGE_DBG(("ProcessPendingAction: Notifying EPG Failed to start playback"));
                    }
#ifdef FEATURE_UPNP_MEDIARENDERER
                        locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                        locator.loc.srv_ref = streaming_state_ptr->decoder.loc.loc.srv_ref;
                        REMOTEAVTACTION_NotifyStreamErrors(
                            &locator, streaming_state_ptr->transition_data.action.type, AVT_ERROR_UNSPECIFIED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
                }
                SetDecoderLocatorToLPS(streaming_state_ptr);
                break;

            case STREAM_TYPE_REVIEWBUFFER:
                EPGE_DBG((" processing pending stream STREAM_TYPE_REVIEWBUFFER "));
                XTVCONTROL_GetReviewBufferDuration(&rb_duration);
                if (rb_duration>0)
                {
                    serv_ref.service_id = streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id;
                    serv_ref.transport_stream_id = streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id;
                    serv_ref.original_network_id = streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id;
                }
                break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            case STREAM_TYPE_NONE:
                EPGE_DBG((" processing pending stream STREAM_TYPE_NONE "));
                /* CQ762335: Ensure live is running before calling StopLive */
                if (IS_LIVE_RUNNING(streaming_state_ptr))
                {
                    ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_DEFAULT);
                    xstatus = XPVR_StopLiveViewing(streaming_state_ptr->decoder.xconn);
                    EPGE_DBG(("ProcessPendingAction: XPVR_StopLiveViewing return [%d]",xstatus));

                    if (xstatus == XSTATUS_OK)
                    {
                        streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;

                        ClearTransitionData(streaming_state_ptr);
                    }
                    else
                    {
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                        EPGE_FATAL_DBG(("ProcessPendingAction : Stream failed to stop"));
                    }
                }
                else if (IS_PLAYBACK_RUNNING(streaming_state_ptr) || IS_RB_PLAYBACK_RUNNING(streaming_state_ptr))
                {
#ifdef ENABLE_MR_DVR_CLIENT
                    UpdateLastViewedPosition(streaming_state_ptr,0);
#endif
                    xstatus = XPVR_StopPlay (streaming_state_ptr->decoder.xconn, streaming_state_ptr->transition_data.action.stop_mode);
                    ResetVideoStopMode(streaming_state_ptr);

                    if(xstatus == XSTATUS_OK)
                    {
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                        EnableWatermarkingContent(streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
                    }
                    else
                    {
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                        EPGE_FATAL_DBG(("ProcessPendingAction : Stream failed to stop"));
                    }

                }
                else if(streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)
                {
                    xstatus = XSTATUS_OK;
                    EPGE_DBG((" ProcessPendingAction: Stream stop already requested"));
                }
                break;

             default:
                    break;
            }
        memset(&streaming_state_ptr->transition_data.action, '\0', sizeof(TRANSITION_PARAMS));
        streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
        streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
        streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;
        streaming_state_ptr->transition_data.action.type = STREAM_TYPE_NONE;
        ResetVideoStopMode(streaming_state_ptr);
        DumpCurrentStreamState(streaming_state_ptr);
    }
    return xstatus;
}

#ifdef FEATURE_DATA_RETRIEVER

static XSTATUS GetPlaybackURL(_in_ STREAMING_STATE *streaming_state_ptr, _in_ CONTENT_ORIGIN_TYPE origin_type, _out_ XUCHAR *pb_uri,
                              _out_ AMS_REMOTE_CONTENT_LOGGING_DETAILS *remote_content_logging_details_ptr)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
    DR_DATA dr_data = {{{{0}}}};
#ifdef FEATURE_DRM_ABR_VOD
    USHORT drm_token_asset_id_len = 0;
#endif /* FEATURE_DRM_ABR_VOD */
#ifdef FEATURE_MR_DVR_CLIENT
    USHORT asset_id_len = 0;
#endif /* FEATURE_MR_DVR_CLIENT */


    if ((streaming_state_ptr->transition_data.action.dr_request_id != INVALID_DR_REQUEST_ID) &&
        (streaming_state_ptr->transition_data.action.md_req_status == METADATA_REQ_STATUS_SUCCESS))
    {
        if (DATARETRIEVER_FetchData(streaming_state_ptr->transition_data.action.dr_request_id, &dr_data) == OK)
        {
            delivery_type = dr_data.playback_data.delivery_detail[0].delivery_type;
            streaming_state_ptr->decoder.content_delivery_type = delivery_type;

            if ((delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HOME_NETWORK) &&
                (origin_type == ORIGIN_TYPE_HOME_NETWORK))
            {
#ifdef FEATURE_MR_DVR_CLIENT
                /* copy content to streaming_state_ptr->action.nw_event_cache for MR DVR */
                streaming_state_ptr->decoder.nw_event_cache.recorded_time =
                                        dr_data.playback_data.content_detail.recorded_time;
                streaming_state_ptr->decoder.nw_event_cache.duration =
                                        dr_data.playback_data.content_detail.duration;
                streaming_state_ptr->decoder.nw_event_cache.main_genre =
                                        dr_data.playback_data.content_detail.main_genre;
                streaming_state_ptr->decoder.nw_event_cache.sub_genre =
                                        dr_data.playback_data.content_detail.sub_genre;
                streaming_state_ptr->decoder.nw_event_cache.content_bits =
                                        dr_data.playback_data.content_detail.content_bits;
                streaming_state_ptr->decoder.nw_event_cache.parental_rating =
                                        dr_data.playback_data.content_detail.parental_rating;
                streaming_state_ptr->decoder.nw_event_cache.content_type =
                                        dr_data.playback_data.content_detail.content_type;
                streaming_state_ptr->decoder.nw_event_cache.channel_number =
                                        dr_data.playback_data.content_detail.channel_number;
                memcpy(&streaming_state_ptr->decoder.nw_event_cache.service_ref,
                        &dr_data.playback_data.content_detail.service_ref,
                        sizeof(SERVICE_REF));

#ifdef FEATURE_HEP_BILL_ON_VIEW
                streaming_state_ptr->decoder.nw_event_cache.report_status =
                                        dr_data.playback_data.content_detail.view_report.report.report_status;
                streaming_state_ptr->decoder.nw_event_cache.prog_id =
                                        dr_data.playback_data.content_detail.view_report.report.prog_id;
                streaming_state_ptr->decoder.nw_event_cache.offer_id =
                                        dr_data.playback_data.content_detail.view_report.report.offer_id;
                streaming_state_ptr->decoder.nw_event_cache.is_hep =
                                        dr_data.playback_data.content_detail.view_report.is_hep;
                EPGE_DBG(("GetPlaybackURL : View Report Data --> is_hep = %d, "\
                    "report status = %d, prog_id = %d, offer_id = %d",
                streaming_state_ptr->decoder.nw_event_cache.is_hep,
                streaming_state_ptr->decoder.nw_event_cache.report_status,
                streaming_state_ptr->decoder.nw_event_cache.prog_id,
                streaming_state_ptr->decoder.nw_event_cache.offer_id));
#endif
                streaming_state_ptr->decoder.nw_event_cache.is_valid = TRUE;

                EPGE_DBG((" GetPlaybackURL : XPVR_PLAY_PROGRAM_TYPE_MRDVR"));
                if ((APIStrnCpy(pb_uri,dr_data.playback_data.delivery_detail[0].pb_uri,
                        (MAX_EVENT_FILE_NAME))) == OK)
                {
                    xstatus = XSTATUS_OK;
                }

                /* Fill MRDVR AMS Logging related data */
                if (remote_content_logging_details_ptr != NULL)
                {
                    remote_content_logging_details_ptr->content_source = API_MDM_RETRIEVAL_SOURCE_MRDVR;
                    remote_content_logging_details_ptr->details.mrdvr_content_details.booking_details.booking_type =
                        dr_data.playback_data.content_detail.booking_type;
                    remote_content_logging_details_ptr->details.mrdvr_content_details.booking_details.base_type =
                        dr_data.playback_data.content_detail.booking_base_type;
                    remote_content_logging_details_ptr->details.mrdvr_content_details.booking_details.booking_source =
                        dr_data.playback_data.content_detail.booking_source;
                    remote_content_logging_details_ptr->details.mrdvr_content_details.duration_real =
                        dr_data.playback_data.content_detail.duration_real;
                    remote_content_logging_details_ptr->details.mrdvr_content_details.recorded_time =
                        dr_data.playback_data.content_detail.recorded_time;
                    APIStrnCpy (remote_content_logging_details_ptr->details.mrdvr_content_details.server_identifier,
                        AMS_REMOTE_SERVER_IDENTIFIER, AMS_MAX_SERVER_ID_LENGTH);

                    if (remote_content_logging_details_ptr->details.mrdvr_content_details.booking_details.base_type == API_MDM_BASE_TYPE_DOWNLOAD)
                    {
                        /* Fill PDL details */
                        memset(remote_content_logging_details_ptr->details.mrdvr_content_details.event_details.pdl_event.asset_id, 0,
                                                                                    AMS_MAX_ASSET_ID_LENGTH);
                        xstatus = APIStrLen((const UBYTE *) dr_data.playback_data.delivery_detail[0].physical_content_id,
                                            &asset_id_len);
                        if (xstatus == XSTATUS_OK)
                        {
                            remote_content_logging_details_ptr->details.mrdvr_content_details.event_details.pdl_event.asset_id_length =
                                asset_id_len - 1; /* asset_id length without NULL Terminator */
                            APIStrnCpy (remote_content_logging_details_ptr->details.mrdvr_content_details.event_details.pdl_event.asset_id,
                                   dr_data.playback_data.delivery_detail[0].physical_content_id,
                                   asset_id_len);
                        }
                    }
                    else
                    {
                        /* Fill Recorded Event Details */
                        remote_content_logging_details_ptr->details.mrdvr_content_details.event_details.rec_event.service_ref.service_id =
                            dr_data.playback_data.content_detail.service_ref.service_id;
                        remote_content_logging_details_ptr->details.mrdvr_content_details.event_details.rec_event.service_ref.transport_stream_id =
                            dr_data.playback_data.content_detail.service_ref.transport_stream_id;
                        remote_content_logging_details_ptr->details.mrdvr_content_details.event_details.rec_event.service_ref.original_network_id=
                            dr_data.playback_data.content_detail.service_ref.original_network_id;
                    }
                }
#endif /* FEATURE_MR_DVR_CLIENT */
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
        DestroyPlaybackDRRequest(streaming_state_ptr);
    }

    return xstatus;
}
#endif /*FEATURE_DATA_RETRIEVER*/


static XSTATUS
    PendingStartPlayBack(_in_ LOCATOR *xtv_locator, _in_ XULONG position, _in_ STREAMING_STATE *streaming_state_ptr, _in_ BOOLEAN notify_app)
    {
        /*CQ#120686 - Live pause stopping confirmation screen displayed if tried to playback the recording events */
        XSTATUS xstatus = XSTATUS_ERROR;
        XPVR_PLAY_PARAMS_HANDLE play_params_handle = XPVR_PLAY_PARAMS_HANDLE_ILLEGAL;
        XLOCATOR src_locator = {{{0,}}};
        ULONG reason_code = ERROR_REASON_CODE_OK;

        EPGE_DBG(("PendingStartPlayBack: xprogram_id = %u",xtv_locator->loc.xtv_prog_id));
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        EPGE_DBG(("PendingStartPlayBack: content_identifier = %s",xtv_locator->content_identifier));
#endif /* FEATURE_UNIFIED_CONTENT_IDENTIFIER */

        streaming_state_ptr->decoder.stream_type = STREAM_TYPE_PLAYBACK;

        if (streaming_state_ptr->transition_data.action.md_req_status != METADATA_REQ_STATUS_FAILED)
        {
        xstatus = XPVR_PlayParamsCreate (&play_params_handle);
        }

        if (XSTATUS_OK == xstatus)
        {
            xstatus = SetPlaybackConfigToXtv(play_params_handle, position, xtv_locator, &src_locator, streaming_state_ptr);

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
                xstatus = StartPlayBack(play_params_handle, xtv_locator, streaming_state_ptr,&src_locator);
             }

             /* Destroy param bag. This function is always expected to be success */
             XPVR_PlayParamsDestroy(play_params_handle);
        }

        if (xstatus != XSTATUS_OK)
        {
            /* ULive00902876: Reset the ca override permission if it is set */
            VIDEOGUARD_CaOverrideClearModePermission(FALSE);

            EPGE_ERROR_DBG(("PendingStartPlayBack: Failed to start playback"));
            streaming_state_ptr->decoder.stream_state = STREAM_STATE_START_FAILED;
            EPGE_DBG(("PendingStartPlayBack: notify_app:%d", notify_app));

            if(notify_app == TRUE)
            {
                reason_code = GetErrorReasonCodeFromXstatus(xstatus);

                NotifyJava_StreamStateChange(streaming_state_ptr->decoder.stream_type,
                 streaming_state_ptr->decoder.stream_state, reason_code,streaming_state_ptr, TRUE);
                EPGE_DBG(("PendingStartPlayBack: Notifying EPG. Failed to start playback"));
            }
#ifdef FEATURE_UPNP_MEDIARENDERER
            REMOTEAVTACTION_NotifyStreamErrors(
                xtv_locator, streaming_state_ptr->transition_data.action.type, AVT_ERROR_UNSPECIFIED);
#endif /* FEATURE_UPNP_MEDIARENDERER */
        }

        EPGE_DBG(("PendingStartPlayBack: Return status = %u",xstatus));

        return xstatus;
    }

static XSTATUS SetPlaybackConfigToXtv(_in_ XPVR_PLAY_PARAMS_HANDLE play_params_handle,
                               _in_ XULONG position, _in_ LOCATOR *xtv_locator, _in_ XLOCATOR *src_locator, _in_ STREAMING_STATE *streaming_state_ptr)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
#ifdef FEATURE_DRM_ABR_VOD
        UBYTE *temp_drm = NULL;
        ULONG drm_len = 0;
        ULONG temp_count = 0;
#endif /* FEATURE_DRM_ABR_VOD */
        ULONG event_resolution_type = XSTREAM_DEFINITION_TYPE_UNDEF;
        XDECODER_TYPE decoder_type = XDECODER_TYPE_DEFAULT;
#ifdef FEATURE_MR_DVR_CLIENT
        AMS_REMOTE_CONTENT_LOGGING_DETAILS *remote_content_logging_details_ptr = NULL;
#endif

        if (f_playback_config.valid_session == XTRUE)
        {
            if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_SPEED_MASK))
            {
            xstatus = XPVR_PlayParamsSetSpeed(play_params_handle, f_playback_config.speed);
            EPGE_DBG(("SetPlaybackConfigToXtv: speed:[%d] xstatus:[%d]", f_playback_config.speed, xstatus));
            }

            if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_POSITION_MASK))
            {
            xstatus |= XPVR_PlayParamsSetPosition(play_params_handle, f_playback_config.offset, position);
            EPGE_DBG(("SetPlaybackConfigToXtv: offset : [%d] position: [%d] xstatus [%d]",
                         f_playback_config.offset, position, xstatus));
            }

            if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_PREVIEW_MODE_MASK))
            {
            xstatus |= XPVR_PlayParamsSetPreviewMode(play_params_handle, f_playback_config.preview_mode);
            EPGE_DBG(("SetPlaybackConfigToXtv: preview_mode:[%d] xstatus:[%d]", f_playback_config.preview_mode, xstatus));
            }

            if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_LED_MODE_MASK))
            {
            xstatus |= XPVR_PlayParamsSetLedMode(play_params_handle, f_playback_config.led_mode);
            EPGE_DBG(("SetPlaybackConfigToXtv: led_mode :[%d] xstatus:[%d]", f_playback_config.led_mode, xstatus));
        }

#ifdef FEATURE_DRM_ABR_VOD
            if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_ENCRYPTION_SCHEME_MASK))
            {
                xstatus |= XPVR_PlayParamSetDRMflags(play_params_handle,
                    f_playback_config.extra_pb_info.encryption_scheme);
                EPGE_DBG(("SetPlaybackConfigToXtv: encryption_scheme :[%d] xstatus:[%d]",
                    f_playback_config.extra_pb_info.encryption_scheme, xstatus));
            }
            if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_OFFER_ID_MASK))
            {
               xstatus |= XPVR_PlayParamsSetOfferID(play_params_handle,
                   f_playback_config.extra_pb_info.offer_id);
               EPGE_DBG(("SetPlaybackConfigToXtv: offer Id :[%d] xstatus:[%d]",
                    f_playback_config.extra_pb_info.offer_id, xstatus));
            }

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
            if (streaming_state_ptr->transition_data.action.loc.content_identifier[0] != '\0')
            {
                xstatus |= XPVR_PlayParamSetContentID(play_params_handle,
                streaming_state_ptr->transition_data.action.loc.content_identifier,EPGE_MAX_LOCATOR_URI_LENGTH);
                EPGE_DBG(("SetPlaybackConfigToXtv: content Id :[%s] xstatus:[%d]",
                    streaming_state_ptr->transition_data.action.loc.content_identifier, xstatus));
            }
#endif /*FEATURE_UNIFIED_CONTENT_IDENTIFIER*/
#endif /*FEATURE_DRM_ABR_VOD*/

        }
        else
        {
            xstatus = XPVR_PlayParamsSetSpeed(play_params_handle, PVR_SPEED_PLAY);
            xstatus |= XPVR_PlayParamsSetPosition(play_params_handle, XPOSITION_OFFSET_START, position);
            xstatus |= XPVR_PlayParamsSetPreviewMode(play_params_handle, XFALSE);
            xstatus |= XPVR_PlayParamsSetLedMode(play_params_handle, E_XLED_MODE_NORMAL);
        }

        if (xtv_locator->origin_type == ORIGIN_TYPE_LOCAL)
        {
            EPGE_DBG((" SetPlaybackConfigToXtv : XPVR_PLAY_PROGRAM_TYPE_LOCAL"));
            /* Set the program type */
            xstatus = XPVR_PlayParamsSetProgramType(play_params_handle, XPVR_PLAY_PROGRAM_TYPE_LOCAL);

            if (xstatus == XSTATUS_OK)
            {
                xstatus = XPVR_PlayParamsSetProgID(play_params_handle, xtv_locator->loc.xtv_prog_id);
                EPGE_DBG((" SetPlaybackConfigToXtv : XPVR_PlayParamsSetProgID called for xprogram_id = %ld, returned status = %d ",
                                   xtv_locator->loc.xtv_prog_id,xstatus));
            }
            xstatus = LPS_API_GetXTVEventResolutionType(xtv_locator,&event_resolution_type);
            EPGE_DBG((" SetPlaybackConfigToXtv : LPS_API_GetXTVEventResolutionType() for xprogram_id = %ld returned status = %d "\
                " and event_resolution_type = %d ", xtv_locator->loc.xtv_prog_id, xstatus, event_resolution_type));
            if (xstatus == XSTATUS_OK)
            {
                switch (event_resolution_type)
                {
                    case XSTREAM_DEFINITION_TYPE_VIDEO_SD:
                    case XSTREAM_DEFINITION_TYPE_VIDEO_HD:
                    case XSTREAM_DEFINITION_TYPE_VIDEO_3D:
                        decoder_type = XDECODER_TYPE_DEFAULT;
                        break;

                    case XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10:
                    case XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS:
                    case XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG:
                    case XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K:
                        decoder_type = XDECODER_TYPE_4K;
                }
                xstatus = XPVR_PlayParamsSetDecoderType (play_params_handle, decoder_type);
                EPGE_DBG((" SetPlaybackConfigToXtv : XPVR_PlayParamsSetDecoderType called for xprogram_id = %ld, "\
                        "with decoder_type = %d returned status = %d ", xtv_locator->loc.xtv_prog_id, decoder_type, xstatus));
            }
        }
        else if (xtv_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
#ifdef FEATURE_MR_DVR_CLIENT
            EPGE_DBG((" PendingStartPlayBack : XPVR_PLAY_PROGRAM_TYPE_MRDVR"));
            /* Set the program type */
            xstatus = XPVR_PlayParamsSetProgramType(play_params_handle, XPVR_PLAY_PROGRAM_TYPE_MRDVR);

            if (xstatus == XSTATUS_OK)
            {
                remote_content_logging_details_ptr =
                    (AMS_REMOTE_CONTENT_LOGGING_DETAILS *)APIMalloc(sizeof(AMS_REMOTE_CONTENT_LOGGING_DETAILS));

                xstatus = GetPlaybackURL(streaming_state_ptr, xtv_locator->origin_type, src_locator->type.file.file_name,
                                         remote_content_logging_details_ptr);
            }
            src_locator->type.file.tag = XLOCATOR_TYPE_FILE;
            EPGE_DBG((" PendingStartPlayBack : Call XPVR_StartPlayProgramEx with URI \"%s\"", src_locator->type.file.file_name));

            if (remote_content_logging_details_ptr != NULL) {
                XPVR_PlayParamsSetRemoteLoggingContent(play_params_handle,
                                                       (XUCHAR *)remote_content_logging_details_ptr,
                                                       sizeof(AMS_REMOTE_CONTENT_LOGGING_DETAILS));
                APIFree(remote_content_logging_details_ptr);
                remote_content_logging_details_ptr = NULL;
            }
#else
            xstatus = XSTATUS_ERROR;
#endif
        }
        else if (xtv_locator->origin_type == ORIGIN_TYPE_REMOTE_NETWORK)
        {
#ifdef FEATURE_DRM_ABR_VOD
            EPGE_DBG((" PendingStartPlayBack : XPVR_PLAY_PROGRAM_TYPE_ABR_VOD"));
            /* Set the program type */
            xstatus = XPVR_PlayParamsSetProgramType(play_params_handle, XPVR_PLAY_PROGRAM_TYPE_ABR_VOD);

            if (xstatus == XSTATUS_OK)
            {
                xstatus = GetPlaybackURL(streaming_state_ptr,xtv_locator->origin_type,src_locator->type.ip_program.data.uri, NULL);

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

                   xstatus |= XPVR_PlayParamSetHFECM(play_params_handle,
                                                     &f_playback_config.extra_pb_info.fecm);
                   EPGE_DBG(("SetPlaybackConfigToXtv: fecm length:[%d] xstatus:[%d]",
                        f_playback_config.extra_pb_info.fecm.length, xstatus));
                }
                if (f_playback_config.extra_pb_info.encryption_scheme == DRM)
                {
                    if (IS_VALID_PLAYBACK_CONFIG(PB_CONFIG_PHYSICAL_ASSET_ID_MASK))
                    {
                        APIStrLen((const UBYTE *) f_playback_config.extra_pb_info.asset_id.physical_content_identifier,
                                  (USHORT *) &f_playback_config.extra_pb_info.asset_id.length);

                        xstatus |= XPVR_PlayParamSetPhysicalContentID(play_params_handle,&f_playback_config.extra_pb_info.asset_id);
                        EPGE_DBG(("XPVR_PlayParamSetPhysicalContentID: Asset ID length:[%d] xstatus:[%d]",
                              f_playback_config.extra_pb_info.asset_id.length, xstatus));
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
            }
            src_locator->type.ip_program.tag = XLOCATOR_TYPE_IP_PROGRAM_URI;
            EPGE_DBG((" PendingStartPlayBack : Call XPVR_StartPlayProgramEx with URI \"%s\"", src_locator->type.ip_program.data.uri));
#else
            xstatus = XSTATUS_ERROR;
#endif

#if  defined (FEATURE_MS_SMOOTH_STREAMING) || defined (FEATURE_DRM_ABR_VOD)
            xstatus |= XPVR_PlayParamSetDeliveryType(play_params_handle, streaming_state_ptr->decoder.content_delivery_type);
            EPGE_DBG(("SetPlaybackConfigToXtv: delivery_type :[%d] xstatus:[%d]", streaming_state_ptr->decoder.content_delivery_type));
#endif /* FEATURE_MS_SMOOTH_STREAMING || FEATURE_DRM_ABR_VOD */
        }
        else
        {
            xstatus = XSTATUS_ERROR;
        }

        EPGE_DBG(("SetPlaybackConfigToXtv: xstatus:[%d]", xstatus));
        return xstatus;
    }

static XSTATUS
    StartPlayBack(_in_ XPVR_PLAY_PARAMS_HANDLE play_params_handle,
    _in_ LOCATOR *xtv_locator, _in_ STREAMING_STATE *streaming_state_ptr, _in_ XLOCATOR *src_locator)
    {
        XSTATUS          xstatus = XSTATUS_OK;
        XCONNECTION  xconnection = XCONNECTION_INVALID;
        DVB_SERVICE_INFO serv_info   = {0};
        LOCATOR          service_locator = {0};
#ifdef FEATURE_HEP_BILL_ON_VIEW
        VIEW_REPORT_START_PLAY_DATA view_report_pb_data = {{0},};
#endif

        EPGE_DBG((" StartPlayBack : XPVR_PlayParamsSetProgID called for xprogram_id = %ld, uri = %s ",
                               xtv_locator->loc.xtv_prog_id, src_locator->type.file.file_name));
#ifdef FEATURE_HEP_BILL_ON_VIEW
#ifdef ENABLE_MR_DVR_CLIENT
        if (xtv_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
            memcpy(&(view_report_pb_data.nw_event_cache),
                &(streaming_state_ptr->decoder.nw_event_cache), sizeof(NW_EVENT_CACHE));
        }
#endif
        memcpy(&(view_report_pb_data.xtv_locator), xtv_locator, sizeof(LOCATOR));
        view_report_pb_data.context_id =
            (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
        view_report_pb_data.position = streaming_state_ptr->transition_data.action.position;

        /* The reason why this function is called before start play is that,
                   incase retrieve HEP info for the event failed, playback should not be allowed! */
        xstatus = BILLONVIEW_HandleStreamTransition(STREAM_TYPE_PLAYBACK, &view_report_pb_data);
        EPGE_DBG((" StartPlayBack: BILLONVIEW_HandleStreamTransition returns status = %d", xstatus));
#endif /* FEATURE_HEP_BILL_ON_VIEW */

        if (XSTATUS_OK == xstatus)
        {
            xstatus = XPVR_StartPlayProgramEx(src_locator,
                            &streaming_state_ptr->decoder.context_info.destination_locator,
                            play_params_handle, &xconnection);
            EPGE_DBG((" StartPlayBack : XPVR_StartPlayProgramEx returned xstatus  = %u", xstatus ));

            if ( xstatus == XSTATUS_OK)
            {
                ENGAPIXtvEimGetXTVEventServiceInfo(xtv_locator,&serv_info);
                SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.prev_session_handle=
                    streaming_state_ptr->decoder.cur_session_handle);
                SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.cur_session_handle =
                    streaming_state_ptr->transition_data.action.session_handle);
                streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                streaming_state_ptr->decoder.xconn = xconnection;
                memcpy(&(streaming_state_ptr->decoder.loc),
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
                    (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
                    &service_locator);
            }
        }

        EPGE_DBG(("StartPlayBack: Return status = %u",xstatus));
        return xstatus;
    }

/* Start Timer for processing Live tune request */
static STATUS
    StartLiveTuneTimer(_in_ STREAMING_STATE *streaming_state_ptr)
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
            if (NULL != streaming_state_ptr)
            {
                f_fast_zap_tune_context_id = (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
            }
        }

        return(OK);
    }

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
static STATUS
    StartLiveTuneTimerDL(void)
    {
        ULONG   delay   = 1000;

        TIMERUTIL_StartTimer(&f_download_timerId, delay, (TIMER_CALLBACK)ProcessSoftwareDownLoadTimerProc, NULL);

        return(OK);
    }

static STATUS 
    ProcessSoftwareDownLoadTimerProc (_in_ TAG user_data)
{
    f_download_timerId = INVALID_TIMER_ID;
    SWDOWNLOAD_SoftwareDownLoadPreProcessing();
    return OK;
}
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */

/* Process the pending tune request after timeout */
static STATUS
    ProcessTuneTimerProc (_in_ TAG user_data)
    {
        XSTATUS     xstatus        = XSTATUS_ERROR;
        EPGE_TUNE_PARAM tune_param = {{0},0};
        STREAMING_STATE *streaming_state_ptr = NULL;

        f_fastZapTimerId = INVALID_TIMER_ID;

        streaming_state_ptr = GetStreamStateReferenceFromContextID(f_fast_zap_tune_context_id);

        if (NULL != streaming_state_ptr)
        {
            streaming_state_ptr->zapping_state.mode = CHANNEL_ZAP_MODE_FAST_ZAP_TIMEOUT;

            EPGE_DBG(("ProcessTuneTimerProc: Live tune called from fast zap mode time out"));
            memcpy(&tune_param.locator, &(streaming_state_ptr->zapping_state.locator), sizeof(LOCATOR));
            tune_param.force_tune = XTRUE;
            tune_param.context_id = f_fast_zap_tune_context_id;
            tune_param.is_conversion_required = TRUE;
            SET_MP_SESSION_HANDLE(tune_param.session_handle = streaming_state_ptr->zapping_state.session_handle);
            SET_MP_SESSION_HANDLE(streaming_state_ptr->zapping_state.session_handle = INVALID_PLAYER_SESSION_HANDLE);

            /* Process the pending Tune request */
            xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);

            if(xstatus == ILLEGAL_FEATURE)
            {
                EPGE_DBG(("ProcessTuneTimerProc: Notifying  TUNE_STATE_NOT_SUPPORTED to EPG"));
                NotifyJava_StreamTuneStateChange (streaming_state_ptr,TUNE_STATE_NOT_SUPPORTED);
            }
        }
        return(OK);
    }

/**Debug function to show the current stream state**/
static void
DumpCurrentStreamState( _in_ STREAMING_STATE *streaming_state_ptr)
{
	if ( streaming_state_ptr != NULL )
	{
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    RB_STATES   rb_state;
    XCONNECTION rbXconn;

    rb_state = XTVREVIEWBUFFER_GetRBSTATE();
    XTVREVIEWBUFFER_GetRBXconnection(& rbXconn);
    EPGE_DBG(("CurrentStreamState: DecStreamType[%d] DecStreamState[%d] TrActionStreamType[%d] TrState[%d] TrPendingInfo[0x%x] DecXCON[%d] RBState[%d] RBXCON[%d] context_id[%d]",
            streaming_state_ptr->decoder.stream_type,
            streaming_state_ptr->decoder.stream_state,
            streaming_state_ptr->transition_data.action.type,
            streaming_state_ptr->transition_data.state,
            streaming_state_ptr->transition_data.pending_mask,
            streaming_state_ptr->decoder.xconn,
            rb_state,
            rbXconn,
            (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id));
#else
    EPGE_DBG(("CurrentStreamState: DecStreamType[%d] DecStreamState[%d] TrActionStreamType[%d] TrState[%d] DecXCON[%d] context_id[%d]",
            streaming_state_ptr->decoder.stream_type, streaming_state_ptr->decoder.stream_state, streaming_state_ptr->transition_data.action.type,
            streaming_state_ptr->transition_data.state,streaming_state_ptr->decoder.xconn,
            (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id));
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
}
}

static void HandlePreLiveTuneSetup(_in_ STREAMING_STATE *streaming_state_ptr)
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
    DVBSIM_DisableEitService(&streaming_state_ptr->decoder.loc.loc.srv_ref, EIT_PF);
#ifdef FEATURE_BISS
    BISS_ClearBissDecodingServiceState();
#endif /* FEATURE_BISS */

}

static BOOLEAN  CheckTunerConflict(_in_ STREAMING_STATE *streaming_state_ptr, XLOCATOR *src_locator,_in_ LOCATOR * locator,XULONG  *conflict_handle)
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
    xstatus = ENGAPIXtvRcmCheckTunerImmediateConflict(src_locator,&(streaming_state_ptr->decoder.context_info.destination_locator),
                        (XRCM_CONFLICT_HANDLE*)conflict_handle, &conflict_exists);
    EPGE_DBG(("CheckTunerConflict: ENGAPIXtvRcmCheckTunerImmediateConflict : return status = [%d]", xstatus));
    EPGE_CHANNEL_CHANGE_DBG((" CCA: CheckTunerConflict: ENGAPIXtvRcmCheckTunerImmediateConflict : return status = [%d]", xstatus));

    if((xstatus == XSTATUS_OK) && (conflict_exists == XTRUE))
    {
        EPGE_DBG(("CheckTunerConflict: Tuner not available- Conflict exists conflict_handle = %ld",*conflict_handle));
        NotifyConflict(*conflict_handle);
        /* Updating the live conflict info only if there is conflict*/
        XTVRCM_SetConflictLiveInfo(locator, *conflict_handle,
                        (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
    }
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */
    return conflict_exists;

}

/* Set the new LIVE transition information in streaming_state_ptr->transition_data.action  */
static void
    UpdateLiveTransitionstateData(_in_ SERVICE_REF  service_ref ,_in_ LOCATOR *locator, _in_ BOOLEAN is_fast_zap_tune,_in_ EPGE_TUNE_PARAM *tune_param,_in_ STREAMING_STATE *streaming_state_ptr )
    {
        TRANSITION_PARAMS *transition_action = &streaming_state_ptr->transition_data.action;

        transition_action->type  = STREAM_TYPE_LIVE;
        transition_action->loc.loc.srv_ref.service_id   = service_ref.service_id;
        transition_action->loc.loc.srv_ref.transport_stream_id = service_ref.transport_stream_id;
        transition_action->loc.loc.srv_ref.original_network_id = service_ref.original_network_id;
        transition_action->loc.extra_info.cache_info = locator->extra_info.cache_info;
        transition_action->is_fast_zap_tune  = is_fast_zap_tune;
        SET_MP_SESSION_HANDLE(transition_action->session_handle = tune_param->session_handle);
        /*For restart service, offset type and offset value needs to be filled */
        transition_action->position = tune_param->offset_value;
        transition_action->position_origin = tune_param->offset_type;
        transition_action->position_mask = tune_param->offset_mask;
        transition_action->loc.loc_type = tune_param->locator.loc_type;
        transition_action->is_decoding_via_cam = FALSE;
    }

/* clears the transition data and CA related problems on stop decoder */
static void
    ClearTransitionData(_in_ STREAMING_STATE *streaming_state_ptr)
    {
        memset (&streaming_state_ptr->transition_data.action, 0, sizeof(TRANSITION_PARAMS));
        streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
        streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;
        streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE;

        /*Based on metadata  pending state , destroy previous DR request,
                if any and clear metadata pending bit*/
        CleanNWPbConfigData();
#ifdef FEATURE_DATA_RETRIEVER
        DestroyPlaybackDRRequest(streaming_state_ptr);
#endif

        /* CQ: ULive00656581.
        * On stream stop clear CA problems other wise this will lead into holding wrong CA data.
        * In case of SD box if user tunes to HD service (which is not supported) then EPG will show
        * HD alert screen to user. If engine is not clearing CA problem on stream stop then EPG will
        * endup in getting wrong CA status on call to ENGAPIVideoguardGetCAStatus().
        */
        EPGE_DBG(("ClearTransitionData: Calling VIDEOGUARD_HandleStreamStop"));
        VIDEOGUARD_HandleStreamStop((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
        EPGE_DBG(("ClearTransitionData: Calling BLOCKED_HandleStreamStop"));
        BLOCKED_HandleStreamStop((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
        EPGE_DBG(("ClearTransitionData: Calling PARENTAL_HandleStreamStop"));
        PARENTAL_HandleStreamStop((TAG)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
#ifdef FEATURE_AUTO_SWITCH_BACK_TO_ORIGINAL_SERVICE
       SWITCHBACK_HandleStreamStop((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id);
#endif
    }

static BOOLEAN
    ValidateXconn(_in_ XCONNECTION xconnection)
    {
        XPVR_XCON_INFO   xconn_info = {0};

        return ((XSTATUS_OK == XPVR_GetXconnInfo(xconnection,&xconn_info))?TRUE:FALSE);
    }

static void UpdateCurrentTransitionType(_in_ STREAMING_STATE *streaming_state_ptr, _in_ BOOLEAN same_service)
{
    /* CQ762335: current decoder stream state needs to be considered in all cases where
        stream type is being checked while setting the transition_type*/

    if (NULL != streaming_state_ptr)
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        if(IS_RB_PLAYBACK_RUNNING(streaming_state_ptr))
        {
            switch(streaming_state_ptr->transition_data.action.type)
            {
                case STREAM_TYPE_LIVE:
                    if(same_service == TRUE)
                    {
                        streaming_state_ptr->transition_data.type = TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE;
                    }
                    else
                    {
                        streaming_state_ptr->transition_data.type = TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE;
                    }
                    break;

                case STREAM_TYPE_PLAYBACK:
                    streaming_state_ptr->transition_data.type = TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK;
                    break;

                default:
                    break;
            }
        }
        else
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        if(IS_PLAYBACK_RUNNING(streaming_state_ptr))
        {
            switch(streaming_state_ptr->transition_data.action.type)
            {
                case STREAM_TYPE_LIVE:
                    streaming_state_ptr->transition_data.type = TRANSITION_TYPE_PLAYBACK_TO_LIVE;
                    break;

                case STREAM_TYPE_PLAYBACK:
                    streaming_state_ptr->transition_data.type = TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK;
                    break;

                default:
                    break;
            }
        }
        else if (IS_LIVE_RUNNING(streaming_state_ptr))
        {
            switch (streaming_state_ptr->transition_data.action.type)
            {
            case STREAM_TYPE_LIVE:
                streaming_state_ptr->transition_data.type = TRANSITION_TYPE_LIVE_TO_LIVE;
                break;

            case STREAM_TYPE_PLAYBACK:
                streaming_state_ptr->transition_data.type = TRANSITION_TYPE_LIVE_TO_PLAYBACK;
                break;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                streaming_state_ptr->transition_data.type = TRANSITION_TYPE_LIVE_TO_RBPLAYBACK;
                break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

            default:
                break;
            }
        }
        else if(STREAMSTATE_IsStreamTypeNONE((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id) ||
                streaming_state_ptr->decoder.stream_state == STREAM_STATE_STOPPING)
        {
            /* CQ983068: transition request when stream state is STREAM_STATE_STOPPING
            needs to be considered as transition from NONE to new transition */
              switch(streaming_state_ptr->transition_data.action.type)
                {
                    case STREAM_TYPE_LIVE:
                        streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE_TO_LIVE;
                        break;

                case STREAM_TYPE_PLAYBACK:
                    streaming_state_ptr->transition_data.type = TRANSITION_TYPE_NONE_TO_PLAYBACK;
                        break;

                    default:
                        break;
                }
        }
    }
    DumpCurrentStreamState(streaming_state_ptr);
    EPGE_DBG(("UpdateCurrentTransitionType : Transition Type = %d",streaming_state_ptr->transition_data.type));
}

static void SetTransitionRules( _in_ STREAMING_STATE *streaming_state_ptr, _in_ BOOLEAN is_primary)
{
    RB_STATES rb_state = RB_STATE_NONE;
    XLONG rb_depth = 0;

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    rb_state = XTVREVIEWBUFFER_GetRBSTATE();
    XTVCONTROL_GetReviewBufferDuration(&rb_depth);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    EPGE_DBG(("SetTransitionRules: rb_depth- %ld ,rb_state- %d ",rb_depth,rb_state));

    /* Clear transition state and previous pending transition state */
    streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
    streaming_state_ptr->transition_data.pending_mask = TRANSITION_PENDING_MASK_NONE;

    switch(streaming_state_ptr->transition_data.type)
    {

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        case TRANSITION_TYPE_LIVE_TO_LIVE:
        case TRANSITION_TYPE_LIVE_TO_PLAYBACK:
            if (rb_state == RB_STATE_STOP_REQUESTED && is_primary == TRUE)
            {
                SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP);
            }
            else if (rb_state == RB_STATE_CLEANUP_REQUESTED && is_primary == TRUE)
            {
                SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_CLEANUP);
            }
            break;

        case TRANSITION_TYPE_LIVE_TO_RBPLAYBACK:
            if (rb_state != RB_STATE_STARTED && is_primary == TRUE)
            {
                SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_START);
            }
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE:
            SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_PLAYBACK_STOP);
            if (rb_depth == 0)
            {
                SET_PENDING_TRANSITION(streaming_state_ptr,GetPendingStatesForRBTransitions());
            }
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
        case TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK:
            SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_PLAYBACK_STOP);
            SET_PENDING_TRANSITION(streaming_state_ptr,GetPendingStatesForRBTransitions());
            break;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        case TRANSITION_TYPE_PLAYBACK_TO_LIVE:
        case TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK:
            SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_PLAYBACK_STOP);
            break;

        default:
            break;
    }

    EPGE_DBG(("SetTransitionRules : Transition Type = %d Transition Pending Mask - 0x%x",
        streaming_state_ptr->transition_data.type,
        streaming_state_ptr->transition_data.pending_mask));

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
    IsSameServiceTuned(_in_ SERVICE_REF* service_ref, _in_ BOOLEAN force_tune,STREAMING_STATE *streaming_state_ptr)
    {

        BOOLEAN same_service = FALSE;

        if ((NULL != streaming_state_ptr) &&
            (IS_LIVE_RUNNING(streaming_state_ptr)) &&
            (IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_STOP) == FALSE) &&
            (IS_TRANSITION_PENDING(streaming_state_ptr,TRANSITION_PENDING_MASK_RB_CLEANUP) == FALSE) &&
            (force_tune == FALSE))
        {
            same_service = APPBASE_CompareDVBServiceRef(&streaming_state_ptr->decoder.loc.loc.srv_ref, service_ref);
        }
        return same_service;
    }

static BOOLEAN IsCurrentlyPlaying(_in_ STREAMING_STATE *streaming_state_ptr, _in_ LOCATOR *xtv_event_locator)
{
    BOOLEAN is_playing = FALSE;
    XPVR_XCON_INFO xconn_info = {0};
    STATUS status = ERROR;
    BOOLEAN is_same_loc = FALSE;

    if (IS_PLAYBACK_RUNNING(streaming_state_ptr))
    {
        /* Check if we're trying to playback the same remote content */
        if (xtv_event_locator->origin_type == ORIGIN_TYPE_LOCAL)
        {
            /*check if playback is requested for the same event or not */
            if (XPVR_GetXconnInfo(streaming_state_ptr->decoder.xconn, &xconn_info) == XSTATUS_OK)
            {
                 /* a playback request is considered as a request for the same event if:
                  - the prog id matches &&
                  - if the stream is running */
                 if (xtv_event_locator->loc.xtv_prog_id == xconn_info.prog_id)
                 {
                     is_playing =  TRUE;
                     EPGE_ERROR_DBG(("IsCurrentlyPlaying: Playback requested for same event"));
                 }
            }
            else
            {
               EPGE_ERROR_DBG(("IsCurrentlyPlaying: Failed to get Xconnection info for xconn = %d", streaming_state_ptr->decoder.xconn));
            }
        }
        else if (xtv_event_locator->origin_type == ORIGIN_TYPE_HOME_NETWORK)
        {
            status = ENGAPIAppBaseEqualLocator(&(streaming_state_ptr->decoder.loc),
                xtv_event_locator, &is_same_loc);
            if ((status == OK) && (TRUE == is_same_loc))
            {
                is_playing = TRUE;
                EPGE_ERROR_DBG(("IsCurrentlyPlaying: Playback requested for same event"));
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
                                            _in_ ULONG reason_code, _in_ STREAMING_STATE *streaming_state_ptr, BOOLEAN is_propagate)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if ((is_propagate == TRUE) && (OK == status) && (TRUE == is_primary))
        {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            if (STATUS_CONTINUE == NotifyMP_StreamStateChange(streaming_state_ptr,newStreamState))
#endif
            {
                if (streamStateChangeCallback != NULL)
                    streamStateChangeCallback( streamType, newStreamState, reason_code);
            }
        }

        UpdateLastStreamStateStatus(streaming_state_ptr,streamType, newStreamState, reason_code);

        if (TRUE == is_propagate)
        {
            CONTEXT_NotifyApplicationStatusChange((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, EVENT_TYPE_STREAM_STATE);
        }
    }


void STREAMSTATE_NotifyJavaPredictedStreamDeferredEvents(_in_ CONTEXT_ID context_ID ,_in_  STREAM_EVENT stream_event)
{

    BOOLEAN is_primary = FALSE;
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(( " STREAMSTATE_NotifyJavaPredictedStreamDeferredEvents  Enter"));
    status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)context_ID, &is_primary);
    if((OK == status) && ( is_primary == TRUE))
    {
         EPGE_DBG((" Notifying the cached messages to EPG "));
         if (streamStateChangeCallback != NULL)
         {
             streamStateChangeCallback( stream_event.streamType, stream_event.newStreamState, stream_event.reason_code);
         }
    }
    CONTEXT_NotifyApplicationStatusChange(context_ID,  EVENT_TYPE_STREAM_STATE);
}


/* Notifies the application when there is a change in stream state */
static void
    NotifyJava_PlaybackPosChange (_in_ STREAMING_STATE *streaming_state_ptr, _in_ PLAYBACK_POSITION newPositionOffset, _in_ XLONG newPosition)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if (OK == status)
        {
            if((streamPosChangeCallback != NULL) && (TRUE == is_primary))
            {
                streamPosChangeCallback( newPositionOffset, newPosition);
            }
        }
    }


/* Notifies the application when there is a change in stream speed*/
static void
    NotifyJava_StreamSpeedChange(_in_ STREAMING_STATE *streaming_state_ptr, _in_ STREAM_TYPE stream_type, _in_ LONG newSpeed)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if (OK == status)
        {
            if((streamSpeedChangeCallback != NULL) && (TRUE == is_primary))
            {
                streamSpeedChangeCallback(stream_type, newSpeed);
            }
        }
    }

/* Notifies the application when live tune is initiated */
static void
    NotifyJava_StreamTuneStateChange(_in_ STREAMING_STATE *streaming_state_ptr, _in_ TUNE_STATE tune_state)
    {
        BOOLEAN is_primary = FALSE;
        STATUS status = ERROR;

        status = ENGAPIContextIsPrimaryContext((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &is_primary);

        if ((OK == status) && (TRUE == is_primary))
        {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
            if (STATUS_CONTINUE == NotifyMP_StreamTuneStateChange(streaming_state_ptr,tune_state))
#endif
            {
                if (streamTuneStateCallback != NULL)
                    streamTuneStateCallback(tune_state);
            }
        }
        CONTEXT_NotifyApplicationStatusChange((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, EVENT_TYPE_TUNE_STATUS);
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

static void NotifyJava_StreamOffsetReached(_in_ STREAM_TYPE stream_type,_in_ USHORT offset_type,_in_ ULONG offset_value)
{
    if(NULL != streamOffsetReachedCallback)
    {
        streamOffsetReachedCallback(stream_type, offset_type, offset_value);
    }
}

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

static void UpdateLastStreamStateStatus(STREAMING_STATE *streaming_state_ptr,STREAM_TYPE streamType, STREAM_STATE newStreamState,
                                                 ULONG reason_code)
{
    UBYTE streaming_state_index = 0;
    STATUS status = ERROR;

    status = GetStreamingStateIndexFromContextID((CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id, &streaming_state_index);
    if (OK == status)
    {
        f_last_stream_state_status[streaming_state_index].newStreamState = newStreamState;
        f_last_stream_state_status[streaming_state_index].streamType = streamType;
        f_last_stream_state_status[streaming_state_index].reason_code = reason_code;
    }

}

#ifdef ENABLE_MR_DVR_CLIENT
/* Updates last viewed position for MRDVR assets. LVP should be in milliseconds*/
static STATUS UpdateLastViewedPosition(STREAMING_STATE *streaming_state_ptr,LONG lvp)
{
    STATUS status = OK;

    if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        EPGE_DBG(("UpdateLastViewedPosition: lvp[%d]", lvp));
        if(lvp == 0)
        {
            status = ENGAPIStreamStateGetPlayPosition(streaming_state_ptr->decoder.xconn, &lvp);
        }

        if (status == OK)
        {
            status = DLNA_UpdateObjectProperties(DLNA_PROPERRTY_TYPE_LVP,
                       streaming_state_ptr->decoder.loc.content_identifier, &lvp);
        }
    }
    else
    {
        status = ERROR;
    }

    EPGE_DBG(("UpdateLastViewedPosition: status[%d]", status));
    return status;
}

static STATUS UpdateRemoteEventViewedStatus(STREAMING_STATE *streaming_state_ptr,BOOLEAN is_viewed)
{
    STATUS status = ERROR;

    if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
        status = DLNA_UpdateObjectProperties(DLNA_PROPERRTY_TYPE_IS_VIEWED,
                      streaming_state_ptr->decoder.loc.content_identifier, &is_viewed);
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
    STREAMING_STATE *streaming_state_ptr = NULL;

    xstatus = XPVR_GetEnabled(&xpvr_enabled, &xpvr_enable_info);
    EPGE_DBG(("HandleForEnablePVR: XPVR_GetEnabled xstatus = %u, xpvr_enabled = %d",xstatus, xpvr_enabled));

    /*ULive00754551 - XPVR_GetEnabled() does not update enable_reason.
      So removing the check for (enable_info->enable_reason == xpvr_enable_info.enable_reason).*/

    if (xstatus == XSTATUS_OK && xpvr_enabled == enabled &&
        (enable_info->enabled_type == xpvr_enable_info.enabled_type))
    {
        EPGE_DBG(("HandleForEnablePVR: XTV already %s.", enabled?"Enabled":"Disabled"));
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
        if ( OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        }
#if (defined FEATURE_SYNC_AND_GO && !(defined FEATURE_UNIFIED_PLANNER_SUPPORT))
        SESSION_HandleDisablePVR();
#endif
        if (streaming_state_ptr != NULL )
        {
            if (IS_PLAYBACK_RUNNING(streaming_state_ptr) || IS_RB_PLAYBACK_RUNNING(streaming_state_ptr))
            {
#ifdef ENABLE_MR_DVR_CLIENT
                UpdateLastViewedPosition(streaming_state_ptr,0);
#endif
                xstatus = XPVR_StopPlay(streaming_state_ptr->decoder.xconn, XSTOP_MODE_DEFAULT);
                EPGE_DBG(("HandleForEnablePVR: XPVR_StopPlay() xstatus = [%d] XCONN = [%d] ",
                        xstatus, streaming_state_ptr->decoder.xconn));
                if ( xstatus == XSTATUS_OK )
                {
                    f_pvr_enable_info.pending = XTRUE;
                    f_pvr_enable_info.enabled = enabled;
                    memcpy(&(f_pvr_enable_info.enable_info), enable_info, sizeof(XPVR_ENABLED_INFO));
                    xstatus = XSTATUS_ASYNCHRONOUS;
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
#ifdef FEATURE_CIVOLUTION_WATERMARKING_SUPPORT
                    EnableWatermarkingContent(streaming_state_ptr->decoder.xconn, FALSE);
#endif /*FEATURE_CIVOLUTION_WATERMARKING_SUPPORT*/
                }
                else
                {
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
                    EPGE_FATAL_DBG(("HandleForEnablePVR : Stream failed to stop"));
                }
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
        EPGE_DBG(("HandleForEnablePVR:  XPVR_SetEnabled() return status = [%d]  enabled = [%d]", xstatus, enabled));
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
                        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id_list[list_index]);
                        if (streaming_state_ptr != NULL)
                        {
                            if ((enable_info->enabled_type == XPVR_ENABLED_TYPE_ALL) &&
                                IS_LIVE_RUNNING(streaming_state_ptr))
                            {
                                streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
                                streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
                            }
                        }
                    }
                }
            }
        }
    }

    return xstatus;
}

static void ConfigureLiveVideoStopMode(STREAMING_STATE *streaming_state_ptr,XSTOP_MODE video_stop_mode)
{
    XPVR_LIVE_PARAMS_HANDLE live_params = XPVR_LIVE_PARAMS_HANDLE_ILLEGAL;
    XPVR_LIVE_HANDLE live_handle = XPVR_LIVE_HANDLE_ILLEGAL;

    if (streaming_state_ptr->transition_data.action.is_stop_mode_overriden == TRUE)
    {
        video_stop_mode = streaming_state_ptr->transition_data.action.stop_mode;
    }
#ifndef FEATURE_MEDIA_GATEWAY_CLIENT
    if (XPVR_LiveParamsCreate(&live_params) == XSTATUS_OK)
    {
        XPVR_LiveParamsSetStopMode(live_params, video_stop_mode);
        XPVR_LiveConfigUpdate(streaming_state_ptr->decoder.xconn, live_handle, live_params);
        XPVR_LiveParamsDestroy(live_params);
    }
#endif
    ResetVideoStopMode(streaming_state_ptr);
}


static void ResetVideoStopMode(STREAMING_STATE *streaming_state_ptr)
{
    streaming_state_ptr->transition_data.action.is_stop_mode_overriden = FALSE;
    streaming_state_ptr->transition_data.action.stop_mode = XSTOP_MODE_DEFAULT;
}

static void SetDecoderLocatorToLPS(STREAMING_STATE *streaming_state_ptr)
{
    LPS_CONFIG_CURRENT_CONTEXT_INFO context_info = {{0},0};

    context_info.stream_type     = streaming_state_ptr->decoder.stream_type;
    context_info.context_id      = streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

    STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_info.context_id,&(context_info.decoder_locator));

    XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_CURRENT_DECODER_INFO, &context_info);

    return;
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

/*ULive01280835*/
#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
BOOLEAN STREAMSTATE_HandleServiceSuspended(_in_ SERVICE_STATUS service_status)
{
    BOOLEAN is_notified = FALSE;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    if ( OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
    }
    if (streaming_state_ptr != NULL)
    {
        DumpCurrentStreamState(streaming_state_ptr);
        if (((service_status == SS_AWAITING_SIGNAL_LOCK) || (service_status == SS_SERVICE_UNAVAILABLE)) &&
            (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
            ((streaming_state_ptr->decoder.stream_state == STREAM_STATE_STARTING) ||
            (streaming_state_ptr->decoder.stream_state == STREAM_STATE_CREATED)))
        {
            streaming_state_ptr->decoder.stream_state = STREAM_STATE_PAUSED;
            NotifyJava_StreamStateChange(streaming_state_ptr->decoder.stream_type,STREAM_STATE_PAUSED,
                ERROR_REASON_CODE_OK, streaming_state_ptr,TRUE);
            is_notified = TRUE;
        }
        else if ((service_status == SS_SERVICE_RUNNING) &&
                (streaming_state_ptr->decoder.stream_type == STREAM_TYPE_LIVE) &&
                (streaming_state_ptr->decoder.stream_state == STREAM_STATE_PAUSED))
        {
            is_notified = FALSE;
            streaming_state_ptr->decoder.stream_state = STREAM_STATE_CREATED;
            /* STARTED Notification will send in HandleStreamNotifications() in START_PLAY */
        }
        DumpCurrentStreamState(streaming_state_ptr);
        EPGE_DBG(("STREAMSTATE_HandleServiceSuspended: is_notified = %d",is_notified));
    }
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

static XSTATUS SetLvpUpdateTriggerOffset(STREAMING_STATE *streaming_state_ptr,XCONNECTION play_xconn)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG interval = 0;
    EPGE_ENTRY_DBG(("SetLvpUpdateTriggerOffset"));

    EPGE_DBG(("SetLvpUpdateTriggerOffset: play_handle = %lu", \
                      play_xconn));

    interval = CLIENT_GetLVPUpdateInterval(streaming_state_ptr->decoder.loc.origin_type);

    if (interval)
    {
        xstatus = XPVR_PlaySetTriggerOffset(play_xconn, interval,
                              XPOSITION_OFFSET_START, LVP_TRIGGER_OFFSET_HANDLE,
                              XPVR_OFFSET_NOTIFICATION_TYPE_TIME_INTERVAL);
    }

    EPGE_EXIT_DBG(("SetLvpUpdateTriggerOffset: Return status = %d", xstatus));
    return xstatus;
}

static STATUS UpdateLVPOnXTVTrigger(_in_ ULONG lvp, _in_ STREAMING_STATE *streaming_state_ptr)
{
    STATUS status = ERROR;

    EPGE_DBG(("UpdateLVPOnXTVTrigger: xtv_param = 0X%x", lvp));

    if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK)
    {
#ifdef ENABLE_MR_DVR_CLIENT
        status = UpdateLastViewedPosition(streaming_state_ptr,lvp);
#endif
    }
    else if (streaming_state_ptr->decoder.loc.origin_type == ORIGIN_TYPE_LOCAL)
    {
        status = ENGAPIXtvEimSetXTVLastPlaybackPosition(&(streaming_state_ptr->decoder.loc),
                                          (XULONG)lvp);
    }

    EPGE_DBG(("UpdateLVPOnXTVTrigger: status = %d", status));

    return status;
}

static STATUS HandleNotifyOffsetReachedEvent(_in_ ULONG handle ,_in_ XCONNECTION xconn,_in_ ULONG xtv_event, _in_ STREAMING_STATE *streaming_state_ptr)
{
    STATUS status = OK;
    USHORT offset_handle = 0;
    LONG lvp= 0;

    offset_handle = (handle>>16) & 0xFFFF;

    EPGE_DBG(("UpdateLVPOnXTVTrigger: offset_handle = 0X%x", offset_handle));

    switch(offset_handle)
    {
#ifdef FEATURE_HEP_BILL_ON_VIEW
        case BILL_ON_VIEW_TRIGGER_OFFSET_HANDLE:
            BILLONVIEW_HandleStreamNotifications(xtv_event, xconn,
              (CONTEXT_ID)streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id,
              &(streaming_state_ptr->decoder.loc));
            break;
#endif

        case LVP_TRIGGER_OFFSET_HANDLE:
            /* MSB 16 bit : User parameter, 16 bit LSB time offset Seconds */
            lvp = ((handle & 0x0000FFFF)) * 1000; /*converting to millisecond*/
            UpdateLVPOnXTVTrigger(lvp,streaming_state_ptr);
            break;

        case OFFSET_HANDLE_SKIP_WINDOW_INTRO_START:
        case OFFSET_HANDLE_SKIP_WINDOW_INTRO_END:
        case OFFSET_HANDLE_SKIP_WINDOW_SUMMARY_START:
        case OFFSET_HANDLE_SKIP_WINDOW_SUMMARY_END:
        case OFFSET_HANDLE_SKIP_WINDOW_CREDITS_START:
        case OFFSET_HANDLE_SKIP_WINDOW_CREDITS_END:
            UpdateOffsetReachedHandle(offset_handle, streaming_state_ptr, FETCH_OFFSET(handle));/* max supported offset 0xFFFF, ~1092 hours */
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

static BOOLEAN IsNetworkPlayback(STREAMING_STATE *streaming_state_ptr)
{
    BOOLEAN is_nw_playback = FALSE;

    if ((streaming_state_ptr->transition_data.action.loc.origin_type == ORIGIN_TYPE_HOME_NETWORK) ||
        (streaming_state_ptr->transition_data.action.loc.origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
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
static XSTATUS PrepareForNWPlayback(STREAMING_STATE *streaming_state_ptr)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("PrepareForNWPlayback: locator origin type [%d]",
        streaming_state_ptr->transition_data.action.loc.origin_type));

    /* set metadata pending state ir-respective of request is sucess or failure.*/
    SET_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_METADATA);

    /*In case of MRDVR or ABR VOD playback, intiate request to retrieve addtional information from DR module */
    if (CreateDRRequestForPlaybackData(streaming_state_ptr,&streaming_state_ptr->transition_data.action.loc) == OK)
    {
        xstatus = XSTATUS_ASYNCHRONOUS;
    }
    else
    {
        /* if failed , then dont clear metadata pending state but notify EPG about failure*/
        EPGE_ERROR_DBG(("PrepareForNWPlayback:Create DR request failed!!"));
    }

    EPGE_DBG(("PrepareForNWPlayback: pending mask [0x%x] return status [%d]",
                streaming_state_ptr->transition_data.pending_mask, xstatus));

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
    STREAMING_STATE *streaming_state_ptr = NULL;

    STREAM_MODULE_LOCK;

    EPGE_DBG(("STREAMSTATE_PlayBackResponseHandler: DR RequestId [%d] DR request type[%d] response status [%d] ",
        response->request_id, response->request_type,response->response_status));

    status = GetContextIdFromDRRequestId(response->request_id,&context_id);

    if (status == OK)
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        /*Updating metadata request status.*/

        streaming_state_ptr->transition_data.action.md_req_status =
                (response->response_status == DR_RESPONSE_STATUS_SUCCESS)?
                        METADATA_REQ_STATUS_SUCCESS : METADATA_REQ_STATUS_FAILED;

        ProcessStreamTransition(TRANSITION_PENDING_MASK_METADATA,streaming_state_ptr);
    }
    else
    {
        /*This error should not occur in any use case!!!!*/
        EPGE_ERROR_DBG(("STREAMSTATE_PlayBackResponseHandler: Invalid response!!"));
    }

    STREAM_MODULE_UNLOCK;
}

static void DestroyPlaybackDRRequest(STREAMING_STATE *streaming_state_ptr)
{
    STATUS status = ERROR;

    status = DATARETRIEVER_DestroyRequest(streaming_state_ptr->transition_data.action.dr_request_id);
    streaming_state_ptr->transition_data.action.dr_request_id = INVALID_DR_REQUEST_ID;

    /* Clearing metadata pendng bit as the request is cancelled */
    CLEAR_PENDING_TRANSITION(streaming_state_ptr,TRANSITION_PENDING_MASK_METADATA);

    if(streaming_state_ptr->transition_data.pending_mask == TRANSITION_PENDING_MASK_NONE)
    {
        streaming_state_ptr->transition_data.state = TRANSITION_STATE_NONE;
    }
}

/* AI: Return Error status from here. to throw exception*/

static STATUS CreateDRRequestForPlaybackData(_in_ STREAMING_STATE *streaming_state_ptr,_in_ LOCATOR *locator)
{
    STATUS status = ERROR;
    DR_REQUEST request = {0};
    DR_FILTER dr_filter[3] = {{0}};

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
#endif

    if (status == OK)
    {
        request.request_type = DR_REQ_TYPE_PLAYBACK_DATA;
        request.filter_array = dr_filter;
        /* create DR Request for playback data */
        status = DATARETRIEVER_RequestData(&request,0,
         STREAMSTATE_PlayBackResponseHandler,&streaming_state_ptr->transition_data.action.dr_request_id);
    }

    return status;
}
#endif /*FEATURE_DATA_RETRIEVER*/

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
static STATUS NotifyMP_StreamStateChange(_in_ STREAMING_STATE *streaming_state_ptr, _in_ STREAM_STATE streamState)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl     = {MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE};
    MEDIAPLAYER_SESSION_HANDLE session_handle   = INVALID_PLAYER_SESSION_HANDLE;
    STATUS status       = STATUS_CONTINUE;
    BOOLEAN is_valid    = TRUE;

    session_handle = (streamState == STREAM_STATE_STOPPED) ? \
                        streaming_state_ptr->decoder.prev_session_handle : \
                        streaming_state_ptr->decoder.cur_session_handle;

    if (INVALID_PLAYER_SESSION_HANDLE != session_handle)
    {
        EPGE_DBG(("NotifyMP_StreamStateChange: streamState [%d] session_handle[0x%x]", streamState, session_handle));

        /* Only primary context id is support in appEngine */
        mp_notify_pl.session_handle = session_handle;
        mp_notify_pl.context_id = streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;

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
            break;

        case STREAM_STATE_START_FAILED:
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
            EPGE_DBG(("NotifyMP_StreamStateChange: STREAMSTATE_NotifyPlayerEvents() returned status [%d]", status));
        }

        if (STREAM_STATE_STOPPED == streamState)
        {
            /* Prev handle is not valid in MP, if stop is requested by MP.
             * MP Will return STATUS_CONTINUE which shouldnt be notified to EPG.
             * Incase of MP starts live and JEPG stops live then Previous handle
             * will be valid which will be consumed by MP.
             */
            SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.prev_session_handle = INVALID_PLAYER_SESSION_HANDLE);
            status = OK;
        }
    }

    EPGE_DBG(("NotifyMP_StreamStateChange: Exit status [%d]", status));

    return status;
}

/* Fast channel zap to Tune, this API is triggered */
static STATUS NotifyMP_StreamTuneStateChange(_in_ STREAMING_STATE *streaming_state_ptr, _in_ TUNE_STATE tune_state)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_notify_pl = {MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE};
    STATUS status = STATUS_CONTINUE;
    BOOLEAN is_valid = TRUE;

    EPGE_DBG(("NotifyMP_StreamTuneStateChange: tune_state [%d] session_handle[0x%x]",
                        tune_state, streaming_state_ptr->zapping_state.session_handle));

    if (INVALID_PLAYER_SESSION_HANDLE != streaming_state_ptr->zapping_state.session_handle)
    {
        mp_notify_pl.session_handle = streaming_state_ptr->zapping_state.session_handle;
        mp_notify_pl.context_id = streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id;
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

STATUS STREAMSTATE_UplayerEventHandler(_in_ ULONG  event, _in_ void *payload)
{
    STATUS status = PLAYER_STATUS_ERROR;
    PLAYER_NOTIFY_PAYLOAD *player_pl = (PLAYER_NOTIFY_PAYLOAD *)payload;

    EPGE_DBG(("STREAMSTATE_UplayerEventHandler: event = %d", event));

    if(NULL == player_pl)
    {
        EPGE_ERROR_DBG(("STREAMSTATE_UplayerEventHandler: Payload is NULL"));
        return status;
    }

    switch(player_pl->notification)
    {
        case PLAYER_NOTIFY_SESSION_START_ERROR:
        case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            status = ProcessStreamError(player_pl);
            break;

        case PLAYER_NOTIFY_SESSION_STARTED:
        case PLAYER_NOTIFY_SESSION_STOPPED:
            status = ProcessSessionNotification(player_pl);
            break;

        default:
            EPGE_DBG(("STREAMSTATE_UplayerEventHandler: In default case"));
            break;
    }
    return status;
}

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
    STREAMING_STATE *streaming_state_ptr = NULL;

    status = GetContextIDFromSessionHandle(session_handle, &context_id);

    if (status == OK)
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);

        if (NULL != streaming_state_ptr)
        {
            /* Update the transition params */
            streaming_state_ptr->transition_data.action.context_id =
                payload->context_id;
            memcpy((UBYTE *)streaming_state_ptr->transition_data.action.loc.content_identifier,
                (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
            if (streaming_state_ptr->transition_data.state != TRANSITION_STATE_PENDING)
            {
                streaming_state_ptr->transition_data.state = TRANSITION_STATE_PENDING;
                streaming_state_ptr->transition_data.type = TRANSITION_TYPE_STREAMING_TO_STREAMING;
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
    STREAMING_STATE *streaming_state_ptr = NULL;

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
                    EPGE_DBG(("ProcessContentStreamingStartRequest: CA viewed is FALSE for PPV event"));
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
                    streaming_state_ptr = GetStreamStateReferenceFromContextID(payload->context_id);

                    if(NULL != streaming_state_ptr)
                    {
                        streaming_state_ptr->decoder.uplayer_data.session_handle = session_handle;
                        streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTING;
                        streaming_state_ptr->decoder.stream_type = STREAM_TYPE_CONTENT_STREAMING;
                        memcpy((UBYTE *)streaming_state_ptr->decoder.loc.content_identifier,
                            (UBYTE *)payload->content_id, EPGE_MAX_LOCATOR_URI_LENGTH);
                                memcpy((UBYTE *)streaming_state_ptr->decoder.dev_ip_address,
                                    (UBYTE *)remote_client_info.dev_ip, REMOTE_DEVICE_IP_MAX_LENGTH);
                    }
                }
                else
                {
                    remote_action_error_code = MapUplayerErrorToCoreError(status);
                    EPGE_DBG(("ProcessContentStreamingStartRequest: UPLAYERCLIENT_StartSession FAILED"));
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

static STATUS ProcessStreamError(_in_ PLAYER_NOTIFY_PAYLOAD *payload)
{
    STATUS status = PLAYER_STATUS_ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    STREAMING_STATE *streaming_state_ptr = NULL;

    status = GetContextIDFromSessionHandle(payload->handle, &context_id);
    EPGE_DBG(("ProcessStreamError: Calling GetContextIDFromSessionHandle with handle = %d "
        "reason = %d context_id %d",
        payload->handle,
        payload->reason,
        context_id));

    if ( (status == OK) && (context_id != CONTEXT_ID_INVALID) )
{
        status = UPLAYERCLIENT_StopSession(payload->handle, payload->reason);

        EPGE_DBG(("ProcessStreamError: UPLAYERCLIENT_StopSession returns status = %d", status));

        if(status == PLAYER_STATUS_OK)
{
            streaming_state_ptr = GetStreamStateReferenceFromContextID(payload->context_id);

            if(NULL != streaming_state_ptr )
            {
                streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
            }
        }
    }
    EPGE_DBG(("ProcessStreamError returns %d", status));
    return status;
}

static STATUS ProcessSessionNotification(_in_ PLAYER_NOTIFY_PAYLOAD *payload)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    PL_REQUEST_START_CONTENT_STREAMING streaming_start_payload = {0};
    STREAMING_STATE *streaming_state_ptr = NULL;

    status = GetContextIDFromSessionHandle(payload->handle, &context_id);
    EPGE_DBG(("ProcessSessionNotification: event = %d, session_handle = %d, context_id = %d",
        payload->notification, payload->handle, context_id));

    if ( (status == OK) && (context_id != CONTEXT_ID_INVALID) )
    {
        streaming_state_ptr = GetStreamStateReferenceFromContextID(context_id);
        if (NULL != streaming_state_ptr)
        {
            switch(payload->notification)
            {
                case PLAYER_NOTIFY_SESSION_STARTED:
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STARTED;
                    break;

                case PLAYER_NOTIFY_SESSION_STOPPED:
                    streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPED;
                    streaming_state_ptr->decoder.uplayer_data.session_handle = ILLEGAL_SESSION_HANDLE;
                    streaming_state_ptr->decoder.context_info.destination_locator.type.context.context_id = CONTEXT_ID_INVALID;
                    memset(streaming_state_ptr->decoder.dev_ip_address, 0, REMOTE_DEVICE_IP_MAX_LENGTH);

                    if (streaming_state_ptr->transition_data.state == TRANSITION_STATE_PENDING)
                    {
                        streaming_start_payload.context_id =
                            streaming_state_ptr->transition_data.action.context_id;
                        memcpy((UBYTE *)streaming_start_payload.content_id,
                            (UBYTE *)streaming_state_ptr->transition_data.action.loc.content_identifier,
                            EPGE_MAX_LOCATOR_URI_LENGTH);
                        EPGE_DBG(("ProcessSessionNotification: Starting the pending streaming"));
                        ProcessContentStreamingStartRequest(&streaming_start_payload);
                        ClearTransitionData(streaming_state_ptr);
                    }
                    /* Notify PMM that content streaming is stopped */
                    if( (STREAMSTATE_IsContentStreamingActive() == FALSE) &&
                        (f_stream_status_cb != NULL) )
                    {
                        f_stream_status_cb();
                    }
                    break;

                default:
                    EPGE_DBG(("ProcessSessionNotification: In default case"));
                    break;
            }
        }
    }
    EPGE_DBG(("ProcessSessionNotification returns %d", status));
    return status;
}
#endif /* FEATURE_CONTENT_STREAMING */

XSTATUS STREAMSTATE_GetXConnInfo(XCONNECTION xconn, STREAM_XCONN_INFO *xconn_info)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XPVR_XCON_INFO  pxconn_info  = {0};

    if(xconn_info != NULL)
    {
        xstatus = XPVR_GetXconnInfo(xconn, &pxconn_info);
    }

    if(xstatus == XSTATUS_OK)
    {
        xconn_info->con_type = pxconn_info.xcon_type;
        xconn_info->stream_status = pxconn_info.stream_status;
        xconn_info->prog_id = pxconn_info.prog_id;
        xconn_info->conn_id = pxconn_info.conn_id;
        xconn_info->file_duration = pxconn_info.file_duration;
        xconn_info->file_cut_position = pxconn_info.file_cut_position;
    }
    return xstatus;
}


XSTATUS STREAMSTATE_SwapProperty(_in_ CONTEXT_ID context_id1, _in_  CONTEXT_ID context_id2 , STREAMSTATE_PROPERTY  property )
{
    USHORT count = 0 ;
    USHORT context_index1 = CONTEXT_ID_INVALID;
    USHORT context_index2 = CONTEXT_ID_INVALID;
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG((" STREAMSTATE_SwapProperty  context_id1 = %d  context_id2 property = %d ", context_id1 , context_id2 , property));
    for ( count =0 ; count < MAX_NUMBER_OF_CONTEXTS ; count++)
    {
        if (context_id1 == f_streaming_state[count].decoder.context_info.destination_locator.type.context.context_id)
        {
            EPGE_DBG(( " context_id1 matched count = %d ",count));
            context_index1 = count;
        }
        if (context_id2== f_streaming_state[count].decoder.context_info.destination_locator.type.context.context_id)
        {
            EPGE_DBG(("  context_id2 matched count = %d \n",count));
            context_index2 = count;
        }
    }
    if (( context_id1 ==  CONTEXT_ID_INVALID) || ( context_id2 ==  CONTEXT_ID_INVALID))
    {
        EPGE_DBG((" One of the context is invalid  context_id1= %d context_id2 = %d ",context_id1 , context_id2));
        xstatus = XSTATUS_ERROR;
    }
    else
    {
        switch (property)
        {
            case PROPERTY_LIVE:
            {
                XPVR_LIVE_TYPE temp_live_type = f_streaming_state[context_index1].decoder.live_type;
                f_streaming_state[context_index1].decoder.live_type =  f_streaming_state[context_index2].decoder.live_type;
                f_streaming_state[context_index2].decoder.live_type =  temp_live_type;
                xstatus = XSTATUS_OK;
                EPGE_DBG((" updated property live "));
                break;
            }
            default:
            {
                EPGE_DBG((" Property missing "));
                break;
            }
        }
    }
    return  xstatus;

}

void STREAMSTATE_GetLiveType( _in_ CONTEXT_ID context_id, _out_ XPVR_LIVE_TYPE  *live_type)
{

    UBYTE  count;

    for(count = 0; count < MAX_NUMBER_OF_CONTEXTS; count++)
    {
        if(context_id ==f_streaming_state[count].decoder.context_info.destination_locator.type.context.context_id)
        {
            *live_type = f_streaming_state[count].decoder.live_type;
            break;
        }
    }
    if (count == MAX_NUMBER_OF_CONTEXTS)
    {
        *live_type = XPVR_LIVE_TYPE_UNDEF;
    }
}

 STATUS ENGAPIStreamStateGetAppContextsList(_out_ CONTEXT_ID *context_id_list,
                    _out_ USHORT *used_no_contexts)
{
    USHORT max_no_contexts = 0;
    STATUS status = ERROR;
    UBYTE context_index = 0;
    UBYTE   context_id_index = 0;

    STREAM_MODULE_LOCK;
    if ((NULL != context_id_list) && (NULL != used_no_contexts))
    {
        status = APIGetNoOfContexts (&max_no_contexts, used_no_contexts);
        EPGE_DBG(( "  ENGAPIStreamStateGetAppContextsList  used_no_contexts = %d ",*used_no_contexts));
        if (OK == status)
        {
            for (context_index = 0; context_index < *used_no_contexts;context_index++)
            {
#ifdef FEATURE_CONTENT_PREDICTION
                /* Prediction contexts shall not be included in Context ID list given to Application.*/
                if (PREDICTION_IsPredictionContext(f_streaming_state[context_index].decoder.context_info.destination_locator.type.context.context_id) == FALSE)
#endif
                {
                    *(context_id_list + context_id_index) =
                    (CONTEXT_ID)f_streaming_state[context_index].decoder.context_info.destination_locator.type.context.context_id;
                    context_id_index++;
                }
            }
            *used_no_contexts =  context_id_index;
            EPGE_DBG( ( "  ENGAPIStreamStateGetAppContextsList  after update used_no_contexts = %d ",*used_no_contexts));
        }
    }
    STREAM_MODULE_UNLOCK;

    return status;

}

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
    if ((NULL != streaming_state_ptr) && (IS_LIVE_RUNNING(streaming_state_ptr)))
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

static XSTATUS SetContentTriggerOffsets(_in_ STREAMING_STATE *streaming_state_ptr,
                                        _in_ XCONNECTION play_xconn)
{
    XSTATUS xstatus = XSTATUS_OK;
    CONTENT_OFFSET_INFO_LIST offset_info_list = {0};
    USHORT count = 0;

    EPGE_DBG(("SetContentTriggerOffsets: play_handle = %lu", play_xconn));

    xstatus = ENGAPIXTVEIMGetNumOfOffsets(&streaming_state_ptr->decoder.loc, &offset_info_list.num_of_offsets);
    if((XSTATUS_OK == xstatus) && (0 < offset_info_list.num_of_offsets) && \
       (CONTENT_OFFSET_TYPE_LAST > offset_info_list.num_of_offsets))
    {
        offset_info_list.offset_info = (CONTENT_OFFSET_INFO *)APIMalloc(offset_info_list.num_of_offsets * sizeof(CONTENT_OFFSET_INFO));
        if(NULL != offset_info_list.offset_info)
        {
            xstatus = ENGAPIXTVEIMGetContentOffsetInfo(&streaming_state_ptr->decoder.loc, &offset_info_list);
            if((XSTATUS_OK == xstatus) && (CONTENT_OFFSET_TYPE_LAST > offset_info_list.num_of_offsets))
            {
                for(count = 0; count < offset_info_list.num_of_offsets; count++)
                {
                    if((CONTENT_OFFSET_TYPE_INTRO_START <= offset_info_list.offset_info[count].offset_type) && \
                       (CONTENT_OFFSET_TYPE_LAST > offset_info_list.offset_info[count].offset_type))
                    {
                        xstatus |= XPVR_PlaySetTriggerOffset(play_xconn,
                                        (OFFSET_HANDLE)offset_info_list.offset_info[count].offset_value,/* time offset in seconds */
                                        XPOSITION_OFFSET_START,
                                        offset_info_list.offset_info[count].offset_type,
                                        XPVR_OFFSET_NOTIFICATION_TYPE_NORMAL_SPEED_REPEAT);
                    }
                }
            }
            APIFree(offset_info_list.offset_info);
            offset_info_list.offset_info = NULL;
        }
    }
    EPGE_DBG(("SetContentTriggerOffsets: xstatus = %d num of offsets = %d", \
                              xstatus, offset_info_list.num_of_offsets));

    return xstatus;
}

static XSTATUS UpdateOffsetReachedHandle(_in_ OFFSET_HANDLE offset_handle,
                 _in_ STREAMING_STATE *streaming_state_ptr, _in_ ULONG offset_value)
{
    XSTATUS              xstatus = XSTATUS_ERROR;
    CONTENT_OFFSET_TYPE  offset_type = CONTENT_OFFSET_TYPE_LAST;
    STREAM_TYPE          stream_type = STREAM_TYPE_NONE;

    if((NULL != streamOffsetReachedCallback) && (NULL != streaming_state_ptr))
    {
        stream_type = streaming_state_ptr->decoder.stream_type;
        offset_type = (CONTENT_OFFSET_TYPE)offset_handle;

        NotifyJava_StreamOffsetReached(stream_type, (USHORT)offset_type, offset_value);
        xstatus = XSTATUS_OK;
    }

    return xstatus;
}

XSTATUS STREAMSTATE_GetStreamType(_in_ XCONNECTION xconnection, _out_ STREAM_TYPE *stream_type)
{
    XSTATUS         xstatus               = XSTATUS_ERROR;
    STREAMING_STATE *streaming_state_ptr  = NULL;

    if ((NULL != stream_type) && (XCONNECTION_INVALID != xconnection))
    {
        STREAM_MODULE_LOCK;
        streaming_state_ptr = GetStreamStateReferenceFromXconn(xconnection);

        if ((NULL != streaming_state_ptr) && IS_STREAM_ACTIVE(streaming_state_ptr))
        {
            *stream_type = streaming_state_ptr->decoder.stream_type;
            xstatus = XSTATUS_OK;
        }
        STREAM_MODULE_UNLOCK;
    }

    return xstatus;
}
#ifdef FEATURE_USB_CAM
static XSTATUS HandleStopLive(_in_out_ STREAMING_STATE *streaming_state_ptr)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if(IS_LIVE_RUNNING(streaming_state_ptr))
    {
        ConfigureLiveVideoStopMode(streaming_state_ptr,XSTOP_MODE_DEFAULT);
        xstatus = XPVR_StopLiveViewing(streaming_state_ptr->decoder.xconn);
        if(xstatus == XSTATUS_OK)
        {
            /* Clear the current decoder info */
            streaming_state_ptr->decoder.xconn = XCONNECTION_INVALID;
            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOPPING;
            SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.prev_session_handle = streaming_state_ptr->decoder.cur_session_handle);
            SET_MP_SESSION_HANDLE(streaming_state_ptr->decoder.cur_session_handle = INVALID_PLAYER_SESSION_HANDLE);
        }
        else
        {
            streaming_state_ptr->decoder.stream_state = STREAM_STATE_STOP_FAILED;
            EPGE_FATAL_DBG(("HandleStopLive : Stream failed to stop xstatus =%d",xstatus));
        }
    }
    else
    {
        /* CQ762335: If stream stop request is already made.
        xstatus is set to XSTATUS_OK, to avoid throwing exception to application*/
        ClearTransitionData(streaming_state_ptr);
        xstatus = XSTATUS_OK;
    }
    EPGE_DBG(("HandleStopLive: XPVR_StopLiveViewing status %d",xstatus));
    return xstatus;
}

static XSTATUS HandleThirdPartyService(_in_out_ STREAMING_STATE *streaming_state_ptr)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG((" HandleThirdPartyService : tuning to Third party servcie for CAM LIVE\n"));
    /*Set the Transition state as In progress and current live type as CAM*/
    streaming_state_ptr->transition_data.state = TRANSITION_STATE_PROGRESS;
    streaming_state_ptr->transition_data.action.is_decoding_via_cam = TRUE;
    streaming_state_ptr->transition_data.action.type = STREAM_TYPE_LIVE;
    streaming_state_ptr->transition_data.action.live_type = XPVR_LIVE_TYPE_USB_CAM;

	streaming_state_ptr->transition_data.action.loc.loc.srv_ref.service_id = streaming_state_ptr->decoder.loc.loc.srv_ref.service_id;
    streaming_state_ptr->transition_data.action.loc.loc.srv_ref.original_network_id = streaming_state_ptr->decoder.loc.loc.srv_ref.original_network_id;
	streaming_state_ptr->transition_data.action.loc.loc.srv_ref.transport_stream_id = streaming_state_ptr->decoder.loc.loc.srv_ref.transport_stream_id;

    xstatus = ProcessPendingAction(FALSE, streaming_state_ptr);
    EPGE_DBG(("HandleThirdPartyService: xstatus = %d",xstatus));
    return xstatus;
}
#endif/*FEATURE_USB_CAM*/
