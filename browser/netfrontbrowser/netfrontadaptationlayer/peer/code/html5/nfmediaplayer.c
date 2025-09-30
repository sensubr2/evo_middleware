/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  MediaPlayer Streaming
*  File Name           :  nfmediaplayer.c
*  Author              :  Kannan Muthu
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "nfengine_intf.h"

/* This file is not used, please refer nfvideotagpeer.c */
#if 0
#ifdef SLIM_CONFIG_USE_MEDIA
#include <ebl.h>

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "appmgr.h"
#include "api_dvci.h"
#include "apicontext.h"
#include "apigui.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "states.h"
#include "storage.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

#include "netappdef.h"
#include "player.h"
#include "nfpeerhandler.h"
#include "netfrontdebug.h"
#include "nfmem.h"
#include "nfvideo.h"
#include "nfavcomp.h"

#include <libwww/dom/slim_dom_ext_framework.h>
#include <slim/mediaplayer/mp_peer.h>

#define CORE_ILLEGAL_HANDLE                 (0xFFFFFFFF)
#define DEFAULT_PLAYBACK_RATE               (1)
#define NUMERATOR_DIVISOR_FACTOR            (100)
#define MEDIAPLAYER_PLAY_TYPE_1             "VIDEO/MP4"
#define MEDIAPLAYER_PLAY_TYPE_2             "video/mp4"
#define MEDIAPLAYER_PLAY_TYPE_RESPONSE      "probably"
#define NULL_SIZE                           (1)
#define MAX_VOLUME_LEVEL                    (1.0)
#define MIN_VOLUME_LEVEL                    (0)
#define VOLUME_LEVEL_FACTOR                 (100)

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_MEDIAPLAYER_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

/* structure for maintaing the media player property*/
typedef struct _MP_COMP_PROP_VALUE {
    slim_bool   seek_state;
    slim_bool   autoplay_state;
    slim_bool   loop_state;
    slim_bool   controls_state;
    USHORT      cur_src_url_pos;
}MP_COMP_PROP_VALUE;

/* List to maintain the src url*/
typedef struct _MP_COMP_SRC_LIST {
    UBYTE   *src_url;
    struct _MP_COMP_SRC_LIST *next_element;
}MP_COMP_SRC_LIST;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
static TOIPFInstanceID      *f_mp_instance      = slim_nil;
static PLAYER_INSTANCE      f_player_instance   = NULL;
static MP_COMP_PROP_VALUE   *f_mp_property      = NULL;
static MP_COMP_SRC_LIST     *f_mp_src_head      = NULL,
                            *f_mp_src_tail      = NULL;

static void PlayerEventCallback(void *user_data, PLAYER_UPDATE player_update);
static slim_double GetPlayerSpeed(PLAYER_INSTANCE player_instance);
static void AddSrcList(slim_char* in_val);
static void ClearSrcList(void);
static UBYTE* FindLastUpdatedURL(void);
static USHORT FindElementsCount(void);
static UBYTE* FindURLByPosition(USHORT url_pos);
static void FindNumeratorDenominatorFromSpeed(slim_double in_value, SHORT *speed_num, USHORT *speed_den);
static USHORT FindHCFofTwoNumbers( USHORT x_in, USHORT y_in);
static slim_bool IsPlaying(PLAYER_INSTANCE player_instance);
static STATUS StartPlay(slim_double play_rate);

static void SetSeekState(slim_bool is_seeking);
static slim_bool IsSeeking(void);
static void SetAutoPlayState(slim_bool is_autoplay);
static slim_bool IsAutoPlay(void);
static void SetLoopState(slim_bool is_loop);
static slim_bool IsLoop(void);
static void SetControlsState(slim_bool is_controls);
static slim_bool IsControls(void);
static void SetCurrentSrcURLPos(USHORT url_pos);
static USHORT GetCurrentSrcURLPos(void);
static MP_READY_STATE GetReadyState(void);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

