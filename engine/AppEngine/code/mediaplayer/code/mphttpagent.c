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
*  Project Name        :  AppEngine - MediaPlayer                             *
*  Task/Module Name    :  Media Player, HTTP content player Agent Module      *
*  File Name           :  mphttpagent.c                              *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface to handle HTTP content     *
*                         playback functionality.                             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.01  $$Author:   vijayp  $$Date:   Jun 01 2013 15:56:06    $ *
*                                                                             *
******************************************************************************/
#include "type.h"

#if ( defined FEATURE_IP_HTTP_TS_PLAYBACK || defined FEATURE_NONTS_PLAYBACK )
#include <stdio.h>
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apierror.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apiplay.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicaprv.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "api_vod.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "storage.h"

#include "appbase.h"
#include "appevent.h"
#include "mediaplayer.h"
#include "appeng_mutex.h"
#include "player.h"
#include "mpagent.h"
#include "mphttpagent.h"
#include "uplayer.h"
#ifdef FEATURE_ABR_CLEAR
#include "content_util.h"
#endif
/*For Logger*/
#include "appenglog.h"
#include "stream.h"
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_MEDIAPLAYER_DBG(params)
    #define EPGE_MIL_DBG(params)   \
               APPENG_INFO_HDR; 	  \
               EngineDebug params
#else
    #define EPGE_DBG(params)
    #define EPGE_MIL_DBG(params)
#endif

#define MIN(a, b)	(((a) < (b)) ? a : b)

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT

#define HLS_URL_IS_M3U8        ".m3u8"

#define ILLEGAL_CLIENT_HANDLE            (0xffff)
#define START_POSITION_IN_MILISECONDS    (1000)

static STATUS UnifiedPlayerToHTTPClBk(_in_ PLAYER_CLIENT_HANDLE client_handle,
                                      _in_ PLAYER_NOTIFY_PAYLOAD *params);
static void StreamPlaySuccess(void);
static void ClearPlayerConfiguration(void);
static void NotifyUnifiedPlayerErrorsToMPErrorrs(_in_ PLAYER_NOTIFY_PAYLOAD* payload);



typedef struct _MPHTTP_PENDING_REQ_INFO
{
    MEDIAPLAYER_START_PARAM start_param;
    MEDIAPLAYER_SESSION_HANDLE pending_session_handle;
    BOOLEAN is_force_stop_needed;
} MPHTTP_PENDING_REQ_INFO;

typedef enum _MPHTTP_STATE
{
    MPHTTP_STATE_NONE = 0,
    MPHTTP_STATE_PLAY_STARTING = 1,        /* Play start requested  */
    MPHTTP_STATE_PLAY_STARTED = 2,         /* Play streaming started */
    MPHTTP_STATE_PLAY_STOPPED = 3,         /* Play stopped */
    MPHTTP_STATE_PLAY_STOPPING = 4,        /* Play stop requested */
    MPHTTP_STATE_LAST
} MPHTTP_STATE;

typedef struct _MPHTTP_SESSION_INFO
{
    MPHTTP_PENDING_REQ_INFO pending_req;
    MEDIAPLAYER_SESSION_HANDLE mp_session_handle;
    MEDIAPLAYER_SESSION_HANDLE up_session_handle;
    //BOOLEAN is_stop_in_progress;/* Not required after caching the  session state*/
    BOOLEAN is_waiting_for_decoder_stop;
    MPHTTP_STATE state;
} MPHTTP_SESSION_INFO;

typedef struct _MPHTTP_CURRENT_PLAYBACK_INFO
{
    BOOLEAN is_playback_started_with_first_frame;
    BOOLEAN is_playback_running;   /* Flag to indicate whether playback is running or not */
    BOOLEAN is_set_position_call_trigger;
    BOOLEAN is_need_to_set_plbk_startparam;
    BOOLEAN is_drm_content;
    BOOLEAN is_video_profile_change_notification_before_comp_start;  /* Flag to handle edge case scenario where video_profile_change event comes before first_frame_present event */
    char     current_resolution[MAX_RESOLUTION_STR_LEN];
    uint32_t buffer_start_time;
    uint32_t first_frame_render_time;
    uint32_t current_playback_bandwidth;
    LONG     current_position;
    uint64_t current_bitrate_info;
    uint32_t rate_switch_indx;
    MEDIAPLAYER_BITRATESWITCH_INST rate_switch[MAX_METRICS_INST];
} MPHTTP_CURRENT_PLAYBACK_INFO;

typedef struct _MPHTTP_PLAY_REBUFFER_INFO
{
    uint32_t    rebuffer_count;
    ULONG       total_rebuffer_time;
    double      rebuffer_percentage;
    MEDIAPLAYER_BUFFERING_INST    rebuffer_inst[MAX_METRICS_INST];
}MPHTTP_PLAY_REBUFFER_INFO;

typedef struct _VIDEO_RESOLUTION{
    int h_res;
    int v_res;
} Res;

//mapping for resolution enum to horizontal and verical resoution
typedef struct _resItems{
    MEDIAPLAYER_VIDEO_RESOLUTION_PROFILE res_id;
    Res res_cap;
} resItem;

