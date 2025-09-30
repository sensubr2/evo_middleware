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
*  Task/Module Name    :  HTTP Streaming
*  File Name           :  oipfpeer_avcontrol.c
*  Author              :  sasikumard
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

#ifdef SLIM_CONFIG_USE_HBBTV

#include "type.h"
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicontext.h"
#include "apiprov.h"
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
#include "memcfg.h"
#include "states.h"
#include "parental.h"
#include "transportstream.h"
#include "storage.h"
#include "data2ird.h"
#include "dvbsim.h"
#include "blocked.h"
#include "videoguard.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"

#include "oipfpeer_avcontrol.h"
#include "oipf_externalevents.h"
#include "player.h"

#include "nfpeerhandler.h"
#include "nfvideo.h"
#include "nfavcomp.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)              NF_HBBTV_DBG(params)
#else
    #define NF_DBG(params)              /* NOP */
#endif /* NF_DEBUG */

#define CORE_ILLEGAL_HANDLE             (0xFFFFFFFF)
#define AVCONTROL_MIME_TYPE_STRING      "video/mpeg"
#define NULL_CHAR_SIZE                  1

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
static TOIPFInstanceID *f_oipf_instance  = slim_nil;
static PLAYER_INSTANCE f_player_instance = NULL;

static void PlayerEventCallback(void *user_data, PLAYER_UPDATE player_update);
static slim_double GetPlayerSpeed(PLAYER_INSTANCE player_instance);
static void SendPlayerErrorEvent(void);
static void SendFullScreenChangeEvent(void);
static slim_bool IsInPlayState(PLAYER_INSTANCE player_instance);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

