/**
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  MediaPlayer
*  File Name           :  nfvideotagpeer.c
*  Author              :  Kannan Muthu
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "nfengine_intf.h"

#ifdef SLIM_CONFIG_USE_MEDIA
#include <ebl.h>

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#include "apitype.h"
#include "apiinit.h"
#include "device.h"
#include "apigui.h"
#include "apierror.h"
#include "apiplay.h"
#include "locator.h"
#include "apicontext.h"
#include "apisvm.h"
#include "apidld.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "memcfg.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "mediaplayer.h"

/* NetFront */
#include "netappdef.h"
#include "nfpeerhandler.h"
#include "nfmem.h"
#include "nfvideo.h"
#include "nfplugin.h"
#include "netfunctdec.h"
#include "nfplayerinfo.h"
#include "netfrontdebug.h"

#include <libwww/dom/slim_dom_ext_framework.h>
#include <slim/mediaplayer/mp_peer.h>

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEDIAPLAYER_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

#define DEFAULT_PLAYBACK_RATE               (1.0)
#define SPEED_CONVERSION_MULTIPLIER         (1000)
#define PAUSE_SPEED                         (0)
#define NORMAL_SPEED                        ((LONG)(DEFAULT_PLAYBACK_RATE * SPEED_CONVERSION_MULTIPLIER))
#define MAX_VOLUME_LEVEL                    (1.0)
#define MIN_VOLUME_LEVEL                    (0)
#define VOLUME_LEVEL_FACTOR                 (100)
#define CLIENT_NAME                         "NETFRONT"
#define NULL_SIZE                           (1)
#define DELIMITER_URI_DVB                   ("uri=dvb://")
#define DELIMITER_LOCALHOST                 ("http://localhost/content?")
#define DELIMITER_URI_CURRENT               ("uri=current")
#define DVB_URL_PREFIX                      ("dvb://")
#define DVB_TRIPLET_LENGTH                  (32)
#define MAX_INT                             (0xFFFFFFFF)
#define CANPLAY_TYPE_RESPONSE_SUCCESS       ("maybe")
#define CANPLAY_TYPE_RESPONSE_FAILURE       ("")
#define NUMBER_OF_MS_PER_SECOND             (1000)

/* Video Element plug-in registration info*/
#define VIDEO_ELEMENT_PLUGIN_REGISTRATION   { \
        {PLUGIN_MIMETYPE_VIDEO_ELEMENT_MP4, PLUGIN_SUFFIX_VIDEO_ELEMENT_MP4}, \
        {PLUGIN_MIMETYPE_VIDEO_ELEMENT_MPEG, PLUGIN_SUFFIX_VIDEO_ELEMENT_MPEG}, \
        {PLUGIN_MIMETYPE_VIDEO_ELEMENT_MPEG_AUDIO, PLUGIN_SUFFIX_VIDEO_ELEMENT_MPEG_AUDIO} \
}

typedef enum _INPUT_URL_TYPE {
    URL_TYPE_GENERAL,
    URL_TYPE_LOCAL_HOST_CURRENT,
    URL_TYPE_LOCAL_HOST_DVB
}INPUT_URL_TYPE;

/* structure for maintaing the media player property */
typedef struct _MP_COMP_PROP_VALUE {
    slim_bool       is_autoplay;
    slim_bool       is_ended;
    slim_bool       is_ratechange;
    slim_bool       is_seeking;
    slim_bool       is_liveerror;
    slim_bool       is_srcerror;
    slim_bool       is_waiting_to_pause;
    INPUT_URL_TYPE  url_type;
}MP_COMP_PROP_VALUE;

typedef struct _MP_PLATFORM_INFO {
    CONTEXT_ID                  context_id;
    MEDIAPLAYER_SESSION_HANDLE  session_handle;
    UBYTE*                      url;
    MEDIAPLAYER_STATE           play_state;
}MP_PLATFORM_INFO;

typedef struct _CURRENT_DECODING_INFO {
    XCONNECTION decoder_xconn;
    STREAM_TYPE stream_type;
}CURRENT_DECODING_INFO;

typedef struct _VIDEO_ELEMENT_PLUGIN_INFO
{
    char* mime_type;
    char* suffix;
}VIDEO_ELEMENT_PLUGIN_INFO;

static TOIPFInstanceID              *f_mp_instance      = slim_nil;
static MEDIAPLAYER_CLIENT_HANDLE    f_client_handle     = INVALID_PLAYER_CLIENT_HANDLE;
static MP_COMP_PROP_VALUE           f_mp_property       = {0};
static MP_PLATFORM_INFO             f_mp_platform_info  = {0};

static void MediaPlayerPlatformCallback(MEDIAPLAYER_CLIENT_HANDLE handle, MEDIAPLAYER_NOTIFY_PAYLOAD *payload);
static void SendMediaPlayerEvents(ITV_STATE_CHANGE *state_change);
static NF_MP_STATE ConvertMediaPlayerState(MEDIAPLAYER_STATE play_state);
static NF_MP_POSITION ConvertMediaPlayerPositionOffset(MEDIAPLAYER_POSITION offset);
static void UpdatePlayerState(NF_MP_STATE nf_mp_play_state);
static void UpdatePlayerPosition(NF_MP_NOTIFY_POSITION_CHANGE_DATA payload);
static void UpdatePlayerSpeed(NF_MP_NOTIFY_SPEED_CHANGE_DATA payload);
static void UpdateNetworkStatusChange(NF_MP_NOTIFY_NETWORK_STATUS_DATA payload);
static slim_bool IsPlaying(void);
static MP_MEDIA_ERR GetErrorCode(void);
static MP_READY_STATE GetReadyState(void);
static MP_NETWORK_STATE GetNetworkState(void);
static STATUS StartPlay(void);
static STATUS SetSpeed(slim_double in_rate);
static STATUS SetPosition(LONG play_pos);
static STATUS StopPlay(void);
static LONG GetPlayerSpeed(void);
static LONG GetPlayerPosition(void);
static ULONG GetPlayerDuration(void);
static MEDIAPLAYER_STATE GetPlayState(void);
static MP_E GetSrc(MPString *out_retval);
static void UpdateContextID(void);
static STATUS SantizeURL(UBYTE *url);
static void ResetPlatformInfo(void);
static UBYTE* GetURL(void);
static CONTEXT_ID GetContextID(void);
static XSTATUS GetCurrentServiceLocator(LOCATOR* locator);
static STATUS GetVideoConfigParam(VIDEO_CONFIG *config_param);
static XSTATUS GetCurrentDecoderInfo(CURRENT_DECODING_INFO *decoder_info);
static void SetInputURLType(INPUT_URL_TYPE url_type);
static INPUT_URL_TYPE GetInputURLType(void);
static BOOLEAN IsLiveActive(void);
static slim_bool RegisterVideoElementsPlugin(_in_ TNSPlugin *self);
static BOOLEAN IsMimeTypeSupported(slim_char* in_type);
static void ConvertToLowerCase(UBYTE* in_value);
static BOOLEAN IsValidPlugInRegisterParams(VIDEO_ELEMENT_PLUGIN_INFO plugin_info);
static MEDIAPLAYER_SESSION_HANDLE GetSessionHandle(void);
static void SetAutoPlayState(slim_bool is_autoplay);
static slim_bool IsAutoPlay(void);
static void SetEndedState(slim_bool is_ended);
static slim_bool IsEnded(void);
static void SetRateChangeState(slim_bool is_ratechange);
static slim_bool IsRateChange(void);
static void SetSeekingState(slim_bool is_seeking);
static slim_bool IsSeeking(void);
static void SetLiveErrorState(slim_bool is_error);
static slim_bool IsLiveError(void);
static void SetSrcErrorState(slim_bool is_srcerror);
static slim_bool IsSrcError(void);
static void SetWaitingToPause(slim_bool is_waiting_to_pause);
static slim_bool IsWaitingToPause(void);
static void ResetMediaPlayerProperties(void);
static void ResetPlayerInfo(void);