slim_bool MP_CreateInstancePeer(TBrowserWindow* in_bw, TOIPFInstanceID* inout_id)
{
    slim_bool   ret = slim_false;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_CreateInstancePeer"));
    NF_PARAM_DBG(("MP_CreateInstancePeer: inout_id[%p]", inout_id));

    if ((slim_nil != in_bw) && (slim_nil != inout_id))
    {
        if (slim_nil == f_mp_instance)
        {
            f_player_instance = ENGAPIPlayerCreateInstance(&f_mp_instance, PlayerEventCallback);
            NF_DBG(("MP_CreateInstancePeer: f_player_instance[%p]", f_player_instance));
        }

        if (NULL != f_player_instance)
        {
            f_mp_instance = inout_id;
            inout_id->fUserData = (slim_opaque)&f_player_instance;
            ret = slim_true;

            NFVIDEO_OpenWindow();

            if (NULL == f_mp_property)
            {
                f_mp_property = NetfrontMemory_Malloc(sizeof(MP_COMP_PROP_VALUE));

                if (NULL != f_mp_property)
                {
                    memset(f_mp_property, 0, sizeof(MP_COMP_PROP_VALUE));
                }
                else
                {
                    NF_ERROR_DBG(("MP_CreateInstancePeer: Memory Allocation failed"));
                }
            }
        }
        else
        {
            NF_ERROR_DBG(("MP_CreateInstancePeer: ENGAPIPlayerCreateInstance failed, f_player_instance is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_CreateInstancePeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_CreateInstancePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(ret);
}

slim_bool MP_RemoveInstancePeer(TBrowserWindow* in_bw, TOIPFInstanceID* in_id)
{
    slim_bool ret = slim_false;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_RemoveInstancePeer"));
    NF_PARAM_DBG(("MP_RemoveInstancePeer: in_id[%p] f_mp_instance[%p]", in_id, f_mp_instance));

    if (slim_nil != in_id)
    {
        if (in_id == f_mp_instance)
        {
            ENGAPIPlayerDestroy(f_player_instance);
            f_player_instance = NULL;
            f_mp_instance   = slim_nil;
        }
        else
        {
            NF_ERROR_DBG(("MP_RemoveInstancePeer: Action not taken, more instance are created"));
        }

        NFVIDEO_CloseWindow();

        ClearSrcList();

        if (NULL != f_mp_property)
        {
            NetfrontMemory_Free(f_mp_property);

            f_mp_property = NULL;
        }

        ret = slim_true;
    }

    NF_EXIT_DBG(("MP_RemoveInstancePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(ret);
}

MP_E MP_SetSrcPeer(TOIPFInstanceID* inout_instance, slim_char* in_val)
{
    MP_E        mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    slim_bool   is_playing      = slim_false;
    USHORT      total_elements  = 0;
    SOURCE_DATA source_data     = {0};
    STATUS      status          = ERROR;

    NF_ENTRY_DBG(("MP_SetSrcPeer"));
    NF_PARAM_DBG(("MP_SetSrcPeer: in_val[%s]", in_val));

    if ((slim_nil != inout_instance) && (slim_nil != in_val))
    {
        if(f_mp_instance == inout_instance)
        {
            is_playing = IsPlaying(f_player_instance);

            NF_DBG(("MP_SetSrcPeer: is_playing[%d] ", is_playing));

            if (slim_true == is_playing)
            {
                ClearSrcList();
            }

            total_elements = FindElementsCount();

            NF_DBG(("MP_SetSrcPeer: total_elements[%d] ", total_elements));

            if (0 == total_elements)
            {
                source_data.type       = PLAYER_SOURCE_TYPE_URL;
                source_data.data.url   = (UBYTE*) in_val;

                status = ENGAPIPlayerSetSource(f_player_instance, &source_data);

                NF_DBG(("MP_SetSrcPeer: ENGAPIPlayerSetSource status[%d] ", status));

                /* As of now, the first URL in the list is set to AppEngine, but
                   it will be modified to check whether the platfrom has a capable
                   to play the assets(MP4, FLV, etc) */
                SetCurrentSrcURLPos(1);
            }

            AddSrcList(in_val);

            mp_error = MP_E_OK;
        }
        else
        {
            NF_ERROR_DBG(("MP_SetSrcPeer: MP Instance is not yet created"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_SetSrcPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_SetSrcPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_PlayPeer(TOIPFInstanceID* inout_instance, slim_double in_rate)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status      = ERROR;

    NF_ENTRY_DBG(("MP_PlayPeer"));
    NF_PARAM_DBG(("MP_PlayPeer: inout_instance[%p] in_rate[%lf]", inout_instance, in_rate));

    if (slim_nil != inout_instance)
    {
        status = StartPlay(in_rate);

        NF_DBG(("MP_PlayPeer: StartPlay status[%d]", status));

        if (OK == status)
        {
            mp_error = MP_E_OK;
        }

    }
    else
    {
        NF_ERROR_DBG(("MP_PlayPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_PlayPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

slim_int MP_StopPeer(TOIPFInstanceID* inout_instance)
{
    MP_E     mp_error      = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS   player_status = ERROR;

    NF_ENTRY_DBG(("MP_StopPeer"));

    if (slim_nil != inout_instance)
    {
        player_status = ENGAPIPlayerStop(f_player_instance);

        NF_DBG(("MP_StopPeer: ENGAPIPlayerStop status[%d]", player_status));

        if (OK == player_status)
        {
            mp_error = SLIM_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_StopPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_StopPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_UpdateScreenRectanglePeer(TOIPFInstanceID* inout_instance, slim_int in_x,
    slim_int in_y, slim_int in_width, slim_int in_height)
{
    MP_E     mp_error       = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetErrorCodePeer(TOIPFInstanceID* inout_instance, MP_MEDIA_ERR *out_retval)
{
    MP_E         mp_ret         = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    MP_MEDIA_ERR mp_error       = MEDIA_ERR_NO_ERROR;
    ULONG        player_error   = IP_PLAYER_HTTP_ERROR_UNKNOWN;

    NF_ENTRY_DBG(("MP_GetErrorCodePeer"));

    if (slim_nil != out_retval)
    {
        player_error = ENGAPIPlayerGetError(f_player_instance);

        NF_DBG(("MP_GetErrorCodePeer: player_error[%d]", player_error));

        switch (player_error)
        {
            case IP_PLAYER_HTTP_BAD_SYNTAX:
            case IP_PLAYER_HTTP_SERVER_ERROR:
            case IP_PLAYER_HTTP_NETWORK_DOWN:
            case IP_PLAYER_HTTP_REQUEST_TIMED_OUT:
            case IP_PLAYER_HTTP_CONNECTION_FAILED:
            case IP_PLAYER_HTTP_CONNECTION_REFUSED:
            case IP_PLAYER_HTTP_ACCESS_FORBIDDEN:
            case IP_PLAYER_HTTP_NAME_LOOKUP_FAILED:
            case IP_PLAYER_PROTOCOL_NOT_SUPPORTED:
            case IP_CONNECTIVITY_LOST:
            case IP_PLAYER_SOCKET_ERROR:
            case IP_PLAYER_MEMORY_ERROR:
            case IP_PLAYER_MAX_PLAYERS_CREATED:
            case IP_PLAYER_MAX_SESSIONS_CREATED:
            case IP_PLAYER_HTTP_INVALID_URL:
            case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
            case IP_PLAYER_HTTP_CONTENT_GONE:
            {
                mp_error = MEDIA_ERR_NETWORK;
                break;
            }

            case ILLEGAL_FEATURE:
            case FEATURE_NOT_SUPPORTED:
            case FEATURE_NOT_IMPLEMENTED:
            case IP_PLAYER_PROGRAM_UNAVAILABLE:
            {
                mp_error = MEDIA_ERR_SRC_NOT_SUPPORTED;
                break;
            }

            case IP_PLAYER_HTTP_ERROR_UNSPECIFIED:
            case IP_PLAYER_HTTP_ERROR_UNKNOWN:
            case IP_PLAYER_HTTP_INTERNAL_ERROR:
            case IP_PLAYER_ERROR:
            case IP_PLAYER_INTERN_ERROR:
            case IP_PLAYER_CRITICAL_ERROR:
            case IP_PLAYER_INVALID_SESSION:
            case IP_PLAYER_INVALID_CLIENT_HANDLE:
            case IP_PLAYER_CLIENT_CREATE_FAILURE:
            case IP_PLAYER_SVM_INTERN_ERROR:
            case IP_PLAYER_CLOSE_FAILURE:
            case ILLEGAL_PARAMETER:
            {
                mp_error = MEDIA_ERR_DECODE;
                break;
            }

            case OK:
            case IP_PLAYER_HTTP_OK:
            {
                mp_error = MEDIA_ERR_NO_ERROR;
                break;
            }

            default:
            {
                NF_DBG(("MP_GetErrorCodePeer: default case"));
                break;
            }
        }

        *out_retval = mp_error;

        mp_ret = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetErrorCodePeer: NULL arg(s)"));
    }

    NF_DBG(("MP_GetErrorCodePeer: mp_error[%d]", mp_error));
    NF_EXIT_DBG(("MP_GetErrorCodePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_ret);
}

MP_E MP_PausePeer(TOIPFInstanceID* inout_instance)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  pause_status    = ERROR;
    SHORT   speed_num       = 0;
    USHORT  speed_den       = 1;

    NF_ENTRY_DBG(("MP_PausePeer"));
    NF_PARAM_DBG(("MP_PausePeer: inout_instance[%p]", inout_instance));

    if (slim_nil != inout_instance)
    {
        NF_DBG(("MP_PausePeer: speed_num[%d] speed_den[%d]", speed_num, speed_den));

        pause_status = ENGAPIPlayerPlay(f_player_instance, speed_num, speed_den);

        NF_DBG(("MP_PausePeer: ENGAPIPlayerPlay status[%d]", pause_status));

        if (OK == pause_status)
        {
            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_PausePeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_PausePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

slim_int MP_SeekPeer(TOIPFInstanceID* inout_instance, slim_int in_pos)
{
    slim_int    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS status = ERROR;

    NF_ENTRY_DBG(("MP_SeekPeer"));

    NF_PARAM_DBG(("MP_SeekPeer: inout_instance[%p] in_pos[%d]", inout_instance, in_pos));

    status  = ENGAPIPlayerSeek(f_player_instance, in_pos, SEEK_POS_SET);

    NF_DBG(("MP_SeekPeer: ENGAPIPlayerSeek status[%d]", status));

    if (status == OK)
    {
        SetSeekState(slim_true);

        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_SeekPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetFullScreenPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_GetFullScreenPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = NFVIDEO_IsFullScreen();

        NF_DBG(("MP_GetFullScreenPeer: out_retval[%d]", *out_retval));

        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_GetFullScreenPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetFullScreenPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E   mp_error = MP_E_OK;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS status = ERROR;

    NF_ENTRY_DBG(("MP_SetFullScreenPeer"));
    NF_PARAM_DBG(("MP_SetFullScreenPeer: in_val[%d]", in_val));

    if (slim_true == in_val)
    {
        status = NFVIDEO_SetFullScreen(in_val);

        NF_DBG(("MP_SetFullScreenPeer: NFVIDEO_SetFullScreen status[%d]", status));
    }

    NF_EXIT_DBG(("MP_SetFullScreenPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetSrcPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    UBYTE   *src_url    = NULL;
    USHORT  string_len  = 0;

    NF_ENTRY_DBG(("MP_GetSrcPeer"));

    if (slim_nil != out_retval)
    {
        src_url = FindLastUpdatedURL();

        if (NULL != src_url)
        {
            APIStrLen(src_url, &string_len);

            *out_retval = MP_AllocateString(SLIM_T(src_url), (string_len - NULL_SIZE));

            if (slim_nil != *out_retval)
            {
                mp_error = MP_E_OK;
            }
            else
            {
                mp_error = MP_E_NOMEM;

                NF_ERROR_DBG(("MP_GetSrcPeer: MP_AllocateString failed"));
            }

            NF_DBG(("MP_GetSrcPeer: url[%s]", out_retval));
        }
        else
        {
            NF_ERROR_DBG(("MP_GetSrcPeer: Unable to get src url"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetSrcPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetSrcPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return (mp_error);
}

MP_E MP_GetCurrentSrcPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    MP_E    mp_error                = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    USHORT  cur_src_url_pos         = 0;
    UBYTE   *cur_src_url            = NULL;
    USHORT  string_len              = 0;

    NF_ENTRY_DBG(("MP_GetCurrentSrcPeer"));

    if (slim_nil != out_retval)
    {
        cur_src_url_pos = GetCurrentSrcURLPos();

        NF_DBG(("MP_GetCurrentSrcPeer: Current Played URL pos[%d]", cur_src_url_pos));

        cur_src_url = FindURLByPosition(cur_src_url_pos);

        if (NULL != cur_src_url)
        {
            APIStrLen(cur_src_url, &string_len);

            *out_retval = MP_AllocateString(SLIM_T(cur_src_url), (string_len - NULL_SIZE));

            if (slim_nil != *out_retval)
            {
                mp_error = MP_E_OK;
            }
            else
            {
                mp_error = MP_E_NOMEM;

                NF_ERROR_DBG(("MP_GetCurrentSrcPeer: MP_AllocateString failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("MP_GetCurrentSrcPeer: unable to get current played URL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetCurrentSrcPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetCurrentSrcPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return (mp_error);
}

MP_E MP_GetNetworkStatePeer(TOIPFInstanceID* inout_instance, MP_NETWORK_STATE *out_retval)
{
    MP_E                mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    APP_PLAYER_STATE    player_state    = APP_PLAYER_STATE_ERROR;
    MP_NETWORK_STATE    network_state   = NETWORK_STATE_EMPTY;

    NF_ENTRY_DBG(("MP_GetNetworkStatePeer"));

    if (slim_nil != out_retval)
    {
        if (NULL != f_player_instance)
        {
            player_state = ENGAPIPlayerGetState(f_player_instance);

            NF_DBG(("MP_GetNetworkStatePeer: ENGAPIPlayerGetState - player_state[%d]", player_state));

            switch (player_state)
            {
                case APP_PLAYER_STATE_PLAYING:
                case APP_PLAYER_STATE_PAUSED:
                case APP_PLAYER_STATE_CONNECTING:
                case APP_PLAYER_STATE_BUFFERING:
                {
                    network_state = NETWORK_STATE_LOADING;
                    break;
                }

                case APP_PLAYER_STATE_STOPPED:
                {
                    network_state = NETWORK_STATE_IDLE;
                    break;
                }

                default:
                {
                    NF_DBG(("MP_GetNetworkStatePeer: default case"));
                    break;
                }
            }
        }
        else
        {
            network_state = NETWORK_STATE_EMPTY;

            NF_ERROR_DBG(("MP_GetNetworkStatePeer: Player instance is not yet created"));
        }

        *out_retval = network_state;

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetNetworkStatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetNetworkStatePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_LoadPeer(TOIPFInstanceID* inout_instance)
{
    MP_E        mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    slim_double play_rate       = DEFAULT_PLAYBACK_RATE;
    STATUS      status          = ERROR;

    NF_ENTRY_DBG(("MP_LoadPeer"));

    NF_DBG(("MP_LoadPeer: play_rate[%lf]", play_rate));

    if (slim_nil != inout_instance)
    {
        /* On each playback start, reset the subtitle state to the user setting */
        NFAVCOMP_RestoreUserState();

        status = StartPlay(play_rate);

        NF_DBG(("MP_LoadPeer: status[%d]", status));

        if (OK == status)
        {
            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_LoadPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("MP_LoadPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_CanPlayTypePeer(TOIPFInstanceID* inout_instance, slim_char* in_type,
    MPString *out_retval)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    BOOLEAN is_same         = FALSE;
    USHORT  string_len      = 0;

    NF_ENTRY_DBG(("MP_CanPlayTypePeer"));
    NF_PARAM_DBG(("MP_CanPlayTypePeer: inout_instance[%p] in_type[%s]", inout_instance, in_type));

    if ((slim_nil != out_retval) && (slim_nil != in_type))
    {
        APIStrCmp((const UBYTE*)in_type, (const UBYTE*)MEDIAPLAYER_PLAY_TYPE_1, &is_same);

        if (!is_same)
        {
            APIStrCmp((const UBYTE*)in_type, (const UBYTE*)MEDIAPLAYER_PLAY_TYPE_2, &is_same);
        }

        if (is_same)
        {
            APIStrLen((const UBYTE*)MEDIAPLAYER_PLAY_TYPE_RESPONSE, &string_len);

            *out_retval = MP_AllocateString(SLIM_T(MEDIAPLAYER_PLAY_TYPE_RESPONSE), (string_len - NULL_SIZE));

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
            NF_ERROR_DBG(("MP_CanPlayTypePeer: Container format is not supported"));
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_CanPlayTypePeer: args is NULL"));
    }

    NF_EXIT_DBG(("MP_CanPlayTypePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return (mp_error);
}

MP_E MP_GetReadyStatePeer(TOIPFInstanceID* inout_instance, MP_READY_STATE *out_retval)
{
    MP_E                mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsSeekingPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_IsSeekingPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = IsSeeking();

        NF_DBG(("MP_IsSeekingPeer: out_retval[%d]", *out_retval));

        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_IsSeekingPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetCurrentTimePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status          = ERROR;
    ULONG   play_position   = 0;

    NF_ENTRY_DBG(("MP_GetCurrentTimePeer"));

    if (slim_nil != out_retval)
    {
        status = ENGAPIPlayerGetPosition(f_player_instance, &play_position);

        NF_DBG(("MP_GetCurrentTimePeer: ENGAPIPlayerGetPosition - status[%d] play_position[%ld]", status, play_position));

        if (status == OK)
        {
            *out_retval = (slim_double) play_position;

            mp_error = MP_E_OK;
        }
    }

    NF_EXIT_DBG(("MP_GetCurrentTimePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetCurrentTimePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status      = ERROR;
    ULONG   position    = (ULONG) in_val;

    NF_ENTRY_DBG(("MP_SetCurrentTimePeer"));
    NF_PARAM_DBG(("MP_SetCurrentTimePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    NF_DBG(("MP_SetCurrentTimePeer: ENGAPIPlayerSeek - position[%ld]", position));

    status = ENGAPIPlayerSeek(f_player_instance, position, SEEK_POS_SET);

    NF_DBG(("MP_SetCurrentTimePeer: ENGAPIPlayerSeek - status[%d]", status));

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_SetCurrentTimePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetInitialTimePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_GetInitialTimePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = 0;

        NF_DBG(("MP_GetInitialTimePeer: out_retval[%lf]", *out_retval));

        mp_error = MP_E_OK;
    }

    NF_EXIT_DBG(("MP_GetInitialTimePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetDurationPeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status          = ERROR;
    ULONG   play_duration   = 0;

    NF_ENTRY_DBG(("MP_GetDurationPeer"));

    if (slim_nil != out_retval)
    {
        status = ENGAPIPlayerGetDuration(f_player_instance, &play_duration);

        NF_DBG(("MP_GetDurationPeer: ENGAPIPlayerGetDuration status[%d]", status));

        if (OK == status)
        {
            *out_retval = (slim_double)play_duration;

            mp_error = MP_E_OK;
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetDurationPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetDurationPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsPausedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E        mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    slim_double player_speed    = 0;
    slim_bool   is_paused       = slim_false;

    NF_ENTRY_DBG(("MP_IsPausedPeer"));

    if (slim_nil != out_retval)
    {
        player_speed = (USHORT) GetPlayerSpeed(f_player_instance);

        if (0 == (USHORT)player_speed)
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
#endif /* #if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK) */

    return(mp_error);
}

MP_E MP_GetDefaultPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_GetDefaultPlaybackRatePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = (slim_double) DEFAULT_PLAYBACK_RATE;

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetDefaultPlaybackRatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetDefaultPlaybackRatePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetDefaultPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status  = ERROR;
    SHORT   speed_num   = 0;
    USHORT  speed_den   = 0;

    NF_ENTRY_DBG(("MP_SetDefaultPlaybackRatePeer"));
    NF_PARAM_DBG(("MP_SetDefaultPlaybackRatePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    FindNumeratorDenominatorFromSpeed(in_val, &speed_num, &speed_den);

    NF_DBG(("MP_SetDefaultPlaybackRatePeer: speed_num[%d] speed_den[%d]", speed_num, speed_den));

    status = ENGAPIPlayerPlay(f_player_instance, speed_num, speed_den);

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_DBG(("MP_SetDefaultPlaybackRatePeer: status[%d]", status));

    NF_EXIT_DBG(("MP_SetDefaultPlaybackRatePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_GetPlaybackRatePeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = GetPlayerSpeed(f_player_instance);

        NF_DBG(("MP_GetPlaybackRatePeer: speed[%lf]", *out_retval));

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_GetPlaybackRatePeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetPlaybackRatePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetPlaybackRatePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status      = ERROR;
    SHORT   speed_num   = 0;
    USHORT  speed_den   = 0;

    NF_ENTRY_DBG(("MP_SetPlaybackRatePeer"));
    NF_PARAM_DBG(("MP_SetPlaybackRatePeer: inout_instance[%p] in_val[%lf]", inout_instance, in_val));

    FindNumeratorDenominatorFromSpeed(in_val, &speed_num, &speed_den);

    NF_DBG(("MP_SetPlaybackRatePeer: speed_num[%d] speed_den[%d]", speed_num, speed_den));

    status = ENGAPIPlayerPlay(f_player_instance, speed_num, speed_den);

    if (OK == status)
    {
        mp_error = MP_E_OK;
    }

    NF_DBG(("MP_SetPlaybackRatePeer: status[%d]", status));

    NF_EXIT_DBG(("MP_SetPlaybackRatePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsEndedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E                mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    APP_PLAYER_STATE    player_state    = APP_PLAYER_STATE_ERROR;
    slim_bool           is_ended        = slim_false;

    NF_ENTRY_DBG(("MP_IsEndedPeer"));

    if (slim_nil != out_retval)
    {
        player_state = ENGAPIPlayerGetState(f_player_instance);

        NF_DBG(("MP_IsEndedPeer: ENGAPIPlayerGetState - player_state[%d]", player_state));

        if (APP_PLAYER_STATE_FINISHED == player_state)
        {
            is_ended = slim_true;
        }

        *out_retval = is_ended;
        mp_error    = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_IsEndedPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsEndedPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsAutoplayPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetAutoplayPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_SetAutoplayPeer"));

    NF_PARAM_DBG(("MP_SetAutoplayPeer: in_val[%d]", in_val));

    SetAutoPlayState(in_val);

    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_SetAutoplayPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsLoopPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_IsLoopPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = IsLoop();

        NF_DBG(("MP_IsLoopPeer: out_retval[%d]", *out_retval));

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_IsLoopPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsLoopPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetLoopPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_SetLoopPeer"));
    NF_PARAM_DBG(("MP_SetLoopPeer: in_val[%d]", in_val));

    SetLoopState(in_val);

    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_SetLoopPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsControlsPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_IsControlsPeer"));

    if (slim_nil != out_retval)
    {
        *out_retval = IsControls();

        NF_DBG(("MP_IsControlsPeer: out_retval[%d]", *out_retval));

        mp_error = MP_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("MP_IsControlsPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_IsControlsPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetControlsPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("MP_SetControlsPeer"));
    NF_PARAM_DBG(("MP_SetControlsPeer: in_val[%d]", in_val));

    SetControlsState(in_val);

    mp_error = MP_E_OK;

    NF_EXIT_DBG(("MP_SetControlsPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetVolumePeer(TOIPFInstanceID* inout_instance, slim_double *out_retval)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetVolumePeer(TOIPFInstanceID* inout_instance, slim_double in_val)
{
    MP_E    mp_error        = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_IsMutedPeer(TOIPFInstanceID* inout_instance, slim_bool *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status  = ERROR;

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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_SetMutedPeer(TOIPFInstanceID* inout_instance, slim_bool in_val)
{
    MP_E    mp_error    = MP_E_OK;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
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
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetVideoWidthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status      = ERROR;
    VIDEO_CONFIG        vid_config      = {0};
    XCONNECTION         xcon            = 0;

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
            status = APIGetXConnectionByType(&xcon, XCONNTYPE_NETWORK_FILE_PLAYBACK);

            NF_DBG(("MP_GetVideoWidthPeer: APIGetXConnectionByType - status[%d]", status));

            if (OK == status)
            {
                status = APIEnquireVideoParameters(&vid_config, xcon);

                NF_DBG(("MP_GetVideoWidthPeer: APIEnquireVideoParameters - status[%d]", status));

                if (OK == status)
                {
                    NF_DBG(("MP_GetVideoWidthPeer: vid_config.horiz_res[%d]", vid_config.horiz_res));

                    *out_retval = vid_config.horiz_res;
                    mp_error = MP_E_OK;
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetVideoWidthPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetVideoWidthPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetVideoHeightPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    MP_E    mp_error    = MP_E_INVALID_VALUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS  status      = ERROR;
    VIDEO_CONFIG        vid_config      = {0};
    XCONNECTION         xcon            = 0;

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
            status = APIGetXConnectionByType(&xcon, XCONNTYPE_NETWORK_FILE_PLAYBACK);

            NF_DBG(("MP_GetVideoHeightPeer: APIGetXConnectionByType - status[%d]", status));

            if (OK == status)
            {
                status = APIEnquireVideoParameters(&vid_config, xcon);

                NF_DBG(("MP_GetVideoHeightPeer: APIEnquireVideoParameters - status[%d]", status));

                if (OK == status)
                {
                    NF_DBG(("MP_GetVideoHeightPeer: vid_config.vert_res[%d]", vid_config.vert_res));

                    *out_retval = vid_config.vert_res;
                    mp_error = MP_E_OK;
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("MP_GetVideoHeightPeer: out_retval is NULL"));
    }

    NF_EXIT_DBG(("MP_GetVideoHeightPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(mp_error);
}

MP_E MP_GetPreloadPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    NF_ENTRY_DBG(("MP_GetPreloadPeer"));
    NF_EXIT_DBG(("MP_GetPreloadPeer"));
    return MP_E_OK;
}

MP_E MP_SetPreloadPeer(TOIPFInstanceID* inout_instance, slim_char* in_val)
{
    NF_ENTRY_DBG(("MP_SetPreloadPeer"));
    NF_EXIT_DBG(("MP_SetPreloadPeer"));
    return MP_E_OK;
}

MP_E MP_GetBufferedLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    NF_ENTRY_DBG(("MP_GetBufferedLengthPeer"));
    NF_EXIT_DBG(("MP_GetBufferedLengthPeer"));
    return MP_E_OK;
}

MP_E MP_BufferedRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index,
    slim_double *out_start, slim_double *out_end)
{
    NF_ENTRY_DBG(("MP_BufferedRangePeer"));
    NF_EXIT_DBG(("MP_BufferedRangePeer"));
    return MP_E_OK;
}

MP_E MP_GetPlayedLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    NF_ENTRY_DBG(("MP_GetPlayedLengthPeer"));
    NF_EXIT_DBG(("MP_GetPlayedLengthPeer"));
    return MP_E_OK;
}

MP_E MP_PlayedRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index,
    slim_double *out_start, slim_double *out_end)
{
    NF_ENTRY_DBG(("MP_PlayedRangePeer"));
    NF_EXIT_DBG(("MP_PlayedRangePeer"));
    return MP_E_OK;
}

MP_E MP_GetSeekableLengthPeer(TOIPFInstanceID* inout_instance, slim_word *out_retval)
{
    NF_ENTRY_DBG(("MP_GetSeekableLengthPeer"));
    NF_EXIT_DBG(("MP_GetSeekableLengthPeer"));
    return MP_E_OK;
}

MP_E MP_SeekableRangePeer(TOIPFInstanceID* inout_instance, slim_word in_index,
    slim_double *out_start, slim_double *out_end)
{
    NF_ENTRY_DBG(("MP_SeekableRangePeer"));
    NF_EXIT_DBG(("MP_SeekableRangePeer"));
    return MP_E_OK;
}

MP_E MP_GetPosterPeer(TOIPFInstanceID* inout_instance, MPString *out_retval)
{
    NF_ENTRY_DBG(("MP_GetPosterPeer"));
    NF_EXIT_DBG(("MP_GetPosterPeer"));
    return MP_E_OK;
}

MP_E MP_SetPosterPeer(TOIPFInstanceID* inout_instance, slim_char* in_val)
{
    NF_ENTRY_DBG(("MP_SetPosterPeer"));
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
                            static functions
*******************************************************************************/

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
static void PlayerEventCallback(void *user_data, PLAYER_UPDATE player_update)
{
    slim_int            mp_result       = MP_E_Enums;
    APP_PLAYER_STATE    player_state    = APP_PLAYER_STATE_ERROR;

    if (slim_nil != f_mp_instance)
    {
        if (PLAYER_UPDATE_STATE_CHANGE == player_update)
        {
            NF_DBG(("PlayerEventCallback: PLAYER_UPDATE_STATE_CHANGE"));

            player_state = ENGAPIPlayerGetState(f_player_instance);

            switch(player_state)
            {
                case APP_PLAYER_STATE_CONNECTING:
                {
                    NF_DBG(("PlayerEventCallback: player_state:: APP_PLAYER_STATE_CONNECTING"));

                    mp_result = Html5_MediaEvent_Generate_onloadstart(slim_nil, f_mp_instance);

                    NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onloadstart - mp_result[%d]", mp_result));

                    break;
                }

                case APP_PLAYER_STATE_BUFFERING:
                {
                    NF_DBG(("PlayerEventCallback: player_state:: APP_PLAYER_STATE_BUFFERING"));

                    mp_result = Html5_MediaEvent_Generate_onprogress(slim_nil, f_mp_instance);

                    NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onprogress - mp_result[%d]", mp_result));

                    break;
                }

                case APP_PLAYER_STATE_PLAYING:
                {
                    NF_DBG(("PlayerEventCallback: player_state:: APP_PLAYER_STATE_PLAYING"));

                    mp_result = Html5_MediaEvent_Generate_onplaying(slim_nil, f_mp_instance);

                    NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onplaying - mp_result[%d]", mp_result));

                    break;
                }

                case APP_PLAYER_STATE_BEGINNING:
                case APP_PLAYER_STATE_PAUSED:
                {
                    NF_DBG(("PlayerEventCallback: player_state:: APP_PLAYER_STATE_PAUSED or APP_PLAYER_STATE_BEGINNING"));

                    mp_result = Html5_MediaEvent_Generate_onpause(slim_nil, f_mp_instance);

                    NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onpause - mp_result[%d]", mp_result));

                    break;
                }

                case APP_PLAYER_STATE_FINISHED:
                {
                    NF_DBG(("PlayerEventCallback: player_state:: APP_PLAYER_STATE_FINISHED"));

                    mp_result = Html5_MediaEvent_Generate_onended(slim_nil, f_mp_instance);

                    NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onended - mp_result[%d]", mp_result));

                    break;
                }

                default:
                {
                    NF_DBG(("PlayerEventCallback: player_state[%d] is not posted to Applicaton", player_state));

                    break;
                }
            }
        }
        else if (PLAYER_UPDATE_SPEED_CHANGE == player_update)
        {
            NF_DBG(("PlayerEventCallback: PLAYER_UPDATE_SPEED_CHANGE"));

            mp_result = Html5_MediaEvent_Generate_onratechange(slim_nil, f_mp_instance);

            NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onratechange - mp_result[%d]", mp_result));
        }
        else if (PLAYER_UPDATE_POS_CHANGE == player_update)
        {
            NF_DBG(("PlayerEventCallback: PLAYER_UPDATE_POS_CHANGE"));

            mp_result = Html5_MediaEvent_Generate_onseeking(slim_nil, f_mp_instance);

            NF_DBG(("PlayerEventCallback: Html5_MediaEvent_Generate_onseeking - mp_result[%d]", mp_result));
        }
        else
        {
            NF_DBG(("PlayerEventCallback: PLAYER_UPDATE[%d] is not supported", player_update));
        }
    }
    else
    {
        NF_ERROR_DBG(("PlayerEventCallback: f_mp_instance is NULL"));
    }
}

/* Internal function to get the player speed */
static slim_double GetPlayerSpeed(PLAYER_INSTANCE player_instance)
{
    STATUS      player_status = ERROR;
    SHORT       speed_num     = DEFAULT_PLAYBACK_RATE;
    USHORT      speed_den     = DEFAULT_PLAYBACK_RATE;
    slim_double mp_speed      = 0;

    if (NULL != player_instance)
    {
        player_status = ENGAPIPlayerGetSpeed(player_instance, &speed_num, &speed_den);

        NF_DBG(("GetPlayerSpeed: ENGAPIPlayerGetSpeed - status[%d] speed_num[%d] speed_den[%d]",
            player_status, speed_num, speed_den));
    }
    else
    {
        NF_ERROR_DBG(("GetPlayerSpeed: player_instance is NULL"));
    }

    if (speed_num > 0)
    {
        mp_speed = (slim_double) speed_num/speed_den;
    }

    NF_DBG(("GetPlayerSpeed: mp_speed[%lf]", mp_speed));

    return(mp_speed);
}

/* Internal function to add the url into list */
static void AddSrcList(slim_char * in_val)
{
    MP_COMP_SRC_LIST    *temp_element   = NULL;
    USHORT              src_url_len     = 0;
    STATUS              status          = ERROR;

    NF_DBG(("AddSrcList: in_val[%s]", in_val));

    status  = APIStrLen(in_val, &src_url_len);

    NF_DBG(("AddSrcList: APIStrLen status[%d] Len[%d]", status, src_url_len));

    temp_element = (MP_COMP_SRC_LIST*) NetfrontMemory_Malloc(sizeof(MP_COMP_SRC_LIST));

    if (NULL != temp_element)
    {
        temp_element->src_url       = NULL;
        temp_element->next_element  = NULL;

        temp_element->src_url = (UBYTE*) NetfrontMemory_Malloc(src_url_len);

        if (NULL != temp_element->src_url)
        {
            APIStrCpy(temp_element->src_url, in_val);

            if (NULL == f_mp_src_head)
            {
                f_mp_src_head   = temp_element;
                f_mp_src_tail   = temp_element;
            }
            else
            {
                f_mp_src_tail->next_element = temp_element;
                f_mp_src_tail = temp_element;
            }
        }
        else
        {
            NF_ERROR_DBG(("AddSrcList: Memory Allocation failed for src url"));
        }
    }
    else
    {
        NF_ERROR_DBG(("AddSrcList: Memory Allocation failed for src list"));
    }
}

/* Internal function to remove the list */
static void ClearSrcList(void)
{
    MP_COMP_SRC_LIST *temp_element   = f_mp_src_head,
                     *next_element   = NULL;

    NF_DBG(("ClearSrcList: temp_element[%p]", temp_element));

    while (NULL != temp_element)
    {
        if (NULL != temp_element->src_url)
        {
            NetfrontMemory_Free(temp_element->src_url);
            temp_element->src_url = NULL;
        }

        next_element = temp_element->next_element;

        NetfrontMemory_Free(temp_element);

        temp_element = next_element;
    }

    f_mp_src_head = NULL;
    f_mp_src_tail = NULL;
}

/* Internal function to find the last updated url */
static UBYTE* FindLastUpdatedURL(void)
{
    MP_COMP_SRC_LIST *temp_element      = f_mp_src_head;
    UBYTE            *last_updated_url  = NULL;

    NF_DBG(("FindLastUpdatedURL: temp_element[%p]", temp_element));

    while (NULL !=temp_element)
    {
        if ((NULL == temp_element->next_element) && (NULL != temp_element->src_url))
        {
            last_updated_url = temp_element->src_url;
        }

        temp_element = temp_element->next_element;
    }

    NF_DBG(("FindLastUpdatedURL: last updated url[%s]", last_updated_url));

    return(last_updated_url);
}

/* Internal function to count the total elements in the list */
static USHORT FindElementsCount(void)
{
    MP_COMP_SRC_LIST    *temp_element   = f_mp_src_head;
    USHORT              count           = 0;

    NF_DBG(("FindElementsCount: temp_element[%p]", temp_element));

    while (NULL != temp_element)
    {
        ++count;

        temp_element = temp_element->next_element;
    }

    NF_DBG(("FindElementsCount: Element Count[%d]", count));

    return(count);
}

/* Internal function to find the current played url */
static UBYTE* FindURLByPosition(USHORT url_pos)
{
    MP_COMP_SRC_LIST    *temp_element   = f_mp_src_head;
    USHORT              count           = 0;
    UBYTE               *url            = NULL;
    USHORT              total_elements  = FindElementsCount();

    NF_DBG(("FindURLByPosition: temp_element[%p] pos[%d] total_elements[%d]",
        temp_element, url_pos, total_elements));

    if ((url_pos > 0) && (url_pos <= total_elements))
    {
        while (NULL != temp_element)
        {
            ++count;

            if ((count == url_pos) && (NULL != temp_element->src_url))
            {
                url = temp_element->src_url;

                NF_DBG(("FindURLByPosition: URL[%s]", url));
            }

            temp_element = temp_element->next_element;
        }
    }
    else
    {
        NF_DBG(("FindURLByPosition: URL position is invalid"));
    }

    return(url);
}

/* Internal function to find numerator & denominator from float value
   For example:
   float value is 0.5 then numerator is 1 and denominator is 2
*/
static void FindNumeratorDenominatorFromSpeed(slim_double in_value, SHORT *speed_num, USHORT *speed_den)
{
    USHORT  temp_speed_num  = 0,
            temp_speed_den  = 0,
            hcf_num         = 0;

    if ((NULL != speed_num) && (NULL != speed_den) && ((USHORT)in_value > 0))
    {
        temp_speed_num  = (USHORT) (in_value * NUMERATOR_DIVISOR_FACTOR);
        temp_speed_den  = NUMERATOR_DIVISOR_FACTOR;

        hcf_num = FindHCFofTwoNumbers(temp_speed_num, temp_speed_den);

        *speed_num  = (SHORT)(temp_speed_num / hcf_num);
        *speed_den  = (temp_speed_den / hcf_num);
    }
    else
    {
        *speed_num = 0;
        *speed_den = 0;

        NF_ERROR_DBG(("FindNumeratorDenominatorFromSpeed: NULL arg(s)"));
    }
}

/* Internal function to find the HCF two numbers */
static USHORT FindHCFofTwoNumbers( USHORT x_in, USHORT y_in)
{
    USHORT  max_num     = 0,
            hcf_num     = 0,
            count       = 0;

    NF_DBG(("FindHCFofTwoNumbers: x_in[%d] y_in[%d]", x_in, y_in));

    if (x_in > y_in)
    {
        max_num = y_in;
    }
    else
    {
        max_num = x_in;
    }

    for (count = max_num; count >= 1; count--)
    {
        if ((0 == x_in % count) && (0 == y_in % count))
        {
            hcf_num = count;
            break;
        }
    }

    NF_DBG(("FindHCFofTwoNumbers: hcf_num[%d]", hcf_num));

    return(hcf_num);
}

static slim_bool IsPlaying(PLAYER_INSTANCE player_instance)
{
    APP_PLAYER_STATE    player_state    = APP_PLAYER_STATE_ERROR;
    slim_bool           is_playing      = slim_false;

    player_state = ENGAPIPlayerGetState(player_instance);

    NF_DBG(("IsPlaying: player_state[%d]", player_state));

    if ((player_state == APP_PLAYER_STATE_STOPPED) ||
        (player_state == APP_PLAYER_STATE_ERROR) ||
        (player_state == APP_PLAYER_STATE_CONNECTING))
    {
        is_playing = slim_false;
    }
    else
    {
        is_playing = slim_true;
    }

    return(is_playing);
}

static STATUS StartPlay(slim_double play_rate)
{
    STATUS  status      = ERROR;
    SHORT   speed_num   = 0;
    USHORT  speed_den   = 0;

    FindNumeratorDenominatorFromSpeed(play_rate, &speed_num, &speed_den);

    NF_DBG(("StartPlay: speed_num[%d] speed_den[%d]", speed_num, speed_den));

    status = ENGAPIPlayerPlay(f_player_instance, speed_num, speed_den);

    NF_DBG(("StartPlay: ENGAPIPlayerPlay status[%d]", status));

    return(status);
}

/****************** Media Player property API for read/write ******************/
static void SetSeekState(slim_bool is_seeking)
{
    NF_DBG(("SetSeekState: is_seeking[%d]", is_seeking));

    if (NULL != f_mp_property)
    {
        f_mp_property->seek_state = is_seeking;
    }
}

static slim_bool IsSeeking(void)
{
    slim_bool   is_seeking = slim_false;

    if (NULL != f_mp_property)
    {
        is_seeking = f_mp_property->seek_state;
    }

    NF_DBG(("IsSeeking: is_seeking[%d]", is_seeking));

    return(is_seeking);
}

static void SetAutoPlayState(slim_bool is_autoplay)
{
    NF_DBG(("SetAutoPlayState: is_autoplay[%d]", is_autoplay));

    if (NULL != f_mp_property)
    {
       f_mp_property->autoplay_state =  is_autoplay;
    }
}

static slim_bool IsAutoPlay(void)
{
    slim_bool   is_autoplay = slim_false;

    if (NULL != f_mp_property)
    {
        is_autoplay = f_mp_property->autoplay_state;
    }

    NF_DBG(("IsAutoPlay: is_autoplay[%d]", is_autoplay));

    return(is_autoplay);
}

static void SetLoopState(slim_bool is_loop)
{
    NF_DBG(("SetLoopState: is_loop[%d]", is_loop));

    if (NULL != f_mp_property)
    {
       f_mp_property->loop_state =  is_loop;
    }
}

static slim_bool IsLoop(void)
{
    slim_bool   is_looped = slim_false;

    if (NULL != f_mp_property)
    {
        is_looped = f_mp_property->loop_state;
    }

    NF_DBG(("IsLoop: is_looped[%d]", is_looped));

    return(is_looped);
}

static void SetControlsState(slim_bool is_controls)
{
    NF_DBG(("SetControlsState: is_controls[%d]", is_controls));

    if (NULL != f_mp_property)
    {
       f_mp_property->controls_state =  is_controls;
    }
}

static slim_bool IsControls(void)
{
    slim_bool   is_controls = slim_false;

    if (NULL != f_mp_property)
    {
        is_controls = f_mp_property->controls_state;
    }

    NF_DBG(("IsControls: is_controls[%d]", is_controls));

    return(is_controls);
}

static void SetCurrentSrcURLPos(USHORT url_pos)
{
    NF_DBG(("SetCurrentSrcURLPos: url_pos[%d]", url_pos));

    if (NULL != f_mp_property)
    {
        f_mp_property->cur_src_url_pos = url_pos;
    }
}

static USHORT GetCurrentSrcURLPos(void)
{
    USHORT  url_pos = 0;

    if (NULL != f_mp_property)
    {
        url_pos = f_mp_property->cur_src_url_pos;
    }

    NF_DBG(("GetCurrentSrcURLPos: url_pos[%d]", url_pos));

    return(url_pos);
}

static MP_READY_STATE GetReadyState(void)
{
    MP_READY_STATE      ready_state     = READY_STATE_HAVE_NOTHING;
    APP_PLAYER_STATE    player_state    = APP_PLAYER_STATE_ERROR;

    if (NULL != f_player_instance)
    {
        player_state = ENGAPIPlayerGetState(f_player_instance);

        NF_DBG(("GetReadyState: ENGAPIPlayerGetState - player_state[%d]", player_state));

        switch (player_state)
        {
            case APP_PLAYER_STATE_PLAYING:
            case APP_PLAYER_STATE_PAUSED:
            case APP_PLAYER_STATE_FINISHED:
            case APP_PLAYER_STATE_BEGINNING:
            case APP_PLAYER_STATE_STOPPED:
            {
                ready_state = READY_STATE_HAVE_ENOUGH_DATA;
                break;
            }

            case APP_PLAYER_STATE_CONNECTING:
            {
                ready_state = READY_STATE_HAVE_NOTHING;
                break;
            }

            case APP_PLAYER_STATE_BUFFERING:
            {
                ready_state = READY_STATE_HAVE_CURRENT_DATA;
                break;
            }

            case APP_PLAYER_STATE_ERROR:
            {
                ready_state = READY_STATE_HAVE_NOTHING;
                break;
            }

            default:
            {
                NF_DBG(("GetReadyState: default case"));
                break;
            }
        }
    }
    else
    {
        ready_state = READY_STATE_HAVE_NOTHING;

        NF_ERROR_DBG(("GetReadyState: Player instance is not yet created"));
    }

    return(ready_state);
}
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#endif /* SLIM_CONFIG_USE_MEDIA */
#endif /* #if 0 */