STATUS AVCONTROL_CreateInstance(TOIPFContext in_ctx, TOIPFInstanceID *inout_oipfInstanceId)
{
    STATUS player_status = ERROR;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("AVCONTROL_CreateInstance"));
    NF_PARAM_DBG(("AVCONTROL_CreateInstance: inout_oipfInstanceId[%p]", inout_oipfInstanceId));

    if (slim_nil == f_oipf_instance)
    {
        f_player_instance = ENGAPIPlayerCreateInstance(&f_oipf_instance, PlayerEventCallback);

        if (NULL != f_player_instance)
        {
            NF_DBG(("AVCONTROL_CreateInstance: f_player_instance[%p]", f_player_instance));
            player_status = OK;
        }
        else
        {
            NF_ERROR_DBG(("AVCONTROL_CreateInstance: ENGAPIPlayerCreateInstance failed, f_player_instance is NULL"));
        }
    }
    else
    {
        NF_DBG(("AVCONTROL_CreateInstance: More than one instance is active"));
        player_status = OK;
    }

    NFVIDEO_OpenWindow();
    f_oipf_instance = inout_oipfInstanceId;

    NF_DBG(("AVCONTROL_CreateInstance: player_status[%d]", player_status));
    NF_EXIT_DBG(("AVCONTROL_CreateInstance"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(player_status);
}

STATUS AVCONTROL_DiscardInstance(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    STATUS player_status = ERROR;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("AVCONTROL_DiscardInstance"));
    NF_PARAM_DBG(("AVCONTROL_DiscardInstance: in_instance[%p]", in_instance));

    if (in_instance == f_oipf_instance)
    {
        ENGAPIPlayerDestroy(f_player_instance);
        f_player_instance = NULL;
        f_oipf_instance   = slim_nil;
    }
    else
    {
        NF_ERROR_DBG(("AVCONTROL_DiscardInstance: Action not taken, more instance are created"));
    }

    NFVIDEO_CloseWindow();
    player_status = OK;

    NF_DBG(("AVCONTROL_DiscardInstance: player_status[%d]", player_status));
    NF_EXIT_DBG(("AVCONTROL_DiscardInstance"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(player_status);
}

/*******************************************************************************
                                OIPF FUNCTIONS
*******************************************************************************/
slim_int OIPFAVControl_UpdateScreenRectanglePeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height)
{
    slim_int oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    TRect    output_rect   = {0};
    STATUS   player_status = ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_UpdateScreenRectanglePeer"));
    NF_PARAM_DBG(("OIPFAVControl_UpdateScreenRectanglePeer: Rect[%d:%d:%d:%d]",
        in_x, in_y, in_width, in_height));

    if ((slim_nil != in_instance) && (0 <= in_x) && (0 <= in_y) && (0 < in_width) && (0 < in_height))
    {
        oipf_result = SLIM_E_OK;

        output_rect.fX      = in_x;
        output_rect.fY      = in_y;
        output_rect.fWidth  = in_width;
        output_rect.fHeight = in_height;

        player_status = NFVIDEO_SetOutputWindow(&output_rect);

        if (OK != player_status)
        {
            NF_ERROR_DBG((
                "OIPFAVControl_UpdateScreenRectanglePeer: NFVIDEO_SetOutputWindow failed, Err[%d]", player_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_UpdateScreenRectanglePeer: Invalid arg(s)"));
    }

    NF_DBG(("OIPFAVControl_UpdateScreenRectanglePeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_UpdateScreenRectanglePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_SetSourcePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid)
{
    slim_int    oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    SOURCE_DATA source_data   = {0};
    STATUS      player_status = ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_SetSourcePeer"));
    NF_PARAM_DBG(("OIPFAVControl_SetSourcePeer: in_sourceid[%s]", in_sourceid));

    if ((slim_nil != in_instance) && (slim_nil != in_sourceid))
    {
        oipf_result          = SLIM_E_OK;
        source_data.type     = PLAYER_SOURCE_TYPE_URL;
        source_data.data.url = (UBYTE*)in_sourceid;

        player_status = ENGAPIPlayerSetSource(f_player_instance, &source_data);

        if (OK != player_status)
        {
            NF_ERROR_DBG((
                "OIPFAVControl_SetSourcePeer: ENGAPIPlayerSetSource failed, Err[%d]", player_status));
        }
        /* On each playback start, reset the subtitle state to the user setting */
        NFAVCOMP_RestoreUserState();
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_SetSourcePeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_SetSourcePeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_SetSourcePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_GetMimeTypeForIDPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_char *in_sourceid, OIPFString* out_mimetype)
{
    slim_int oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    USHORT   string_length = 0;

    NF_ENTRY_DBG(("OIPFAVControl_GetMimeTypeForIDPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetMimeTypeForIDPeer: in_sourceid[%s]", in_sourceid));

    if ((slim_nil != in_instance) && (slim_nil != in_sourceid) && (slim_nil != out_mimetype))
    {
        APIStrLen((const UBYTE*)AVCONTROL_MIME_TYPE_STRING, &string_length);
        *out_mimetype = OIPF_AllocateString(SLIM_T(AVCONTROL_MIME_TYPE_STRING), (string_length - NULL_CHAR_SIZE));

        if (NULL != *out_mimetype)
        {
            oipf_result = SLIM_E_OK;
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_GetMimeTypeForIDPeer: OIPF_AllocateString returns NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetMimeTypeForIDPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetMimeTypeForIDPeer: mimetype[%s] oipf_result[%d]",
        AVCONTROL_MIME_TYPE_STRING, oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_GetMimeTypeForIDPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_PlayPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed)
{
    slim_int         oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    APP_PLAYER_STATE player_state  = APP_PLAYER_STATE_ERROR;
    STATUS           player_status = ERROR;
    SHORT            speed_num     = 0;
    USHORT           speed_den     = 1;

    NF_ENTRY_DBG(("OIPFAVControl_PlayPeer"));
    NF_PARAM_DBG(("OIPFAVControl_PlayPeer: in_speed[%lf]", in_speed));

    if (slim_nil != in_instance)
    {
        oipf_result  = SLIM_E_OK;
        speed_num    = (SHORT)in_speed;
        player_state = ENGAPIPlayerGetState(f_player_instance);

        NF_DBG(("OIPFAVControl_PlayPeer: speed_num[%d] speed_den[%d]", speed_num, speed_den));
        player_status = ENGAPIPlayerPlay(f_player_instance, speed_num, speed_den);

        if (OK != player_status)
        {
            NF_ERROR_DBG(("OIPFAVControl_PlayPeer: ENGAPIPlayerPlay failed, Err[%d]", player_status));

            if ((APP_PLAYER_STATE_PLAYING != player_state)
                && (APP_PLAYER_STATE_PAUSED != player_state)
                && (APP_PLAYER_STATE_BUFFERING != player_state))
            {
                SendPlayerErrorEvent();
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_PlayPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_PlayPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_PlayPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_StopPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    slim_int oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS   player_status = ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_StopPeer"));
    NF_PARAM_DBG(("OIPFAVControl_StopPeer: Stop"));

    if (slim_nil != in_instance)
    {
        oipf_result   = SLIM_E_OK;
        player_status = ENGAPIPlayerStop(f_player_instance);

        if (OK != player_status)
        {
            NF_ERROR_DBG(("OIPFAVControl_StopPeer: ENGAPIPlayerStop failed, Err[%d]", player_status));
            SendPlayerErrorEvent();
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_StopPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_StopPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_StopPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_SeekPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_pos)
{
    slim_int oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS   player_status = ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_SeekPeer"));
    NF_PARAM_DBG(("OIPFAVControl_SeekPeer: in_pos[%d]", in_pos));

    if (slim_nil != in_instance)
    {
        oipf_result   = SLIM_E_OK;
        player_status = ENGAPIPlayerSeek(f_player_instance, (ULONG)in_pos, SEEK_POS_SET);

        if (OK != player_status)
        {
            NF_ERROR_DBG(("OIPFAVControl_SeekPeer: ENGAPIPlayerSeek failed, Err[%d]", player_status));
            SendPlayerErrorEvent();
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_SeekPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_SeekPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_SeekPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_GetPositionAndDurationPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int *out_curposition, slim_int *out_totaltime)
{
    slim_int oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    ULONG    play_position = 0;
    ULONG    play_duration = 0;
    STATUS   player_status = ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_GetPositionAndDurationPeer"));

    if ((slim_nil != in_instance) && (slim_nil != out_curposition) && (slim_nil != out_totaltime))
    {
        oipf_result   = SLIM_E_OK;
        player_status = ENGAPIPlayerGetPosition(f_player_instance, &play_position);

        if (OK != player_status)
        {
            play_position = 0;
            NF_ERROR_DBG(("OIPFAVControl_GetPositionAndDurationPeer: ENGAPIPlayerGetPosition failed, Err[%d]", player_status));
        }

        player_status = ENGAPIPlayerGetDuration(f_player_instance, &play_duration);

        if (OK != player_status)
        {
            play_duration = 0;
            NF_ERROR_DBG(("OIPFAVControl_GetPositionAndDurationPeer: ENGAPIPlayerGetDuration failed, Err[%d]", player_status));
        }

        *out_curposition = (slim_int)play_position;
        *out_totaltime   = (slim_int)play_duration;
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetPositionAndDurationPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetPositionAndDurationPeer: out_curposition[%d] out_totaltime[%d] oipf_result[%d]",
        *out_curposition, *out_totaltime, oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_GetPositionAndDurationPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

OIPFAVControlPlayStateEnum OIPFAVControl_GetPlayStatePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    OIPFAVControlPlayStateEnum oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_ERROR;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    APP_PLAYER_STATE           player_state    = APP_PLAYER_STATE_ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_GetPlayStatePeer"));

    if (slim_nil != in_instance)
    {
        player_state = ENGAPIPlayerGetState(f_player_instance);
        NF_DBG(("OIPFAVControl_GetPlayStatePeer: ENGAPIPlayerGetState, player_state[%d]", player_state));

        switch (player_state)
        {
            case APP_PLAYER_STATE_STOPPED:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_STOPPED;
            }
            break;

            case APP_PLAYER_STATE_PLAYING:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_PLAYING;
            }
            break;

            case APP_PLAYER_STATE_PAUSED:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_PAUSED;
            }
            break;

            case APP_PLAYER_STATE_CONNECTING:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_CONNECTING;
            }
            break;

            case APP_PLAYER_STATE_BUFFERING:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_BUFFERING;
            }
            break;

            case APP_PLAYER_STATE_FINISHED:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_FINISHED;
            }
            break;

            case APP_PLAYER_STATE_ERROR:
            default:
            {
                oipf_play_state = OIPF_AVCONTROL_PLAYSTATE_ERROR;
            }
            break;
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetPlayStatePeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetPlayStatePeer: oipf_play_state[%d]", oipf_play_state));
    NF_EXIT_DBG(("OIPFAVControl_GetPlayStatePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_play_state);
}

OIPFAVControlErrorEnum OIPFAVControl_GetErrorPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    OIPFAVControlErrorEnum oipf_error   = OIPF_AVCONTROL_ERROR_NONE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    ULONG                  player_error = IP_PLAYER_HTTP_ERROR_UNKNOWN;

    NF_ENTRY_DBG(("OIPFAVControl_GetErrorPeer"));

    if (slim_nil != in_instance)
    {
        player_error = ENGAPIPlayerGetError(f_player_instance);
        NF_DBG(("OIPFAVControl_GetErrorPeer: ENGAPIPlayerGetError, player_error[%ld]", player_error));

        switch (player_error)
        {
            case ILLEGAL_FEATURE:
            case FEATURE_NOT_SUPPORTED:
            case FEATURE_NOT_IMPLEMENTED:
            case IP_PLAYER_PROGRAM_UNAVAILABLE:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_AVFORMATNOTSUPPORTED;
            }
            break;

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
            {
                oipf_error = OIPF_AVCONTROL_ERROR_CANNOTCONNECT_OR_CONNECTIONLOST;
            }
            break;

            case IP_PLAYER_MEMORY_ERROR:
            case IP_PLAYER_MAX_PLAYERS_CREATED:
            case IP_PLAYER_MAX_SESSIONS_CREATED:
            /*Core notifies the error IP_PLAYER_INTERN_ERROR for XCONN connection failure,
            it is considered as NF_PLAYER_ERROR_INSUFFICIENT_RESOURCES*/
            case IP_PLAYER_INTERN_ERROR:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_INSUFFICIENT_RESOURCES;
            }
            break;

            case IP_PLAYER_HTTP_INVALID_URL:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_CONTENT_CORRUPT_OR_INVALID;
            }
            break;

            case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_CONTENT_NOT_AVAILABLE;
            }
            break;

            case IP_PLAYER_HTTP_CONTENT_GONE:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_CONTENT_NOT_AVAILABLE_AT_POSITION;
            }
            break;

            case OK:
            case IP_PLAYER_HTTP_OK:
            case IP_PLAYER_HTTP_OBJECT_REDIRECTED:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_NONE;
            }
            break;

            case IP_PLAYER_HTTP_ERROR_UNSPECIFIED:
            case IP_PLAYER_HTTP_ERROR_UNKNOWN:
            case IP_PLAYER_HTTP_INTERNAL_ERROR:
            case IP_PLAYER_ERROR:
            case IP_PLAYER_SOCKET_ERROR:
            case IP_PLAYER_CRITICAL_ERROR:
            case IP_PLAYER_INVALID_SESSION:
            case IP_PLAYER_INVALID_CLIENT_HANDLE:
            case IP_PLAYER_CLIENT_CREATE_FAILURE:
            case IP_PLAYER_SVM_INTERN_ERROR:
            case IP_PLAYER_CLOSE_FAILURE:
            case ILLEGAL_PARAMETER:
            case CORE_ILLEGAL_HANDLE:
            default:
            {
                oipf_error = OIPF_AVCONTROL_ERROR_UNIDENTIFIED;
            }
            break;
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetErrorPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetErrorPeer: oipf_error[%d]", oipf_error));
    NF_EXIT_DBG(("OIPFAVControl_GetErrorPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_error);
}

slim_int OIPFAVControl_GetTrackPropertiesPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int *out_curtrack, slim_int *out_totaltracks)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetTrackPropertiesPeer"));

    if ((slim_nil != in_instance) && (slim_nil != out_curtrack) && (slim_nil != out_totaltracks))
    {
        NF_ERROR_DBG(("OIPFAVControl_GetTrackPropertiesPeer: FEATURE_NOT_SUPPORTED"));

        *out_curtrack    = 0;
        *out_totaltracks = 0;
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetTrackPropertiesPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetTrackPropertiesPeer: out_curtrack[%d] out_totaltracks[%d] oipf_result[%d]",
        *out_curtrack, *out_totaltracks, oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_GetTrackPropertiesPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_ChangeTrackPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_track)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_ChangeTrackPeer"));
    NF_PARAM_DBG(("OIPFAVControl_ChangeTrackPeer: in_track[%d]", in_track));

    if (slim_nil != in_instance)
    {
        NF_ERROR_DBG(("OIPFAVControl_ChangeTrackPeer: FEATURE_NOT_SUPPORTED"));
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_ChangeTrackPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_ChangeTrackPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_ChangeTrackPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_SetVolumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_SetVolumePeer"));
    NF_PARAM_DBG(("OIPFAVControl_SetVolumePeer: in_volume[%d]", in_volume));

    if (slim_nil != in_instance)
    {
        NF_ERROR_DBG(("OIPFAVControl_SetVolumePeer: FEATURE_NOT_SUPPORTED"));
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_SetVolumePeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_SetVolumePeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_SetVolumePeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_double OIPFAVControl_GetCurrentSpeedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    slim_double oipf_speed = 1;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetCurrentSpeedPeer"));

    if (slim_nil != in_instance)
    {
        oipf_speed = GetPlayerSpeed(f_player_instance);
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetCurrentSpeedPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetCurrentSpeedPeer: oipf_speed[%lf]", oipf_speed));
    NF_EXIT_DBG(("OIPFAVControl_GetCurrentSpeedPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_speed);
}

slim_int OIPFAVControl_SetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen)
{
    slim_int oipf_result   = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS   player_status = ERROR;

    NF_ENTRY_DBG(("OIPFAVControl_SetFullScreenPeer"));
    NF_PARAM_DBG(("OIPFAVControl_SetFullScreenPeer: in_fullscreen[%d]", in_fullscreen));

    if (slim_nil != in_instance)
    {
        oipf_result   = SLIM_E_OK;
        player_status = NFVIDEO_SetFullScreen((slim_true == in_fullscreen) ? TRUE : FALSE);

        if (OK == player_status)
        {
            if (slim_true == in_fullscreen)
            {
                SendFullScreenChangeEvent();
            }
        }
        else
        {
            NF_ERROR_DBG((
                "OIPFAVControl_SetFullScreenPeer: NFVIDEO_SetFullScreen failed, Err[%d]", player_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_SetFullScreenPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_SetFullScreenPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_SetFullScreenPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_GetNumPlaybackSpeedsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    slim_int num_of_play_speeds = 0;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetNumPlaybackSpeedsPeer"));

    if (slim_nil != in_instance)
    {
        num_of_play_speeds = 1;
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetNumPlaybackSpeedsPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetNumPlaybackSpeedsPeer: num_of_play_speeds[%d]", num_of_play_speeds));
    NF_EXIT_DBG(("OIPFAVControl_GetNumPlaybackSpeedsPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(num_of_play_speeds);
}

slim_double OIPFAVControl_GetPlaybackSpeedForIndexPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_int in_index)
{
    slim_double oipf_speed = 1;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetPlaybackSpeedForIndexPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetPlaybackSpeedForIndexPeer: in_index[%d]", in_index));

    if (slim_nil != in_instance)
    {
        oipf_speed = 1;
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetPlaybackSpeedForIndexPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetPlaybackSpeedForIndexPeer: oipf_speed[%lf]", oipf_speed));
    NF_EXIT_DBG(("OIPFAVControl_GetPlaybackSpeedForIndexPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_speed);
}

void OIPFAVControl_SetPersistAfterDiscardInstancePeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_bool in_persist)
{
    NF_ENTRY_DBG(("OIPFAVControl_SetPersistAfterDiscardInstancePeer"));
    NF_PARAM_DBG(("OIPFAVControl_SetPersistAfterDiscardInstancePeer: in_persist[%d]", in_persist));

    if (slim_nil != in_instance)
    {
        NF_ERROR_DBG(("OIPFAVControl_SetPersistAfterDiscardInstancePeer: FEATURE_NOT_SUPPORTED"));
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_SetPersistAfterDiscardInstancePeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("OIPFAVControl_SetPersistAfterDiscardInstancePeer"));
}

slim_int OIPFAVControl_GetNumAVComponentsPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType)
{
    slim_int num_of_av_components = 0;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetNumAVComponentsPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetNumAVComponentsPeer: in_componentType[%d]",
        in_componentType));

    if (slim_nil != in_instance)
    {
        if (IsInPlayState(f_player_instance) == slim_true)
        {
            num_of_av_components = (slim_int)NFAVCOMP_GetNumAVComponents((AVCOMP_TYPE) in_componentType);
            NF_DBG(("OIPFAVControl_GetNumAVComponentsPeer: num_of_av_components[%d]", num_of_av_components));
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_GetNumAVComponentsPeer: Not in play state"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetNumAVComponentsPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("OIPFAVControl_GetNumAVComponentsPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(num_of_av_components);
}

slim_int OIPFAVControl_GetAVComponentIDByIndexPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType,
    slim_int in_index, OIPFString *out_avComponentID)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS status = ERROR;
    UBYTE comp_id[AVCOMP_ID_MAX_LEN] = {0};

    NF_ENTRY_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer: in_componentType[%d] "
        "in_index[%d]", in_componentType, in_index));

    if ((slim_nil != in_instance) && (slim_nil != out_avComponentID))
    {
        if (IsInPlayState(f_player_instance) == slim_true)
        {
            status = NFAVCOMP_GetComponentID(in_componentType, in_index, comp_id, AVCOMP_ID_MAX_LEN);
            if (status == OK)
            {
                NF_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer: comp_id[%s]", comp_id));
                *out_avComponentID = OIPF_AllocateString(comp_id, slim_strlen(comp_id));
                oipf_result = SLIM_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer: status[0x%x]", status));
            }
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer: Not in play state"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("OIPFAVControl_GetAVComponentIDByIndexPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_GetPropertyForAVComponentIDPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetPropertyForAVComponentIDPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetPropertyForAVComponentIDPeer: "
        "in_AVComponentID[%s] inout_property->fPropertyType[%d]",
        in_AVComponentID, inout_property->fPropertyType));

    if (IsInPlayState(f_player_instance) == slim_true)
    {
        oipf_result = OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(in_ctx,
            in_instance, in_AVComponentID, inout_property);
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetPropertyForAVComponentIDPeer: Not in play state"));
    }

    NF_EXIT_DBG(("OIPFAVControl_GetPropertyForAVComponentIDPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_GetNumActiveAVComponentsPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType)
{
    slim_int num_of_av_components = 0;
    USHORT comp_index             = 0;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetNumActiveAVComponentsPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetNumActiveAVComponentsPeer: in_componentType[%d]",
        in_componentType));

    if (slim_nil != in_instance)
    {
        if (IsInPlayState(f_player_instance) == slim_true)
        {
            num_of_av_components = (slim_int)NFAVCOMP_GetNumAVActiveComponents((AVCOMP_TYPE) in_componentType, &comp_index);
            NF_DBG(("OIPFAVControl_GetNumActiveAVComponentsPeer: num_of_av_components[%d]", num_of_av_components));
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_GetNumActiveAVComponentsPeer: Not in play state"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetNumActiveAVComponentsPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("OIPFAVControl_GetNumActiveAVComponentsPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(num_of_av_components);
}

slim_int OIPFAVControl_GetActiveAVComponentIDByIndexPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType,
    slim_int in_index, OIPFString *out_avComponentID)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    STATUS status = ERROR;
    UBYTE comp_id[AVCOMP_ID_MAX_LEN] = {0};

    NF_ENTRY_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer"));
    NF_PARAM_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer: in_componentType[%d] "
        "in_index[%d] ", in_componentType, in_index));

    if ((slim_nil != in_instance) && (slim_nil != out_avComponentID))
    {
        if (IsInPlayState(f_player_instance) == slim_true)
        {
            status = NFAVCOMP_GetActiveComponentID((AVCOMP_TYPE) in_componentType,
                in_index, comp_id, AVCOMP_ID_MAX_LEN);
            if (status == OK)
            {
                NF_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer: comp_id[%s]", comp_id));
                *out_avComponentID = OIPF_AllocateString(comp_id, slim_strlen(comp_id));
                oipf_result = SLIM_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer: status[0x%x]", status));
            }
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer: Not in play state"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer: NULL arg(s)"));
    }

    NF_EXIT_DBG(("OIPFAVControl_GetActiveAVComponentIDByIndexPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_SelectComponentPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_char* in_componentID)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_SelectComponentPeer"));
    NF_PARAM_DBG(("OIPFAVControl_SelectComponentPeer:  in_componentID[%s]",
        in_componentID));

    if ((slim_nil != in_instance) && (slim_nil != in_componentID))
    {
        if (IsInPlayState(f_player_instance) == slim_true)
        {
            oipf_result = NFAVCOMP_SelectComponent(in_componentID);
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_SelectComponentPeer: Not in play state"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_SelectComponentPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_SelectComponentPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_SelectComponentPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_int OIPFAVControl_UnselectComponentPeer(TOIPFContext in_ctx,
    TOIPFInstanceID *in_instance, slim_char* in_componentID)
{
    slim_int oipf_result = SLIM_E_GENERIC;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_UnselectComponentPeer"));
    NF_PARAM_DBG(("OIPFAVControl_UnselectComponentPeer:  in_componentID[%s]",
        in_componentID));

    if ((slim_nil != in_instance) && (slim_nil != in_componentID))
    {
        if (IsInPlayState(f_player_instance) == slim_true)
        {
            oipf_result = NFAVCOMP_UnselectComponent(in_componentID);
        }
        else
        {
            NF_ERROR_DBG(("OIPFAVControl_UnselectComponentPeer: Not in play state"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_UnselectComponentPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_UnselectComponentPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFAVControl_UnselectComponentPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(oipf_result);
}

slim_bool OIPFAVControl_GetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    slim_bool is_full_screen = slim_false;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    NF_ENTRY_DBG(("OIPFAVControl_GetFullScreenPeer"));

    if (slim_nil != in_instance)
    {
        is_full_screen = (FALSE == NFVIDEO_IsFullScreen()) ? slim_false : slim_true;
    }
    else
    {
        NF_ERROR_DBG(("OIPFAVControl_GetFullScreenPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFAVControl_GetFullScreenPeer: is_full_screen[%d]", is_full_screen));
    NF_EXIT_DBG(("OIPFAVControl_GetFullScreenPeer"));
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(is_full_screen);
}

/*******************************************************************************
                            INTERNAL FUNCTIONS
*******************************************************************************/
STATUS AVCONTROL_StateChangeEvent(ITV_STATE_CHANGE *state_change)
{
    STATUS status = STATUS_CONTINUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    if (NULL != state_change)
    {
        if (slim_nil != f_oipf_instance)
        {
            status = OK;
            NF_DBG(("AVCONTROL_StateChangeEvent: PLAYER_UPDATE_STATE_CHANGE"));
            PlayerEventCallback(f_oipf_instance, PLAYER_UPDATE_STATE_CHANGE);
        }
    }
    else
    {
        NF_ERROR_DBG(("AVCONTROL_StateChangeEvent: state_change is NULL"));
    }
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(status);
}

STATUS AVCONTROL_FullScreenChangeEvent(ITV_FULL_SCREEN_CHANGE *full_screen_change)
{
    STATUS   status      = STATUS_CONTINUE;

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
    slim_int oipf_result = SLIM_E_GENERIC;

    if (NULL != full_screen_change)
    {
        if (slim_nil != f_oipf_instance)
        {
            status = OK;
            NF_DBG(("AVCONTROL_FullScreenChangeEvent: GENERATE_FULL_SCREEN_CHANGE"));
            oipf_result = OIPFAVControl_GenerateFullScreenChange(slim_nil, f_oipf_instance);

            if (SLIM_E_OK != oipf_result)
            {
                NF_ERROR_DBG((
                    "AVCONTROL_FullScreenChangeEvent: OIPFAVControl_GenerateFullScreenChange failed, Err[%d]", oipf_result));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("AVCONTROL_FullScreenChangeEvent: full_screen_change is NULL"));
    }
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

    return(status);
}

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
static void PlayerEventCallback(void *user_data, PLAYER_UPDATE player_update)
{
    slim_int    oipf_result   = SLIM_E_GENERIC;
    ULONG       play_position = 0;
    slim_double oipf_speed    = 1;
    STATUS      player_status = ERROR;

    if (slim_nil != f_oipf_instance)
    {
        NF_DBG(("PlayerEventCallback: f_oipf_instance[%p] player_update[%d]", f_oipf_instance, player_update));

        switch (player_update)
        {
            case PLAYER_UPDATE_STATE_CHANGE:
            {
                NF_DBG(("PlayerEventCallback: PLAYER_UPDATE_STATE_CHANGE"));

                oipf_result = OIPFAVControl_GeneratePlayStateChange(slim_nil, f_oipf_instance);

                if (SLIM_E_OK != oipf_result)
                {
                    NF_ERROR_DBG((
                        "PlayerEventCallback: OIPFAVControl_GeneratePlayStateChange failed, Err[%d]", oipf_result));
                }
            }
            break;

            case PLAYER_UPDATE_SPEED_CHANGE:
            {
                oipf_speed = GetPlayerSpeed(f_player_instance);
                NF_DBG(("PlayerEventCallback: PLAYER_UPDATE_SPEED_CHANGE[%lf]", oipf_speed));

                oipf_result = OIPFAVControl_GeneratePlaySpeedChanged(slim_nil, f_oipf_instance, oipf_speed);

                if (SLIM_E_OK != oipf_result)
                {
                    NF_ERROR_DBG((
                        "PlayerEventCallback: OIPFAVControl_GeneratePlaySpeedChanged failed, Err[%d]", oipf_result));
                }
            }
            break;

            case PLAYER_UPDATE_POS_CHANGE:
            {
                player_status = ENGAPIPlayerGetPosition(f_player_instance, &play_position);
                NF_DBG(("PlayerEventCallback: ENGAPIPlayerGetPosition, player_status[%d] play_position[%ld]",
                    player_status, play_position));

                if (OK == player_status)
                {
                    NF_DBG(("PlayerEventCallback: PLAYER_UPDATE_POS_CHANGE[%d]", play_position));
                    oipf_result = OIPFAVControl_GeneratePlayPositionChanged(slim_nil,
                        f_oipf_instance, (slim_int)play_position);

                    if (SLIM_E_OK != oipf_result)
                    {
                        NF_ERROR_DBG((
                            "PlayerEventCallback: OIPFAVControl_GeneratePlayPositionChanged failed, Err[%d]", oipf_result));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("PlayerEventCallback: ENGAPIPlayerGetPosition failed, Err[%d]", player_status));
                }
            }
            break;

            default:
            {
                NF_DBG(("PlayerEventCallback: PLAYER_UPDATE[%d] is not supported", player_update));
            }
            break;
        }
    }
    else
    {
        NF_ERROR_DBG(("PlayerEventCallback: f_oipf_instance is NULL"));
    }
}

static slim_double GetPlayerSpeed(PLAYER_INSTANCE player_instance)
{
    slim_double oipf_speed    = 1;
    SHORT       speed_num     = 0;
    USHORT      speed_den     = 1;
    STATUS      player_status = ERROR;

    if (NULL != player_instance)
    {
        player_status = ENGAPIPlayerGetSpeed(player_instance, &speed_num, &speed_den);
        NF_DBG(("GetPlayerSpeed: ENGAPIPlayerGetSpeed, speed_num[%d] speed_den[%d]",
            speed_num, speed_den));

        if (OK == player_status)
        {
            oipf_speed = (slim_double)speed_num;
        }
        else
        {
            NF_ERROR_DBG(("GetPlayerSpeed: ENGAPIPlayerGetSpeed failed, Err[%d]", player_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("GetPlayerSpeed: player_instance is NULL"));
    }

    NF_DBG(("GetPlayerSpeed: oipf_speed[%lf]", oipf_speed));
    return(oipf_speed);
}

static void SendPlayerErrorEvent(void)
{
    ITV_STATE_CHANGE state_change = {0};
    STATUS           status       = ERROR;

    memset(&state_change, 0, sizeof(ITV_STATE_CHANGE));
    state_change.instance = f_oipf_instance;
    state_change.plugin_type = NF_HBBTV_TYPE;

    status = ENGAPISystemSendSelfEvent(AP_EV_ITV_STATE_CHANGE, (void*)&state_change, sizeof(ITV_STATE_CHANGE));
    if (OK != status)
    {
        NF_ERROR_DBG(("SendPlayerErrorEvent: ENGAPISystemSendSelfEvent failed, status[%d]", status));
    }
}

static void SendFullScreenChangeEvent(void)
{
    ITV_FULL_SCREEN_CHANGE full_screen_change = {0};
    STATUS                 status             = ERROR;

    memset(&full_screen_change, 0, sizeof(ITV_FULL_SCREEN_CHANGE));
    full_screen_change.instance = f_oipf_instance;

    status = ENGAPISystemSendSelfEvent(AP_EV_ITV_FULL_SCREEN_CHANGE, (void*)&full_screen_change, sizeof(ITV_FULL_SCREEN_CHANGE));
    if (OK != status)
    {
        NF_ERROR_DBG(("SendFullScreenChangeEvent: ENGAPISystemSendSelfEvent failed, status[%d]", status));
    }
}

static slim_bool IsInPlayState(PLAYER_INSTANCE player_instance)
{
    APP_PLAYER_STATE player_state = APP_PLAYER_STATE_ERROR;
    slim_bool        is_playing   = slim_false;

    player_state = ENGAPIPlayerGetState(player_instance);

    if ((APP_PLAYER_STATE_STOPPED == player_state)
        || (APP_PLAYER_STATE_ERROR == player_state))
    {
        is_playing = slim_false;
    }
    else
    {
        is_playing = slim_true;
    }

    return(is_playing);
}

#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

#endif /* SLIM_CONFIG_USE_HBBTV */