slim_bool MP_CreateInstancePeer(TBrowserWindow* in_bw, TOIPFInstanceID* inout_id)
{
    slim_bool   ret     = slim_false;
    STATUS      status  = ERROR;

    NF_ENTRY_DBG(("MP_CreateInstancePeer"));
    NF_PARAM_DBG(("MP_CreateInstancePeer: inout_id[%p]", inout_id));

    if (slim_nil != inout_id)
    {
        if (slim_nil == f_mp_instance)
        {
            status = ENGAPIMEDIAPLAYERRegisterClient(CLIENT_NAME,
                MediaPlayerPlatformCallback, &f_client_handle);

            NF_DBG(("MP_CreateInstancePeer: ENGAPIMEDIAPLAYERRegisterClient - status[%d]", status));

            if (OK == status)
            {
                /* Caching the Main Context ID*/
                UpdateContextID();
            }
        }

        NF_DBG(("MP_CreateInstancePeer: f_client_handle[%d]", f_client_handle));

        if (f_client_handle)
        {
            f_mp_instance = inout_id;

            inout_id->fUserData = (slim_opaque) &f_mp_platform_info;

            if (NULL == f_mp_platform_info.url)
            {
                f_mp_platform_info.url = NFMEM_Malloc(MEDIAPLAYER_MAX_URL_LENGTH);

                if (f_mp_platform_info.url)
                {
                    memset(f_mp_platform_info.url, 0, MEDIAPLAYER_MAX_URL_LENGTH);
                }
                else
                {
                    NF_ERROR_DBG(("MP_CreateInstancePeer: Memory Allocation Failed for f_mp_platform_info.url"));
                }
            }

            ret = slim_true;
        }

        NFVIDEO_OpenWindow();
    }
    else
    {
        NF_ERROR_DBG(("MP_CreateInstancePeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_CreateInstancePeer"));
    return(ret);
}

slim_bool MP_RemoveInstancePeer(TBrowserWindow* in_bw, TOIPFInstanceID* in_id)
{
    slim_bool   ret     = slim_false;
    STATUS      status  = ERROR;

    NF_ENTRY_DBG(("MP_RemoveInstancePeer"));
    NF_DBG(("MP_RemoveInstancePeer: in_id[%p] f_mp_instance[%p]", in_id, f_mp_instance));

    if (slim_nil != in_id)
    {
        if (f_mp_instance == in_id)
        {
            StopPlay();

            status = ENGAPIMEDIAPLAYERDeRegisterClient(f_client_handle);

            NF_DBG(("MP_RemoveInstancePeer: ENGAPIMEDIAPLAYERDeRegisterClient - status[%d]", status));
            f_mp_instance = slim_nil;
            f_client_handle = INVALID_PLAYER_CLIENT_HANDLE;

            /* Resetting platform info */
            ResetPlatformInfo();
        }
        else
        {
            NF_ERROR_DBG(("MP_RemoveInstancePeer: Action not taken"));
        }

        /* Resetting mediaplayer properties */
        ResetMediaPlayerProperties();

        NFVIDEO_CloseWindow();

#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT
        TRACKLIST_MediaElementRemovedFromPage();
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */

        ret = slim_true;
    }
    else
    {
        NF_ERROR_DBG(("MP_RemoveInstancePeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_RemoveInstancePeer"));
    return(ret);
}

MP_E MP_SetSrcPeer(TOIPFInstanceID* inout_instance, slim_char* in_val)
{
    MP_E                mp_error        = MP_E_INVALID_VALUE;
    STATUS              status          = ERROR;
    USHORT              url_length      = 0;
    ITV_STATE_CHANGE    state_change    = {0};
    slim_bool           is_autoplay     = IsAutoPlay();
    slim_int            mp_result       = MP_E_Enums;

    NF_ENTRY_DBG(("MP_SetSrcPeer"));
    NF_PARAM_DBG(("MP_SetSrcPeer: in_val[%s]", in_val));

    if (slim_nil != in_val)
    {
        APIStrLen((UBYTE *)in_val, &url_length);

        NF_DBG(("MP_SetSrcPeer: url_length[%d] MEDIAPLAYER_MAX_URL_LENGTH[%d]", url_length, MEDIAPLAYER_MAX_URL_LENGTH));

        if ((url_length - NULL_SIZE) < MEDIAPLAYER_MAX_URL_LENGTH)
        {
            status = SantizeURL((UBYTE *) in_val);

            NF_DBG(("MP_SetSrcPeer: SantizeURL - status[%d]", status));

            /* TODO: If santize URL is failed, we need to stop the current playback
            and track info clean-up is also required (by sending loadstart event to tracklist JS) */
            if (OK != status)
            {
                state_change.plugin_type            = NF_VIDEO_TAG_TYPE;
                state_change.mp_payload.event_type  = NF_MP_NOTIFY_EVENT_STATE_CHANGE;
                state_change.mp_payload.event_payload.state_change_data.play_state =\
                    ConvertMediaPlayerState(MEDIAPLAYER_STATE_ERROR);

                SendMediaPlayerEvents(&state_change);
            }
            else
            {
                StopPlay();

                mp_result = Html5_MediaEvent_Generate_onloadstart(slim_nil, f_mp_instance);
                NF_DBG(("MP_SetSrcPeer: Html5_MediaEvent_Generate_onloadstart - mp_result[%d]", mp_result));

                /* As per W3C media elements standard,
                 * 1) if autoplay set as TRUE and changing the source then it
                 *    should be played automatically irrespective of user action to play
                 * 2) if the autplay set as FALSE and chaning the source then
                 *    the playback should be loaded and in paused state
                 */
                if ((slim_true == is_autoplay && INVALID_PLAYER_SESSION_HANDLE != GetSessionHandle()) ||\
                    (slim_false == is_autoplay))
                {
                    StartPlay();

                    if (slim_false == is_autoplay)
                    {
                        SetWaitingToPause(slim_true);
                    }
                }

                mp_error = MP_E_OK;
            }
        }
        else
        {
            NF_ERROR_DBG(("MP_SetSrcPeer: URL Length exceeds the platform limitation"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_SetSrcPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_SetSrcPeer"));
    return(mp_error);
}

MP_E MP_PlayPeer(TOIPFInstanceID* inout_instance, slim_double in_rate)
{
    MP_E                    mp_error    = MP_E_INVALID_VALUE;
    STATUS                  status      = ERROR;

    NF_ENTRY_DBG(("MP_PlayPeer"));
    NF_PARAM_DBG(("MP_PlayPeer: inout_instance[%p] in_rate[%lf]", inout_instance, in_rate));

    if (IsWaitingToPause())
    {
        SetWaitingToPause(slim_false);
        mp_error = MP_E_OK;
    }
    else
    {
        /*
         * NOTE: StartPlay() doesn't support video pause resume  
         * because it creates new mediaplayer instance for every call. 
         * So call SetSpeed() API for successive calls after
         * a player session created otherwise call StartPlay()
         */
        if ( IsPlaying() && slim_false == IsEnded() )
        {
            status = SetSpeed(in_rate);
        }
        else
        {
            /* Creates new player session */
            status = StartPlay();
        }

        if (OK == status)
        {
            ResetPlayerInfo();
            mp_error = MP_E_OK;
        }
    }

    NF_EXIT_DBG(("MP_PlayPeer"));
    return(mp_error);
}

slim_int MP_StopPeer(TOIPFInstanceID* inout_instance)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    STATUS  status      = ERROR;

    NF_ENTRY_DBG(("MP_StopPeer"));

    status = StopPlay();

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_StopPeer"));
    return(mp_error);
}

MP_E MP_UpdateScreenRectanglePeer(TOIPFInstanceID* inout_instance, slim_int in_x,
    slim_int in_y, slim_int in_width, slim_int in_height)
{
    MP_E     mp_error       = MP_E_INVALID_VALUE;
    TRect    output_rect    = {0};
    STATUS   status         = ERROR;

    NF_ENTRY_DBG(("MP_UpdateScreenRectanglePeer"));

    NF_PARAM_DBG(("MP_UpdateScreenRectanglePeer: Rect[%d:%d:%d:%d]",
        in_x, in_y, in_width, in_height));

    if ((slim_nil != inout_instance) && (0 <= in_x) && (0 <= in_y) && (0 < in_width) && (0 < in_height))
    {
        output_rect.fX      = in_x;
        output_rect.fY      = in_y;
        output_rect.fWidth  = in_width;
        output_rect.fHeight = in_height;

        status = NFVIDEO_SetOutputWindow(&output_rect);

        NF_DBG(("MP_UpdateScreenRectanglePeer: NFVIDEO_SetOutputWindow status[%d]", status));

        if (OK == status)
        {
            status = NFVIDEO_EnableWindow(TRUE);

            NF_DBG(("MP_UpdateScreenRectanglePeer: NFVIDEO_EnableWindow status[%d]", status));

            status = NFVIDEO_ClearRect(&output_rect, NULL);

            NF_DBG(("MP_UpdateScreenRectanglePeer: NFVIDEO_ClearRect status[%d]", status));

            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_UpdateScreenRectanglePeer: Invalid arg(s)"));
    }

    NF_EXIT_DBG(("MP_UpdateScreenRectanglePeer"));
    return(mp_error);
}

MP_E MP_GetErrorCodePeer(TOIPFInstanceID* inout_instance, MP_MEDIA_ERR *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetErrorCodePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = GetErrorCode();
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetErrorCodePeer: out_retval is NULL)"));
    }

    NF_EXIT_DBG(("MP_GetErrorCodePeer"));
    return(mp_error);
}

MP_E MP_PausePeer(TOIPFInstanceID* inout_instance)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    STATUS  status      = ERROR;

    NF_ENTRY_DBG(("MP_PausePeer"));

    status = SetSpeed(PAUSE_SPEED);

    if (OK == status)
    {
        /* Clear rate change flag if set via MP_SetplaybackRatePeer API earlier
         * to ignore ratechange event getting posted from callback from MW.
         */
        SetRateChangeState(slim_false);
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_PausePeer"));
    return(mp_error);
}

slim_int MP_SeekPeer(TOIPFInstanceID* inout_instance, slim_int in_pos)
{
    slim_int    mp_error    = MP_E_INVALID_VALUE;
    STATUS      status      = ERROR;

    NF_ENTRY_DBG(("MP_SeekPeer"));

    NF_PARAM_DBG(("MP_SeekPeer: inout_instance[%p] in_pos[%d]", inout_instance, in_pos));

    status = SetPosition((LONG) in_pos);

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_SeekPeer"));
    return(mp_error);
}

MP_E MP_GetFullScreenPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E        mp_error        = MP_E_INVALID_VALUE;
    slim_bool   is_fullscreen   = slim_false;

    NF_ENTRY_DBG(("MP_GetFullScreenPeer"));

    if (slim_nil != out_retval)
    {
        is_fullscreen = NFVIDEO_IsFullScreen();

        NF_DBG(("MP_GetFullScreenPeer: out_retval[%d]", is_fullscreen));

        *out_retval = is_fullscreen;

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetFullScreenPeer: out_retval is NULL)"));
    }

    NF_EXIT_DBG(("MP_GetFullScreenPeer"));
    return(mp_error);
}

MP_E MP_SetFullScreenPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E   mp_error = MP_E_OK;
    STATUS status   = ERROR;

    NF_ENTRY_DBG(("MP_SetFullScreenPeer"));
    NF_PARAM_DBG(("MP_SetFullScreenPeer: in_val[%d]", in_val));

    if (slim_true == in_val)
    {
        status = NFVIDEO_SetFullScreen(in_val);

        NF_DBG(("MP_SetFullScreenPeer: NFVIDEO_SetFullScreen status[%d]", status));
    }

    NF_EXIT_DBG(("MP_SetFullScreenPeer"));
    return(mp_error);
}

MP_E MP_GetSrcPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetSrcPeer"));

    mp_error = GetSrc(out_retval);

    NF_EXIT_DBG(("MP_GetSrcPeer"));
    return (mp_error);
}

MP_E MP_GetCurrentSrcPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetCurrentSrcPeer"));

    mp_error = GetSrc(out_retval);

    NF_EXIT_DBG(("MP_GetCurrentSrcPeer"));
    return (mp_error);
}

MP_E MP_GetNetworkStatePeer(TOIPFInstanceID* inout_instance, MP_NETWORK_STATE *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetNetworkStatePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = GetNetworkState();
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetNetworkStatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetNetworkStatePeer"));
    return(mp_error);
}