resItem resItemPara[]= {
            { MEDIAPLAYER_VIDEO_RESOLUTION_NONE,  { -1, -1} },
            //SD
            { MEDIAPLAYER_VIDEO_RESOLUTION_180x144, { 180, 144 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_360x288, { 360, 288} },
            { MEDIAPLAYER_VIDEO_RESOLUTION_450x360 , { 450, 360 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_600x480 , { 600, 480 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_720x576 , { 720, 576 } },
            //HD
            { MEDIAPLAYER_VIDEO_RESOLUTION_256x144 , { 256, 144 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_512x288  , { 512, 288 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_640x360  , { 640, 360 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_854x480   , { 854, 480 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_1024x576  , { 1024, 576 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_1280x720  , { 1280, 720 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_1920x1080 , { 1920, 1080} },
            { MEDIAPLAYER_VIDEO_RESOLUTION_1920x1084 , { 1920, 1084} },
            //UHD
            { MEDIAPLAYER_VIDEO_RESOLUTION_1280x736  , { 1280, 736 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_1920x1088 , { 1920, 1088 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_2560x1440 , { 2560, 1440 } },
            { MEDIAPLAYER_VIDEO_RESOLUTION_3840x2176 , { 3840, 2176} },
    };

static MPHTTP_SESSION_INFO f_session_info;
static MPHTTP_CURRENT_PLAYBACK_INFO f_playback_info = {0};
static PLAYER_CLIENT_HANDLE f_up_client_handle = ILLEGAL_CLIENT_HANDLE;
static LONG f_client_data = (LONG)&f_up_client_handle;

static MPHTTP_PLAY_REBUFFER_INFO f_play_rebuffer_info = {0};
static ULONG f_underflow_start_time = 0;
static ULONG f_underflow_stop_time = 0;

static void ProcessPendingRequest(void);

static MEDIAPLAYER_STATUS HandleNewPlayRequest(_in_ MEDIAPLAYER_START_PARAM* start_param,
                                               _in_ MEDIAPLAYER_SESSION_HANDLE session_handle);

#if 0
/* Code not required. Retained for leagacy history maintaince*/
static MEDIAPLAYER_STATUS HandleLegacyTransition(_in_ MEDIAPLAYER_START_PARAM* start_param,
                                                 _in_ MEDIAPLAYER_SESSION_HANDLE session_handle);

#endif
static void GetPlayerConfiguration(_in_ MEDIAPLAYER_START_PARAM* mp_start_param,
                                   _out_ PLAYER_SESSION_START_PARAM* pl_start_param);

static Res ResFromEnum(MEDIAPLAYER_VIDEO_RESOLUTION_PROFILE res_id);

static void HandleSessionError(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static void HandleSessionSpeed(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static void HandleSessionADStarted(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static void HandleSessionVideoProfileChange(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static void HandleSessionCurrentPlaybackBandwidthChange(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static void HandleSessionPlayerABRAssetInfo(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static void HandleSessionPosition(_in_ PLAYER_NOTIFY_PAYLOAD* payload);

static MEDIAPLAYER_STATUS ConvertPlayerStatusToMPStatus(STATUS status);

static void ResetSessionInfo(void);

static void ResetPlaybackInfo(void);

#endif

/*--------------------------- STATIC DECLARATIONS -----------------------------*/

static MEDIAPLAYER_STATUS MPHttpAgentCheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS MPHttpAgentStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS MPHttpAgentStopPlay (_in_ MP_REQ_INFO *mp_req_info);

static MEDIAPLAYER_STATUS MPHttpAgentSetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                          _in_ LONG speed,
                                          _out_ MEDIAPLAYER_REQUEST_STATUS *req_status);
static MEDIAPLAYER_STATUS MPHttpAgentSetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                             _in_ MEDIAPLAYER_OFFSET origin,
                                             _in_ LONG position);
static MEDIAPLAYER_STATUS MPHttpAgentGetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                          _out_ LONG *speed);
static MEDIAPLAYER_STATUS MPHttpAgentGetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                             _out_ LONG   *position);
static MEDIAPLAYER_STATUS MPHttpAgentGetDuration (_in_ MP_REQ_INFO *mp_req_info,
                                             _out_ ULONG   *duration);

static MEDIAPLAYER_STATUS MPHttpAgentGetAudioTrackList(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list);

static MEDIAPLAYER_STATUS MPHttpAgentGetAdList(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AD_LIST *ad_list);

static MEDIAPLAYER_STATUS MPHttpAgentGetMetadata(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_METADATA *metadata);

static MEDIAPLAYER_STATUS MPHttpAgentGetBufferProgressMetadata(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_BUFFER_PROGRESS_METADATA *mp_play_buffer_progress_metadata);

static MEDIAPLAYER_STATUS MPHttpAgentEnableAudioTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id);

static MEDIAPLAYER_STATUS MPHttpAgentGetNoOfAudioTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *audio_track_count);

static MEDIAPLAYER_STATUS MPHttpAgentGetAudioTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track);

static MEDIAPLAYER_STATUS MPHttpAgentGetTextTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track);

static MEDIAPLAYER_STATUS MPHttpAgentGetNoOfTextTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *text_tracks_count);

static MEDIAPLAYER_STATUS MPHttpAgentEnableTextTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id);

static MEDIAPLAYER_STATUS MPHttpAgentGetPlayStatusInfo(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_PLAY_STATUS_INFO *mp_play_status_info);

static MEDIAPLAYER_STATUS MPHttpAgentSetLanguageInAdvance(_in_ MP_REQ_INFO *mp_req_info,
                                    _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info);

static MEDIAPLAYER_STATUS ConvertStatusToMPStatus(STATUS status);

static MEDIAPLAYER_STATUS StartHttpPlay(_in_ MEDIAPLAYER_START_PARAM* start_param,
                                   _out_ MEDIAPLAYER_SESSION_HANDLE session_handle);

static MEDIAPLAYER_STATUS MPHttpAgentQueryAgent(_in_ MEDIAPLAYER_QUERY_TYPE query_type,
                                                _in_ MEDIAPLAYER_START_PARAM *start_param,
                                                _out_ void *result);

static MP_AGENT_INTERFACES f_http_agent_functions = {
    MPHttpAgentCheckConflict,
    MPHttpAgentStartPlay,
    MPHttpAgentStopPlay,
    MPHttpAgentSetSpeed,
    MPHttpAgentSetPosition,
    MPHttpAgentGetSpeed,
    MPHttpAgentGetPosition,
    MPHttpAgentGetDuration,
    MPHttpAgentGetAudioTrackList,
    MPHttpAgentEnableAudioTrack,
    MPHttpAgentGetAudioTrackInfo,
    MPHttpAgentGetNoOfAudioTracks,
    MPHttpAgentGetTextTrackInfo,
    MPHttpAgentGetNoOfTextTracks,
    MPHttpAgentEnableTextTrack,
    NULL,
    MPHttpAgentGetAdList,
    MPHttpAgentGetPlayStatusInfo,
    MPHttpAgentGetMetadata,
    MPHttpAgentSetLanguageInAdvance,
    MPHttpAgentGetBufferProgressMetadata,
    MPHttpAgentQueryAgent
};


/*=================== PUBLIC FUNCTIONS IMPLEMENTATION ========================*/

MEDIAPLAYER_STATUS MPHttpAgent_Initialise(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    PLAYER_NOTIFY_EVENT_MASK event_group = {0};
#endif

    EPGE_ENTRY_DBG(("MPHttpAgent_Initialise"));

    mp_status = MEDIAPLAYER_RegisterPlayerAgent(MP_AGENT_HTTP_PLAYER,
                                    &f_http_agent_functions);

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    event_group |= PLAYER_NOTIFY_EVENT_STYPE_HTTP_NON_TS;
    event_group |= PLAYER_NOTIFY_EVENT_STYPE_ABRCONTENT;

    mp_status = PLAYER_RegisterClient((UBYTE *) "MEDIAPLAYER",
                    (PLAYER_CLIENT_CALLBACK_FUNC)UnifiedPlayerToHTTPClBk,
                    f_client_data,
                    event_group,
                    &f_up_client_handle);

    ResetSessionInfo();
    ResetPlaybackInfo();
#endif

    EPGE_EXIT_DBG(("MPHttpAgent_Initialise"));
    return mp_status;
}

MEDIAPLAYER_STATUS MPHttpAgent_Terminate(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPHttpAgent_Terminate"));

    MEDIAPLAYER_DeRegisterPlayerAgent(MP_AGENT_HTTP_PLAYER);

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT

    if(f_up_client_handle != ILLEGAL_CLIENT_HANDLE)
    {
        mp_status = PLAYER_UnRegisterClient(f_up_client_handle);
        f_up_client_handle = ILLEGAL_CLIENT_HANDLE;
        ResetSessionInfo();
        ResetPlaybackInfo();
    }

    EPGE_DBG(("PLAYER_UnRegisterClient status = %d", mp_status));
#endif

    EPGE_EXIT_DBG(("MPHttpAgent_Terminate"));
    return mp_status;
}

/*=================== STATIC FUNCTIONS IMPLEMENTATION ========================*/

static BOOLEAN IsLiveOrPlayback()
{
    XSTATUS status = ERROR;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION xconn = XCONNECTION_INVALID;
    BOOLEAN is_decoding = FALSE;

    status = ENGAPIStreamStateGetCurrentDecoderInfo(&xconn, &stream_type);
    EPGE_DBG(("IsLiveOrPlayback: ENGAPIStreamStateGetCurrentDecoderInfo: stream_type[%d],xconn[%d]", stream_type, xconn));
    if (status == OK)
    {
        switch (stream_type)
        {
            case STREAM_TYPE_LIVE:
            case STREAM_TYPE_PLAYBACK:
            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                is_decoding = TRUE;
                break;
            default:
                break;
        }
    }
    return is_decoding;
}
static MEDIAPLAYER_STATUS MPHttpAgentCheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPHttpAgentCheckConflict"));

    EPGE_EXIT_DBG(("MPHttpAgentCheckConflict"));
    return mp_status;

}

static MEDIAPLAYER_STATUS MPHttpAgentStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    ULONG curr_ticks = 0;

    EPGE_ENTRY_DBG(("MPHttpAgentStartPlay"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
#if 0
    if (f_session_info.is_stop_in_progress == TRUE)
    {
        EPGE_DBG(("Previous session stop in progress, Pending the Request"));
        mp_status = HandleNewPlayRequest(start_param, session_handle);
    }
 /*   Below code is unreachable code as per the mediaplayer design. MediaPlayer
     should trigger the transition between the different agent. In the existing
     product with unified player EPG(Application) stop the live before starting
     the http streaming.Retained  commented code for leagacy history maintaince*/ ~RD */
    else if (ENGAPIStreamStateIsContextActive(start_param->context_id) == TRUE)
    {
        EPGE_DBG(("Handle the JEPG Live to ITV http transition"));
        mp_status = HandleLegacyTransition(start_param, session_handle);
    }
    else
#endif

    APIGetOSTime(&curr_ticks);
    f_playback_info.buffer_start_time = (uint32_t)(curr_ticks * 10);

    if (IsLiveOrPlayback() == TRUE)
    {
        ENGAPIStreamStateStopDecoder();
    }

    mp_status = HandleNewPlayRequest(start_param, session_handle);
    if (mp_status == MP_STATUS_ERROR)
    {
        EPGE_DBG(("No Active session, ready to play"));
        mp_status = StartHttpPlay(start_param, session_handle);
    }
#else
    mp_status = StartHttpPlay(start_param, session_handle);
#endif

    mp_response->content_type = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;

    EPGE_DBG(("MPHttpAgentStartPlay: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPHttpAgentStartPlay"));
    return mp_status;
}

static MEDIAPLAYER_STATUS StartHttpPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MEDIAPLAYER_SESSION_HANDLE session_handle)
{
    STATUS status = ERROR;
    STATUS fd_status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("StartHttpPlay"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    PLAYER_SESSION_START_PARAM session_start_param;
    ULONG up_session_handle = 0;
    ULONG fd_state = PLAYER_CLEAR_MODE_DISABLE;

    memset(&session_start_param,0,sizeof(PLAYER_SESSION_START_PARAM));

    GetPlayerConfiguration(start_param, &session_start_param);

#ifdef SAFEC_LIB_SUPPORT
    memzero_s(&f_play_rebuffer_info,sizeof(MPHTTP_PLAY_REBUFFER_INFO));
    memzero_s(&f_playback_info,sizeof(MPHTTP_CURRENT_PLAYBACK_INFO));
#else
    memset(&f_play_rebuffer_info,0,sizeof(MPHTTP_PLAY_REBUFFER_INFO));
    memset(&f_playback_info,0,sizeof(MPHTTP_CURRENT_PLAYBACK_INFO));
#endif

    f_underflow_stop_time = f_underflow_start_time = 0;

    status = PLAYER_StartSession(session_start_param, &up_session_handle);

    if (status == PLAYER_STATUS_OK)
    {
        fd_status = CLIENT_GetPlayerFDConfiguration(PLAYER_CLEARMODE_SUPPORT, &fd_state);
	if((fd_status == OK) && (PLAYER_CLEAR_MODE_ENABLE == fd_state))
	{
	    VIDEOGUARD_CaOverrideClearModePermission(TRUE);
	}
        f_session_info.mp_session_handle = session_handle;
        f_session_info.state = MPHTTP_STATE_PLAY_STARTING;
        //f_session_info.is_stop_in_progress = FALSE;/* Code not required. Retained for leagacy history maintaince*/
        f_session_info.up_session_handle = up_session_handle;

        /* Enabling subtitle display for VOD/restrt playback. */
        APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)TRUE);
    }
    mp_status = ConvertPlayerStatusToMPStatus(status);
#else
    status = PLAYERHTTP_Play(session_handle, start_param);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    EPGE_DBG(("StartHttpPlay: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("StartHttpPlay"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentStopPlay (_in_ MP_REQ_INFO *mp_req_info)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentStopPlay"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    ULONG   fd_state = PLAYER_CLEAR_MODE_DISABLE;

    status = CLIENT_GetPlayerFDConfiguration(PLAYER_CLEARMODE_SUPPORT, &fd_state);

    if(PLAYER_CLEAR_MODE_ENABLE == fd_state)
    {
	VIDEOGUARD_CaOverrideClearModePermission(FALSE);
    }

    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        status = PLAYER_StopSession(f_session_info.up_session_handle,
                                    PLAYER_STOP_MODE_DEFAULT,
                                    PLAYER_ERROR_REASON_OK);

        if (status == PLAYER_STATUS_OK || status == PLAYER_STATUS_ASYNCHRONOUS)
        {
            f_session_info.state = MPHTTP_STATE_PLAY_STOPPING;
            status = PLAYER_STATUS_OK;
        }
    }
    else if (f_session_info.pending_req.pending_session_handle == mp_req_info->session_handle)
    {
        EPGE_DBG(("Stop call received for the pending request. Set f_session_info.pending_req.is_force_stop_needed to TRUE to indicate that the pending request should not be started during ProcessPendingRequest()") );

        f_session_info.pending_req.is_force_stop_needed = TRUE;
        status = PLAYER_STATUS_OK;
    }

	ClearPlayerConfiguration();
    mp_status = ConvertPlayerStatusToMPStatus(status);
#else
    status = PLAYERHTTP_Stop(mp_req_info->session_handle);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    EPGE_DBG(("MPHttpAgentStopPlay: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPHttpAgentStopPlay"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentSetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                          _in_ LONG speed,
                                          _out_ MEDIAPLAYER_REQUEST_STATUS *req_status)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentSetSpeed"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        status = PLAYER_SetSpeed(f_session_info.up_session_handle, speed);
    }
    mp_status = ConvertPlayerStatusToMPStatus(status);
#else
    status = PLAYERHTTP_SetSpeed(mp_req_info->session_handle, speed);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    *req_status = MEDIAPLAYER_REQUEST_STATUS_SUCCESS;
    EPGE_MIL_DBG(("MPHttpAgentSetSpeed: Exit speed[%ld] mp_status [%d]",speed, mp_status));

    EPGE_EXIT_DBG(("MPHttpAgentSetSpeed"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentSetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                            _in_ MEDIAPLAYER_OFFSET origin,
                                            _in_ LONG position)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentSetPosition"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        status = PLAYER_SetPosition(f_session_info.up_session_handle,
                                    origin, position);
    }
    mp_status = ConvertPlayerStatusToMPStatus(status);
    if((MP_STATUS_OK == mp_status) || (MP_STATUS_ASYNC == mp_status))
    {
        f_playback_info.is_set_position_call_trigger = TRUE;
    }
#else
    status = PLAYERHTTP_SetPosition(mp_req_info->session_handle, origin, position);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    EPGE_DBG(("MPHttpAgentSetPosition: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPHttpAgentSetPosition"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                         _out_ LONG *speed)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentGetSpeed"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        status = PLAYER_GetSpeed(f_session_info.up_session_handle, speed);
    }
    mp_status = ConvertPlayerStatusToMPStatus(status);
#else
    status = PLAYERHTTP_GetSpeed(mp_req_info->session_handle, speed);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    EPGE_DBG(("MPHttpAgentGetSpeed: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPHttpAgentGetSpeed"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                            _out_ LONG   *position)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentGetPosition"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        status = PLAYER_GetPosition(f_session_info.up_session_handle,
                                    PLAYER_OFFSET_BEGINNING,
                                    position);
    }
    mp_status = ConvertPlayerStatusToMPStatus(status);
    if((MP_STATUS_OK == mp_status) && (!f_playback_info.is_set_position_call_trigger))
    {
        f_playback_info.current_position = *position;
    }
#else
    status = PLAYERHTTP_GetPosition(mp_req_info->session_handle, position);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    EPGE_DBG(("MPHttpAgentGetPosition: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPHttpAgentGetPosition"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetAdList(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AD_LIST *ad_list)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentGetAdList"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        mp_status = PLAYER_GetAdList(f_session_info.up_session_handle,
                                        (PLAYER_AD_LIST *)ad_list);
    }
    mp_status = ConvertPlayerStatusToMPStatus(mp_status);
#else
    EPGE_ERROR_DBG(("MPHttpAgentGetAdList: not supported "));
#endif

    EPGE_EXIT_DBG(("MPHttpAgentGetAdList"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetMetadata(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_METADATA *metadata)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    PLAYER_METADATA player_metadata = {0};

    EPGE_ENTRY_DBG(("MPHttpAgentGetMetadata"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        mp_status = PLAYER_GetMetadata(f_session_info.up_session_handle,
                                        &player_metadata);
        EPGE_DBG(("MPHttpAgentGetMetadata(): after calling PLAYER_GetMetadata(): player_status = %d, player_metadata.manifest_type = %d\n", mp_status, player_metadata.manifest_type));
    }

    mp_status = ConvertPlayerStatusToMPStatus(mp_status);
    if(mp_status == MP_STATUS_OK)
    {
        metadata->metadata.vod_md.manifest_type = player_metadata.manifest_type;
    }
    else
    {
        metadata->metadata.vod_md.manifest_type = MEDIAPLAYER_MANIFEST_TYPE_UNDEFINED;
    }
#else
    EPGE_ERROR_DBG(("MPHttpAgentGetMetadata: not supported "));
#endif

    EPGE_EXIT_DBG(("MPHttpAgentGetMetadata"));

    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetBufferProgressMetadata(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_BUFFER_PROGRESS_METADATA *mp_play_buffer_progress_metadata)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    PLAYER_BUFFER_PROGRESS_METADATA player_buffer_progress_metadata = {0};

    EPGE_ENTRY_DBG(("MPHttpAgentGetBufferProgressMetadata"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        mp_status = PLAYER_GetBufferProgressMetadata(f_session_info.up_session_handle,&player_buffer_progress_metadata);
        EPGE_DBG(("PLAYER_GetBufferProgressMetadata: player_status = %d, buffer_progress_percentage= %d", mp_status, player_buffer_progress_metadata.buffer_progress_in_percent));
        mp_status = ConvertPlayerStatusToMPStatus(mp_status);
        if(mp_status == MP_STATUS_OK)
        {
            mp_play_buffer_progress_metadata->buffer_progress_percentage = player_buffer_progress_metadata.buffer_progress_in_percent;
        }

    }
#else
    EPGE_ERROR_DBG(("MPHttpAgentGetBufferProgressMetadata: not supported "));
#endif

    EPGE_EXIT_DBG(("MPHttpAgentGetBufferProgressMetadata"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentQueryAgent(_in_ MEDIAPLAYER_QUERY_TYPE query_type,
                                                _in_ MEDIAPLAYER_START_PARAM *start_param,
                                                _out_ void *result)
{
    STATUS status = MP_STATUS_OK;
    if ((NULL == start_param) || (NULL == result))
    {
        status = MP_STATUS_INVALID_PARAMETER;
    }
    else if (query_type == MP_QUERY_CONTENT_TYPE)
    {
        *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;
    }
    else
    {
        status = MP_STATUS_INVALID_PARAMETER;
    }
    return status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetDuration (_in_ MP_REQ_INFO *mp_req_info,
                                            _out_ ULONG   *duration)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPHttpAgentGetDuration"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        status = PLAYER_GetDuration(f_session_info.up_session_handle,
                                    duration);
    }
    mp_status = ConvertPlayerStatusToMPStatus(status);
#else
    status = PLAYERHTTP_GetDuration(mp_req_info->session_handle, duration);
    mp_status = ConvertStatusToMPStatus(status);
#endif

    EPGE_EXIT_DBG(("MPHttpAgentGetDuration"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetAudioTrackList(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    AUDIO_DESC_EX       audio_desc[MAX_AUDIO_TRACK_COUNT] = {0};
    USHORT              audio_tracks_count = MAX_AUDIO_TRACK_COUNT, active_idx = 0;
    USHORT              idx = 0;
    XCONNECTION         xconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("MPHttpAgentGetAudioTrackList"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, NULL);
    xstatus |= ENGAPIStreamGetAudioTrackList(audio_desc, &audio_tracks_count, &active_idx, xconn);
    if (XSTATUS_OK == xstatus)
    {
        audio_track_list->length = audio_tracks_count;
        for (idx = 0; idx < audio_tracks_count; idx++)
        {
            audio_track_list->audio_track[idx].id = idx;
            strcpy(audio_track_list->audio_track[idx].kind, AUDIO_TRACK_KIND_MAIN);
            audio_track_list->audio_track[idx].label[0] = 0;
#ifdef SAFEC_LIB_SUPPORT
            memcpy_s(audio_track_list->audio_track[idx].language,
                (rsize_t)MAX_ISO_LANG_LEN, audio_desc[idx].lang.lang, (rsize_t)MAX_ISO_LANG_LEN);
#else
            memcpy(audio_track_list->audio_track[idx].language,
                audio_desc[idx].lang.lang, MAX_ISO_LANG_LEN);
#endif
            audio_track_list->audio_track[idx].enabled = (idx == active_idx) ? TRUE : FALSE;
        }
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPHttpAgentGetAudioTrackList"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetNoOfAudioTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *audio_tracks_count)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPHttpAgentGetNoOfAudioTracks"));

    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }
    else if (XSTATUS_OK != ENGAPIStreamGetAudioTrackCount(audio_tracks_count, xconn))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetAudioTrackCount: Failed "));
    }
    else
    {
        mp_status = MP_STATUS_OK;
    }

    EPGE_DBG(("MPHttpAgentGetNoOfAudioTracks mp_status %ld audio_tracks_count %d",
        mp_status, *audio_tracks_count));

    EPGE_EXIT_DBG(("MPHttpAgentGetNoOfAudioTracks"));
    return mp_status;
}


static MEDIAPLAYER_STATUS MPHttpAgentGetAudioTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track)
{
    ENGINE_AUDIO_DESC   engine_audio_desc = {0};
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
    USHORT              active_idx  = 0xFF; /* Invalid index */

    EPGE_ENTRY_DBG(("MPHttpAgentGetAudioTrackInfo"));

    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }
    else if (XSTATUS_OK != ENGAPIStreamGetAudioTrackDesc(audio_track_id, &engine_audio_desc, xconn))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetAudioTrackDesc: Failed "));
    }
    else
    {
        audio_track->id = audio_track_id;
        strcpy(audio_track->kind, AUDIO_TRACK_KIND_MAIN);
        audio_track->label[0] = 0;
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s(audio_track->language, (rsize_t)MAX_ISO_LANG_LEN,
            engine_audio_desc.lang.lang, (rsize_t)MAX_ISO_LANG_LEN);
#else
        memcpy(audio_track->language, engine_audio_desc.lang.lang, MAX_ISO_LANG_LEN);
#endif

        ENGAPIStreamGetActiveAudioTrack(&active_idx, xconn);
        audio_track->enabled = (audio_track_id == active_idx) ? TRUE : FALSE;
        audio_track->audio_comp_type = engine_audio_desc.type;
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPHttpAgentGetAudioTrackInfo"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetNoOfTextTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *text_tracks_count)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPHttpAgentGetNoOfTextTracks"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }

    else if (XSTATUS_OK != ENGAPIStreamGetSubtitleTrackCount(text_tracks_count, xconn))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetTextTrackCount: Failed "));
    }
    else
    {
        mp_status = MP_STATUS_OK;
    }
#endif

    EPGE_DBG(("MPHttpAgentGetNoOfTextTracks mp_status %ld text_tracks_count %d",
        mp_status, *text_tracks_count));

    EPGE_EXIT_DBG(("MPHttpAgentGetNoOfTextTracks"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetTextTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track)
{
    ENGINE_SUBTITLE_PROPERTIES  subt_prop = {0};
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
    USHORT              active_idx  = 0xFF; /* Invalid index */

    EPGE_ENTRY_DBG(("MPHttpAgentGetTextTrackInfo"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }
    else if (XSTATUS_OK != ENGAPIStreamGetSubtitleTrackProperties(text_track_id, xconn, &subt_prop))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetTextTrackDesc: Failed "));
    }
    else
    {
        text_track->id = text_track_id;
        strcpy(text_track->kind, TEXT_TRACK_KIND_MAIN);
        text_track->label[0] = 0;
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s(text_track->language, (rsize_t)MAX_ISO_LANG_LEN,
            subt_prop.iso_lang.lang, (rsize_t)MAX_ISO_LANG_LEN);
#else
        memcpy(text_track->language, subt_prop.iso_lang.lang, MAX_ISO_LANG_LEN);
#endif
        ENGAPIStreamGetActiveSubtitleTrack(&active_idx, xconn);
        text_track->enabled = (text_track_id == active_idx) ? TRUE : FALSE;
        text_track->standard = subt_prop.info.standard;
        text_track->sub_type = subt_prop.info.sub_type;

        mp_status = MP_STATUS_OK;
    }
#endif

    EPGE_EXIT_DBG(("MPHttpAgentGetTextTrackInfo"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentEnableTextTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;


    EPGE_ENTRY_DBG(("MPHttpAgentEnableTextTrack"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type);
    xstatus |= ENGAPIStreamSetActiveSubtitleTrack(text_track_id, xconn);
    if (XSTATUS_OK == xstatus)
    {
        mp_status = MP_STATUS_OK;
    }
#endif

    EPGE_EXIT_DBG(("MPHttpAgentEnableTextTrack"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentEnableAudioTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
    STREAM_COMPONENT_OVERRIDE_INFO stream_comp_override_info;
    ISO639 language;

    EPGE_ENTRY_DBG(("MPHttpAgentEnableAudioTrack"));

    memset(&stream_comp_override_info, 0, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
    memset(&language, 0, sizeof(ISO639));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type);

    stream_comp_override_info.index = audio_track_id;
    stream_comp_override_info.componenet_type = CT_AUDIO;
    stream_comp_override_info.selction_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;

    /*
     * As the API ENGAPIStreamSelectOverrideLanguage() was not supporting the XCONN, (before)
     * so passing it as XCONNECTION_INVALID. In case the requirement is to support XCONN based it has to be changed
     */
    /* Application selection from banner is always a override over the preference with selection of index */
    xstatus |= ENGAPIStreamSelectOverrideLanguage(XCONNECTION_INVALID, &stream_comp_override_info, &language);
    if (XSTATUS_OK == xstatus)
    {
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPHttpAgentEnableAudioTrack"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentGetPlayStatusInfo(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_PLAY_STATUS_INFO *mp_play_status_info)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    PLAYER_PLAY_STATUS_INFO play_status_info = {0};

    EPGE_ENTRY_DBG(("MPHttpAgentGetPlayStatusInfo"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if (f_session_info.mp_session_handle == mp_req_info->session_handle)
    {
        mp_status = PLAYER_GetPlayStatusInfo(f_session_info.up_session_handle,&play_status_info);
        if(mp_status == MP_STATUS_OK)
        {
            mp_play_status_info->average_segment_response_time = play_status_info.average_segment_response_time;
            mp_play_status_info->average_segment_size = play_status_info.average_segment_size;
            mp_play_status_info->average_segment_time = play_status_info.average_segment_time;
            mp_play_status_info->total_segment_response_time = play_status_info.total_segment_response_time;
            mp_play_status_info->total_segment_size = play_status_info.total_segment_size;
            mp_play_status_info->playback_bandwidth = play_status_info.playback_bandwidth;

            /* For any HTTP error encountered prior to the Play status AP call is triggered,
               the DRM flag will be by default false, and the DRM flag will have valid value
               thereafter as the play status API will be modified to have the drm flag.

               For any Decryption errors, the DRM flag will be by default true in HandleSessionError() API.
             */
            f_playback_info.is_drm_content = play_status_info.is_drm_content;

            mp_play_status_info->bitrate = f_playback_info.current_bitrate_info;
            mp_play_status_info->click_to_play = (uint32_t)(f_playback_info.first_frame_render_time - f_playback_info.buffer_start_time);
#ifdef SAFEC_LIB_SUPPORT
            memzero_s(mp_play_status_info->current_resolution,MAX_RESOLUTION_STR_LEN);
            strncpy_s(mp_play_status_info->current_resolution,MAX_RESOLUTION_STR_LEN,f_playback_info.current_resolution,MAX_RESOLUTION_STR_LEN);
#else
            memset(mp_play_status_info->current_resolution,0,MAX_RESOLUTION_STR_LEN);
            strncpy(mp_play_status_info->current_resolution,f_playback_info.current_resolution,MAX_RESOLUTION_STR_LEN);
#endif
            mp_play_status_info->initial_buffer_time = f_playback_info.buffer_start_time;
            mp_play_status_info->play_time = (uint32_t)f_playback_info.current_position;
            mp_play_status_info->rebuffer_count = f_play_rebuffer_info.rebuffer_count;
            mp_play_status_info->rebuffer_percentage = f_play_rebuffer_info.rebuffer_percentage;
            mp_play_status_info->rebuffer_time = (uint32_t)f_play_rebuffer_info.total_rebuffer_time;
#ifdef SAFEC_LIB_SUPPORT
            memcpy_s(mp_play_status_info->rateswitch_inst,sizeof(MEDIAPLAYER_BITRATESWITCH_INST)*MAX_METRICS_INST, \
                    f_playback_info.rate_switch,sizeof(f_playback_info.rate_switch));
            memcpy_s(mp_play_status_info->rebuffer_inst,sizeof(MEDIAPLAYER_BUFFERING_INST)*MAX_METRICS_INST,   \
                    f_play_rebuffer_info.rebuffer_inst,sizeof(f_play_rebuffer_info.rebuffer_inst));
#else
            memcpy(mp_play_status_info->rateswitch_inst,f_playback_info.rate_switch,sizeof(f_playback_info.rate_switch));
            memcpy(mp_play_status_info->rebuffer_inst,f_play_rebuffer_info.rebuffer_inst,sizeof(f_play_rebuffer_info.rebuffer_inst));
#endif
        }

    }
#else
    EPGE_ERROR_DBG(("MPHttpAgentGetPlayStatusInfo: not supported "));
#endif

    EPGE_EXIT_DBG(("MPHttpAgentGetPlayStatusInfo"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPHttpAgentSetLanguageInAdvance(_in_ MP_REQ_INFO *mp_req_info,
                                    _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    STREAM_TYPE         next_stream_type = STREAM_TYPE_NONE;
    STREAM_COMPONENT_OVERRIDE_INFO stream_comp_override_info = {{{0}}, 0};
    DEPLOYMENT_MODE deployment_mode = DEPLOYMENT_MODE_INVALID;
    int str_operation_ret_status = EOK;

    EPGE_ENTRY_DBG(("MPHttpAgentSetLanguageInAdvance"));

    deployment_mode = ENGAPIStorageGetDeploymentMode();

    /* This API will be called by Application, only in case of same channel switching from restart
       playback to live (Switch To Live) to retain the audio & subtitle language, which is selected
       by user in player banner. So, passing next_stream_type as always STREAM_TYPE_LIVE for DTH
       mode and STREAM_TYPE_HTTP_PLAYBACK for Unicast mode */

#ifdef SAFEC_LIB_SUPPORT
    if (ERR_IS_OK(strcmp_s(override_language_info->content_type,MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_LINEAR,&str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    if (0 == strncmp(override_language_info->content_type,MEDIAPLAYER_CONTENT_TYPE_LINEAR,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif
    {
        next_stream_type = (deployment_mode == DEPLOYMENT_MODE_DTH) ?
                            STREAM_TYPE_LIVE : STREAM_TYPE_HTTP_PLAYBACK;
        xstatus = XSTATUS_OK;
    }
#ifdef SAFEC_LIB_SUPPORT
    else if (ERR_IS_OK(strcmp_s(override_language_info->content_type,MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_TSTV_RESTART, &str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    else if (0 == strncmp(override_language_info->content_type,MEDIAPLAYER_CONTENT_TYPE_TSTV_RESTART,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif
    {
        next_stream_type = STREAM_TYPE_HTTP_PLAYBACK;
        xstatus = XSTATUS_OK;
    }
#ifdef SAFEC_LIB_SUPPORT
    else if (ERR_IS_OK(strcmp_s(override_language_info->content_type,MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_VOD, &str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    else if (0 == strncmp(override_language_info->content_type,MEDIAPLAYER_CONTENT_TYPE_VOD,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif
    {
        next_stream_type = STREAM_TYPE_HTTP_PLAYBACK;
        xstatus = XSTATUS_OK;
    }
#ifdef SAFEC_LIB_SUPPORT
    else if (ERR_IS_OK(strcmp_s(override_language_info->content_type,MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_CDVR, &str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    else if (0 == strncmp(override_language_info->content_type,MEDIAPLAYER_CONTENT_TYPE_CDVR,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif
    {
        next_stream_type = STREAM_TYPE_HTTP_PLAYBACK;
        xstatus = XSTATUS_OK;
    }
    else
    {
        EPGE_DBG(("Not Supported Content Type !!!"));
    }

    if (XSTATUS_OK == xstatus)
    {
        /* Cache the selected audio language from banner in advance to override over the
            preference with selection of index */
#ifdef SAFEC_LIB_SUPPORT
        memset_s(&stream_comp_override_info, sizeof(STREAM_COMPONENT_OVERRIDE_INFO), 0,
            sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy_s (stream_comp_override_info.override_lang.lang, sizeof(ISO639),
            override_language_info->audio_language.lang, sizeof(ISO639));
#else
        memset(&stream_comp_override_info, 0, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy (stream_comp_override_info.override_lang.lang,
            override_language_info->audio_language.lang, sizeof(ISO639));
#endif
        stream_comp_override_info.componenet_type = CA_STREAM_TYPE_AUDIO_MASK;
        /*[IPDTH-30792]: There can be use cases, Live & Restart content can have same language
        with multiple audio types (ex:- English & English Dolby). To retain the audio language
        with type, passing selection type as COMPONENT_OVERRIDE_SELECTION_BY_TYPE instead of
        COMPONENT_OVERRIDE_SELECTION_BY_INDEX*/
        stream_comp_override_info.selction_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
        stream_comp_override_info.subcomponent_type = override_language_info->audio_type;
        xstatus |= ENGAPIStreamSelectOverrideLanguageInAdvance(&stream_comp_override_info,
            &override_language_info->audio_language, next_stream_type);

        /* Cache the selected subtitle language from banner in advance to override over
            the preference with selection of index */
#ifdef SAFEC_LIB_SUPPORT
        memset_s(&stream_comp_override_info, sizeof(STREAM_COMPONENT_OVERRIDE_INFO), 0,
            sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy_s (stream_comp_override_info.override_lang.lang, sizeof(ISO639),
            override_language_info->subtitle_language.lang, sizeof(ISO639));
#else
        memset(&stream_comp_override_info, 0, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy(stream_comp_override_info.override_lang.lang,
            override_language_info->subtitle_language.lang, sizeof(ISO639));
#endif
        stream_comp_override_info.componenet_type = CA_STREAM_TYPE_SUBTITLES_MASK;
        stream_comp_override_info.selction_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
        stream_comp_override_info.subtitle_info.standard = override_language_info->subtitle_info.standard;
        stream_comp_override_info.subtitle_info.sub_type = override_language_info->subtitle_info.sub_type;
        xstatus |= ENGAPIStreamSelectOverrideLanguageInAdvance(&stream_comp_override_info,
            &override_language_info->subtitle_language, next_stream_type);
    }

    if (XSTATUS_OK == xstatus)
    {
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPHttpAgentSetLanguageInAdvance"));
    return mp_status;
}


static MEDIAPLAYER_STATUS ConvertStatusToMPStatus(STATUS status)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    switch (status)
    {
        case OK:
            mp_status = MP_STATUS_OK;
            break;

        case ERROR:
            mp_status = MP_STATUS_ERROR;
            break;

        case STATUS_ASYNCHRONOUS:
            mp_status = MP_STATUS_ASYNC;
            break;

        default:
            mp_status = MP_STATUS_ERROR;
            break;
    }

    return mp_status;
}

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT

static void ResetSessionInfo()
{
    f_session_info.mp_session_handle = INVALID_PLAYER_SESSION_HANDLE;
    f_session_info.up_session_handle = ILLEGAL_CLIENT_HANDLE;
    //f_session_info.is_stop_in_progress = FALSE;
    f_session_info.pending_req.pending_session_handle = INVALID_PLAYER_SESSION_HANDLE;
    f_session_info.state = MPHTTP_STATE_NONE;
}

static void ResetPlaybackInfo()
{
    f_playback_info.current_bitrate_info = 0;
    f_playback_info.current_position = 0;
    f_playback_info.buffer_start_time = 0;
    f_playback_info.first_frame_render_time = 0;
    f_playback_info.is_need_to_set_plbk_startparam = FALSE;
    f_playback_info.is_playback_started_with_first_frame = FALSE;
    f_playback_info.is_video_profile_change_notification_before_comp_start = FALSE;
    f_playback_info.is_playback_running = FALSE;
    f_playback_info.is_set_position_call_trigger = FALSE;
    f_playback_info.current_playback_bandwidth = 0;
    f_playback_info.is_drm_content = FALSE;
}

static Res ResFromEnum(MEDIAPLAYER_VIDEO_RESOLUTION_PROFILE res_id) {
    EPGE_ENTRY_DBG(("ResFromEnum"));
    Res res_cap_def = { -1, -1 } ;
    int i = 0;
    for ( i = 0 ; i < MEDIAPLAYER_VIDEO_RESOLUTION_MAX ; i++ ){
        if(resItemPara[i].res_id == res_id){
            return resItemPara[i].res_cap;
        }
    }
    return res_cap_def; // Error value
}

static void GetPlayerConfiguration(MEDIAPLAYER_START_PARAM* mp_start_param,
                                   PLAYER_SESSION_START_PARAM* pl_start_param)
{
    SHORT numerator = 0;
    USHORT denominator = 0;
    pl_start_param->context_id = mp_start_param->context_id;

    pl_start_param->sourceDevType = PLAYER_SOURCE_DEVICE_TYPE_NONE;
    pl_start_param->destnDevType = PLAYER_DESTINATION_DEVICE_TYPE_NONE;
    Res res_cap_def = { -1, -1 };

    if(mp_start_param->content_id[0] != '\0')
    {
#ifndef FEATURE_NONTS_PLAYBACK
        if((NULL != strstr((char *)mp_start_param->content_id,(const char *)HLS_URL_IS_M3U8)))
        {
            pl_start_param->play_type = PLAYER_TYPE_HLS_STREAMING;
            pl_start_param->start_param.abrcontent.position_in_ms =
                mp_start_param->start_param.play_control_param.position;
            pl_start_param->start_param.abrcontent.speed =
                mp_start_param->start_param.play_control_param.speed;

#ifdef FEATURE_ABR_CLEAR
            /* Preprocess the content url mapping it with a content id & propagate it down-layers */
            CU_CreateContentIdentifier(CU_CONTENT_SOURCE_HTTP,
               CU_CONTENT_TYPE_REMOTE,
               (UBYTE *)&mp_start_param->content_id[0],
               pl_start_param->start_param.abrcontent.content_url,
               MAX_CONENTID_STRING_SIZE
              );
#else
            memcpy(pl_start_param->start_param.abrcontent.content_url, mp_start_param->content_id,
                     MIN(MAX_CONENTID_STRING_SIZE,MEDIAPLAYER_MAX_URL_LENGTH)*sizeof(UBYTE));

#endif
            EPGE_DBG(("GetPlayerConfiguration content_url [%s]",pl_start_param->start_param.abrcontent.content_url));
        }
        else
#endif
        {
            pl_start_param->play_type = PLAYER_TYPE_NON_TS_STREAMING;
            PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
                &numerator,
                &denominator,
                mp_start_param->start_param.play_control_param.speed);

            pl_start_param->start_param.http_nonts_play.start_position =
                mp_start_param->start_param.play_control_param.position;
            pl_start_param->start_param.http_nonts_play.stop_position = END_POSITION;
            pl_start_param->start_param.http_nonts_play.speed_num = numerator;
            pl_start_param->start_param.http_nonts_play.speed_den = denominator;
            pl_start_param->start_param.http_nonts_play.thumbnail_seek_interval = mp_start_param->start_param.play_control_param.thumbnail_seek_interval;

            pl_start_param->start_param.http_nonts_play.video_selection_cap.bitrate_cap = mp_start_param->start_param.play_control_param.bitrate_cap;
            res_cap_def = ResFromEnum( mp_start_param->start_param.play_control_param.video_resolution);
            pl_start_param->start_param.http_nonts_play.video_selection_cap.video_h_res = res_cap_def.h_res;
            pl_start_param->start_param.http_nonts_play.video_selection_cap.video_v_res = res_cap_def.v_res;

            EPGE_DBG(("GetPlayerConfiguration video res h_res - v_res :[ %d - %d]",res_cap_def.h_res,res_cap_def.v_res));

#ifdef FEATURE_MULTIDRM_SUPPORT

            memset(&(pl_start_param->plyrdrmInfo),0,sizeof(pl_start_param->plyrdrmInfo));

            if(mp_start_param->mp_drm_info.content_source == CONTENT_SOURCE_SYNAMEDIA)
            {
                if (mp_start_param->mp_drm_info.token_id_len!=0 && mp_start_param->mp_drm_info.asset_id_len!=0)
                {
                    pl_start_param->plyrdrmInfo.auth_token =
                        mp_start_param->mp_drm_info.token_id;

                    pl_start_param->plyrdrmInfo.asset_id =
                        mp_start_param->mp_drm_info.asset_id,

                    pl_start_param->plyrdrmInfo.auth_token_length =
                        mp_start_param->mp_drm_info.token_id_len;

                    pl_start_param->plyrdrmInfo.asset_length =
                        mp_start_param->mp_drm_info.asset_id_len;

                }
                pl_start_param->plyrdrmInfo.content_type =
                  mp_start_param->mp_drm_info.content_type;

                pl_start_param->plyrdrmInfo.content_source = PLAYER_DRM_CONTENT_SOURCE_SYNAMEDIA;

            }
            else if(mp_start_param->mp_drm_info.content_source == CONTENT_SOURCE_THIRD_PARTY)
            {
                if(mp_start_param->mp_drm_info.tp_cp_blob_len!=0)
                {
                    pl_start_param->plyrdrmInfo.tp_cp_blob =
                      mp_start_param->mp_drm_info.tp_cp_blob;

                    pl_start_param->plyrdrmInfo.tp_cp_blob_len =
                      mp_start_param->mp_drm_info.tp_cp_blob_len;

                    if(mp_start_param->mp_drm_info.tp_token_len!=0)
                    {
                        pl_start_param->plyrdrmInfo.tp_tokens =
                          mp_start_param->mp_drm_info.tp_tokens;

                        pl_start_param->plyrdrmInfo.tp_token_len =
                          mp_start_param->mp_drm_info.tp_token_len;
                    }
                    pl_start_param->plyrdrmInfo.content_source = PLAYER_DRM_CONTENT_SOURCE_THIRD_PARTY;
                }
            }
#endif

            memcpy(pl_start_param->start_param.http_nonts_play.content_url, mp_start_param->content_id,
                MIN(MAX_CONTENT_URL_STRING_SIZE,MEDIAPLAYER_MAX_URL_LENGTH)*sizeof(UBYTE));

            if (mp_start_param->abr_vod_download_dir[0] != '\0')
            {
                pl_start_param->lo_plyrnoIpCheck =
                    mp_start_param->start_param.play_control_param.mp_lo_player_noIpCheck;
                memcpy(pl_start_param->start_param.http_nonts_play.abr_vod_download_dir, mp_start_param->abr_vod_download_dir,
                    MEDIAPLAYER_MAX_DLD_DIR_PATH_LENGTH);
                pl_start_param->start_param.http_nonts_play.abr_vod_download_dir[MEDIAPLAYER_MAX_DLD_DIR_PATH_LENGTH] = '\0';

                EPGE_DBG(("GetPlayerConfiguration download_dir [%s]", pl_start_param->start_param.http_nonts_play.abr_vod_download_dir));
            }

            EPGE_DBG(("GetPlayerConfiguration content_url [%s]",pl_start_param->start_param.http_nonts_play.content_url));
        }
    }
}

static void StreamPlaySuccess(void)
{
    STATUS status = ERROR;
    XCONNECTION xconnection = 0;
    SERVICE_REF svc_ref = {0};
    SERVICE_STATUS svc_status = SS_NO_SERVICE_SELECTED;
    BOOLEAN video_plane_enabled = TRUE;

    /*As this new Xconnection is created by core, so engine needs
      to update the stream module with this new xconnection.*/
    status = APIGetXConnectionByType(&xconnection, XCONNTYPE_NETWORK_FILE_PLAYBACK);
    EPGE_DBG(("StreamPlaySuccess: APIGetXConnectionByType() returned"
        " status [%d] and xconnection [%d]", status, xconnection));
    if (OK == status)
    {
        status = APICurrentServiceStatus(&svc_ref, &svc_status, xconnection);
        if (OK == status)
        {
            status = ENGAPIStreamStateHandleHttpPlayback(xconnection, &svc_ref, TRUE);
            EPGE_DBG(("StreamPlaySuccess: ENGAPIStreamStateHandleHttpPlayback() Return status = %u", status));
        }
        else
        {
            EPGE_ERROR_DBG(("StreamPlaySuccess: APICurrentServiceStatus failed, status[%d]", status));
        }
        ENGAPISystemGetVideoPlaneEnableStatus(&video_plane_enabled);
        if (FALSE == video_plane_enabled)
        {
            ENGAPISystemEnableVideoPlane(TRUE);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("StreamPlaySuccess: APIGetXConnectionByType failed, status[%d]", status));
    }
}

static void ClearPlayerConfiguration(void)
{
    STATUS status = ERROR;
    VIDEOGUARD_CaOverrideClearModePermission(FALSE);

    /* Update stream state and decoder info in Engine.*/
    status = ENGAPIStreamStateHandleHttpPlayback(XCONNECTION_INVALID, NULL, FALSE);
    EPGE_DBG(("ClearPlayerConfiguration: ENGAPIStreamStateHandleHttpPlayback - status [0x%x]", status));

}
static STATUS UnifiedPlayerToHTTPClBk(_in_ PLAYER_CLIENT_HANDLE client_handle,
                                      _in_ PLAYER_NOTIFY_PAYLOAD* params)
{
    STATUS status = PLAYER_STATUS_OK;
    PL_GENERIC_EVENT_PAYLOAD* event_payload = NULL;
    PL_PLAYER_VIDEO_PROFILE_CHANGE *pl_vid_profile_change = NULL;
    PL_PLAYER_AD_STARTED_INFO *pl_ad_started_info = NULL;
    PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE *pl_plbk_bandwidth_change = NULL;

    if(params != NULL  && params->client_data == f_client_data)
    {
        EPGE_DBG(("UnifiedPlayerToHTTPClBk notification [%d], handle[%d]",
                 params->notification, params->handle));

        switch (params->notification)
        {
            case PLAYER_NOTIFY_SESSION_STARTED:
            case PLAYER_NOTIFY_SESSION_STOPPED:
            case PLAYER_NOTIFY_SESSION_START_ERROR:
            case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            case PLAYER_NOTIFY_SESSION_STOP_ERRROR:
            case PLAYER_NOTIFY_SESSION_POSITION:
            case PLAYER_NOTIFY_SESSION_SPEED:
            case PLAYER_NOTIFY_SESSION_WARNING:
            case PLAYER_NOTIFY_SESSION_OFFSET_REACHED:
            case PLAYER_NOTIFY_SESSION_BUFFER_DEPTH_EXPIRED:
            case PLAYER_NOTIFY_SESSION_COMPONENT_STATE_CHANGED:
            case PLAYER_NOTIFY_SESSION_ABR_ASSET_INFO:
                APISendSelfEvent(AP_EV_UPLAYER_SESSION, params,
                                sizeof(PLAYER_NOTIFY_PAYLOAD));
                break;
            case PLAYER_NOTIFY_SESSION_AD_STARTED:
                if(params != NULL)
                {
                    event_payload = params->param.u_long[0];

                    if(NULL != event_payload)
                    {
                        pl_ad_started_info = (PL_PLAYER_AD_STARTED_INFO*)APIMalloc(sizeof(PL_PLAYER_AD_STARTED_INFO));
                        if(pl_ad_started_info != NULL)
                        {
                            memcpy(pl_ad_started_info, &(event_payload->httpplyr_ad_started_info), sizeof(PL_PLAYER_AD_STARTED_INFO));
                            params->param.u_long[0] = pl_ad_started_info;
                            APISendSelfEvent(AP_EV_UPLAYER_SESSION, params,
                                sizeof(PLAYER_NOTIFY_PAYLOAD));
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: Memory allocation for pl_ad_started_info failed! Can't process PLAYER_NOTIFY_SESSION_AD_STARTED event."));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: PLAYER_NOTIFY_SESSION_AD_STARTED: video profile info in event_payload is NULL! Can't proceed."));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: PLAYER_NOTIFY_SESSION_AD_STARTED event_payload from uplayer is NULL! Can't proceed."));
                }
                break;

            case PLAYER_NOTIFY_SESSION_VIDEO_PROFILE_CHANGE:
                if(params != NULL)
                {
                    event_payload = params->param.u_long[0];

                    if(NULL != event_payload)
                    {
                        pl_vid_profile_change = (PL_PLAYER_VIDEO_PROFILE_CHANGE *)APIMalloc(sizeof(PL_PLAYER_VIDEO_PROFILE_CHANGE));
                        if(pl_vid_profile_change != NULL)
                        {
                            memcpy(pl_vid_profile_change, &(event_payload->httpplyr_new_video_profile), sizeof(PL_PLAYER_VIDEO_PROFILE_CHANGE));
                            params->param.u_long[0] = pl_vid_profile_change;

                            APISendSelfEvent(AP_EV_UPLAYER_SESSION, params,
                                sizeof(PLAYER_NOTIFY_PAYLOAD));
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: Memory allocation for pl_vid_profile_change failed! Can't process PLAYER_NOTIFY_SESSION_VIDEO_PROFILE_CHANGE event."));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: PLAYER_NOTIFY_SESSION_VIDEO_PROFILE_CHANGE: video profile info in event_payload is NULL! Can't proceed."));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: PLAYER_NOTIFY_SESSION_VIDEO_PROFILE_CHANGE event_payload from uplayer is NULL! Can't proceed."));
                }
                break;

            case PLAYER_NOTIFY_SESSION_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE:
                if(params != NULL)
                {
                    event_payload = params->param.u_long[0];

                    if(NULL != event_payload)
                    {
                        pl_plbk_bandwidth_change = (PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE *)APIMalloc(sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE));
                        if(pl_plbk_bandwidth_change != NULL)
                        {
#ifdef SAFEC_LIB_SUPPORT
                            memcpy_s(pl_plbk_bandwidth_change, sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE), &(event_payload->httpplyr_playback_bandwidth_change), sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE));
#else
                            memcpy(pl_plbk_bandwidth_change, &(event_payload->httpplyr_playback_bandwidth_change), sizeof(PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE));
#endif
                            params->param.u_long[0] = pl_plbk_bandwidth_change;

                            APISendSelfEvent(AP_EV_UPLAYER_SESSION, params,
                                sizeof(PLAYER_NOTIFY_PAYLOAD));
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: Memory allocation for pl_plbk_bandwidth_change failed! Can't process PLAYER_NOTIFY_SESSION_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE event."));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: PLAYER_NOTIFY_SESSION_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE: playback bandwidth info in event_payload is NULL! Can't proceed."));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("UnifiedPlayerToHTTPClBk: PLAYER_NOTIFY_SESSION_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE event_payload from uplayer is NULL! Can't proceed."));
                }
                break;

            default:
                break;
        }
    }
    return status;
}
static void  NotifyUnifiedPlayerErrorsToMPErrorrs(_in_ PLAYER_NOTIFY_PAYLOAD * payload)
{
    STATUS status = ERROR;
    MEDIAPLAYER_ERROR_REASON_DATA   pl_err_data = {0};

    EPGE_DBG(("NotifyUnifiedPlayerErrorsToMPErrorrs: player_error_reason[%d]", payload->reason));

#ifdef SAFEC_LIB_SUPPORT
    memzero_s(&pl_err_data,sizeof(MEDIAPLAYER_ERROR_REASON_DATA));
#else
    memset(&pl_err_data,0,sizeof(MEDIAPLAYER_ERROR_REASON_DATA));
#endif

    switch(payload->reason)
    {
        case PLAYER_ERROR_REASON_IP_NETWORK_DOWN:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_NETWORK_ERROR;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            if(payload->param.u_long[1] < 300)
            {
                sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[1],"R");
            }
            else
            {
                sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[1],"NR");
            }
            break;
        case PLAYER_ERROR_REASON_IP_INVALID_URL:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_NETWORK_INVALID_URL;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",payload->param.u_long[1]);
            break;
        case PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_NETWORK_CONTENT_NOT_FOUND;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            if(payload->param.u_long[1] < 300)
            {
                sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[1],"R");
            }
            else
            {
                sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[1],"NR");
            }
            break;
        case PLAYER_ERROR_REASON_IP_ACCESS_DENIED:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_NETWORK_ACCESS_DENIED;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",payload->param.u_long[1]);
            break;
        case PLAYER_ERROR_REASON_CONNECTION_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_NETWORK_CONNECTION_ERROR;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",payload->param.u_long[1]);
            break;
        case PLAYER_ERROR_REASON_DRM_PROVISIONING_FETCH_ERROR:
        case PLAYER_ERROR_REASON_DRM_PROVISIONING_UPDATE_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_FETCH_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_UPDATE_ERROR:
        case PLAYER_ERROR_REASON_DRM_SERVICE_CERT_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_CONTENT_ERROR;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[1],"NR");
            break;
        case PLAYER_ERROR_REASON_DISK_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DISK_ERROR;
            pl_err_data.http_response_code = INVALID_HTTP_RESPONSE_CODE;
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",payload->param.u_long[1]);
            break;
        case PLAYER_ERROR_REASON_INTERNAL_API_FAILURE:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_INTERNAL_API_FAILURE;
            pl_err_data.http_response_code = INVALID_HTTP_RESPONSE_CODE;
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[1],"NR");
            break;
        default:
            pl_err_data.failure_reason = MEDIAPLAYER_FAILURE_REASON_LAST;
            pl_err_data.http_response_code = (uint32_t)(payload->param.u_long[1]);
            pl_err_data.is_drm_content = FALSE;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",payload->param.u_long[1]);
            break;
    }

    pl_err_data.remote_error_type = NETWORK_COMM;

    /* Update current playback bandwidth info. */
    pl_err_data.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

    EPGE_DBG(("NotifyUnifiedPlayerErrorsToMPErrorrs: error_reason[%d]  error_string[%s]  http_response_code[%lu]  playback_bandwidth[%lu]  is_drm_content[%d]", pl_err_data.failure_reason, pl_err_data.failure_reason_str, pl_err_data.http_response_code, pl_err_data.playback_bandwidth, pl_err_data.is_drm_content));
    PLAYERBASE_InformErrorStringWithMetadataInfoToMP(f_session_info.mp_session_handle,&pl_err_data);
}

STATUS MPHTTPAGENT_UplayerEventHandler(ULONG event, void* payload)
{
    STATUS status = STATUS_CONTINUE;
    PLAYER_NOTIFY_PAYLOAD* params = (PLAYER_NOTIFY_PAYLOAD*)payload;
    static BOOLEAN should_propagate_error = TRUE;
    MEDIAPLAYER_ERR_REASON  error_reason = MEDIAPLAYER_ERR_REASON_NONE;
    char error_str[MEDIAPLAYER_MAX_ERROR_STR_LEN];
    ULONG curr_ticks = 0;

    MEDIAPLAYER_STATE_PLAY_STOP_DATA  pl_stop_data = {0};

    MEDIAPLAYER_MODULE_LOCK;

    if (params != NULL && params->client_data == f_client_data
        && f_session_info.up_session_handle == params->handle)
    {
        status = OK;
        switch (params->notification)
        {
            case PLAYER_NOTIFY_SESSION_STARTED:
                /* Enable the flag for every session */
                EPGE_MIL_DBG(("MPHTTPAGENT_UplayerEventHandler: PLAYER_NOTIFY_SESSION_STARTED"));
                should_propagate_error = TRUE;
                StreamPlaySuccess();
                f_session_info.state = MPHTTP_STATE_PLAY_STARTED;
                PLAYERBASE_InformStatusChangesToMP(
                    f_session_info.mp_session_handle,
                    MEDIAPLAYER_STATE_PLAY_STARTED);
                break;

            case PLAYER_NOTIFY_SESSION_STOPPED:
                ClearPlayerConfiguration();
                EPGE_MIL_DBG(("MPHTTPAGENT_UplayerEventHandler: PLAYER_NOTIFY_SESSION_STOPPED"));
                f_session_info.state = MPHTTP_STATE_PLAY_STOPPED;
                f_playback_info.is_playback_started_with_first_frame = FALSE;
                //f_session_info.is_stop_in_progress = FALSE;/* Code not required. Retained for leagacy history maintaince*/
#ifdef SAFEC_LIB_SUPPORT
                memzero_s(&pl_stop_data,sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA));
#else
                memset(&pl_stop_data, 0, sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA));
#endif
                pl_stop_data.bitrate = (uint64_t)f_playback_info.current_bitrate_info;
                pl_stop_data.play_time = (uint32_t)f_playback_info.current_position;
                pl_stop_data.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

                PLAYERBASE_InformPlayStopWithMetadataInfoToMP(
                    f_session_info.mp_session_handle,
                    &pl_stop_data);
                f_playback_info.is_playback_running = FALSE;
                ProcessPendingRequest();
                break;

            case PLAYER_NOTIFY_SESSION_START_ERROR:
            case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            case PLAYER_NOTIFY_SESSION_STOP_ERRROR:
                HandleSessionError(params);
                break;

            case PLAYER_NOTIFY_SESSION_SPEED:
                HandleSessionSpeed(params);
                break;

            case PLAYER_NOTIFY_SESSION_POSITION:
                HandleSessionPosition(params);
                break;

            case PLAYER_NOTIFY_SESSION_VIDEO_PROFILE_CHANGE:
                HandleSessionVideoProfileChange(params);
                break;

            case PLAYER_NOTIFY_SESSION_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE:
                HandleSessionCurrentPlaybackBandwidthChange(params);
                break;

            case PLAYER_NOTIFY_SESSION_AD_STARTED:
                HandleSessionADStarted(params);
                break;

            case PLAYER_NOTIFY_SESSION_WARNING:
                EPGE_DBG(("MPHTTPAGENT_UplayerEventHandler: reason[%d]", params->reason));
                switch(params->reason)
                {
                    case PLAYER_ERROR_REASON_UNDERFLOW:
                         if (MPHTTP_STATE_PLAY_STARTED == f_session_info.state)
                        {
                            PLAYERBASE_InformStatusChangesToMP(
                                f_session_info.mp_session_handle,
                                MEDIAPLAYER_STATE_BUFFERING );
                            /* Propagate the network error only after the Underflow notification is triggered */
                            should_propagate_error = TRUE;
                            f_play_rebuffer_info.rebuffer_count++;
                            f_play_rebuffer_info.rebuffer_inst[(f_play_rebuffer_info.rebuffer_count-1)%MAX_METRICS_INST].pos = f_playback_info.current_position;
                            curr_ticks = 0;
                            APIGetOSTime(&curr_ticks);
                            f_underflow_start_time = (curr_ticks * 10);
                        }
                        break;
                    case PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED:
                        if (MPHTTP_STATE_PLAY_STARTED == f_session_info.state)
                        {
                            PLAYERBASE_InformStatusChangesToMP(
                                f_session_info.mp_session_handle,
                                MEDIAPLAYER_STATE_HAS_ENOUGH_DATA );
                            /* Reset the propagating of the network error once the Underflow recovery notification is triggered */
                            should_propagate_error = FALSE;
                            curr_ticks = 0;
                            APIGetOSTime(&curr_ticks);
                            f_underflow_stop_time = (curr_ticks * 10);
                            f_play_rebuffer_info.total_rebuffer_time += (f_underflow_stop_time - f_underflow_start_time);
                            f_play_rebuffer_info.rebuffer_percentage += (double)((f_play_rebuffer_info.total_rebuffer_time * 100.0f)/60000);
                            f_play_rebuffer_info.rebuffer_inst[(f_play_rebuffer_info.rebuffer_count-1)%MAX_METRICS_INST].dur = (f_underflow_stop_time - f_underflow_start_time);
                            f_underflow_start_time = f_underflow_stop_time = 0;
                        }
                        break;
                    case PLAYER_ERROR_REASON_IP_NETWORK_DOWN:
                    case PLAYER_ERROR_REASON_IP_INVALID_URL:
                    case PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND:
                    case PLAYER_ERROR_REASON_IP_ACCESS_DENIED:
                    case PLAYER_ERROR_REASON_CONNECTION_ERROR:
                    case PLAYER_ERROR_REASON_DISK_ERROR:
                        /* Propagate the Network Error only when there is an underflow notified or first frame event is not propagated to Application */
                        if((MPHTTP_STATE_PLAY_STARTED == f_session_info.state) && (should_propagate_error == TRUE))
                        {
                            NotifyUnifiedPlayerErrorsToMPErrorrs(params);
                            should_propagate_error = FALSE;
                        }
                        break;
                    case PLAYER_ERROR_REASON_OK:
                        EPGE_DBG(("MPHTTPAGENT_UplayerEventHandler: f_session_info.state[%d] \n",f_session_info.state));
                        if(MPHTTP_STATE_PLAY_STARTED == f_session_info.state)
                        {
                            /* Play resumed from the warning */
                            PLAYERBASE_InformStatusChangesToMP(f_session_info.mp_session_handle,MEDIAPLAYER_STATE_PLAY_STARTING);
                        }
                        break;
                    default:
                        EPGE_DBG(("MPHTTPAGENT_UplayerEventHandler: Unknown reason[%d]", params->reason));
                        break;
                }
                break;
                case PLAYER_NOTIFY_SESSION_ABR_ASSET_INFO:
                {
                    /* Randomly ABR_ASSET_INFO will receive before MPHTTP_STATE_PLAY_STARTED status. Because all this notifications are
                    async. So now adding MPHTTP_STATE_PLAY_STARTING state as well. */
                    if (MPHTTP_STATE_PLAY_STARTED == f_session_info.state || MPHTTP_STATE_PLAY_STARTING == f_session_info.state)
                    {
                        EPGE_MIL_DBG(("MPHTTPAGENT_UplayerEventHandler: PLAYER_NOTIFY_SESSION_ABR_ASSET_INFO"));
                        HandleSessionPlayerABRAssetInfo(params);
                    }
                }
                break;
                case PLAYER_NOTIFY_SESSION_COMPONENT_STATE_CHANGED:
                    switch(params->reason)
                    {
                        case PLAYER_COMPONENT_TYPE_VIDEO:
                             if (MPHTTP_STATE_PLAY_STARTED == f_session_info.state)
                            {
                                EPGE_MIL_DBG(("MPHTTPAGENT_UplayerEventHandler: MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED"));
                                PLAYERBASE_InformStatusChangesToMP(
                                    f_session_info.mp_session_handle,
                                    MEDIAPLAYER_STATE_VIDEO_COMPONENT_STARTED );
                                should_propagate_error = FALSE;

                                /* NOTE:: These two condition checks added to differentiate playback start scenario only. */
                                if((!f_playback_info.is_playback_started_with_first_frame) && (!f_playback_info.is_need_to_set_plbk_startparam))
                                {
                                    curr_ticks = 0;
                                    APIGetOSTime(&curr_ticks);
                                    f_playback_info.first_frame_render_time = (uint32_t)(curr_ticks * 10);
                                    f_playback_info.is_playback_started_with_first_frame = TRUE;

                                    /* NOTE:: If video profile change event does not come before video component started
                                       event only then make this flag as TRUE to send play_started event notification
                                       from once video profile change would be happened.
                                     */
                                    if(!f_playback_info.is_video_profile_change_notification_before_comp_start)
                                    {
                                        f_playback_info.is_need_to_set_plbk_startparam = TRUE;
                                    }
                                }

                                /* NOTE:: If video profile change event comes before video component started
                                   event then we should send play_started event to logging client from here.

                                   This is one special edge case for sending play_started event to logging client
                                   which happens very rare.
                                 */
                                if(f_playback_info.is_video_profile_change_notification_before_comp_start)
                                {
                                    MEDIAPLAYER_STATE_PLAY_START_DATA   pl_start_data = {0};
#ifdef SAFEC_LIB_SUPPORT
                                    memzero_s(&pl_start_data, sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA));
#else
                                    memset(&pl_start_data, 0, sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA));
#endif //SAFEC_LIB_SUPPORT
                                    pl_start_data.bitrate = (uint64_t)f_playback_info.current_bitrate_info;
                                    pl_start_data.initial_buffer_time = (uint32_t)f_playback_info.buffer_start_time;
                                    pl_start_data.click_to_play = (uint32_t)(f_playback_info.first_frame_render_time - f_playback_info.buffer_start_time);
                                    pl_start_data.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;
                                    PLAYERBASE_InformPlayStartWithMetadataInfoToMP(
                                        f_session_info.mp_session_handle,
                                        &pl_start_data);

                                    f_playback_info.is_video_profile_change_notification_before_comp_start = FALSE;
                                    f_playback_info.is_playback_running = TRUE;
                                }
                            }
                            break;
                        default:
                            EPGE_DBG(("MPHTTPAGENT_UplayerEventHandler: Unknown reason[%d]", params->reason));
                            break;
                    }
                    break;
            case PLAYER_NOTIFY_SESSION_OFFSET_REACHED:
            case PLAYER_NOTIFY_SESSION_BUFFER_DEPTH_EXPIRED:
                break;
            default :
                break;
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    return status;
}

static MEDIAPLAYER_STATUS HandleNewPlayRequest(_in_ MEDIAPLAYER_START_PARAM* start_param,
                                               _in_ MEDIAPLAYER_SESSION_HANDLE session_handle)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    MP_REQ_INFO  mp_req_info;
    switch(f_session_info.state)
    {
        case MPHTTP_STATE_PLAY_STARTED:
        case MPHTTP_STATE_PLAY_STARTING:
        {
            mp_req_info.session_handle = f_session_info.mp_session_handle;
            mp_req_info.context_id = start_param->context_id;
            mp_status = MPHttpAgentStopPlay(&mp_req_info);
        }
        break;
        case MPHTTP_STATE_PLAY_STOPPING:
        {
            mp_status = MP_STATUS_OK;
        }
        break;
        default:
        break;
    }
    if ((session_handle != INVALID_PLAYER_SESSION_HANDLE) && (mp_status == MP_STATUS_OK))
    {
        f_session_info.pending_req.start_param = *start_param;

#ifdef FEATURE_MULTIDRM_SUPPORT
        /* For encrypted content playback */
        /*The DRM info is cached here a second time. The previous instance being within mediaplayer.c. The second caching here is required
          because there are separate state machines for mediaplayer and mphttpagent and start_play is handled asynchronously in both*/
        f_session_info.pending_req.start_param.mp_drm_info.content_source = start_param->mp_drm_info.content_source;

        if(start_param->mp_drm_info.content_source == CONTENT_SOURCE_SYNAMEDIA)
        {
            /* Asset ID */
            if(start_param->mp_drm_info.asset_id_len!=0)
            {
                f_session_info.pending_req.start_param.mp_drm_info.asset_id = (char *)APIMalloc(start_param->mp_drm_info.asset_id_len);
                if(f_session_info.pending_req.start_param.mp_drm_info.asset_id != NULL)
                {
                    memcpy(f_session_info.pending_req.start_param.mp_drm_info.asset_id,
                            start_param->mp_drm_info.asset_id,
                            start_param->mp_drm_info.asset_id_len);
                }
                else
                {
                    mp_status = MP_STATUS_ERROR;
                    EPGE_ERROR_DBG(("HandleNewPlayRequest: asset id memory allocation failed."));
                }
                f_session_info.pending_req.start_param.mp_drm_info.asset_id_len = start_param->mp_drm_info.asset_id_len;
            }
            /* Token ID */
            if(start_param->mp_drm_info.token_id_len!=0)
            {
                f_session_info.pending_req.start_param.mp_drm_info.token_id = (char *)APIMalloc(start_param->mp_drm_info.token_id_len);
                if(f_session_info.pending_req.start_param.mp_drm_info.token_id != NULL)
                {
                    memcpy(f_session_info.pending_req.start_param.mp_drm_info.token_id,
                            start_param->mp_drm_info.token_id,
                            start_param->mp_drm_info.token_id_len);
                }
                else
                {
                    mp_status = MP_STATUS_ERROR;
                    EPGE_ERROR_DBG(("HandleNewPlayRequest: token id memory allocation failed."));
                }
                f_session_info.pending_req.start_param.mp_drm_info.token_id_len = start_param->mp_drm_info.token_id_len;
            }
            /* Content Type */
            f_session_info.pending_req.start_param.mp_drm_info.content_type = start_param->mp_drm_info.content_type;
            if(mp_status != MP_STATUS_ERROR)
            {
                mp_status = MP_STATUS_OK;
            }
        }
        else if(start_param->mp_drm_info.content_source == CONTENT_SOURCE_THIRD_PARTY)
        {
            if(start_param->mp_drm_info.tp_cp_blob_len!=0)
            {

                f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob = (char *)APIMalloc(start_param->mp_drm_info.tp_cp_blob_len);
                if(f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob != NULL)
                {
                    memcpy(f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob,
                            start_param->mp_drm_info.tp_cp_blob,
                            start_param->mp_drm_info.tp_cp_blob_len);
                    f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob_len = start_param->mp_drm_info.tp_cp_blob_len;
                }
                else
                {
                    mp_status = MP_STATUS_ERROR;
                    EPGE_ERROR_DBG(("HandleNewPlayRequest: tpCpBlob memory allocation failed."));
                }

                if(start_param->mp_drm_info.tp_token_len!=0)
                {
                    f_session_info.pending_req.start_param.mp_drm_info.tp_tokens = (char *)APIMalloc(start_param->mp_drm_info.tp_token_len);
                    if(f_session_info.pending_req.start_param.mp_drm_info.tp_tokens != NULL)
                    {
                        memcpy(f_session_info.pending_req.start_param.mp_drm_info.tp_tokens,
                                start_param->mp_drm_info.tp_tokens,
                                start_param->mp_drm_info.tp_token_len);
                        f_session_info.pending_req.start_param.mp_drm_info.tp_token_len = start_param->mp_drm_info.tp_token_len;
                    }
                    else
                    {
                        mp_status = MP_STATUS_ERROR;
                        EPGE_ERROR_DBG(("HandleNewPlayRequest: tpTokens memory allocation failed."));
                    }
                }

                if(mp_status != MP_STATUS_ERROR)
                {
                    mp_status = MP_STATUS_OK;
                }
            }
        }
#else
            mp_status = MP_STATUS_OK;
#endif
        f_session_info.pending_req.pending_session_handle = session_handle;
        f_session_info.pending_req.is_force_stop_needed = FALSE;
    }

    return mp_status;
}

#if 0
/* Code not required. Retained for leagacy history maintaince*/
static MEDIAPLAYER_STATUS HandleLegacyTransition(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                                 _in_ MEDIAPLAYER_SESSION_HANDLE session_handle)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("HandleLegacyTransition: Stopping currently playing stream."));

    xstatus = ENGAPIStreamStateStopDecoderEx(start_param->context_id);;

    EPGE_DBG(("HandleLegacyTransition : ENGAPIStreamStateStopDecoderEx: status : [%d]", xstatus));

    if ((XSTATUS_ASYNCHRONOUS == xstatus) || (XSTATUS_OK == xstatus))
    {
        f_session_info.is_waiting_for_decoder_stop = TRUE;
        mp_status = HandleNewPlayRequest(start_param, session_handle);
    }

    return mp_status;
}
#endif
static void HandleSessionError(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    STATUS status = ERROR;
    BOOLEAN notify_err_str = TRUE;
    MEDIAPLAYER_ERROR_REASON_DATA   pl_err_data = {0};

    EPGE_DBG(("HandleSessionError: player_error_reason[%d]", payload->param.u_long[1]));

#ifdef SAFEC_LIB_SUPPORT
    memzero_s(&pl_err_data, sizeof(MEDIAPLAYER_ERROR_REASON_DATA));
#else
    memset(&pl_err_data, 0, sizeof(MEDIAPLAYER_ERROR_REASON_DATA));
#endif

    switch (payload->param.u_long[1])
    {
        case PLAYER_ERROR_REASON_DRM_PROVISIONING_FETCH_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DRM_PROV_CERTIFICATE_ERROR;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            break;
        case PLAYER_ERROR_REASON_DRM_LICENSE_FETCH_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DRM_LIC_CERTIFICATE_ERROR;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            break;
        case PLAYER_ERROR_REASON_DRM_PROVISIONING_UPDATE_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DRM_PROV_UPDATE_ERROR;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            break;
        case PLAYER_ERROR_REASON_DRM_LICENSE_UPDATE_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DRM_LIC_UPDATE_ERROR;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            break;
        case PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_NETWORK_CONTENT_NOT_FOUND;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            if(payload->param.u_long[1] < 300)
            {
                sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"R");
            }
            else
            {
                sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            }
        break;
        case PLAYER_ERROR_REASON_DRM_DECRYPTION_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_CONTENT_ERROR;
            pl_err_data.http_response_code = INVALID_HTTP_RESPONSE_CODE;
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            break;
        case PLAYER_ERROR_REASON_DRM_SERVICE_CERT_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DRM_SERVICE_CERT_ERROR;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = TRUE;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
        break;
        case PLAYER_ERROR_REASON_CONNECTION_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT;
            pl_err_data.http_response_code = payload->param.u_long[0];
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",0);
        break;
        case PLAYER_ERROR_REASON_DISK_ERROR:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_DISK_ERROR;
            pl_err_data.http_response_code = INVALID_HTTP_RESPONSE_CODE;
            sprintf(pl_err_data.failure_reason_str,"\"%d\"",0);
            break;
        case PLAYER_ERROR_REASON_INTERNAL_API_FAILURE:
            pl_err_data.failure_reason = MEDIAPLAYER_ERR_REASON_INTERNAL_API_FAILURE;
            pl_err_data.http_response_code = INVALID_HTTP_RESPONSE_CODE;
            pl_err_data.is_drm_content = f_playback_info.is_drm_content;
            sprintf(pl_err_data.failure_reason_str,"\"%d-%s\"",payload->param.u_long[0],"NR");
            break;
        default:
            notify_err_str = FALSE;
            pl_err_data.http_response_code = INVALID_HTTP_RESPONSE_CODE;
            break;
    }

    pl_err_data.remote_error_type = NETWORK_COMM;

    /* Update current playback bandwidth info. */
    pl_err_data.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

    EPGE_DBG(("HandleSessionError: error_reason[%d]  error_string[%s]  http_response_code[%lu]  playback_bandwidth[%lu]  is_drm_content[%d]", pl_err_data.failure_reason, pl_err_data.failure_reason_str, pl_err_data.http_response_code, pl_err_data.playback_bandwidth, pl_err_data.is_drm_content));

    /* In case of DASH VOD playback errors, notify the error code string to appilcation along with the error reason */
    if(notify_err_str == TRUE)
    {
        PLAYERBASE_InformErrorStringWithMetadataInfoToMP(f_session_info.mp_session_handle,&pl_err_data);
    }
    else
    {
        PLAYERBASE_InformStatusChangesToMP(
        f_session_info.mp_session_handle,
        MEDIAPLAYER_STATE_ERROR);
    }
    status = PLAYER_StopSession(f_session_info.up_session_handle,
                                PLAYER_STOP_MODE_DEFAULT,
                                payload->reason);

    if (status == PLAYER_STATUS_OK || status == PLAYER_STATUS_ASYNCHRONOUS)
    {
        f_session_info.state = MPHTTP_STATE_PLAY_STOPPING;
        status = PLAYER_STATUS_OK;
    }
}

static void HandleSessionSpeed(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    LONG speed = 0;

    MEDIAPLAYER_STATE_PLAY_PAUSE_DATA   pl_pause_data = {0};

    speed = payload->param.s_long[0];

    if (speed == 0)
    {
#ifdef SAFEC_LIB_SUPPORT
        memzero_s(&pl_pause_data, sizeof(MEDIAPLAYER_STATE_PLAY_PAUSE_DATA));
#else
        memset(&pl_pause_data, 0, sizeof(MEDIAPLAYER_STATE_PLAY_PAUSE_DATA));
#endif
        pl_pause_data.bitrate = (uint64_t)f_playback_info.current_bitrate_info;
        pl_pause_data.play_time = (uint32_t)f_playback_info.current_position;
        pl_pause_data.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

        PLAYERBASE_InformPauseWithMetadataInfoToMP(
            f_session_info.mp_session_handle,
            &pl_pause_data);
    }
    else
    {
        PLAYERBASE_InformSpeedChangesToMP(
            f_session_info.mp_session_handle,
            speed);
    }
}

static void HandleSessionADStarted(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    PL_PLAYER_AD_STARTED_INFO* event_payload = NULL;
    MEDIAPLAYER_NOTIFY_AD_STARTED_DATA ad_start_info = {0};

    if(payload != NULL)
    {
        event_payload = payload->param.u_long[0];

        if(NULL != event_payload)
        {
            EPGE_MIL_DBG(("HandleSessionADStarted: startpos = %lu, duration = %lu", event_payload->start_position, event_payload->duration));

            ad_start_info.start_position = event_payload->start_position;
            ad_start_info.duration = event_payload->duration;

            PLAYERBASE_InformADStartedToMP(
            f_session_info.mp_session_handle,
                &ad_start_info);

            /* Free the memory allocated for event payload. */
            APIFree(event_payload);
            event_payload = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("HandleSessionADStarted: PL_PLAYER_AD_STARTED_INFO payload is NULL."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleSessionADStarted: Input to function-payload is NULL."));
    }
}


static void HandleSessionVideoProfileChange(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    PL_PLAYER_VIDEO_PROFILE_CHANGE* event_payload = NULL;
    MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA new_video_profile = {0};

    MEDIAPLAYER_STATE_PLAY_START_DATA   pl_start_data = {0};

    if(payload != NULL)
    {
        event_payload = payload->param.u_long[0];

        if(NULL != event_payload)
        {
            EPGE_DBG(("HandleSessionVideoProfileChange: w = %u, h = %u, BR = %llu, is interlaced scn mode = %u", event_payload->video_profile.horizontal_resolution, event_payload->video_profile.vertical_resolution, event_payload->video_profile.bitrate_Bps, event_payload->video_profile.interlaced));

            memset(&new_video_profile, 0, sizeof(MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA));

            new_video_profile.bitrate_Bps = (uint64_t)event_payload->video_profile.bitrate_Bps;
            f_playback_info.current_bitrate_info = (uint64_t)new_video_profile.bitrate_Bps;
            {
                f_playback_info.rate_switch[f_playback_info.rate_switch_indx].bitrate = (uint64_t)new_video_profile.bitrate_Bps;
                f_playback_info.rate_switch[f_playback_info.rate_switch_indx].pos = f_playback_info.current_position;
                if(f_playback_info.rate_switch_indx==MAX_METRICS_INST)
                {
                    f_playback_info.rate_switch_indx = 0;
                }
                else
                {
                    f_playback_info.rate_switch_indx++;
                }
             }
#ifdef SAFEC_LIB_SUPPORT
            memzero_s(f_playback_info.current_resolution,MAX_RESOLUTION_STR_LEN);
#else
            memset(f_playback_info.current_resolution,0,MAX_RESOLUTION_STR_LEN);
#endif
            snprintf(f_playback_info.current_resolution,MAX_RESOLUTION_STR_LEN,"%d * %d",(uint32_t)event_payload->video_profile.horizontal_resolution,(uint32_t)event_payload->video_profile.vertical_resolution);

            if(f_playback_info.is_need_to_set_plbk_startparam == TRUE)
            {
#ifdef SAFEC_LIB_SUPPORT
                memzero_s(&pl_start_data, sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA));
#else
                memset(&pl_start_data, 0, sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA));
#endif
                pl_start_data.bitrate = (uint64_t)f_playback_info.current_bitrate_info;
                pl_start_data.initial_buffer_time = (uint32_t)f_playback_info.buffer_start_time;
                pl_start_data.click_to_play = (uint32_t)(f_playback_info.first_frame_render_time - f_playback_info.buffer_start_time);
                pl_start_data.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

                PLAYERBASE_InformPlayStartWithMetadataInfoToMP(
                    f_session_info.mp_session_handle,
                    &pl_start_data);

                f_playback_info.is_need_to_set_plbk_startparam = FALSE;
                f_playback_info.is_playback_running = TRUE;
            }
            else
            {
                if(!f_playback_info.is_playback_running)
                {
                    /* Note:: This is special edge case handling for pushing play_started event
                       to logging client.

                       Scenario is if video profile change event came before video component
                       started aka. video first frame presented event notification due to timing issue.
                       Then in that case, play_started event wont get pushed to logging client as per
                       earlier business logic.

                       So to overcome this issue added a new boolean variable which will specifally
                       indicate this special edge case scenario. And based on this variable we have
                       to do proper action to send play_started event to logging client.
                    */
                    f_playback_info.is_video_profile_change_notification_before_comp_start = TRUE;
                }
            }

            new_video_profile.horizontal_resolution = (uint32_t)event_payload->video_profile.horizontal_resolution;
            new_video_profile.vertical_resolution = (uint32_t)event_payload->video_profile.vertical_resolution;
            new_video_profile.interlaced = (BOOLEAN)event_payload->video_profile.interlaced;

            EPGE_DBG(("HandleSessionVideoProfileChange: NEW VIDEO PROFILE: w = %u, h = %u, BR = %llu, is scan interlaved = %d", new_video_profile.horizontal_resolution, new_video_profile.vertical_resolution, new_video_profile.bitrate_Bps, new_video_profile.interlaced));

            PLAYERBASE_InformVideoProfileChangesToMP(
                f_session_info.mp_session_handle,
                &new_video_profile );

            /* Free the memory allocated for event payload. */
            APIFree(event_payload);
            event_payload = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("HandleSessionVideoProfileChange: PL_PLAYER_VIDEO_PROFILE_CHANGE payload is NULL. "));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleSessionVideoProfileChange: Input to function-payload is NULL. "));
    }

}

static void HandleSessionCurrentPlaybackBandwidthChange(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE* event_payload = NULL;

    if(payload != NULL)
    {
        event_payload = payload->param.u_long[0];

        if(NULL != event_payload)
        {
            EPGE_DBG(("HandleSessionCurrentPlaybackBandwidthChange: plbk_bandwidth = %u", event_payload->playback_bandwidth));

            f_playback_info.current_playback_bandwidth = (uint32_t)event_payload->playback_bandwidth.observed_bitrate_Bps;

            /* Free the memory allocated for event payload. */
            APIFree(event_payload);
            event_payload = NULL;
        }
        else
        {
            EPGE_ERROR_DBG(("HandleSessionCurrentPlaybackBandwidthChange: PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE payload is NULL. "));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleSessionCurrentPlaybackBandwidthChange: Input to function-payload is NULL. "));
    }

}

static void HandleSessionPlayerABRAssetInfo(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    PL_PLAYER_ABR_ASSET_INFO* event_payload = NULL;
    MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA abr_asset_info = {0};

    if(payload != NULL)
    {
        event_payload = payload->param.u_long[0];

        if(NULL != event_payload)
        {
            EPGE_DBG(("HandleSessionPlayerABRAssetInfo: iframe_duration = %llu, total_num_iframes = %u", event_payload->total_iframe_duration, event_payload->available_iframe_count));

#ifdef SAFEC_LIB_SUPPORT
            memzero_s(&abr_asset_info, sizeof(MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA));
#else
            memset(&abr_asset_info, 0, sizeof(MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA));
#endif

            abr_asset_info.total_iframe_duration = (uint64_t)event_payload->total_iframe_duration;
            abr_asset_info.available_iframe_count = (uint32_t)event_payload->available_iframe_count;
            abr_asset_info.is_ad_list_changed = event_payload->is_ad_list_changed;

            PLAYERBASE_InformABRAssetInfoToMP(
                f_session_info.mp_session_handle,
                &abr_asset_info );

            /* PLAYER_ABR_ASSET_INFO carries global data and so it shouldn't be freed payload->param.u_long[0] */
        }
        else
        {
            EPGE_ERROR_DBG(("HandleSessionPlayerABRAssetInfo: PL_PLAYER_ABR_ASSET_INFO payload is NULL. "));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleSessionPlayerABRAssetInfo: Input to function-payload is NULL. "));
    }

}
static void HandleSessionPosition(_in_ PLAYER_NOTIFY_PAYLOAD* payload)
{
    ULONG position = 0;
    MEDIAPLAYER_POSITION  pos_offset = MEDIAPLAYER_OFFSET_LAST;

    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO  pl_pos_chng_info = {0};

#ifdef SAFEC_LIB_SUPPORT
    memzero_s(&pl_pos_chng_info, sizeof(MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO));
#else
    memset(&pl_pos_chng_info, 0, sizeof(MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO));
#endif

    switch (payload->param.s_long[0])
    {
        case PLAYER_OFFSET_BEGINNING:
            position = payload->param.s_long[1];
            pos_offset = MEDIAPLAYER_POSITION_BOF;
            break;

        case PLAYER_OFFSET_END:
            position = 0;
            pos_offset = MEDIAPLAYER_POSITION_EOF;
            break;

        case PLAYER_OFFSET_CURRENT:
            position = payload->param.s_long[1];
            pos_offset = MEDIAPLAYER_POSITION_CURRENT;
            break;
        default:
            break;
    }

    if( (payload->param.s_long[0] == PLAYER_OFFSET_BEGINNING) ||
        (payload->param.s_long[0] == PLAYER_OFFSET_END) ||
        (payload->param.s_long[0] == PLAYER_OFFSET_CURRENT))
    {
        if((f_playback_info.is_playback_running == TRUE) /* This condition added to restrict sending play_rewind notification while playback is in running state only. */ &&
           ((f_playback_info.current_position >= START_POSITION_IN_MILISECONDS) && (payload->param.s_long[1] < f_playback_info.current_position)))
        {
            pl_pos_chng_info.bitrate = (uint64_t)f_playback_info.current_bitrate_info;
            pl_pos_chng_info.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

            PLAYERBASE_InformPositionChangesWithMetadataInfoToMP(
                f_session_info.mp_session_handle,
                pos_offset,
                position,
                MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_REWIND,
                &pl_pos_chng_info);
        }
        else if((f_playback_info.is_playback_running == TRUE) /* This condition added to restrict sending play_forward notification while playback is in running state only. */ &&
                (payload->param.s_long[1] > f_playback_info.current_position))
        {
            pl_pos_chng_info.bitrate = (uint64_t)f_playback_info.current_bitrate_info;
            pl_pos_chng_info.playback_bandwidth = (uint32_t)f_playback_info.current_playback_bandwidth;

            PLAYERBASE_InformPositionChangesWithMetadataInfoToMP(
                f_session_info.mp_session_handle,
                pos_offset,
                position,
                MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE_FORWARD,
                &pl_pos_chng_info);
        }
        else
        {
            PLAYERBASE_InformPositionChangesToMP(
                f_session_info.mp_session_handle,
                pos_offset,
                position);
        }

        f_playback_info.is_set_position_call_trigger = FALSE;
    }

}

static void ProcessPendingRequest(void)
{
    MEDIAPLAYER_STATE_PLAY_STOP_DATA  pl_stop_data = {0};
    if (f_session_info.pending_req.pending_session_handle != INVALID_PLAYER_SESSION_HANDLE)
    {
        f_session_info.mp_session_handle = f_session_info.pending_req.pending_session_handle;

        if(!(f_session_info.pending_req.is_force_stop_needed) )
        {
            StartHttpPlay(&f_session_info.pending_req.start_param, f_session_info.mp_session_handle);
        }
        else
        {
            EPGE_DBG(("ProcessPendingRequest(): NOT STARTING this Pending request as stop is already requested for this.") );
            f_session_info.pending_req.is_force_stop_needed = FALSE;
            //This is pending connection which is not started but QML expect stop notification
            #ifdef SAFEC_LIB_SUPPORT
                memzero_s(&pl_stop_data,sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA));
            #else
                memset(&pl_stop_data, 0, sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA));
            #endif
                PLAYERBASE_InformPlayStopWithMetadataInfoToMP(
                    f_session_info.pending_req.pending_session_handle,
                    &pl_stop_data);
        }

        f_session_info.pending_req.pending_session_handle = INVALID_PLAYER_SESSION_HANDLE;

#ifdef FEATURE_MULTIDRM_SUPPORT
        if(f_session_info.pending_req.start_param.mp_drm_info.asset_id != NULL)
        {
            APIFree(f_session_info.pending_req.start_param.mp_drm_info.asset_id);
            f_session_info.pending_req.start_param.mp_drm_info.asset_id = NULL;
        }
        f_session_info.pending_req.start_param.mp_drm_info.asset_id_len = 0;

        if(f_session_info.pending_req.start_param.mp_drm_info.token_id!= NULL)
        {
            APIFree(f_session_info.pending_req.start_param.mp_drm_info.token_id);
            f_session_info.pending_req.start_param.mp_drm_info.token_id = NULL;
        }
        f_session_info.pending_req.start_param.mp_drm_info.token_id_len = 0;

        if(f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob != NULL)
        {
            APIFree(f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob);
            f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob = NULL;
        }
        f_session_info.pending_req.start_param.mp_drm_info.tp_cp_blob_len = 0;

        if(f_session_info.pending_req.start_param.mp_drm_info.tp_tokens!= NULL)
        {
            APIFree(f_session_info.pending_req.start_param.mp_drm_info.tp_tokens);
            f_session_info.pending_req.start_param.mp_drm_info.tp_tokens = NULL;
        }
        f_session_info.pending_req.start_param.mp_drm_info.tp_token_len = 0;
#endif
    }
    else
    {
         f_session_info.mp_session_handle = INVALID_PLAYER_SESSION_HANDLE;
         f_session_info.up_session_handle = ILLEGAL_CLIENT_HANDLE;
    }
}

void MPHTTPAGENT_HandleStreamStopped()
{

    MEDIAPLAYER_MODULE_LOCK;

    if (f_session_info.is_waiting_for_decoder_stop == TRUE)
    {
        f_session_info.is_waiting_for_decoder_stop = FALSE;
        ProcessPendingRequest();
    }

    MEDIAPLAYER_MODULE_UNLOCK;
}

static MEDIAPLAYER_STATUS ConvertPlayerStatusToMPStatus(STATUS status)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    switch (status)
    {
        case PLAYER_STATUS_OK:
            mp_status = MP_STATUS_OK;
            break;

        case PLAYER_STATUS_ERROR:
            mp_status = MP_STATUS_ERROR;
            break;

        case PLAYER_STATUS_ASYNCHRONOUS:
            mp_status = MP_STATUS_ASYNC;
            break;

        default:
            mp_status = MP_STATUS_ERROR;
            break;
    }

    return mp_status;
}
#endif /* ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT */

/* This API is called when Playback stop notification happens
   in logging client. Since session_handle will be invalid in
   ENGAPIMEDIAPLAYERGetPosition after playback stop, this API
   gets the last playback postition from f_playback_info,
   which keeps updating the position every 500ms during playback.*/
#ifdef FEATURE_ANALYTICS_LOGGER
STATUS MPHTTPAGENT_GetCurrentPosition(_out_ LONG* position)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("MPHTTPAGENT_GetCurrentPosition"));

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
    if ((position != NULL) && (f_playback_info.current_position !=0))
    {
        *position = f_playback_info.current_position;
        status = OK;
    }
#endif /* ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT */

    EPGE_EXIT_DBG(("MPHTTPAGENT_GetCurrentPosition"));
    return status;
}
#endif

#endif /* defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK) */