MP_E MP_LoadPeer(TOIPFInstanceID* inout_instance)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_LoadPeer"));

    /* To Do */
    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_LoadPeer"));
    return(mp_error);
}

MP_E MP_CanPlayTypePeer(TOIPFInstanceID* inout_instance, slim_char* in_type,
    MPString *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    USHORT  string_len  = 0;

    NF_ENTRY_DBG(("MP_CanPlayTypePeer"));
    NF_PARAM_DBG(("MP_CanPlayTypePeer: inout_instance[%p] in_type[%s]", inout_instance, in_type));

    if ((slim_nil != out_retval) && (slim_nil != in_type))
    {
        if (IsMimeTypeSupported(in_type))
        {
            APIStrLen((const UBYTE*)CANPLAY_TYPE_RESPONSE_SUCCESS, &string_len);
            *out_retval = MP_AllocateString(SLIM_T(CANPLAY_TYPE_RESPONSE_SUCCESS), (string_len - NULL_SIZE));
        }
        else
        {
            APIStrLen((const UBYTE*)CANPLAY_TYPE_RESPONSE_FAILURE, &string_len);
            *out_retval = MP_AllocateString(SLIM_T(CANPLAY_TYPE_RESPONSE_FAILURE), string_len);
        }

        if (slim_nil != *out_retval)
        {
            mp_error = MP_E_OK;
        }
        else
        {
            mp_error = MP_E_NOMEM;
            NF_ERROR_DBG(("MP_CanPlayTypePeer: MP_AllocateString failed"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_CanPlayTypePeer: NULL args"));
    }

    NF_EXIT_DBG(("MP_CanPlayTypePeer"));
    return (mp_error);
}

MP_E MP_GetReadyStatePeer(TOIPFInstanceID* inout_instance, MP_READY_STATE *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetReadyStatePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = GetReadyState();
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetReadyStatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetReadyStatePeer"));
    return(mp_error);
}

MP_E MP_IsSeekingPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_IsSeekingPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = IsSeeking();
        NF_DBG(("MP_IsSeekingPeer: out_retval[%d]", *out_retval));
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetCurrentTimePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsSeekingPeer"));
    return(mp_error);
}

MP_E MP_GetCurrentTimePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    LONG    play_pos    = 0;

    NF_ENTRY_DBG(("MP_GetCurrentTimePeer"));

    if (slim_nil != out_retval)
    {
        if (IsLiveActive())
        {
            *out_retval = (slim_double) MAX_INT;
        }
        else
        {
            play_pos = GetPlayerPosition();

            if(play_pos > 0)
            {
                *out_retval = (slim_double) play_pos / NUMBER_OF_MS_PER_SECOND;
            }
        }

        NF_DBG(("MP_GetCurrentTimePeer: out_retval[%lf]", *out_retval));

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetCurrentTimePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetCurrentTimePeer"));
    return(mp_error);
}

MP_E MP_SetCurrentTimePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    STATUS  status      = ERROR;
    LONG    play_pos    = 0;

    NF_ENTRY_DBG(("MP_SetCurrentTimePeer"));
    NF_PARAM_DBG(("MP_SetCurrentTimePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    play_pos = in_val * NUMBER_OF_MS_PER_SECOND;

    status = SetPosition(play_pos);

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_SetCurrentTimePeer"));
    return(mp_error);
}

MP_E MP_GetInitialTimePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetInitialTimePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = 0;
        NF_DBG(("MP_GetInitialTimePeer: out_retval[%lf]", *out_retval));
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_GetInitialTimePeer"));
    return(mp_error);
}

MP_E MP_GetDurationPeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    ULONG   play_dur    = 0;

    NF_ENTRY_DBG(("MP_GetDurationPeer"));

    if (slim_nil != out_retval)
    {
        play_dur = GetPlayerDuration();
        *out_retval = (slim_double) play_dur / NUMBER_OF_MS_PER_SECOND;
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetDurationPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetDurationPeer"));
    return(mp_error);
}

MP_E MP_IsPausedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E        mp_error        = MP_E_INVALID_VALUE;
    LONG        player_speed    = 0;
    slim_bool   is_paused       = slim_false;

    NF_ENTRY_DBG(("MP_IsPausedPeer"));

    if (slim_nil != out_retval)
    {
        player_speed = GetPlayerSpeed();

        if ((PAUSE_SPEED == player_speed) || IsEnded() )
        {
            is_paused = slim_true;
        }

        *out_retval = is_paused;
        NF_DBG(("MP_IsPausedPeer: out_retval[%d]", *out_retval));
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_IsPausedPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsPausedPeer"));
    return(mp_error);
}

MP_E MP_GetDefaultPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_GetDefaultPlaybackRatePeer"));

    if (slim_nil != out_retval)
    {
        /* Always return normal playback as 1.0 */
        *out_retval = (slim_double) DEFAULT_PLAYBACK_RATE;
        NF_DBG(("MP_GetDefaultPlaybackRatePeer: out_retval[%lf]", *out_retval));
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetDefaultPlaybackRatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetDefaultPlaybackRatePeer"));
    return(mp_error);
}

MP_E MP_SetDefaultPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    STATUS  status      = ERROR;

    NF_ENTRY_DBG(("MP_SetDefaultPlaybackRatePeer"));
    NF_PARAM_DBG(("MP_SetDefaultPlaybackRatePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    /* This property is Not supported in NF Browser Adaptation layer
     *
     * As per standard the default rate has no direct effect on playback,  but if the user 
     * switches to a fast-forward mode, when they return to the normal playback mode, it is
     * expected that the rate of playback will be returned to the default rate of playback.
     */
    status = OK;

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_SetDefaultPlaybackRatePeer"));
    return(mp_error);
}

MP_E MP_GetPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    LONG    speed       = 0;

    NF_ENTRY_DBG(("MP_GetPlaybackRatePeer"));

    if (slim_nil != out_retval)
    {
        speed = GetPlayerSpeed();
        *out_retval = (slim_double) ( speed / SPEED_CONVERSION_MULTIPLIER);

        NF_DBG(("MP_GetPlaybackRatePeer: out_retval[%lf]", *out_retval));

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetPlaybackRatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetPlaybackRatePeer"));
    return(mp_error);
}

MP_E MP_SetPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    STATUS  status      = ERROR;

    NF_ENTRY_DBG(("MP_SetPlaybackRatePeer"));
    NF_PARAM_DBG(("MP_SetPlaybackRatePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    status = SetSpeed(in_val);

    if (OK == status)
    {
        SetRateChangeState(slim_true);
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_SetPlaybackRatePeer"));
    return(mp_error);
}

MP_E MP_IsEndedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_IsEndedPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = IsEnded();
        NF_DBG(("MP_IsEndedPeer: is_ended[%d]", *out_retval));
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_IsEndedPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsEndedPeer"));
    return(mp_error);
}

MP_E MP_IsAutoplayPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_IsAutoplayPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = IsAutoPlay();
        NF_DBG(("MP_IsAutoplayPeer: out_retval[%d]", *out_retval));
        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_IsAutoplayPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsAutoplayPeer"));
    return(mp_error);
}

MP_E MP_SetAutoplayPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_SetAutoplayPeer"));

    SetAutoPlayState(in_val);

    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_SetAutoplayPeer"));
    return(mp_error);
}

MP_E MP_IsLoopPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_IsLoopPeer"));

    /* Not Supported in MW */
    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_IsLoopPeer"));
    return(mp_error);
}

MP_E MP_SetLoopPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_SetLoopPeer"));

    /* Not Supported in MW */
    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_SetLoopPeer"));
    return(mp_error);
}

MP_E MP_IsControlsPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_IsControlsPeer"));

    /* Not Supported in MW */
    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_IsControlsPeer"));
    return(mp_error);
}

MP_E MP_SetControlsPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

    NF_ENTRY_DBG(("MP_SetControlsPeer"));

    /* Not Supported in MW */
    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_SetControlsPeer"));
    return(mp_error);
}

MP_E MP_GetVolumePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;
    USHORT  volume_level    = 0;
    STATUS  status          = ERROR;

    NF_ENTRY_DBG(("MP_GetVolumePeer"));

    if (slim_nil != out_retval)
    {
        status = ENGAPIStorageGetAudioVolume(&volume_level);

        NF_DBG(("MP_GetVolumePeer: ENGAPIPersistentStoreGetAudioVolume - status[%d] volume_level[%d]",
            status, volume_level));

        if (OK == status)
        {
            *out_retval = (slim_double) volume_level / VOLUME_LEVEL_FACTOR;
            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetVolumePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetVolumePeer"));
    return(mp_error);
}

MP_E MP_SetVolumePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;
    STATUS  status          = ERROR;
    USHORT  vol_value       = 0;

    NF_ENTRY_DBG(("MP_SetVolumePeer"));
    NF_PARAM_DBG(("MP_SetVolumePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    if (in_val >= MIN_VOLUME_LEVEL && in_val <= MAX_VOLUME_LEVEL)
    {
        vol_value = (USHORT) (in_val * VOLUME_LEVEL_FACTOR);

        NF_DBG(("MP_SetVolumePeer: vol_value[%d]", vol_value));

        status = ENGAPIStorageSetAudioVolume(vol_value, FALSE);

        NF_DBG(("MP_SetVolumePeer: ENGAPIPersistentStoreSetAudioVolume status[%d]", status));

        if (OK == status)
        {
            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_SetVolumePeer: Volume level is out of Range"));
    }

    NF_EXIT_DBG(("MP_SetVolumePeer"));
    return(mp_error);
}

MP_E MP_IsMutedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;
    STATUS  status      = ERROR;

    NF_ENTRY_DBG(("MP_IsMutedPeer"));

    if (slim_nil != out_retval)
    {
        status = ENGAPISystemGetMuteState(out_retval);

        NF_DBG(("MP_IsMutedPeer: ENGAPISystemGetMuteState status[%d] out_retval[%d]", status, *out_retval));

        if (OK == status)
        {
            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_IsMutedPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsMutedPeer"));
    return(mp_error);
}

MP_E MP_SetMutedPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_OK;
    STATUS  status      = ERROR;
    BOOLEAN is_muted    = FALSE;

    NF_ENTRY_DBG(("MP_SetMutedPeer"));

    ENGAPISystemGetMuteState(&is_muted);

    NF_PARAM_DBG(("MP_SetMutedPeer: Existing[%d] New[%d]", is_muted, in_val));

    if (is_muted != in_val)
    {
        status = ENGAPISystemSetMuteState(in_val, FALSE);

        NF_DBG(("MP_SetMutedPeer: ENGAPISystemSetMuteState status[%d]", status));
    }
    else
    {
        NF_DBG(("MP_SetMutedPeer: Current state is same"));
    }

    NF_EXIT_DBG(("MP_SetMutedPeer"));
    return(mp_error);
}

MP_E MP_GetVideoWidthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    MP_E            mp_error    = MP_E_INVALID_VALUE;
    STATUS          status      = ERROR;
    VIDEO_CONFIG    vid_config  = {0};

    NF_ENTRY_DBG(("MP_GetVideoWidthPeer"));

    if (slim_nil != out_retval)
    {
        if (READY_STATE_HAVE_NOTHING == GetReadyState())
        {
            NF_DBG(("MP_GetVideoHeightPeer:  readyState - READY_STATE_HAVE_NOTHING"));

            *out_retval = 0;
            mp_error = MP_E_OK;
        }
        else
        {
            status = GetVideoConfigParam(&vid_config);

            if (OK == status)
            {
                NF_DBG(("MP_GetVideoWidthPeer: vid_config.horiz_res[%d]", vid_config.horiz_res));

                *out_retval = vid_config.horiz_res;
                mp_error = MP_E_OK;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetVideoWidthPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetVideoWidthPeer"));
    return(mp_error);
}

MP_E MP_GetVideoHeightPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    MP_E            mp_error    = MP_E_INVALID_VALUE;
    STATUS          status      = ERROR;
    VIDEO_CONFIG    vid_config  = {0};

    NF_ENTRY_DBG(("MP_GetVideoHeightPeer"));

    if (slim_nil != out_retval)
    {
        if (READY_STATE_HAVE_NOTHING == GetReadyState())
        {
            NF_DBG(("MP_GetVideoHeightPeer:  readyState - READY_STATE_HAVE_NOTHING"));

            *out_retval = 0;
            mp_error = MP_E_OK;
        }
        else
        {
            status = GetVideoConfigParam(&vid_config);

            if (OK == status)
            {
                NF_DBG(("MP_GetVideoHeightPeer: vid_config.vert_res[%d]", vid_config.vert_res));

                *out_retval = vid_config.vert_res;
                mp_error = MP_E_OK;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetVideoHeightPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetVideoHeightPeer"));
    return(mp_error);
}

MP_E MP_GetPreloadPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    NF_ENTRY_DBG(("MP_GetPreloadPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_GetPreloadPeer"));
    return MP_E_OK;
}

MP_E MP_SetPreloadPeer(TOIPFInstanceID* inout_instance, slim_char* in_val)
{
    NF_ENTRY_DBG(("MP_SetPreloadPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_SetPreloadPeer"));
    return MP_E_OK;
}

MP_E MP_GetBufferedLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    NF_ENTRY_DBG(("MP_GetBufferedLengthPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_GetBufferedLengthPeer"));
    return MP_E_OK;
}

MP_E MP_BufferedRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index,
    slim_double *out_start, slim_double *out_end)
{
    NF_ENTRY_DBG(("MP_BufferedRangePeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_BufferedRangePeer"));
    return MP_E_OK;
}

MP_E MP_GetPlayedLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    NF_ENTRY_DBG(("MP_GetPlayedLengthPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_GetPlayedLengthPeer"));
    return MP_E_OK;
}

MP_E MP_PlayedRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index,
    slim_double *out_start, slim_double *out_end)
{
    NF_ENTRY_DBG(("MP_PlayedRangePeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_PlayedRangePeer"));
    return MP_E_OK;
}

MP_E MP_GetSeekableLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    NF_ENTRY_DBG(("MP_GetSeekableLengthPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_GetSeekableLengthPeer"));
    return MP_E_OK;
}

MP_E MP_SeekableRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index,
    slim_double *out_start, slim_double *out_end)
{
    NF_ENTRY_DBG(("MP_SeekableRangePeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_SeekableRangePeer"));
    return MP_E_OK;
}

MP_E MP_GetPosterPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    NF_ENTRY_DBG(("MP_GetPosterPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_GetPosterPeer"));
    return MP_E_OK;
}

MP_E MP_SetPosterPeer(TOIPFInstanceID* inout_instance, slim_char* in_val)
{
    NF_ENTRY_DBG(("MP_SetPosterPeer"));

    /* Not Supported in M/W */

    NF_EXIT_DBG(("MP_SetPosterPeer"));
    return MP_E_OK;
}

slim_int MP_GetPlayStatePeer(TOIPFInstanceID* inout_instance)
{
    NF_ENTRY_DBG(("MP_GetPlayStatePeer"));

    /* Not implmented in NF Engine*/

    NF_EXIT_DBG(("MP_GetPlayStatePeer"));
    return MP_E_OK;
}

slim_int MP_GetTrackPropertiesPeer(TOIPFInstanceID* inout_instance,
    slim_int *out_curtrack, slim_int *out_totaltracks)
{
    NF_ENTRY_DBG(("MP_GetTrackPropertiesPeer"));

    /* Not implmented in NF Engine*/

    NF_EXIT_DBG(("MP_GetTrackPropertiesPeer"));
    return MP_E_OK;
}

slim_int MP_ChangeTrackPeer(TOIPFInstanceID* inout_instance, slim_int in_track)
{
    NF_ENTRY_DBG(("MP_ChangeTrackPeer"));

    /* Not implmented in NF Engine*/

    NF_EXIT_DBG(("MP_ChangeTrackPeer"));
    return MP_E_OK;
}

void MP_SetPersistAfterDiscardInstancePeer(TOIPFInstanceID* inout_instance, slim_bool in_persist)
{
    NF_ENTRY_DBG(("MP_SetPersistAfterDiscardInstancePeer"));

    /* Not implmented in NF Engine*/

    NF_EXIT_DBG(("MP_SetPersistAfterDiscardInstancePeer"));
    return;
}

/*******************************************************************************
                            External functions
*******************************************************************************/
STATUS MEDIAPLAYER_StateChangeEvent(_in_ ITV_STATE_CHANGE *state_change)
{
    STATUS              status          = ERROR;
    NF_MP_NOTIFY_EVENT  mp_notify_event = NF_MP_NOTIFY_EVENT_LAST;

    if (NULL != state_change)
    {
        mp_notify_event = state_change->mp_payload.event_type;

        switch(mp_notify_event)
        {
            case NF_MP_NOTIFY_EVENT_STATE_CHANGE:
            {
                NF_DBG(("MEDIAPLAYER_StateChangeEvent: NF_MP_NOTIFY_EVENT_STATE_CHANGE"));
                UpdatePlayerState(state_change->mp_payload.event_payload.state_change_data.play_state);
                break;
            }

            case NF_MP_NOTIFY_EVENT_POSITION_CHANGE:
            {
                NF_DBG(("MEDIAPLAYER_StateChangeEvent: NF_MP_NOTIFY_EVENT_POSITION_CHANGE"));
                UpdatePlayerPosition(state_change->mp_payload.event_payload.position_change_data);
                break;
            }

            case NF_MP_NOTIFY_EVENT_SPEED_CHANGE:
            {
                NF_DBG(("MEDIAPLAYER_StateChangeEvent: NF_MP_NOTIFY_EVENT_SPEED_CHANGE"));
                UpdatePlayerSpeed(state_change->mp_payload.event_payload.speed_change_data);
                break;
            }

            case NF_MP_NOTIFY_EVENT_NETWORK_STATUS_CHANGE:
            {
                NF_DBG(("MEDIAPLAYER_StateChangeEvent: NF_MP_NOTIFY_EVENT_NETWORK_STATUS_CHANGE"));
                UpdateNetworkStatusChange(state_change->mp_payload.event_payload.network_status);
                break;
            }

            default:
                NF_DBG(("MEDIAPLAYER_StateChangeEvent: default case - mp_notify_event[%d]", mp_notify_event));
                break;
        }

        status = OK;
    }
    else
    {
        NF_ERROR_DBG(("MEDIAPLAYER_StateChangeEvent: state_change is NULL"));
    }

    return(status);
}

void MEDIAPLAYER_RegisterMIMEType(void)
{
    slim_int                    mime_id         = 0;
    NF_ENGINE_DATA_TYPE_EFront  appEzFront      = NetfrontEng_getEZFront();
    TBrowser                    *browser        = NF_ENGINE_API_Front_getBrowser(appEzFront);
    TMIMEInfoClass              *mime_class     = &browser->fMIMEInfoClass;
    VIDEO_ELEMENT_PLUGIN_INFO   plugin_info[]   = VIDEO_ELEMENT_PLUGIN_REGISTRATION;
    USHORT                      plugin_size     = 0,
                                loop_count;

    if (slim_nil != mime_class)
    {
        plugin_size = sizeof(plugin_info)/sizeof(VIDEO_ELEMENT_PLUGIN_INFO);

        NF_DBG(("MEDIAPLAYER_RegisterMIMEType: plugin_size[%d]", plugin_size));

        if (plugin_size > 0)
        {
            for (loop_count = 0; loop_count < plugin_size; loop_count++)
            {
                if (IsValidPlugInRegisterParams(plugin_info[loop_count]))
                {
                    mime_id = MIMEInfo_Register(mime_class,
                                                SLIM_T(plugin_info[loop_count].mime_type),
                                                SLIM_T(plugin_info[loop_count].suffix),
                                                SLIM_MIME_UNKNOWN);
                }
            }

            NF_ENGINE_API_Front_Register_Plugin(appEzFront,
                                                RegisterVideoElementsPlugin);
        }
    }
    else
    {
        NF_ERROR_DBG(("MEDIAPLAYER_RegisterMIMEType: mime_class is NULL"));
    }
}

/*******************************************************************************
                            static functions
*******************************************************************************/
static void MediaPlayerPlatformCallback(MEDIAPLAYER_CLIENT_HANDLE handle,
    MEDIAPLAYER_NOTIFY_PAYLOAD *payload)
{
    MEDIAPLAYER_NOTIFY_EVENT    player_event = 0;
    ITV_STATE_CHANGE            state_change = {0};

    if (NULL != payload)
    {
        if (handle == f_client_handle && payload->session_handle == GetSessionHandle())
        {
            player_event = payload->event_type;
            state_change.plugin_type    = NF_VIDEO_TAG_TYPE;

            switch(player_event)
            {
                case MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE:
                {
                    NF_DBG(("MediaPlayerPlatformCallback: MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE"));

                    state_change.mp_payload.event_type = NF_MP_NOTIFY_EVENT_STATE_CHANGE;
                    state_change.mp_payload.event_payload.state_change_data.play_state =\
                        ConvertMediaPlayerState(payload->event_payload.state_change_data.play_state);
                    break;
                }

                case MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE:
                {
                    NF_DBG(("MediaPlayerPlatformCallback: MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE"));

                    state_change.mp_payload.event_type = NF_MP_NOTIFY_EVENT_POSITION_CHANGE;
                    state_change.mp_payload.event_payload.position_change_data.position =\
                        payload->event_payload.position_change_data.position;
                    state_change.mp_payload.event_payload.position_change_data.position_offset =\
                        ConvertMediaPlayerPositionOffset(payload->event_payload.position_change_data.position_offset);
                    break;
                }

                case MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE:
                {
                    NF_DBG(("MediaPlayerPlatformCallback: MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE"));

                    state_change.mp_payload.event_type = NF_MP_NOTIFY_EVENT_SPEED_CHANGE;
                    state_change.mp_payload.event_payload.speed_change_data.speed =\
                        payload->event_payload.speed_change_data.speed;
                    break;
                }

                case MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE:
                {
                    NF_DBG(("MediaPlayerPlatformCallback: MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE"));

                    state_change.mp_payload.event_type = NF_MP_NOTIFY_EVENT_NETWORK_STATUS_CHANGE;
                    state_change.mp_payload.event_payload.network_status.connected =\
                        payload->event_payload.network_status.connected;
                    break;
                }

                default:
                    NF_DBG(("MediaPlayerPlatformCallback: default case - player_event[%d]", player_event));
                    break;
            }

            SendMediaPlayerEvents(&state_change);
        }
        else
        {
            NF_ERROR_DBG(("MediaPlayerPlatformCallback: Invalid Player Object"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MediaPlayerPlatformCallback: payload is NULL"));
    }
}

static void SendMediaPlayerEvents(ITV_STATE_CHANGE *state_change)
{
    STATUS status = ERROR;

    if (NULL != state_change)
    {
        status = ENGAPISystemSendSelfEvent(AP_EV_ITV_STATE_CHANGE, (void*)state_change, sizeof(ITV_STATE_CHANGE));

        NF_DBG(("SendMediaPlayerEvents: ENGAPISystemSendSelfEvent- status[%d]", status));
    }
    else
    {
        NF_ERROR_DBG(("SendMediaPlayerEvents: state_change is NULL"));
    }
}

static NF_MP_STATE ConvertMediaPlayerState(MEDIAPLAYER_STATE play_state)
{
    NF_MP_STATE nf_play_state = NF_MP_STATE_NONE;

    switch(play_state)
    {
        case MEDIAPLAYER_STATE_PLAY_STARTING:
            nf_play_state = NF_MP_STATE_CONNECTING;
        break;

        case MEDIAPLAYER_STATE_PLAY_STARTED:
            nf_play_state = NF_MP_STATE_PLAYING;
        break;

        case MEDIAPLAYER_STATE_PLAY_STOPPED:
            nf_play_state = NF_MP_STATE_STOP;
        break;

        case MEDIAPLAYER_STATE_BUFFERING:
            nf_play_state = NF_MP_STATE_BUFFERING;
        break;

        case MEDIAPLAYER_STATE_PAUSE:
            nf_play_state = NF_MP_STATE_PAUSE;
        break;

        case MEDIAPLAYER_STATE_ERROR:
            nf_play_state = NF_MP_STATE_ERROR;
        break;

        default:
            NF_DBG(("ConvertMediaPlayerState: default case - play_state[%d]", play_state));
        break;
    }

    NF_DBG(("ConvertMediaPlayerState: engine_play_state[%d] nfb_play_state[%d]", play_state, nf_play_state));
    return(nf_play_state);
}

static NF_MP_POSITION ConvertMediaPlayerPositionOffset(MEDIAPLAYER_POSITION offset)
{
    NF_MP_POSITION nf_mp_offset = NF_MP_OFFSET_LAST;

    switch(offset)
    {
        case MEDIAPLAYER_POSITION_BOF:
            nf_mp_offset = NF_MP_POSITION_BOF;
        break;

        case MEDIAPLAYER_POSITION_EOF:
            nf_mp_offset = NF_MP_POSITION_EOF;
        break;

        case MEDIAPLAYER_POSITION_CURRENT:
            nf_mp_offset = NF_MP_POSITION_CURRENT;
        break;

        default:
            NF_DBG(("ConvertMediaPlayerPosition: default case - offset[%d]", offset));
        break;
    }

    return(nf_mp_offset);
}

static void UpdatePlayerState(NF_MP_STATE nf_mp_play_state)
{
    slim_int    mp_result   = MP_E_Enums;

    if (slim_nil != f_mp_instance)
    {
        switch(nf_mp_play_state)
        {
            case NF_MP_STATE_CONNECTING:
            {
                NF_DBG(("UpdatePlayerState: NF_MP_STATE_CONNECTING"));
                break;
            }

            case NF_MP_STATE_PLAYING:
            {
                NF_DBG(("UpdatePlayerState: NF_MP_STATE_PLAYING"));

                if (IsWaitingToPause())
                {
                    /* Clearing WaitingToPause State in PAUSE event */
                    SetSpeed(PAUSE_SPEED);
                }
                else
                {
                    mp_result = Html5_MediaEvent_Generate_onplaying(slim_nil, f_mp_instance);
                    NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onplaying - mp_result[%d]", mp_result));
                }
                break;
            }

            case NF_MP_STATE_STOP:
            {
                NF_DBG(("UpdatePlayerState: NF_MP_STATE_STOP"));
                break;
            }

            case NF_MP_STATE_BUFFERING:
            {
                NF_DBG(("UpdatePlayerState: NF_MP_STATE_BUFFERING"));
                mp_result = Html5_MediaEvent_Generate_onprogress(slim_nil, f_mp_instance);
                NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onprogress - mp_result[%d]", mp_result));
                break;
            }

            case NF_MP_STATE_PAUSE:
            {
                NF_DBG(("UpdatePlayerState: NF_MP_STATE_PAUSE"));
                if (IsWaitingToPause())
                {
                    /* Bypass pause event being delivered to application, since 
                       no autoplay case the pause shouldn't get notified       */
                    SetWaitingToPause(slim_false);
                    NF_DBG(("UpdatePlayerState: pause event ignored !!"));
                }
                else
                {
                    mp_result = Html5_MediaEvent_Generate_onpause(slim_nil, f_mp_instance);
                    NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onpause - mp_result[%d]", mp_result));
                }

                break;
            }

            case NF_MP_STATE_ERROR:
            {
                NF_DBG(("UpdatePlayerState: NF_MP_STATE_ERROR"));
                mp_result = Html5_MediaEvent_Generate_onerror(slim_nil, f_mp_instance);
                NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onerror - mp_result[%d]", mp_result));
                break;
            }

            default:
                NF_DBG(("UpdatePlayerState: default case - play_state[%d]", nf_mp_play_state));
                break;
        }
    }
    else
    {
        NF_ERROR_DBG(("UpdatePlayerState: f_mp_instance is NULL"));
    }
}

static void UpdatePlayerPosition(NF_MP_NOTIFY_POSITION_CHANGE_DATA payload)
{
    slim_int    mp_result   = MP_E_Enums;

    NF_DBG(("UpdatePlayerPosition: position[%d] position_offset[%d]",
        payload.position, payload.position_offset));

    if (slim_nil != f_mp_instance)
    {
        if(NF_MP_POSITION_EOF == payload.position_offset)
        {
            /* As per w3 standard, the media element playback ended, 
             * and the direction is forwards, and paused is false,
             * change paused to true and fires a event named 'pause' 
             * and 'ended' event at the media element.
             */
            mp_result = Html5_MediaEvent_Generate_onpause(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerPosition: Html5_MediaEvent_Generate_onpause - mp_result[%d]", mp_result));
            
            mp_result = Html5_MediaEvent_Generate_onended(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerPosition: Html5_MediaEvent_Generate_onended - mp_result[%d]", mp_result));
            SetEndedState(slim_true);
        }
        else
        {
            mp_result = Html5_MediaEvent_Generate_onseeked(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerPosition: Html5_MediaEvent_Generate_onseeking - mp_result[%d]", mp_result));
            SetSeekingState(slim_true);
        }
    }
    else
    {
        NF_ERROR_DBG(("UpdatePlayerPosition: f_mp_instance is NULL"));
    }
}

static void UpdatePlayerSpeed(NF_MP_NOTIFY_SPEED_CHANGE_DATA payload)
{
    slim_int    mp_result   = MP_E_Enums;

    NF_DBG(("UpdatePlayerSpeed: NF MP RATE CHANGE - speed[%d]", payload.speed));

    if (slim_nil != f_mp_instance)
    {
       /* Under normal speed condition, send playing event if previous state 
        * is pause and the pause was not due to playbackRate change,
        * since MP_Play_Peer() calls SetSpeed() to resume the paused video
        * hence generate playing event instead of ratechange 
        */
        if ( NORMAL_SPEED == payload.speed
           && MEDIAPLAYER_STATE_PAUSE == GetPlayState()
           && !IsRateChange() )
        {
            mp_result = Html5_MediaEvent_Generate_onplaying(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onplaying - mp_result[%d]", mp_result));
        }
        /* if actual playback rate change, generate ratechange event */
        else if (IsRateChange())
        {
            SetRateChangeState(slim_false);
            mp_result = Html5_MediaEvent_Generate_onratechange(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerSpeed: Html5_MediaEvent_Generate_onratechange - mp_result[%d]", mp_result));            
        }
        else
        {
            NF_DBG(("UpdatePlayerSpeed: ratechange event ignored!!"));
        }
    }
    else
    {
        NF_ERROR_DBG(("UpdatePlayerSpeed: f_mp_instance is NULL"));
    }
}

static void UpdateNetworkStatusChange(NF_MP_NOTIFY_NETWORK_STATUS_DATA payload)
{
    slim_int mp_result   = MP_E_Enums;

    if (slim_nil != f_mp_instance)
    {
        NF_DBG(("UpdateNetworkStatusChange: connected[%d]", payload.connected));

        if (FALSE == payload.connected)
        {
            mp_result = Html5_MediaEvent_Generate_onerror(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onplaying - mp_result[%d]", mp_result));
            SetLiveErrorState(slim_true);
        }
        else
        {
            mp_result = Html5_MediaEvent_Generate_onplaying(slim_nil, f_mp_instance);
            NF_DBG(("UpdatePlayerState: Html5_MediaEvent_Generate_onplaying - mp_result[%d]", mp_result));
            SetLiveErrorState(slim_false);
        }
    }
    else
    {
        NF_ERROR_DBG(("UpdateNetworkStatusChange: f_mp_instance is NULL"));
    }
}

static slim_bool IsPlaying(void)
{
    MEDIAPLAYER_STATE   player_state    = GetPlayState();
    slim_bool           is_playing      = slim_false;

    if (MEDIAPLAYER_STATE_PLAY_STARTING == player_state ||\
        MEDIAPLAYER_STATE_PLAY_STARTED == player_state || \
        MEDIAPLAYER_STATE_BUFFERING == player_state ||\
        MEDIAPLAYER_STATE_PAUSE == player_state)
    {
        is_playing = slim_true;
    }
    else
    {
        is_playing = slim_false;
    }

    NF_DBG(("IsPlaying: is_playing[%d]", is_playing));

    return(is_playing);
}

static MP_MEDIA_ERR GetErrorCode(void)
{
    MEDIAPLAYER_STREAMING_INFO  mp_stream_info  = { 0 };
    MEDIAPLAYER_ERR_REASON      mp_error        = MEDIAPLAYER_ERR_REASON_NONE;
    MP_MEDIA_ERR                mp_media_error  = MEDIA_ERR_NO_ERROR;
    STATUS                      status          = ERROR;

    if (IsLiveError())
    {
        mp_media_error = MEDIA_ERR_NETWORK;
    }
    else if(IsSrcError())
    {
        mp_media_error = MEDIA_ERR_SRC_NOT_SUPPORTED;
    }
    else
    {
        status = ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(GetContextID(), &mp_stream_info);

        NF_DBG(("GetErrorCode: ENGAPIMEDIAPLAYERGetCurrentStreamingInfo - status[%d]", status));

        if (OK == status)
        {
            mp_error = mp_stream_info.failure_reason_data.failure_reason;

            NF_DBG(("GetErrorCode: mp_error[%d]", mp_error));

            switch(mp_error)
            {
                case MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND:
                case MEDIAPLAYER_ERR_REASON_UNKNOWN:
                case MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE:
                {
                    mp_media_error = MEDIA_ERR_DECODE;
                    break;
                }

                case MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE:
                {
                    mp_media_error = MEDIA_ERR_SRC_NOT_SUPPORTED;
                    break;
                }

                case MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT:
                case MEDIAPLAYER_ERR_REASON_NETWORK_ERROR:
                {
                    mp_media_error = MEDIA_ERR_NETWORK;
                    break;
                }

                default:
                    NF_DBG(("GetErrorCode: default case"));
                    break;
            }
        }
    }

    NF_DBG(("GetErrorCode: mp_media_error[%d]", mp_media_error));

    return(mp_media_error);
}

static MP_READY_STATE GetReadyState(void)
{
    MEDIAPLAYER_STATE   player_state    = GetPlayState();
    MP_READY_STATE      ready_state     = READY_STATE_HAVE_NOTHING;

    switch(player_state)
    {
        case MEDIAPLAYER_STATE_PLAY_STARTED:
        case MEDIAPLAYER_STATE_PLAY_STOPPING:
        case MEDIAPLAYER_STATE_PAUSE:
        {
            ready_state = READY_STATE_HAVE_ENOUGH_DATA;
            break;
        }

        case MEDIAPLAYER_STATE_BUFFERING:
        {
            ready_state = READY_STATE_HAVE_CURRENT_DATA;
            break;
        }


        case MEDIAPLAYER_STATE_PLAY_STARTING:
        case MEDIAPLAYER_STATE_PLAY_STOPPED:
        case MEDIAPLAYER_STATE_ERROR:
        {
            ready_state = READY_STATE_HAVE_NOTHING;
            break;
        }

        default:
            NF_DBG(("GetReadyState: default case"));
            break;
    }

    NF_DBG(("GetReadyState: ready_state[%d]", ready_state));

    return(ready_state);
}

static MP_NETWORK_STATE GetNetworkState(void)
{
    MEDIAPLAYER_STATE   player_state    = GetPlayState();
    MP_NETWORK_STATE    network_state   = NETWORK_STATE_EMPTY;

    switch(player_state)
    {
        case MEDIAPLAYER_STATE_PLAY_STARTING:
        case MEDIAPLAYER_STATE_PLAY_STARTED:
        case MEDIAPLAYER_STATE_BUFFERING:
        case MEDIAPLAYER_STATE_PAUSE:
        {
            network_state = NETWORK_STATE_LOADING;
            break;
        }

        case MEDIAPLAYER_STATE_PLAY_STOPPED:
        case MEDIAPLAYER_STATE_PLAY_STOPPING:
        {
            network_state = NETWORK_STATE_IDLE;
            break;
        }

        default:
            NF_DBG(("MP_GetNetworkStatePeer: default case"));
            break;
    }

    NF_DBG(("GetNetworkState: network_state[%d]", network_state));

    return(network_state);
}

static STATUS StartPlay(void)
{
    STATUS                      status          = ERROR;
    MEDIAPLAYER_PLAY_REQUEST    play_request    = MEDIAPLAYER_PLAY_REQUEST_NONE;
    MEDIAPLAYER_START_PARAM     start_param     = {{0}};

    start_param.context_id = GetContextID();
    start_param.start_param.play_control_param.speed = DEFAULT_PLAYBACK_RATE * SPEED_CONVERSION_MULTIPLIER;

    if (NULL != f_mp_platform_info.url)
    {
        APIStrCpy(start_param.content_id, f_mp_platform_info.url);

        NF_DBG(("StartPlay: context_id[%d] content_id[%s] speed[%d]",
            start_param.context_id, start_param.content_id,
            start_param.start_param.play_control_param.speed));

        status = ENGAPIMEDIAPLAYERStartPlay(&start_param, &f_mp_platform_info.session_handle, &play_request);
        NF_DBG(("StartPlay: ENGAPIMEDIAPLAYERStartPlay - status[%d] play_request[%d]", status, play_request));
    }
    else
    {
        NF_ERROR_DBG(("StartPlay: f_mp_platform_info.url is NULL"));
    }

    return(status);
}

static STATUS SetSpeed(slim_double in_rate)
{
    STATUS status = ERROR;
    MEDIAPLAYER_REQUEST_STATUS req_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;

    NF_DBG(("SetSpeed: in_rate[%lf]", in_rate));

    status = ENGAPIMEDIAPLAYERSetSpeed(GetSessionHandle(), (LONG)( in_rate * SPEED_CONVERSION_MULTIPLIER), &req_status);
    NF_DBG(("SetSpeed: ENGAPIMEDIAPLAYERSetSpeed - status[%d]", status));

    return(status);
}

static STATUS SetPosition(LONG play_pos)
{
    STATUS status = ERROR;

    NF_DBG(("SetPosition: play_pos[%d]", play_pos));

    status = ENGAPIMEDIAPLAYERSetPosition(GetSessionHandle(), XPOSITION_OFFSET_START, play_pos);
    NF_DBG(("SetPosition: ENGAPIMEDIAPLAYERSetPosition - status[%d]", status));

    return(status);
}

static STATUS StopPlay(void)
{
    STATUS status = ERROR;

    status = ENGAPIMEDIAPLAYERStopPlay(GetSessionHandle());
    NF_DBG(("StopPlay: ENGAPIMEDIAPLAYERStopPlay - status[%d]", status));

    return(status);
}

static LONG GetPlayerSpeed(void)
{
    STATUS  status          = ERROR;
    LONG    player_speed    = DEFAULT_PLAYBACK_RATE;

    status = ENGAPIMEDIAPLAYERGetSpeed(GetSessionHandle(), &player_speed);
    NF_DBG(("GetPlayerSpeed: ENGAPIMEDIAPLAYERGetSpeed - status[%d] player_speed[%d]", status, player_speed));

    return(player_speed);
}

static LONG GetPlayerPosition(void)
{
    STATUS  status      = ERROR;
    LONG    play_pos    = 0;

    status = ENGAPIMEDIAPLAYERGetPosition(GetSessionHandle(), &play_pos);
    NF_DBG(("GetPlayerPosition: ENGAPIMEDIAPLAYERGetPosition - status[%d] play_pos[%d]", status, play_pos));

    return(play_pos);
}

static ULONG GetPlayerDuration(void)
{
    STATUS  status      = ERROR;
    ULONG   play_dur    = MAX_INT;

    status = ENGAPIMEDIAPLAYERGetContentDuration(GetSessionHandle(), &play_dur);
    NF_DBG(("MP_GetDurationPeer: ENGAPIMEDIAPLAYERGetContentDuration - status[%d] play_dur[%d]", status, play_dur));

    return(play_dur);
}

static MEDIAPLAYER_STATE GetPlayState(void)
{
    MEDIAPLAYER_STREAMING_INFO  mp_stream_info  = {0};
    MEDIAPLAYER_STATE           play_state      = MEDIAPLAYER_STATE_NONE;
    STATUS                      status          = ERROR;

    /*
     * MW MEDIAPLAYER API gives last player state of the Mediaplayer session
     */
    status = ENGAPIMEDIAPLAYERGetCurrentStreamingInfo(GetContextID(), &mp_stream_info);

    NF_DBG(("GetPlayState: ENGAPIMEDIAPLAYERGetCurrentStreamingInfo - status[%d]", status));

    if (OK == status)
    {
        play_state = mp_stream_info.play_state;
    }

    NF_DBG(("GetPlayState: play_state[%d]", play_state));

    return(play_state);
}

static MP_E GetSrc(MPString *out_retval)
{
    MP_E            mp_error    = MP_E_INVALID_VALUE;
    USHORT          string_len  = 0;
    INPUT_URL_TYPE  url_type    = GetInputURLType();
    UBYTE           *out_url    = NULL;

    if (slim_nil != out_retval)
    {
        if (NULL != f_mp_platform_info.url)
        {
            out_url = NFMEM_Malloc(MEDIAPLAYER_MAX_URL_LENGTH);

            if (NULL != out_url)
            {
                memset(out_url, 0, MEDIAPLAYER_MAX_URL_LENGTH);

                if (URL_TYPE_LOCAL_HOST_CURRENT == url_type ||\
                    URL_TYPE_LOCAL_HOST_DVB == url_type)
                {
                    APIStrCpy(out_url, (const UBYTE*)DELIMITER_LOCALHOST);
                    APIStrCat(out_url, (const UBYTE*)f_mp_platform_info.url);
                }
                else
                {
                    APIStrCpy(out_url, (const UBYTE*)f_mp_platform_info.url);
                }

                APIStrLen(out_url, &string_len);

                *out_retval = MP_AllocateString(SLIM_T(out_url), (string_len - NULL_SIZE));

                if (slim_nil != *out_retval)
                {
                    mp_error = MP_E_OK;
                }
                else
                {
                    mp_error = MP_E_NOMEM;
                    NF_ERROR_DBG(("GetSrc: MP_AllocateString failed"));
                }

                NFMEM_FreePtr((void *) &out_url);
            }
            else
            {
                NF_ERROR_DBG(("GetSrc: MemoryAllocation Failed for out_url"));
            }
        }
        else
        {
            NF_ERROR_DBG(("GetSrc: f_mp_platform_info.url is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("GetSrc: out_retval is NULL"));
    }

    return (mp_error);
}

static void UpdateContextID(void)
{
    STATUS                      status          = ERROR;
    USHORT                      context_count   = 0,
                                loop_count;
    MEDIAPLAYER_CONTEXT_INFO    context_info[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};

    status = ENGAPIMEDIAPLAYERGetContextInfoList(context_info, &context_count);

    NF_DBG(("UpdateContextID: ENGAPIMEDIAPLAYERGetContextInfoList - status[%d] context_count[%d]", status, context_count));

    if (OK == status)
    {
        for (loop_count = 0; loop_count < context_count; ++loop_count)
        {
            NF_DBG(("UpdateContextID: context_id[%d] is_primary_context[%d]",
                context_info[loop_count].context_id,
                context_info[loop_count].is_primary_context));

            if (context_info[loop_count].is_primary_context == TRUE)
            {
                f_mp_platform_info.context_id    = context_info[loop_count].context_id;
                NF_DBG(("UpdateContextID: primary context_id is Cached"));
            }
            else
            {
                NF_ERROR_DBG(("UpdateContextID: primary context not found"));
            }
        }
    }
}

static STATUS SantizeURL(UBYTE *url)
{
    STATUS                  status                          = ERROR;
    XSTATUS                 xstatus                         = XSTATUS_ERROR;
    char                    *delim_localhost                = NULL,
                            *delim_uri_current              = NULL,
                            *delim_uri_dvb                  = NULL,
                            *dvb_url_prefix                 = NULL;
    UBYTE                   dvb_triplet[DVB_TRIPLET_LENGTH] = {0};
    LOCATOR                 live_locator                    = {0};
    CURRENT_DECODING_INFO   cur_decoder_info                = {0};

    NF_DBG(("SantizeURL: input url[%s]", url));

    if (NULL != f_mp_platform_info.url)
    {
        /*
         * URL Sanitization required for the below formats
         * http://localhost/content?uri=current
         * http://localhost/content?uri=dvb://<original_network_id>.<transport_stream_id>.<service_id>
         */

        /*
         * M/W will parse the url and play it. For example: "dvb://AC.1.1&dummy=yes;tune=yes;fullscreen=no;"
         */

        delim_localhost = strstr((const char *)url, (const char *) DELIMITER_LOCALHOST);

        memset(f_mp_platform_info.url, 0, MEDIAPLAYER_MAX_URL_LENGTH);

        if (delim_localhost)
        {
            delim_uri_current = strstr((const char *)url, (const char *) DELIMITER_URI_CURRENT);
            delim_uri_dvb     = strstr((const char *)url, (const char *) DELIMITER_URI_DVB);

            if (delim_uri_current)
            {
                SetInputURLType(URL_TYPE_LOCAL_HOST_CURRENT);

                xstatus = GetCurrentDecoderInfo(&cur_decoder_info);

                if (XSTATUS_OK == xstatus &&\
                    STREAM_TYPE_LIVE == cur_decoder_info.stream_type)
                {
                    xstatus = GetCurrentServiceLocator(&live_locator);

                    if (XSTATUS_OK == xstatus)
                    {
                        sprintf((char *)dvb_triplet,
                                "%x.%x.%x",
                                live_locator.loc.srv_ref.original_network_id,
                                live_locator.loc.srv_ref.transport_stream_id,
                                live_locator.loc.srv_ref.service_id);

                        NF_DBG(("SantizeURL: dvb_triplet[%s]", dvb_triplet));

                        APIStrCpy(f_mp_platform_info.url, (const UBYTE*) DVB_URL_PREFIX);
                        APIStrCat(f_mp_platform_info.url, (const UBYTE*) dvb_triplet);
                        status = OK;
                    }
                }
                else
                {
                    NF_DBG(("SantizeURL: Live is not Active"));
                }
            }
            else if(delim_uri_dvb)
            {
                SetInputURLType(URL_TYPE_LOCAL_HOST_DVB);

                dvb_url_prefix = strstr((const char *)url, (const char *) DVB_URL_PREFIX);

                if(dvb_url_prefix)
                {
                    APIStrCpy(f_mp_platform_info.url, (const UBYTE*) dvb_url_prefix);
                    status = OK;
                }
            }
            else
            {
                NF_DBG(("SantizeURL: Invalid URL format"));
            }
        }
        else
        {
            SetInputURLType(URL_TYPE_GENERAL);
            NF_DBG(("SantizeURL: Not Sanitization required for URL"));
            APIStrCpy(f_mp_platform_info.url, url);
            status = OK;
        }

        NF_DBG(("SantizeURL: sanitized URL[%s]", f_mp_platform_info.url));
    }
    else
    {
        NF_ERROR_DBG(("SantizeURL: f_mp_platform_info.url is NULL"));
    }

    if (OK != status)
    {
        SetSrcErrorState(slim_true);
    }

    return(status);
}

static void ResetPlatformInfo(void)
{
    f_mp_platform_info.context_id     = CONTEXT_ID_INVALID;
    f_mp_platform_info.session_handle = INVALID_PLAYER_SESSION_HANDLE;

    if (NULL != f_mp_platform_info.url)
    {
        NFMEM_FreePtr((void *)&f_mp_platform_info.url);
    }
}

static UBYTE* GetURL(void)
{
    return(f_mp_platform_info.url);
}

static CONTEXT_ID GetContextID(void)
{
    return(f_mp_platform_info.context_id);
}

static XSTATUS GetCurrentServiceLocator(LOCATOR* locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    if (NULL != locator)
    {
        xstatus = ENGAPIStreamStateGetCurrentDecoderLocatorEx(GetContextID(), locator);

        NF_DBG(("GetCurrentServiceLocator: ENGAPIStreamStateGetCurrentDecoderLocatorEx - xstatus[%d] loc_type[%d] TRIPLET[%d %d %d]",
            xstatus, locator->loc_type, locator->loc.srv_ref.original_network_id,
            locator->loc.srv_ref.transport_stream_id, locator->loc.srv_ref.service_id));
    }
    else
    {
        NF_ERROR_DBG(("GetCurrentServiceLocator: locator is NULL"));
    }

    return(xstatus);
}

static XSTATUS GetCurrentDecoderInfo(CURRENT_DECODING_INFO *decoder_info)
{
    XSTATUS     xstatus         = XSTATUS_ERROR;
    XCONNECTION decoder_xconn   = XCONNECTION_INVALID;
    STREAM_TYPE stream_type     = STREAM_TYPE_NONE;

    if (NULL != decoder_info)
    {
        xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(GetContextID(), &decoder_xconn, &stream_type);

        NF_DBG(("GetCurrentDecoderInfo: ENGAPIStreamStateGetCurrentDecoderInfoEx - xstatus[%d] decoder_xconn[%d] stream_type[%d]",
            xstatus, decoder_xconn, stream_type));

        if (XSTATUS_OK == xstatus)
        {
            decoder_info->decoder_xconn = decoder_xconn;
            decoder_info->stream_type   = stream_type;
        }
    }
    else
    {
        NF_ERROR_DBG(("GetCurrentDecoderInfo: decoder_info is NULL"));
    }

    return(xstatus);
}

static STATUS GetVideoConfigParam(VIDEO_CONFIG *config_param)
{
    STATUS          status      = ERROR;
    XSTATUS                 xstatus             = XSTATUS_ERROR;
    CURRENT_DECODING_INFO   cur_decoder_info    = {0};

    if (NULL != config_param)
    {
        xstatus = GetCurrentDecoderInfo(&cur_decoder_info);

        if (XSTATUS_OK == xstatus)
        {
            status = APIEnquireVideoParameters(config_param, cur_decoder_info.decoder_xconn);

            NF_DBG(("GetVideoConfigParam: APIEnquireVideoParameters - status[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("GetVideoConfigParam: config_param is NULL"));
    }

    return(status);
}

static void SetInputURLType(INPUT_URL_TYPE url_type)
{
    NF_DBG(("SetInputURLType: url_type[%d]", url_type));

    if (f_mp_property.url_type != url_type)
    {
        f_mp_property.url_type = url_type;
    }
}

static INPUT_URL_TYPE GetInputURLType(void)
{
    INPUT_URL_TYPE url_type = f_mp_property.url_type;

    NF_DBG(("GetInputURLType: url_type[%d]", url_type));

    return(url_type);
}

static BOOLEAN IsLiveActive(void)
{
    XSTATUS                 xstatus             = XSTATUS_ERROR;
    CURRENT_DECODING_INFO   cur_decoder_info    = {0};
    BOOLEAN                 is_live             = FALSE;

    xstatus = GetCurrentDecoderInfo(&cur_decoder_info);

    if (XSTATUS_OK == xstatus &&\
        STREAM_TYPE_LIVE    == cur_decoder_info.stream_type)
    {
        is_live = TRUE;
    }

    NF_DBG(("IsLiveActive: is_live[%d]", is_live));

    return(is_live);
}

static slim_bool RegisterVideoElementsPlugin(_in_ TNSPlugin *self)
{
    TNSPlugin_Class             plugin_class    = {0};
    slim_bool                   nfp_status      = slim_false;
    VIDEO_ELEMENT_PLUGIN_INFO   plugin_info[]   = VIDEO_ELEMENT_PLUGIN_REGISTRATION;
    USHORT                      plugin_size     = 0,
                                loop_count;

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    if (slim_nil != self)
    {
        plugin_size = sizeof(plugin_info)/sizeof(VIDEO_ELEMENT_PLUGIN_INFO);

        NF_DBG(("RegisterVideoElementsPlugin: plugin_size[%d]", plugin_size));

        if (plugin_size > 0)
        {
            for (loop_count = 0; loop_count < plugin_size; loop_count++)
            {
                if (IsValidPlugInRegisterParams(plugin_info[loop_count]))
                {
                    plugin_class.fSize               = sizeof(TNSPlugin_Class);
                    plugin_class.fName               = String_NewCS(SLIM_T(plugin_info[loop_count].suffix));
                    plugin_class.fDescription        = String_NewCS(SLIM_T(plugin_info[loop_count].suffix));

                    plugin_class.fMIMEType           = String_NewCS(SLIM_T(plugin_info[loop_count].mime_type));
                    plugin_class.fSuffixes           = String_NewCS(SLIM_T(plugin_info[loop_count].suffix));
                    plugin_class.fFileOpenName       = String_NewCS(SLIM_T(plugin_info[loop_count].suffix));

                    plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);
                    plugin_class.fNPPFuncs.version   = 1;

                    if ((slim_nil != plugin_class.fName) && (slim_nil != plugin_class.fDescription)
                        && (slim_nil != plugin_class.fMIMEType) && (slim_nil != plugin_class.fSuffixes)
                        && (slim_nil != plugin_class.fFileOpenName))
                    {
                        nfp_status = TNSPlugin_RegisterClass(self, &plugin_class);
                        NF_DBG(("RegisterVideoElementsPlugin - nfp_status[%d] for mimetype[%s]", nfp_status, plugin_info[loop_count].mime_type));
                    }
                    else
                    {
                        NF_ERROR_DBG(("RegisterVideoElementsPlugin: plugin_class is having NULL string"));
                    }
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("RegisterVideoElementsPlugin: self is NULL"));
    }

    return(nfp_status);
}

static BOOLEAN IsMimeTypeSupported(slim_char* in_type)
{
    NF_PLAYER_CONTENT_TYPE  player_content_type[]       = NF_PLAYER_CONTENT_TYPE_MAP;
    BOOLEAN                 is_matched                  = FALSE;
    USHORT                  player_content_type_size    = 0,
                            loop_count;

    player_content_type_size = sizeof(player_content_type)/sizeof(NF_PLAYER_CONTENT_TYPE);

    NF_DBG(("IsMimeTypeSupported: player_content_type_size[%d]", player_content_type_size));

    for (loop_count = 0; loop_count < player_content_type_size; loop_count++)
    {
        if (NULL != player_content_type[loop_count].plugin_mime_type)
        {
            ConvertToLowerCase((UBYTE *)in_type);

            APIStrCmp((const UBYTE *)in_type, (const UBYTE *)player_content_type[loop_count].plugin_mime_type, &is_matched);

            if (is_matched)
            {
                break;
            }
        }
        else
        {
            NF_DBG(("IsMimeTypeSupported: player_content_type[loop_count].plugin_mime_type is NULL"));
        }
    }

    if (is_matched)
    {
        NF_DBG(("IsMimeTypeSupported: MimeType[%s] is supported by platform", in_type));
    }
    else
    {
        NF_DBG(("IsMimeTypeSupported: MimeType[%s] is not supported by platform", in_type));
    }

    return(is_matched);
}

static void ConvertToLowerCase(UBYTE* in_value)
{
    USHORT  loop_count  = 0,
            length      = 0;

    APIStrLen(in_value, &length);

    while(loop_count < (length - NULL_SIZE))
    {
        if (in_value[loop_count] >= 'A' && in_value[loop_count] <= 'Z')
        {
            in_value[loop_count] += 32;
        }

        loop_count++;
    }
}

static BOOLEAN IsValidPlugInRegisterParams(VIDEO_ELEMENT_PLUGIN_INFO plugin_info)
{
    BOOLEAN is_valid = FALSE;

    if (NULL != plugin_info.mime_type &&\
        NULL != plugin_info.suffix)
    {
        is_valid = TRUE;
    }

    NF_DBG(("IsValidPlugInRegisterParams: is_valid[%d]", is_valid));

    return(is_valid);
}

static MEDIAPLAYER_SESSION_HANDLE GetSessionHandle(void)
{
    MEDIAPLAYER_SESSION_HANDLE session_handle = f_mp_platform_info.session_handle;

    NF_DBG(("GetSessionHandle: session_handle[%d]", session_handle));
    return(session_handle);
}

/****************** Media Player property API for read/write ******************/
static void SetAutoPlayState(slim_bool is_autoplay)
{
    NF_DBG(("SetAutoPlayState: is_autoplay[%d]", is_autoplay));

    if (is_autoplay != f_mp_property.is_autoplay)
    {
        f_mp_property.is_autoplay = is_autoplay;
    }
}

static slim_bool IsAutoPlay(void)
{
    slim_bool   is_autoplay = slim_false;

    is_autoplay = f_mp_property.is_autoplay;

    NF_DBG(("IsAutoPlay: is_autoplay[%d]", is_autoplay));

    return(is_autoplay);
}

static void SetEndedState(slim_bool is_ended)
{
    NF_DBG(("SetEndedState: is_ended[%d]", is_ended));

    if (is_ended != f_mp_property.is_ended)
    {
        f_mp_property.is_ended = is_ended;
    }
}

static slim_bool IsEnded(void)
{
    slim_bool   is_ended = slim_false;

    is_ended = f_mp_property.is_ended;

    NF_DBG(("IsEnded: is_ended[%d]", is_ended));

    return(is_ended);
}

static void SetRateChangeState(slim_bool is_ratechange)
{
    NF_DBG(("SetRateChangeState: is_ratechange[%d]", is_ratechange));

    if (is_ratechange != f_mp_property.is_ratechange)
    {
        f_mp_property.is_ratechange = is_ratechange;
    }
}

static slim_bool IsRateChange(void)
{
    slim_bool   is_ratechange = slim_false;

    is_ratechange = f_mp_property.is_ratechange;

    NF_DBG(("IsRateChange: is_ratechange[%d]", is_ratechange));

    return(is_ratechange);
}

static void SetSeekingState(slim_bool is_seeking)
{
    NF_DBG(("SetSeekingState: is_seeking[%d]", is_seeking));

    if (is_seeking != f_mp_property.is_seeking)
    {
        f_mp_property.is_seeking = is_seeking;
    }
}

static slim_bool IsSeeking(void)
{
    slim_bool   is_seeking = slim_false;

    is_seeking = f_mp_property.is_seeking;

    NF_DBG(("IsSeeking: is_seeking[%d]", is_seeking));

    return(is_seeking);
}

static void SetLiveErrorState(slim_bool is_error)
{
    NF_DBG(("SetLiveErrorState: is_error[%d]", is_error));

    if (is_error != f_mp_property.is_liveerror)
    {
        f_mp_property.is_liveerror = is_error;
    }
}

static slim_bool IsLiveError(void)
{
    slim_bool   is_error = slim_false;

    is_error = f_mp_property.is_liveerror;

    NF_DBG(("IsLiveError: is_error[%d]", is_error));

    return(is_error);
}

static void SetSrcErrorState(slim_bool is_srcerror)
{
    NF_DBG(("SetSrcErrorState: is_srcerror[%d]", is_srcerror));

    if (is_srcerror != f_mp_property.is_srcerror)
    {
        f_mp_property.is_srcerror = is_srcerror;
    }
}

static slim_bool IsSrcError(void)
{
    slim_bool   is_srcerror = slim_false;

    is_srcerror = f_mp_property.is_srcerror;

    NF_DBG(("IsSrcError: is_srcerror[%d]", is_srcerror));

    return(is_srcerror);
}

static void SetWaitingToPause(slim_bool is_waiting_to_pause)
{
    NF_DBG(("SetWaitingToPause: is_waiting_to_pause[%d]", is_waiting_to_pause));

    if (is_waiting_to_pause != f_mp_property.is_waiting_to_pause)
    {
        f_mp_property.is_waiting_to_pause = is_waiting_to_pause;
    }
}

static slim_bool IsWaitingToPause(void)
{
    slim_bool   is_waiting_to_pause = slim_false;

    is_waiting_to_pause = f_mp_property.is_waiting_to_pause;

    NF_DBG(("IsWaitingToPause: is_waiting_to_pause[%d]", is_waiting_to_pause));

    return(is_waiting_to_pause);
}

static void ResetMediaPlayerProperties(void)
{
    SetAutoPlayState(slim_false);
    SetWaitingToPause(slim_false);
    ResetPlayerInfo();
}

static void ResetPlayerInfo(void)
{
    SetRateChangeState(slim_false);
    SetEndedState(slim_false);
    SetSeekingState(slim_false);
    SetLiveErrorState(slim_false);
    SetSrcErrorState(slim_false);
}
#endif /* SLIM_CONFIG_USE_MEDIA */

