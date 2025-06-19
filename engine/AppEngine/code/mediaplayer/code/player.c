/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  App Engine
*  Task/Module Name    :  Player Interface
*  File Name           :  player.c
*  Author              :  Manmohan D
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include <string.h> /* for strcmp */
#include "type.h"
#include "device.h"

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

/* API includes */
#include "hditype.h"
#include "apitype.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"
#include "apierror.h"
#include "api_vod.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appmgr.h"
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "mediaplayer.h"
#include "playerbase.h"
#include "player.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_PLAYER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif /* (defined _DEBUG  || defined WIN32) */

#ifndef EPGE_MAX_NO_PLAYER_OBJECTS
#define EPGE_MAX_NO_PLAYER_OBJECTS      (1)
#endif /* !EPGE_MAX_NO_PLAYER_OBJECTS */

/* Protocol identifier is hardcoded */
#define PROTOCOL_LENGTH                 (4)
#define PROTOCOL_HTTP                   ("http")
#define PROTOCOL_RTSP                   ("rtsp")
#define HTTP_LOCAL_HOST_LENGTH          (17)
#define HTTP_LOCAL_HOST_IDENTIFIDER     ("http://127.0.0.1/")


typedef enum _PLAYER_STATE
{
    PLAYER_STATE_INSTANTIATED,
    PLAYER_STATE_CREATED,
    PLAYER_STATE_SESSION_CREATED,
    PLAYER_STATE_PLAYING,
    PLAYER_STATE_PAUSED,
    PLAYER_STATE_CONNECTING,
    PLAYER_STATE_BUFFERING,
    PLAYER_STATE_FINISHED,
    PLAYER_STATE_BEGINNING,
    PLAYER_STATE_STOPPED,
    PLAYER_STATE_ERROR,
    PLAYER_STATE_SESSION_DESTROYED,
    PLAYER_STATE_PLAYER_DESTROYED,
    PLAYER_STATE_NONE,
    PLAYER_STATE_MAX

} PLAYER_STATE;

typedef struct _PLAYER_DATA
{
    PLAYER_TYPE player_type;
    ULONG player_handle;
    ULONG session_handle;
    ULONG start_pos;
    ULONG stop_pos;
    ULONG position; /*used to set speed */
    SHORT speed_num;
    USHORT speed_den;
}
PLAYER_DATA;

typedef struct
{
    MEDIAPLAYER_SESSION_HANDLE      player_http_handle_mp;
    PLAYER_INSTANCE                 player_http_instance_handle;
    MEDIAPLAYER_START_PARAM         player_http_start_param;
    BOOLEAN                         is_starting_pb_on_existing_player;
} PLAYER_HTTP_SESSION_STRUCT;

typedef struct _PLAYER_OBJECT
{
    void *user_data;
    PLAYER_DATA player_data;
    SOURCE_DATA source;
    PLAYER_STATE player_state;
    USHORT error_state;
    ULONG seek_pos;
    BOOLEAN destroy_player;
    BOOLEAN is_waiting_for_decoder_stop;
    PLAYER_PARAMETER_TYPE param_type;
    PLAYER_PARAMETER *param;
    PLAYER_CALLBACK player_callback;
    PLAYER_HTTP_SESSION_STRUCT player_http_session_info;
    BOOLEAN is_player_first_set_speed_pending;
    BOOLEAN is_speed_update_pend;
    SHORT set_speed_num_pend;
    USHORT set_speed_den_pend;

}PLAYER_OBJECT;

typedef struct _PLAYER_CACHE_OBJECT
{
    BOOLEAN is_stop_inprogress;
    BOOLEAN is_waiting_for_start;
    PLAYER_OBJECT cache_player_obj;

}PLAYER_CACHE_OBJECT;


/*****************************************************************************/
/*                      STATIC VARIABLES                                     */
/*****************************************************************************/

static PLAYER_OBJECT    f_player_obj[EPGE_MAX_NO_PLAYER_OBJECTS]    = {{0}};
static PLAYER_CACHE_OBJECT     f_cache_player_obj                   = {0};
static PLAYER_HTTP_SESSION_STRUCT f_player_http_session;

/*****************************************************************************/
/*                      STATIC FUNCTIONS DECLARATIONS                        */
/*****************************************************************************/
static STATUS HandlePlayerSessionCreateSuccess(void *p_payload);
static STATUS HandlePlayerSessionCreateFailure(void *p_payload);
static STATUS HandlePlayerStreamPlaySuccess(void *p_payload);
static STATUS HandlePlayerStreamPlayFailure(void *p_payload);
static STATUS HandlePlayerStreamStatusChange(void *p_payload);
static STATUS HandlePlayerStreamStopSuccess(void *p_payload);
static STATUS HandlePlayerStreamStopFailure(void *p_payload);
static STATUS HandlePlayerSetSpeedSuccess(void *p_payload);
static STATUS HandlePlayerSetSpeedFailure(void *p_payload);
static STATUS HandlePlayerSetPositionSuccess(void *p_payload);
static STATUS HandlePlayerSetPositionFailure(void *p_payload);
static STATUS HandlePlayerBufferStatus(void *p_payload);
static STATUS HandlePlayerSessionDestroySuccess(void *p_payload);
static STATUS HandlePlayerSessionDestroyFailure(void *p_payload);
static PLAYER_STATE ConvertStreamStatusToPlayerState(PLAYER_STREAM_STATUS stream_status);
static STATUS StopPlayback(PLAYER_OBJECT *player_obj_handle);
static STATUS SetURL(PLAYER_OBJECT* player_obj_handle, SOURCE_DATA* source_data);

static PLAYER_INSTANCE CreatePlayerInstance(void *user_data);
static PLAYER_OBJECT* GetPlayerFromInstance(PLAYER_INSTANCE player_instance);
static PLAYER_OBJECT* GetPlayerObjHandleFromSessionHandle(ULONG player_handle, ULONG session_handle);
static STATUS GetPlayerType(const UBYTE* url, PLAYER_TYPE* player_type);
static STATUS CreatePlayerSession(PLAYER_OBJECT* player_obj_handle, BOOLEAN is_notify);
static void FreePlayerObject(PLAYER_OBJECT* player_obj_handle);
static void FreePlayerData(PLAYER_OBJECT* player_obj_handle);
static BOOLEAN IsPlaying(PLAYER_OBJECT* player_obj_handle);
static BOOLEAN IsDestroyed(PLAYER_OBJECT* player_obj_handle);
static BOOLEAN IsInstantiated(PLAYER_OBJECT* player_obj_handle);
static void DestroySession(PLAYER_OBJECT* player_obj_handle, BOOLEAN is_notify);
static void DestroyPlayer(PLAYER_OBJECT* player_obj_handle, BOOLEAN is_notify);
static void UpdateStateToApp(PLAYER_OBJECT* player_obj_handle, PLAYER_UPDATE ev);
static BOOLEAN IsLiveOrPlayback(void);
static STATUS CreatePlayer(PLAYER_OBJECT* player_obj_handle);
static void UpdateErrorStatus(PLAYER_OBJECT* player_obj_handle, USHORT error);
static void ClearPlayerConfiguration(void);
static void SetSessionParameter(PLAYER_OBJECT *player_obj_handle, PLAYER_PARAMETER_TYPE param_type, PLAYER_PARAMETER *param);
static void UpdatePlayerSessionParams(PLAYER_OBJECT *player_obj_handle);
static PLAYER_OBJECT *FindPlayerObjectByMpHandle( MEDIAPLAYER_SESSION_HANDLE http_player_mp_handle );
static STATUS CreatePlayerForPlaybackRequest( MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle, MEDIAPLAYER_START_PARAM *p_http_player_start_params);
static BOOLEAN IsBackgroundPlayerObject(PLAYER_OBJECT* player_obj_handle);
static void CachePlayerObject(PLAYER_OBJECT *player_obj_handle);

/* Has to put this definition here since it contains references of above functions */
static PLAYER_PLUGIN_EVENT_HANDLER f_player_http_event_handler_array[] =
{
    /* EVENT                                            HANDLER                                   */
    { EV_PLAYER_SESSION_CREATE_SUCCESS,                 HandlePlayerSessionCreateSuccess          },
    { EV_PLAYER_SESSION_CREATE_FAILURE,                 HandlePlayerSessionCreateFailure          },
    { EV_PLAYER_SESSION_DESTROY_SUCCESS,                HandlePlayerSessionDestroySuccess         },
    { EV_PLAYER_SESSION_DESTROY_FAILURE,                HandlePlayerSessionDestroyFailure         },
    { EV_PLAYER_PLAY_SUCCESS,                           HandlePlayerStreamPlaySuccess             },
    { EV_PLAYER_PLAY_FAILURE,                           HandlePlayerStreamPlayFailure             },
    { EV_PLAYER_STOP_SUCCESS,                           HandlePlayerStreamStopSuccess             },
    { EV_PLAYER_STOP_FAILURE,                           HandlePlayerStreamStopFailure             },
    { EV_PLAYER_SET_SPEED_SUCCESS,                      HandlePlayerSetSpeedSuccess               },
    { EV_PLAYER_SET_SPEED_FAILURE,                      HandlePlayerSetSpeedFailure               },
    { EV_PLAYER_SET_POSITION_SUCCESS,                   HandlePlayerSetPositionSuccess            },
    { EV_PLAYER_SET_POSITION_FAILURE,                   HandlePlayerSetPositionFailure            },
    { EV_PLAYER_STREAM_STATUS_CHANGE,                   HandlePlayerStreamStatusChange            },
    { EV_PLAYER_BUFFER_STATUS,                          HandlePlayerBufferStatus                  },
    { EV_PLAYER_PLUGIN_END,                             NULL                                      },
    /* NOTICE: MAKE SURE THIS EVENT MAPPING LIST ENDS WITH EVENT 'EV_PLAYER_PLUGIN_END'         */
};


/*****************************************************************************/
/*                      GLOBAL FUNCTIONS                                     */
/*****************************************************************************/
PLAYER_INSTANCE ENGAPIPlayerCreateInstance(_in_ void *user_data, _in_ PLAYER_CALLBACK clbk)
{
    PLAYER_OBJECT* player_obj_handle = NULL;
    PLAYER_INSTANCE player_instance = PLAYER_INSTANCE_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIPlayerCreateInstance"));

    if(user_data != NULL)
    {
        player_instance = CreatePlayerInstance(user_data);
        if (player_instance != PLAYER_INSTANCE_INVALID)
        {
            player_obj_handle = GetPlayerFromInstance(player_instance);
            if(player_obj_handle != NULL)
            {
                player_obj_handle->player_callback = clbk;
                player_obj_handle->player_state = PLAYER_STATE_INSTANTIATED;
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIPlayerCreateInstance: GetPlayerFromInstance returned NULL"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPlayerCreateInstance: GetPlayerFromInstance returned PLAYER_INSTANCE_INVALID"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerCreateInstance: user_data is NULL"));
    }
    EPGE_EXIT_DBG(("ENGAPIPlayerCreateInstance"));
    return player_instance;
}

STATUS ENGAPIPlayerSetSource(_in_ PLAYER_INSTANCE player_instance, _in_ SOURCE_DATA* source_data)
{
    PLAYER_OBJECT* player_obj_handle = NULL;
    STATUS status = ERROR;
    USHORT url_length = 0;

    EPGE_ENTRY_DBG(("ENGAPIPlayerSetSource"));
    if (source_data != NULL)
    {
        player_obj_handle = GetPlayerFromInstance(player_instance);
        if(player_obj_handle != NULL)
        {
            APIStrLen(source_data->data.url, &url_length);
            if ((source_data->type == PLAYER_SOURCE_TYPE_URL) && (url_length <= MEDIAPLAYER_MAX_URL_LENGTH))
            {
                status = SetURL(player_obj_handle, source_data);
                EPGE_DBG(("ENGAPIPlayerSetSource: SetURL returned status [0x%x]", status));
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIPlayerSetSource: Source type [%d] is not supported", source_data->type));
                status = ILLEGAL_PARAMETER;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPlayerSetSource: GetPlayerFromInstance returned NULL"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerSetSource: source_data is NULL"));
        status = ILLEGAL_PARAMETER;
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerSetSource"));
    return status;
}

STATUS ENGAPIPlayerSeek(_in_ PLAYER_INSTANCE player_instance, _in_ ULONG position, _in_ SEEK_POS seek_pos )
{
    STATUS status = ERROR;
    PLAYER_OBJECT* player_obj_handle = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerSeek"));

    player_obj_handle = GetPlayerFromInstance(player_instance);
    if(player_obj_handle != NULL)
    {
        if(IsPlaying(player_obj_handle) == TRUE)
        {
            status = APISetPosition(player_obj_handle->player_data.player_handle,
                        player_obj_handle->player_data.session_handle, position, seek_pos /* PLAYER_SEEK_SET */);
            EPGE_DBG(("ENGAPIPlayerSeek: APISetPosition returned status[0x%x]", status));
        }
        else
        {
            /* Player is not started, hence store the position use when started */
            player_obj_handle->seek_pos = position;
            EPGE_DBG(("ENGAPIPlayerSeek: player not in playing state hence position stored"));
        }
        EPGE_DBG(("ENGAPIPlayerSeek: Seek Position[%ld]", player_obj_handle->seek_pos));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerSeek: GetPlayerFromInstance returned NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerSeek"));
    return status;
}

/* Handle Play request after stop & session teardown */
STATUS ENGAPIPlayerPlay(_in_ PLAYER_INSTANCE player_instance, _in_ SHORT speed_num, USHORT speed_den)
{
    STATUS status = ERROR;
    PLAYER_OBJECT* player_obj_handle = NULL;

    SHORT cur_speed_num = 0;
    USHORT cur_speed_den = 0;

    EPGE_ENTRY_DBG(("ENGAPIPlayerPlay"));

    if (f_cache_player_obj.is_stop_inprogress == TRUE)
    {
        EPGE_DBG(("ENGAPIPlayerPlay: Stop is in progress - Wait"));
        player_obj_handle = GetPlayerFromInstance(player_instance);
        if (player_obj_handle != NULL)
        {
            player_obj_handle->player_data.speed_num = speed_num;
            player_obj_handle->player_data.speed_den = speed_den;
            player_obj_handle->seek_pos = 0;
            player_obj_handle->error_state = 0;
        }
        f_cache_player_obj.is_waiting_for_start = TRUE;
        status = OK;
    }
    else
    {
        player_obj_handle = GetPlayerFromInstance(player_instance);
        if (player_obj_handle != NULL)
        {
            player_obj_handle->player_data.speed_num = speed_num;
            player_obj_handle->player_data.speed_den = speed_den;

            /* Clear the previous error state before starting the playback */
            player_obj_handle->error_state = 0;

        EPGE_DBG(("ENGAPIPlayerPlay: player_obj_handle->player_state[%d]", player_obj_handle->player_state));
        if ((IsInstantiated(player_obj_handle) == TRUE) ||
            (IsDestroyed(player_obj_handle) == TRUE))
            {
                /* Start playback only if fresh start or if the previous session is
                   closed successfully */
                status = CreatePlayer(player_obj_handle);
                if (status == OK)
                {
                    if (IsLiveOrPlayback() == TRUE)
                    {
                        ENGAPIStreamStateStopDecoder();
                        player_obj_handle->is_waiting_for_decoder_stop = TRUE;
                        EPGE_DBG(("ENGAPIPlayerPlay: Live is going on - Wait for E_XPVR_NOTIFY_STOP_LIVE"));
                    }
                    else
                    {
                        status = CreatePlayerSession(player_obj_handle, FALSE);
                    }
                }
                /* Set the flag to indicate there is first set speed pending for playback
                   request when initiating playback */
                if ((player_obj_handle->player_state == PLAYER_STATE_CREATED) ||
                    (player_obj_handle->player_state == PLAYER_STATE_SESSION_CREATED))
                {
                    player_obj_handle->is_player_first_set_speed_pending = TRUE;
                }
            }
            else if (IsPlaying(player_obj_handle) == TRUE)
            {
                status = APIGetSpeed(player_obj_handle->player_data.player_handle,
                    player_obj_handle->player_data.session_handle,
                    &cur_speed_num, &cur_speed_den);

                if ((status == OK) && ((cur_speed_num != speed_num) || (cur_speed_den != speed_den)))
                    {
                        status = APISetSpeed(player_obj_handle->player_data.player_handle,
                            player_obj_handle->player_data.session_handle,
                            speed_num, speed_den, 0 /* Not Used */);
                        EPGE_DBG(("ENGAPIPlayerPlay: APISetSpeed returned status [0x%x]", status));
                    }
                    else
                    {
                        EPGE_DBG(("ENGAPIPlayerPlay: status [0x%x] Cur Speed [%d, %d] "
                        "New Speed [%d, %d]", status, cur_speed_num, cur_speed_den,
                        speed_num, speed_den));
                        /* Caching speed numerator and speed denominator if first set speed pending */
                        if (player_obj_handle->is_player_first_set_speed_pending == TRUE)
                        {
                            /* Set the flag to indicate there is a set speed update pending */
                            player_obj_handle->is_speed_update_pend = TRUE;
                            player_obj_handle->set_speed_num_pend = speed_num;
                            player_obj_handle->set_speed_den_pend = speed_den;
                        }
                    }
            }
            else
            {
                /* Playback request when playback is going on or when playback is
                   not closed completely cannot be accomadated as of today as we
                   need to implement the complete transition states.
                   While moving to the X37 interfaces for streaming playback, this
                   will be implemented by stream layer */
                EPGE_ERROR_DBG(("ENGAPIPlayerPlay: Invalid state to start play: "
                    "state[%d] ", player_obj_handle->player_state));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPlayerPlay: GetPlayerFromInstance returned NULL"));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIPlayerPlay"));
    return status;
}

STATUS ENGAPIPlayerStop(_in_ PLAYER_INSTANCE player_instance)
{
    PLAYER_OBJECT* player_obj_handle = NULL;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPlayerStop"));
    player_obj_handle = GetPlayerFromInstance(player_instance);
    if (NULL != player_obj_handle)
    {
        status = StopPlayback(player_obj_handle);
        EPGE_DBG(("ENGAPIPlayerStop: StopPlayback returned status [0x%x]", status));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerStop: Player object handle is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerStop"));
    return status;
}

void* ENGAPIPlayerGetUserData(_in_ PLAYER_INSTANCE player_instance)
{
    PLAYER_OBJECT *player_obj_handle = NULL;
    void          *user_data         = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerGetUserData"));
    player_obj_handle = GetPlayerFromInstance(player_instance);
    if (NULL != player_obj_handle)
    {
        user_data = player_obj_handle->user_data;
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerGetUserData"));
    return user_data;
}

APP_PLAYER_STATE ENGAPIPlayerGetState(_in_ PLAYER_INSTANCE player_instance)
{
    PLAYER_OBJECT* player_obj_handle = NULL;
    APP_PLAYER_STATE player_state = APP_PLAYER_STATE_ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPlayerGetState"));

    player_obj_handle = GetPlayerFromInstance(player_instance);
    if (player_obj_handle != NULL)
    {
        if (player_obj_handle->error_state != 0)
        {
            player_state = APP_PLAYER_STATE_ERROR;
        }
        else
        {
            switch (player_obj_handle->player_state)
            {
                case PLAYER_STATE_PLAYING:
                case PLAYER_STATE_SESSION_DESTROYED:
                case PLAYER_STATE_STOPPED:
                    player_state = APP_PLAYER_STATE_PLAYING;
                    break;
                case PLAYER_STATE_PAUSED:
                    player_state = APP_PLAYER_STATE_PAUSED;
                    break;
                case PLAYER_STATE_CONNECTING:
                    player_state = APP_PLAYER_STATE_CONNECTING;
                    break;
                case PLAYER_STATE_BUFFERING:
                    player_state = APP_PLAYER_STATE_BUFFERING;
                    break;
                case PLAYER_STATE_FINISHED:
                    player_state = APP_PLAYER_STATE_FINISHED;
                    break;
                case PLAYER_STATE_BEGINNING:
                    player_state = APP_PLAYER_STATE_PAUSED;
                    break;
                case PLAYER_STATE_INSTANTIATED:
                case PLAYER_STATE_CREATED:
                case PLAYER_STATE_PLAYER_DESTROYED:
                case PLAYER_STATE_SESSION_CREATED:
                    player_state = APP_PLAYER_STATE_STOPPED;
                    break;
                case PLAYER_STATE_ERROR:
                    player_state = APP_PLAYER_STATE_ERROR;
                    break;
                default:
                    EPGE_ERROR_DBG(("ENGAPIPlayerGetState: Unknown player_state[%d]", player_state));
                    break;
            }
        }
        EPGE_DBG(("ENGAPIPlayerGetState: player_state[%d]", player_state));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerGetState: GetPlayerFromInstance returned NULL"));
    }
    EPGE_EXIT_DBG(("ENGAPIPlayerGetState"));
    return player_state;
}

USHORT ENGAPIPlayerGetError(_in_ PLAYER_INSTANCE player_instance)
{
    USHORT error = NOT_OK;
    PLAYER_OBJECT* player_obj_handle = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerGetError"));

    player_obj_handle = GetPlayerFromInstance(player_instance);
    if (player_obj_handle != NULL)
    {
        error = player_obj_handle->error_state;
        EPGE_DBG(("ENGAPIPlayerGetError: error[%d]", error));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerGetPlayState: GetPlayerFromInstance returned NULL"));
    }
    EPGE_EXIT_DBG(("ENGAPIPlayerGetError"));
    return error;
}

STATUS ENGAPIPlayerGetPosition(_in_ PLAYER_INSTANCE player_instance, _out_ ULONG* position)
{
    STATUS status = ERROR;
    ULONG play_pos = 0;
    PLAYER_OBJECT* player_obj_handle = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerGetPosition"));
    if (position != NULL)
    {
        player_obj_handle = GetPlayerFromInstance(player_instance);
        if (player_obj_handle != NULL)
        {
            if (IsPlaying(player_obj_handle) == TRUE)
            {
                status = APIGetPosition(player_obj_handle->player_data.player_handle,
                    player_obj_handle->player_data.session_handle, &play_pos);
                EPGE_DBG(("ENGAPIPlayerGetPosition: APIGetPosition status [0x%x, ]play_pos[%ld]", status, play_pos));
                if(status == OK)
                {
                    *position = play_pos;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIPlayerGetPosition: Not Playing"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPlayerGetPosition: GetPlayerFromInstance returned NULL"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerGetPosition: position is NULL"));
        status = ILLEGAL_PARAMETER;
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerGetPosition"));
    return status;
}

STATUS ENGAPIPlayerGetDuration(_in_ PLAYER_INSTANCE player_instance, _out_ ULONG* duration)
{
    STATUS              status              = ERROR;
    PLAYER_OBJECT*      player_obj_handle   = NULL;
    PLAYER_PARAMETER    player_param        = { 0 };

    EPGE_ENTRY_DBG(("ENGAPIPlayerGetDuration"));

    player_obj_handle = GetPlayerFromInstance(player_instance);

    if ((NULL != player_obj_handle) && (NULL != duration))
    {
        if (TRUE == IsPlaying(player_obj_handle))
        {
            status = APIGetPlayerSessionParameter(player_obj_handle->player_data.player_handle,
                                player_obj_handle->player_data.session_handle,
                                PLAYER_PARAM_TYPE_CONTENT_DURATION,
                                &player_param);

            EPGE_DBG(("ENGAPIPlayerGetDuration: APIGetPlayerSessionParameter status[%d]", status));

            if (status == OK)
            {
                *duration = player_param.content_duration.duration;

                EPGE_DBG(("ENGAPIPlayerGetDuration: duration[%lu]", *duration));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPlayerGetDuration: Playback is not started"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerGetDuration: GetPlayerFromInstance returned NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerGetDuration"));

    return status;
}

void ENGAPIPlayerDestroy(_in_ PLAYER_INSTANCE player_instance)
{
    PLAYER_OBJECT* player_obj_handle = NULL;
    STATUS         status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPlayerDestroy"));

    player_obj_handle = GetPlayerFromInstance(player_instance);
    if (player_obj_handle != NULL)
    {
        player_obj_handle->destroy_player = TRUE;

        EPGE_DBG(("ENGAPIPlayerDestroy: player_obj_handle->player_state[%d] ", player_obj_handle->player_state));
        if (IsPlaying(player_obj_handle) == TRUE)
        {
            if (f_cache_player_obj.is_stop_inprogress == FALSE)
            {
                f_cache_player_obj.is_stop_inprogress = TRUE;

                status = APIStopPlay(player_obj_handle->player_data.player_handle,
                            player_obj_handle->player_data.session_handle);
                EPGE_DBG(("ENGAPIPlayerDestroy: APIStopPlay returned status [0x%x]", status));
                if(status != OK)
                {
#ifdef FEATURE_PCM_PLAYER_SUPPORT
                    PLAYERBASE_InformStatusChangesToMP(
                        player_obj_handle->player_http_session_info.player_http_handle_mp,
                        MEDIAPLAYER_STATE_PLAY_STOPPED );
#endif
                    DestroySession(player_obj_handle, FALSE);
                }
            }
            else
            {
                EPGE_DBG(("ENGAPIPlayerDestroy: In play state - but already stopped - cache and clear"));
            }

            EPGE_DBG(("ENGAPIPlayerDestroy: Stop Called now - Cache Object Updated"));
            CachePlayerObject(player_obj_handle);
            FreePlayerObject(player_obj_handle);

            ClearPlayerConfiguration();
        }
        else if(PLAYER_STATE_CREATED == player_obj_handle->player_state)
        {
            EPGE_DBG(("ENGAPIPlayerDestroy: PLAYER_STATE_CREATED - Waiting for live - destroy player"));
            player_obj_handle->is_waiting_for_decoder_stop = FALSE;
            DestroyPlayer(player_obj_handle, TRUE);
            /* No need to cache as it is sync call */
        }
        else if (PLAYER_STATE_SESSION_CREATED == player_obj_handle->player_state)
        {
            /* Back-up, Destroy only session and handle session success notification */
            EPGE_DBG(("ENGAPIPlayerDestroy: in PLAYER_STATE_SESSION_CREATED: Waiting for create success - Cache and proceed"));
            /* Also when EV_PLAYER_SESSION_CREATE_SUCCESS comes, ignore it */
            DestroySession(player_obj_handle, FALSE);
            CachePlayerObject(player_obj_handle);
            FreePlayerObject(player_obj_handle);
        }
        else if (PLAYER_STATE_SESSION_DESTROYED == player_obj_handle->player_state)
        {
            /* PLAYER_STATE_STOPPED - Need not be handled as once this
               state DestrySession will be called immediately and changes state
               to PLAYER_STATE_SESSION_DESTROYED synchronously
             */
            EPGE_DBG(("ENGAPIPlayerDestroy: in PLAYER_STATE_STOPPED: Waiting for session destroy - Cache and proceed"));
            CachePlayerObject(player_obj_handle);
            FreePlayerObject(player_obj_handle);
        }
        else
        {
            EPGE_DBG(("ENGAPIPlayerDestroy: Play not started - Player Instance freed"));
            FreePlayerObject(player_obj_handle);
        }
        f_cache_player_obj.is_waiting_for_start = FALSE;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerDestroy: GetPlayerFromInstance returned NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerDestroy"));
}

STATUS ENGAPIPlayerGetSpeed(_in_ PLAYER_INSTANCE player_instance, _out_ SHORT *num, _out_ USHORT *den)
{
    STATUS status = ERROR;
    PLAYER_OBJECT* player_obj_handle = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerGetSpeed"));

    player_obj_handle = GetPlayerFromInstance(player_instance);
    if (player_obj_handle != NULL)
    {
        if (IsPlaying(player_obj_handle) == TRUE)
        {
            status = APIGetSpeed(player_obj_handle->player_data.player_handle,
                    player_obj_handle->player_data.session_handle, num, den);
            EPGE_DBG(("ENGAPIPlayerGetSpeed: APIGetSpeed returned speed_num[%d]"
                ", speed_den[%d]", *num, *den));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIPlayerGetSpeed: Not Playing"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerGetSpeed: GetPlayerFromInstance returned NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerGetSpeed"));
    return status;
}

STATUS ENGAPIPlayerSetSessionParameter(_in_ PLAYER_INSTANCE player_instance,
    _in_ PLAYER_PARAMETER_TYPE param_type, _in_ PLAYER_PARAMETER *param)
{
    STATUS          status              = ERROR;
    PLAYER_OBJECT*  player_obj_handle   = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerSetSessionParameter"));

    player_obj_handle = GetPlayerFromInstance(player_instance);

    if (NULL != player_obj_handle)
    {
        EPGE_DBG(("ENGAPIPlayerSetSessionParameter: param_type[%d]", param_type));

        player_obj_handle->param_type    = param_type;
        player_obj_handle->param         = param;

        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerSetSessionParameter: GetPlayerFromInstance returned NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerSetSessionParameter"));

    return(status);
}

STATUS ENGAPIRegisterPlayercallback(_in_ PLAYER_INSTANCE player_instance, _in_ PLAYER_CALLBACK clbk)
{
    STATUS status = ERROR;
    PLAYER_OBJECT* player_obj_handle = NULL;

    player_obj_handle = GetPlayerFromInstance(player_instance);

    EPGE_DBG(("ENGAPIRegisterPlayercallback: player_instance [0X%X] clbk[%X] player_obj_handle[%p]",
            player_instance,
            clbk,
            player_obj_handle));

    if(player_obj_handle != NULL)
    {
        player_obj_handle->player_callback = clbk;
        status = OK;
    }

    return status;
}

void PLAYER_HandleStreamStopped(void)
{
    USHORT player_index = 0;

    EPGE_ENTRY_DBG(("PLAYER_HandleStreamStopped"));

    for(player_index = 0; player_index < EPGE_MAX_NO_PLAYER_OBJECTS; player_index++)
    {
        if (f_player_obj[player_index].is_waiting_for_decoder_stop == TRUE)
        {
            f_player_obj[player_index].is_waiting_for_decoder_stop = FALSE;
                EPGE_DBG(("PLAYER_HandleStreamStopped: CreatePlayerSession success for index [%d]", player_index));
            CreatePlayerSession(&f_player_obj[player_index], TRUE);
        }
    }
    EPGE_EXIT_DBG(("PLAYER_HandleStreamStopped"));
}

STATUS ENGAPIPlayerClearSessionParameter(_in_ PLAYER_INSTANCE player_instance)
{
    STATUS          status              = ERROR;
    PLAYER_OBJECT*  player_obj_handle   = NULL;

    EPGE_ENTRY_DBG(("ENGAPIPlayerClearSessionParameter"));

    player_obj_handle = GetPlayerFromInstance(player_instance);

    if (NULL != player_obj_handle)
    {
        /* Clearing the player session params */
        player_obj_handle->param_type    = 0;
        player_obj_handle->param         = NULL;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIPlayerClearSessionParameter: GetPlayerFromInstance returned NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIPlayerClearSessionParameter"));

    return(status);
}

/* These functions are added for MEDIA PLAYER Http play Support */
STATUS PLAYERHTTP_Play(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                       MEDIAPLAYER_START_PARAM *p_http_player_start_params )
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("[HTTP] PLAYERHTTP_Play()"));

    /* Player currently supports only one player instance. Check if there is an active
       player instance and destroy it. */
    if (f_player_obj[0].player_http_session_info.player_http_handle_mp !=
            INVALID_PLAYER_SESSION_HANDLE)
    {

        EPGE_DBG(("[HTTP] Active player instance exists. "
            "Subsequent play request with content_id [%s].", p_http_player_start_params->content_id ));
        /* ENGAPIPlayerDestroy() handles stopping of playback and destroying the player. */
        ENGAPIPlayerDestroy((PLAYER_INSTANCE)&f_player_obj[0]);
    }
    else
    {
        EPGE_DBG(("[HTTP] New play request with content_id [%s]", p_http_player_start_params->content_id ));
    }

    /* Start the playback. This play request would be handled asynchronously
       in case exisiting playback is pending for stop. */
    status = CreatePlayerForPlaybackRequest(http_player_MP_handle, p_http_player_start_params);

    return status;
}

STATUS PLAYERHTTP_Stop(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle )
{
    STATUS status = NOT_OK;
    PLAYER_OBJECT *player_object = NULL;

    player_object = FindPlayerObjectByMpHandle( http_player_MP_handle );

    if (player_object != NULL)
    {
        /* ENGAPIPlayerDestroy() handles stopping of playback and destroying the player
        as the current player needs to be destroyed for handling futher playback requests. */
        ENGAPIPlayerDestroy(player_object->player_http_session_info.player_http_instance_handle);
        status = OK;
    }
    return status;
}

STATUS PLAYERHTTP_SetSpeed(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                           ULONG new_speed )
{
    STATUS status = NOT_OK;
    SHORT numerator = 0;
    USHORT denominator = 0;
    PLAYER_OBJECT *player_object = NULL;

    player_object = FindPlayerObjectByMpHandle( http_player_MP_handle );

    if (player_object != NULL)
    {
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
            &numerator,
            &denominator,
            new_speed );
#endif

        status = ENGAPIPlayerPlay(
            player_object->player_http_session_info.player_http_instance_handle,
            numerator,
            denominator );
    }

    return status;

}

STATUS PLAYERHTTP_GetSpeed(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                           LONG *p_http_player_speed )
{
    STATUS status = NOT_OK;
    SHORT numerator = 0;
    USHORT denominator = 0;
    PLAYER_OBJECT *player_object = NULL;

    player_object = FindPlayerObjectByMpHandle( http_player_MP_handle );

    if (player_object != NULL)
    {
        status = ENGAPIPlayerGetSpeed(
            player_object->player_http_session_info.player_http_instance_handle,
            &numerator,
            &denominator );

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed(
            numerator,
            denominator,
            p_http_player_speed );
#endif
    }

    return status;

}

STATUS PLAYERHTTP_SetPosition(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                              UBYTE http_player_pos_whence,
                              ULONG http_player_pos_offset )
{
    STATUS status = NOT_OK;
    PLAYER_OBJECT *player_object = NULL;

    player_object = FindPlayerObjectByMpHandle( http_player_MP_handle );

    if (player_object != NULL)
    {
        status = ENGAPIPlayerSeek(
            player_object->player_http_session_info.player_http_instance_handle,
            http_player_pos_offset,
            http_player_pos_whence );
    }

    return status;
}

STATUS PLAYERHTTP_GetPosition(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                              ULONG *p_http_player_position )
{
    STATUS status = NOT_OK;
    PLAYER_OBJECT *player_object = NULL;

    player_object = FindPlayerObjectByMpHandle( http_player_MP_handle );

    if (player_object != NULL)
    {
        status = ENGAPIPlayerGetPosition(
            player_object->player_http_session_info.player_http_instance_handle,
            p_http_player_position );
    }

    return status;
}

STATUS PLAYERHTTP_GetDuration(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                              ULONG *p_http_asset_duration )
{
    STATUS status = NOT_OK;
    PLAYER_OBJECT *player_object = NULL;

    player_object = FindPlayerObjectByMpHandle( http_player_MP_handle );

    if (player_object != NULL)
    {
        status = ENGAPIPlayerGetDuration(
            player_object->player_http_session_info.player_http_instance_handle,
            p_http_asset_duration );
    }

    return status;
}

/*****************************************************************************/
/*                      STATIC FUNCTIONS                                     */
/*****************************************************************************/

static STATUS HandlePlayerSessionCreateSuccess(void *p_payload)
{
    STATUS              ret_status          = STATUS_CONTINUE;
    STATUS              status              = ERROR;
    USHORT              url_length          = 0;
    GENERIC_EVENT_REF   ev_ref              = {0};
    PLAYER_OBJECT*      player_obj_handle   = NULL;
    ULONG               fd_state            = PLAYER_CLEAR_MODE_DISABLE;
	PL_PLAYER_SESSION_CREATE_SUCCESS *payload = ( PL_PLAYER_SESSION_CREATE_SUCCESS * )p_payload;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);

    if (player_obj_handle != NULL)
    {
        if (PLAYER_STATE_SESSION_DESTROYED != player_obj_handle->player_state)
        {
            status = CLIENT_GetPlayerFDConfiguration(PLAYER_CLEARMODE_SUPPORT, &fd_state);

            EPGE_DBG(("HandlePlayerSessionCreateSuccess: CLIENT_GetPlayerFDConfiguration - status[%d] fd_state[%d]",
                status, fd_state));

            if(PLAYER_CLEAR_MODE_ENABLE == fd_state)
            {
                VIDEOGUARD_CaOverrideClearModePermission(TRUE);
            }

            APIStrLen(player_obj_handle->source.data.url, &url_length);

            /* API to set the player session parameters */
            UpdatePlayerSessionParams(player_obj_handle);

            /* APIStrLen includes '\0', hence subtract one */
            status = APIStartPlay(player_obj_handle->player_data.player_handle,
                            player_obj_handle->player_data.session_handle, ev_ref,
                            player_obj_handle->source.data.url, url_length - 1,
                            player_obj_handle->seek_pos, END_POSITION,
                            player_obj_handle->player_data.speed_num,
                            player_obj_handle->player_data.speed_den,
                            NULL);
            EPGE_DBG(("HandlePlayerSessionCreateSuccess: APIStartPlay returned status [0x%x]", status));
            if(status == OK)
            {
                /* Once the session is established, change the state to connecting
                   once the start play is successsfull */
                player_obj_handle->player_state = PLAYER_STATE_CONNECTING;
                UpdateStateToApp(player_obj_handle, PLAYER_UPDATE_STATE_CHANGE);
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                PLAYERBASE_InformStatusChangesToMP(
                    player_obj_handle->player_http_session_info.player_http_handle_mp,
                    MEDIAPLAYER_STATE_PLAY_STARTING );
#endif
            }
            else
            {
                UpdateErrorStatus(player_obj_handle, status);
                /* POSSIBLE ERRORS:
                 * 1. APIStartPlay():
                 *    - IP_CARRIER_NOT_PRESENT   --> NETWORK_ERROR
                 *    - IP_CONNECTIVITY_LOST     --> NETWORK_ERROR
                 *    - IP_PLAYER_MEMORY_ERROR   --> INTERNAL_ERROR
                 *    - FEATURE_NOT_SUPPORTED    --> INTERNAL_ERROR
                 */
                EPGE_ERROR_DBG(("[HTTP] APIStartPlay returned: %d", status ));

                /* Notify MP */
                switch( status )
                {
                case IP_CARRIER_NOT_PRESENT:
                case IP_CONNECTIVITY_LOST:
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                    PLAYERBASE_InformErrorsToMP(
                        player_obj_handle->player_http_session_info.player_http_handle_mp,
                        MEDIAPLAYER_ERR_REASON_NETWORK_ERROR,
                        0 );

#endif
                    break;
                default:
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                    PLAYERBASE_InformErrorsToMP(
                        player_obj_handle->player_http_session_info.player_http_handle_mp,
                        MEDIAPLAYER_ERR_REASON_UNKNOWN,
                        0 );
#endif
                    break;
                }

                DestroySession(player_obj_handle, TRUE);
            }
        }
        else
        {
            EPGE_DBG(("HandlePlayerSessionCreateSuccess: Already Session Destroy Triggered - No action"));
        }
        ret_status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSessionCreateSuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    return ret_status;
}

static STATUS HandlePlayerSessionCreateFailure(void *p_payload)
{
    STATUS ret_status =  STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_SESSION_CREATE_FAILURE *payload = ( PL_PLAYER_SESSION_CREATE_FAILURE * )p_payload;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        UpdateErrorStatus(player_obj_handle, payload->error_code);
        DestroyPlayer(player_obj_handle, TRUE);
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSessionCreateFailure: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformErrorsToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        MEDIAPLAYER_ERR_REMOTE_ERROR,
        payload->error_code );
#endif
    return ret_status;
}

static STATUS HandlePlayerStreamPlaySuccess(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    STATUS status = ERROR;
    PLAYER_OBJECT* player_obj_handle = NULL;
    XCONNECTION xconnection = 0;
    SERVICE_REF svc_ref = {0};
    SERVICE_STATUS svc_status = SS_NO_SERVICE_SELECTED;
    BOOLEAN video_plane_enabled = TRUE;
	PL_PLAYER_PLAY_SUCCESS *payload = ( PL_PLAYER_PLAY_SUCCESS * )p_payload;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        if (FALSE == f_cache_player_obj.is_stop_inprogress)
        {
            player_obj_handle->player_state = PLAYER_STATE_PLAYING;
            /*As this new Xconnection is created by core ,
            so engine needs to update the stream module with this new xconnection.*/
            status = APIGetXConnectionByType(&xconnection, XCONNTYPE_NETWORK_FILE_PLAYBACK);
            EPGE_DBG(("HandlePlayerStreamPlaySuccess: APIGetXConnectionByType() returned"
                " status [%d] and xconnection [%d]", status, xconnection));
            if (OK == status)
            {
                status = APICurrentServiceStatus(&svc_ref, &svc_status, xconnection);
                if (OK == status)
                {
                    status = ENGAPIStreamStateHandleHttpPlayback(xconnection, &svc_ref, TRUE);
                    EPGE_DBG(("HandlePlayerStreamPlaySuccess: ENGAPIStreamStateHandleHttpPlayback()"
                        " Return status = %u", status));
                }
                else
                {
                    EPGE_ERROR_DBG(("HandlePlayerStreamPlaySuccess: APICurrentServiceStatus failed, status[%d]", status));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("HandlePlayerStreamPlaySuccess: APIGetXConnectionByType failed, status[%d]", status));
            }

            /* If Application disables the video plane, what will happen?
            * Disabling of video plane is not available with HbbTV interface but
            * it might be possible with legacy interface. OR we can strict to enabling
            * video plane once the playback is started, once HTTP playback is integrated with CA or DRM,
            * then we might have a proper solution for this
            */
            ENGAPISystemGetVideoPlaneEnableStatus(&video_plane_enabled);
            if (FALSE == video_plane_enabled)
            {
                ENGAPISystemEnableVideoPlane(TRUE);
            }
            EPGE_DBG(("HandlePlayerStreamPlaySuccess: Invoking callback for player_state[%d]", player_obj_handle->player_state));
            UpdateStateToApp(player_obj_handle, PLAYER_UPDATE_STATE_CHANGE);
        }
        else
        {
            EPGE_DBG(("HandlePlayerStreamPlaySuccess: No action, stop called before getting play notification"));
        }
        ret_status = OK;

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        player_obj_handle->player_http_session_info.is_starting_pb_on_existing_player = FALSE;

        PLAYERBASE_InformStatusChangesToMP(
            player_obj_handle->player_http_session_info.player_http_handle_mp,
            MEDIAPLAYER_STATE_PLAY_STARTED );
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerStreamPlaySuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    return ret_status;
}

static STATUS HandlePlayerStreamPlayFailure(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_PLAY_FAILURE *payload = ( PL_PLAYER_PLAY_FAILURE * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        if (TRUE == f_cache_player_obj.is_stop_inprogress)
        {
            EPGE_DBG(("HandlePlayerStreamPlayFailure: No action, stop called before getting play notification"));
        }
        else
        {
            UpdateErrorStatus(player_obj_handle, payload->error_code);
            StopPlayback(player_obj_handle);
        }

        ret_status = OK;

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        player_obj_handle->player_http_session_info.is_starting_pb_on_existing_player = FALSE;

        PLAYERBASE_InformErrorsToMP(
            player_obj_handle->player_http_session_info.player_http_handle_mp,
            MEDIAPLAYER_ERR_REMOTE_ERROR,
            payload->error_code );
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerStreamPlayFailure: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    return ret_status;
}

static STATUS HandlePlayerStreamStatusChange(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    STATUS status = ERROR;
    USHORT stream_status = 0;
    PLAYER_OBJECT* player_obj_handle = NULL;
    USHORT player_error = 0;
    PLAYER_STATE stream_play_state = PLAYER_STATE_NONE;
	PL_PLAYER_STREAM_STATUS_CHANGE *payload = ( PL_PLAYER_STREAM_STATUS_CHANGE * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        if (FALSE == f_cache_player_obj.is_stop_inprogress)
        {
            stream_status = (USHORT)payload->stream_status;
            EPGE_DBG(("HandlePlayerStreamStatusChange: stream_status[%d]", stream_status));

            stream_play_state = ConvertStreamStatusToPlayerState(stream_status);
            if (stream_play_state == PLAYER_STATE_ERROR)
            {
                /* On stream error, get the error status from CORE and update
                   the cache */
                status = APIGetPlayerError(player_obj_handle->player_data.player_handle,
                    player_obj_handle->player_data.session_handle, &player_error);

                EPGE_DBG(("HandlePlayerStreamStatusChange: APIGetPlayerError returned status [0x%x], player_error[%d]", status, player_error));

                UpdateErrorStatus(player_obj_handle, player_error);

                f_cache_player_obj.is_stop_inprogress = TRUE;
                EPGE_DBG(("HandlePlayerStreamStatusChange: Error - Stop initiated - Waiting"));

                /* On stream error, stop the playback and destroy the sessoion */
                status = APIStopPlay(player_obj_handle->player_data.player_handle,
                    player_obj_handle->player_data.session_handle);
                if(status != OK)
                {
                    UpdateErrorStatus(player_obj_handle, status);
                    DestroySession(player_obj_handle, TRUE);
                }
            }
            else
            {
                player_obj_handle->player_state = stream_play_state;
                UpdateStateToApp(player_obj_handle, PLAYER_UPDATE_STATE_CHANGE);
            }
        }
        else
        {
            EPGE_DBG(("HandlePlayerStreamStatusChange: No action, stop called before getting play notification"));
        }
        ret_status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerStreamStatusChange: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformStreamStateToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        payload->stream_status );
#endif
    return ret_status;
}

static STATUS HandlePlayerStreamStopSuccess(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_STOP_SUCCESS *payload = ( PL_PLAYER_STOP_SUCCESS * )p_payload ;

    EPGE_DBG(("HandlePlayerStreamStopSuccess: Handle[%d:%d]", payload->player_handle, payload->session_handle));
    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        player_obj_handle->player_state = PLAYER_STATE_STOPPED;
#ifdef FEATURE_PCM_PLAYER_SUPPORT
        PLAYERBASE_InformStatusChangesToMP(
                player_obj_handle->player_http_session_info.player_http_handle_mp,
                MEDIAPLAYER_STATE_PLAY_STOPPED );
#endif
        DestroySession(player_obj_handle, TRUE);
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerStreamStopSuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }

    return ret_status;
}

static STATUS HandlePlayerStreamStopFailure(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_STOP_FAILURE *payload = ( PL_PLAYER_STOP_FAILURE * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        /* If application explicitly asks to stop(), do not update the error
           state, destroy the session and player */
        /*UpdateErrorStatus(player_obj_handle, payload->error_code);*/
        DestroySession(player_obj_handle, TRUE);
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerStreamStopSuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformErrorsToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        MEDIAPLAYER_ERR_REMOTE_ERROR,
        payload->error_code );
#endif
    return ret_status;
}

static STATUS HandlePlayerSetSpeedSuccess(void *p_payload)
{
    STATUS                  ret_status          = STATUS_CONTINUE;
    STATUS                  status              = ERROR;
    PLAYER_OBJECT*          player_obj_handle   = NULL;
    PLAYER_STREAM_STATUS    stream_status       = STREAM_NOT_STARTED;
    PLAYER_UPDATE           player_update       = PLAYER_UPDATE_MAX;
	PL_PLAYER_SET_SPEED_SUCCESS *payload = ( PL_PLAYER_SET_SPEED_SUCCESS * )p_payload ;
    SHORT numerator = 0;
    USHORT denominator = 0;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    LONG new_speed = 0;
#endif

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        /* To check if stream state change notification will come for all speed changes, if yes, the
           notification here and state change is not required */
        status = APIGetPlayerStreamStatus (player_obj_handle->player_data.player_handle,
                            player_obj_handle->player_data.session_handle, &stream_status);
        EPGE_DBG(("HandlePlayerSetSpeedSuccess: APIGetPlayerStreamStatus, status[%d] stream_status[%d]",
            status, stream_status));

        /* 1x to pause             - Paused
         * pause to 1x             - Playing
         * 1x to 2x and vice versa - SpeedChange
         * Simlar notifications applicable for 1x to 4x & its viceversa, 2x to 4x & its vice versa
         * 2x to pause             - Paused
         * pause to 2x             - Playing
         * similar notification applicable for 4x to pause & its vice versa
         */
        if (status == OK)
        {
            if (stream_status == STREAM_PAUSED)
            {
                player_obj_handle->player_state = PLAYER_STATE_PAUSED;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                PLAYERBASE_InformStatusChangesToMP(
                    player_obj_handle->player_http_session_info.player_http_handle_mp,
                    MEDIAPLAYER_STATE_PAUSE );
#endif
                player_update = PLAYER_UPDATE_STATE_CHANGE;
            }
            else if (stream_status == STREAM_PLAY || stream_status == STREAM_FF || stream_status == STREAM_REWIND)
            {
                if (player_obj_handle->player_state == PLAYER_STATE_PLAYING)
                {
                    player_update = PLAYER_UPDATE_SPEED_CHANGE;
                }
                else if(player_obj_handle->player_state == PLAYER_STATE_PAUSED)
                {
                    player_obj_handle->player_state = PLAYER_STATE_PLAYING;
                    player_update = PLAYER_UPDATE_STATE_CHANGE;
                }
            }

            EPGE_DBG(("HandlePlayerSetSpeedSuccess: player_update[%d] player_state[%d]",
                player_update, player_obj_handle->player_state));

            if (PLAYER_UPDATE_MAX != player_update)
            {
                UpdateStateToApp(player_obj_handle, player_update);
            }
                APIGetSpeed(
                    player_obj_handle->player_data.player_handle,
                    player_obj_handle->player_data.session_handle,
                    &numerator,
                    &denominator );
            /* Set speed with cached speed if first set speed and update is pending */
            if (player_obj_handle->is_player_first_set_speed_pending == TRUE)
            {
                /* Reseting the flag on first set speed success notification */
                player_obj_handle->is_player_first_set_speed_pending = FALSE;
                if ((player_obj_handle->is_speed_update_pend == TRUE) &&
                       ((numerator != player_obj_handle->set_speed_num_pend) ||
                        (denominator != player_obj_handle->set_speed_den_pend)))
                {
                    /* Reset flag to indicate there is no speed update pending anymore */
                    player_obj_handle->is_speed_update_pend = FALSE;
                    status = APISetSpeed(player_obj_handle->player_data.player_handle,
                                player_obj_handle->player_data.session_handle,
                                player_obj_handle->set_speed_num_pend,
                                player_obj_handle->set_speed_den_pend, 0 /* Not Used */);
                    EPGE_DBG(("HandlePlayerSetSpeedSuccess: APISetSpeed returned status [0x%x]", status));
                }
            }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed(
                    numerator,
                    denominator,
                    &new_speed );

                PLAYERBASE_InformSpeedChangesToMP(
                    player_obj_handle->player_http_session_info.player_http_handle_mp,
                    new_speed );
#endif
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSetSpeedSuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    return ret_status;
}

static STATUS HandlePlayerSetSpeedFailure(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_SET_SPEED_FAILURE *payload = ( PL_PLAYER_SET_SPEED_FAILURE * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        /* Should we need to stop the playback or the playback will be stopped automatically?
           will it be notified as part of stream state change if stopped?
           does application needs to know about this failure? how?
         */
        ret_status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSetSpeedFailure: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformErrorsToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        MEDIAPLAYER_ERR_REMOTE_ERROR,
        payload->error_code );
#endif
    return ret_status;
}

static STATUS HandlePlayerSetPositionSuccess(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
    ULONG new_position = 0;
	PL_PLAYER_SET_POSITION_SUCCESS *payload = ( PL_PLAYER_SET_POSITION_SUCCESS * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;

        EPGE_DBG(("HandlePlayerSetPositionSuccess: Invoking callback for position update"));

        UpdateStateToApp(player_obj_handle, PLAYER_UPDATE_POS_CHANGE);
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSetPositionSuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    ret_status = APIGetPosition(
        payload->player_handle,
        payload->session_handle,
        &new_position );
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformPositionChangesToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        MEDIAPLAYER_POSITION_BOF,
        new_position );
#endif
    return ret_status;
}

static STATUS HandlePlayerSetPositionFailure(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_SET_POSITION_FAILURE *payload = ( PL_PLAYER_SET_POSITION_FAILURE * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle((ULONG)(PL_PLAYER_SET_POSITION_SUCCESS*)payload->player_handle,
                        (ULONG)(PL_PLAYER_SET_POSITION_SUCCESS*)payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        /* Should we need to stop the playback or the playback will be stopped automatically?
               will it be notified as part of stream state change if stopped?
               does application needs to know about this failure? how?
             */
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSetPositionFailure: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformErrorsToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        MEDIAPLAYER_ERR_REMOTE_ERROR,
        payload->error_code );
#endif
    return ret_status;
}

static STATUS HandlePlayerBufferStatus(void *p_payload)
{
    PLAYER_OBJECT* player_obj_handle = NULL;
    STATUS ret_status = STATUS_CONTINUE;
    BOOLEAN update_state_msg_req = FALSE;
	PL_PLAYER_BUFFER_STATUS *payload = ( PL_PLAYER_BUFFER_STATUS * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (NULL != player_obj_handle)
    {
        ret_status = OK;
        EPGE_DBG(("HandlePlayerBufferStatus: buffer_status[%d] player_state[%d]",
            payload->buffer_status, player_obj_handle->player_state));

        if (BUFFER_UNDERFLOW == payload->buffer_status)
        {
            if ((PLAYER_STATE_CONNECTING == player_obj_handle->player_state)
                || (PLAYER_STATE_PLAYING == player_obj_handle->player_state))
            {
                player_obj_handle->player_state = PLAYER_STATE_BUFFERING;
                update_state_msg_req = TRUE;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                PLAYERBASE_InformStatusChangesToMP(
                    player_obj_handle->player_http_session_info.player_http_handle_mp,
                    MEDIAPLAYER_STATE_BUFFERING );
#endif
            }
        }
        else if (BUFFER_UNDERFLOW_RECOVERED == payload->buffer_status)
        {
            if (PLAYER_STATE_BUFFERING == player_obj_handle->player_state)
            {
                player_obj_handle->player_state = PLAYER_STATE_PLAYING;
                update_state_msg_req = TRUE;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
                PLAYERBASE_InformStatusChangesToMP(
                    player_obj_handle->player_http_session_info.player_http_handle_mp,
                    MEDIAPLAYER_STATE_PLAY_STARTED );
#endif
            }
        }
        else
        {
            EPGE_DBG(("HandlePlayerBufferStatus: Unknown buffer status[%d]", payload->buffer_status));
        }

        if (TRUE == update_state_msg_req)
        {
            EPGE_DBG(("HandlePlayerBufferStatus: Invoking callback for player_state[%d]", player_obj_handle->player_state));
            UpdateStateToApp(player_obj_handle, PLAYER_UPDATE_STATE_CHANGE);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerBufferStatus: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    return ret_status;
}

static STATUS HandlePlayerSessionDestroySuccess(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_SESSION_DESTROY_SUCCESS *payload = ( PL_PLAYER_SESSION_DESTROY_SUCCESS * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        DestroyPlayer(player_obj_handle, TRUE);
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSessionDestroySuccess: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
    return ret_status;

}

static STATUS HandlePlayerSessionDestroyFailure(void *p_payload)
{
    STATUS ret_status = STATUS_CONTINUE;
    PLAYER_OBJECT* player_obj_handle = NULL;
	PL_PLAYER_SESSION_DESTROY_FAILURE *payload = ( PL_PLAYER_SESSION_DESTROY_FAILURE * )p_payload ;

    player_obj_handle = GetPlayerObjHandleFromSessionHandle(payload->player_handle, payload->session_handle);
    if (player_obj_handle != NULL)
    {
        ret_status = OK;
        DestroyPlayer(player_obj_handle, TRUE);
    }
    else
    {
        EPGE_ERROR_DBG(("HandlePlayerSessionDestroyFailure: GetPlayerObjHandleFromSessionHandle returned NULL"));
    }
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    PLAYERBASE_InformErrorsToMP(
        player_obj_handle->player_http_session_info.player_http_handle_mp,
        MEDIAPLAYER_ERR_REMOTE_ERROR,
        payload->error_code );
#endif
    return ret_status;
}

/*****************************************************************************/
/*                      HELPER FUNCTIONS                                     */
/*****************************************************************************/
static PLAYER_STATE ConvertStreamStatusToPlayerState(PLAYER_STREAM_STATUS stream_status)
{
    PLAYER_STATE player_state = PLAYER_STATE_NONE;
    switch(stream_status)
    {
        case STREAM_NOT_STARTED:
            player_state = PLAYER_STATE_CREATED;
            break;

        case STREAM_PLAY:
        case STREAM_FF:
        case STREAM_REWIND:
            player_state = PLAYER_STATE_PLAYING;
            break;

        case STREAM_REACHED_START: /* Check whether it will be in pause state? if yes, will it be notified? */
            player_state = PLAYER_STATE_BEGINNING;
            break;

        case STREAM_PAUSED:
            player_state = PLAYER_STATE_PAUSED;
            break;

        case STREAM_STOPPED:
            player_state = PLAYER_STATE_STOPPED;
            break;

        case STREAM_REACHED_END:
            player_state = PLAYER_STATE_FINISHED;
            break;

        case STREAM_ERROR:
            player_state = PLAYER_STATE_ERROR;
            break;

        default:
            break;
    }
    return player_state;
}

static STATUS StopPlayback(PLAYER_OBJECT *player_obj_handle)
{
    STATUS status = ERROR;

    if ((IsPlaying(player_obj_handle) == TRUE) && (FALSE == f_cache_player_obj.is_stop_inprogress))
    {
        f_cache_player_obj.is_stop_inprogress = TRUE;
        status = APIStopPlay(player_obj_handle->player_data.player_handle,
                            player_obj_handle->player_data.session_handle);
        EPGE_DBG(("StopPlayback: APIStopPlay returned status [0x%x]", status));
        if(status != OK)
        {
            UpdateErrorStatus(player_obj_handle, status);
            DestroySession(player_obj_handle, FALSE);
        }

        ClearPlayerConfiguration();
    }
    else
    {
        EPGE_DBG(("StopPlayback: Invalid Playing state to stop[%d] is_stop_inprogress[%d]",
            player_obj_handle->player_state, f_cache_player_obj.is_stop_inprogress));
        status = OK;
    }

    return(status);
}

static STATUS SetURL(PLAYER_OBJECT *player_obj_handle, SOURCE_DATA *source_data)
{
    STATUS status = ERROR;
    USHORT url_length = 0;
    BOOLEAN are_strings_same = FALSE;

    /*KRS - To be handled at the end*/
    /* Playback needs to be stopped when setSource is called while playback is going on */
    StopPlayback(player_obj_handle);

    if (source_data->data.url != NULL)
    {
        EPGE_DBG(("SetURL: URL[%s]", source_data->data.url));
        APIStrCmp(player_obj_handle->source.data.url, source_data->data.url, &are_strings_same);
        if (FALSE == are_strings_same)
        {
            EPGE_DBG(("SetURL: Called for new URL"));

            /* Clear the old URL if present */
            if (player_obj_handle->source.data.url != NULL)
            {
                APIFree(player_obj_handle->source.data.url);
                player_obj_handle->source.data.url = NULL;
            }

            APIStrLen(source_data->data.url, &url_length);
            player_obj_handle->source.data.url = (UBYTE*)APIMalloc(url_length);
            if (player_obj_handle->source.data.url != NULL)
            {
                status = APIStrCpy(player_obj_handle->source.data.url, source_data->data.url);
                if(status != OK)
                {
                    APIFree(player_obj_handle->source.data.url);
                    player_obj_handle->source.data.url = NULL;
                    EPGE_ERROR_DBG(("SetURL: APIStrCpy: status [0x%x]", status));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("SetURL: APIMalloc returned NULL"));
            }
        }
        else
        {
            EPGE_DBG(("SetURL: Called for same URL"));
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SetURL: URL is NULL"));
        status = ILLEGAL_PARAMETER;
    }
    return status;
}

static PLAYER_INSTANCE CreatePlayerInstance(void *user_data)
{
    SHORT obj_index = -1;
    SHORT first_free_index = -1;
    PLAYER_INSTANCE player_instance = PLAYER_INSTANCE_INVALID;

    EPGE_DBG(("CreatePlayerInstance: user_data[0x%x]", user_data));
    for (obj_index = 0; obj_index < EPGE_MAX_NO_PLAYER_OBJECTS; obj_index++)
    {
        EPGE_DBG(("CreatePlayerInstance: f_player_obj[%d].user_data[0x%x]", obj_index, f_player_obj[obj_index].user_data));
        if (f_player_obj[obj_index].user_data == user_data)
        {
            first_free_index = -1;
            break;
        }
        if ((first_free_index == -1) && (f_player_obj[obj_index].user_data == NULL))
        {
            first_free_index = obj_index;
        }
        }

    if (first_free_index != -1)
    {
        f_player_obj[first_free_index].user_data = user_data;
        player_instance = ((PLAYER_INSTANCE)&f_player_obj[first_free_index]);
    }
    else if (obj_index == EPGE_MAX_NO_PLAYER_OBJECTS)
    {
        EPGE_ERROR_DBG(("CreatePlayerInstance: No Free Slots Available"));
    }
    else
    {
        EPGE_ERROR_DBG(("CreatePlayerInstance: Create instance is called for "
            "same user data, player cannot be created "));
    }

    return player_instance;
}

static STATUS CreatePlayerSession(PLAYER_OBJECT* player_obj_handle, BOOLEAN is_notify)
{
    STATUS status = ERROR;

    status = APICreatePlayerSessionEx(player_obj_handle->player_data.player_handle,
                    &player_obj_handle->player_data.session_handle);
    if(status == OK)
    {
        status = APIStartPlayerSession(player_obj_handle->player_data.player_handle,
                player_obj_handle->player_data.session_handle);
        EPGE_DBG(("CreatePlayerSession: APIStartPlayerSession: Session Handle[%d] - returned status [0x%x]",
            player_obj_handle->player_data.session_handle, status));
        if(status != OK)
        {
            UpdateErrorStatus(player_obj_handle, status);
            DestroySession(player_obj_handle, is_notify);
        }
        else
        {
            player_obj_handle->player_state = PLAYER_STATE_SESSION_CREATED;
        }
    }
    else
    {
        UpdateErrorStatus(player_obj_handle, status);
        DestroyPlayer(player_obj_handle, is_notify);
    }
    return status;
}

static PLAYER_OBJECT* GetPlayerFromInstance(PLAYER_INSTANCE player_instance)
{
    PLAYER_OBJECT* player_obj_handle = NULL;

    if (player_instance != PLAYER_INSTANCE_INVALID)
    {
        player_obj_handle = (PLAYER_OBJECT*)player_instance;
    }
    else
    {
        EPGE_ERROR_DBG(("GetPlayerFromInstance: PLAYER_INSTANCE_INVALID"));
    }
    EPGE_DBG(("GetPlayerFromInstance: player_obj_handle[%p]", player_obj_handle));
    return player_obj_handle;
}

static PLAYER_OBJECT* GetPlayerObjHandleFromSessionHandle(ULONG player_handle, ULONG session_handle)
{
    PLAYER_OBJECT* player_object = NULL;
    USHORT player_index          = 0;
    BOOLEAN is_found             = FALSE;

    for (player_index = 0; player_index < EPGE_MAX_NO_PLAYER_OBJECTS; player_index++)
    {
        if ((player_handle == f_player_obj[player_index].player_data.player_handle) &&
            (session_handle == f_player_obj[player_index].player_data.session_handle))
        {
            player_object = &f_player_obj[player_index];
            is_found = TRUE;
            break;
        }
    }
    /* Checking for cached player obj if it is not found */
    if (is_found == FALSE)
    {
        if ((player_handle == f_cache_player_obj.cache_player_obj.player_data.player_handle) &&
            (session_handle == f_cache_player_obj.cache_player_obj.player_data.session_handle))
        {
            EPGE_DBG(("GetPlayerObjHandleFromSessionHandle: Cached Object retured"));
            player_object = &f_cache_player_obj.cache_player_obj;
        }

    }

    EPGE_DBG(("GetPlayerObjHandleFromSessionHandle: player_object[%p], player_index[%d]", player_object, player_index));
    return player_object;
}

/* Default Player to be decided in client configuration */
static STATUS GetPlayerType(const UBYTE* url, PLAYER_TYPE* player_type)
{
    STATUS status = ERROR;
    UBYTE protocol[PROTOCOL_LENGTH + 1] = "\0";
    UBYTE local_host[HTTP_LOCAL_HOST_LENGTH +1] = "\0";

    if (url != NULL)
    {
        APIStrnCpy(local_host, url, HTTP_LOCAL_HOST_LENGTH+1);
        local_host[HTTP_LOCAL_HOST_LENGTH] = '\0';
        if (strcmp((char*)local_host, HTTP_LOCAL_HOST_IDENTIFIDER) == 0)
        {
            *player_type = HTTP_LO_PLAYER;
            status = OK;
        }
        else
        {
            APIStrnCpy(protocol, url, PROTOCOL_LENGTH + 1);
            protocol[PROTOCOL_LENGTH] = '\0';
            if (strcmp((char*)protocol, PROTOCOL_HTTP) == 0)
            {
                *player_type = HTTP_PLAYER;
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("GetPlayerType: Protocol not supported"));
                status = ILLEGAL_FEATURE;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetPlayerType: url is NULL"));
        status = ILLEGAL_PARAMETER;
    }
    EPGE_DBG(("GetPlayerType: player_type[%d]", *player_type));
    return status;
}

static BOOLEAN IsPlaying(PLAYER_OBJECT* player_obj_handle)
{
    BOOLEAN is_playing = FALSE;

    if ((player_obj_handle->player_state == PLAYER_STATE_PLAYING) ||
        (player_obj_handle->player_state == PLAYER_STATE_PAUSED) ||
        (player_obj_handle->player_state == PLAYER_STATE_FINISHED) ||
        (player_obj_handle->player_state == PLAYER_STATE_BEGINNING) ||
        (player_obj_handle->player_state == PLAYER_STATE_CONNECTING) ||
        (player_obj_handle->player_state == PLAYER_STATE_BUFFERING))
    {
        is_playing = TRUE;
    }
    EPGE_DBG(("IsPlaying: player_state[%d], is_playing[%d]",
        player_obj_handle->player_state, is_playing));
    return is_playing;
}

static BOOLEAN IsDestroyed(PLAYER_OBJECT* player_obj_handle)
{
    BOOLEAN is_destroyed = FALSE;

    if (player_obj_handle->player_state == PLAYER_STATE_PLAYER_DESTROYED)
    {
        is_destroyed = TRUE;
    }
    EPGE_DBG(("IsDestroyed: player_state[%d], is_destroyed[%d]", player_obj_handle->player_state, is_destroyed));
    return is_destroyed;
}

static BOOLEAN IsInstantiated(PLAYER_OBJECT* player_obj_handle)
{
    BOOLEAN is_instantiated = FALSE;

    if (player_obj_handle->player_state == PLAYER_STATE_INSTANTIATED)
    {
        is_instantiated = TRUE;
    }
    EPGE_DBG(("IsInstantiated: player_state[%d], is_instantiated[%d]", player_obj_handle->player_state, is_instantiated));
    return is_instantiated;
}

static void DestroySession(PLAYER_OBJECT* player_obj_handle, BOOLEAN is_notify)
{
    STATUS status = ERROR;

    EPGE_DBG(("DestroySession: player_obj_handle[%p] ", player_obj_handle));

    EPGE_DBG(("DestroySession: Handle[%d:%d]", player_obj_handle->player_data.player_handle,
        player_obj_handle->player_data.session_handle));

    status = APIDestroyPlayerSession(player_obj_handle->player_data.player_handle,
                                player_obj_handle->player_data.session_handle);
    if (status == OK)
    {
        /* Change state to destroy sesion and wait for success or fail event */
        player_obj_handle->player_state = PLAYER_STATE_SESSION_DESTROYED;
    }
    else
    {
        UpdateErrorStatus(player_obj_handle, status);
        DestroyPlayer(player_obj_handle, is_notify);
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        PLAYERBASE_InformErrorsToMP(
            player_obj_handle->player_http_session_info.player_http_handle_mp,
            MEDIAPLAYER_ERR_REASON_UNKNOWN,
            0 );
#endif
    }
}

static void UpdateErrorStatus(PLAYER_OBJECT* player_obj_handle, USHORT error)
{
    /* For a session (play), a single error will result in destroying the
       complete session and player. So the first error has to be
       stored and subsequent errors while destroying session and player
       should not be stored */
    if (0 == player_obj_handle->error_state)
    {
        player_obj_handle->error_state = error;
        EPGE_DBG(("UpdateErrorStatus: error_state[%d]", player_obj_handle->error_state));
    }
}

static BOOLEAN IsBackgroundPlayerObject(PLAYER_OBJECT* player_obj_handle)
{
    BOOLEAN is_background_player = FALSE;

    if (player_obj_handle == &f_cache_player_obj.cache_player_obj)
    {
        EPGE_DBG(("IsBackgroundPlayerObject: Yes, it is background Player"));
        is_background_player = TRUE;
    }

    return is_background_player;
}

static void DestroyPlayer(PLAYER_OBJECT* player_obj_handle, BOOLEAN is_notify)
{
    STATUS status = ERROR;
    PLAYER_OBJECT* player_obj_handle_new = NULL;
#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
    MEDIAPLAYER_SESSION_HANDLE curr_mp_session_handle = player_obj_handle->player_http_session_info.player_http_handle_mp;
#endif

    APIDestroyPlayer(player_obj_handle->player_data.player_handle);

    /*  This order of de-registration shall be maintained.
        First de-register PlayerInstance and then EventHandlerSet. */
    PLAYERBASE_RegisterPlayerInstanceHandleForPluginType(
        PLAYER_BASE_PLUGIN_TYPE_HTTP_PLAYER,
        INVALID_PLAYER_CLIENT_HANDLE );

    PLAYERBASE_RegisterEventHandlerSet(
        PLAYER_BASE_PLUGIN_TYPE_HTTP_PLAYER,
        NULL );

    player_obj_handle->player_http_session_info.player_http_instance_handle = PLAYER_INSTANCE_INVALID;

    /* Change state to destroy sesion and wait for success or fail event */
    player_obj_handle->player_state = PLAYER_STATE_PLAYER_DESTROYED;
    /* Reset the flag to indicate there is no first set speed and update pending anymore */
    player_obj_handle->is_player_first_set_speed_pending = FALSE;
    player_obj_handle->is_speed_update_pend = FALSE;
    if (player_obj_handle->destroy_player == TRUE)
    {
        if ((f_cache_player_obj.is_waiting_for_start == FALSE) ||
            (TRUE == IsBackgroundPlayerObject(player_obj_handle)))
        {
            FreePlayerObject(player_obj_handle);
        }
        else
        {
            player_obj_handle->player_data.player_handle = 0;
            player_obj_handle->player_data.session_handle = 0;
            EPGE_DBG(("DestroyPlayer: Waiting for start on the same player - ENGAPIPlayerDestroy NOT called"));
        }
    }
    else
    {
        FreePlayerData(player_obj_handle);
        if ((is_notify == TRUE) && (FALSE == f_cache_player_obj.is_waiting_for_start))
        {
            /* Play -> Src -> Play ==> Notification for the old stop
               success/failure has to be skipped */
            UpdateStateToApp(player_obj_handle, PLAYER_UPDATE_STATE_CHANGE);
        }
    }

    /* Reset the flag to indicate there is no stop in progress anymore */
    f_cache_player_obj.is_stop_inprogress = FALSE;
    if (f_cache_player_obj.is_waiting_for_start == TRUE)
    {
        player_obj_handle_new = &f_player_obj[0];
        EPGE_DBG(("DestroyPlayer: Waiting playback is starting now"));
        status = CreatePlayer(player_obj_handle_new);
        if(status == OK)
        {
            if (IsLiveOrPlayback() == TRUE)
            {
                ENGAPIStreamStateStopDecoder();
                player_obj_handle_new->is_waiting_for_decoder_stop = TRUE;
                EPGE_DBG(("DestroyPlayer: Live is going on - Wait for E_XPVR_NOTIFY_STOP_LIVE - Worst case!!!"));
            }
            else
            {
                status = CreatePlayerSession(player_obj_handle_new, FALSE);
                EPGE_DBG(("DestroyPlayer: No Live - Create session for waiting playback"));
            }
        }

        f_cache_player_obj.is_waiting_for_start = FALSE;
    }
    else
    {
        EPGE_DBG(("DestroyPlayer: Player not waiting to start - end"));

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        /*  Notify Mediaplayer that playback is stopped.
            MEDIAPLAYER_STATE_PLAY_STOPPED shall be notified only after the player is destroyed,
            so that Mediaplayer can start the next play request. Otherwise subsequent player creation may fail.

            In play->play case, we need to supress this message. */
        PLAYERBASE_InformStatusChangesToMP( curr_mp_session_handle, MEDIAPLAYER_STATE_PLAY_STOPPED );
#endif /* ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */
    }
}

static void UpdateStateToApp(PLAYER_OBJECT* player_obj_handle, PLAYER_UPDATE ev)
{
    if (TRUE == IsBackgroundPlayerObject(player_obj_handle))
    {
        EPGE_DBG(("UpdateStateToApp: Callback for cache object - ignored"));
    }
    else if(player_obj_handle->player_callback != NULL)
    {
        EPGE_DBG(("UpdateStateToApp: Invoking callback for [%d], player_state[%d]", ev, player_obj_handle->player_state));
        player_obj_handle->player_callback(player_obj_handle->user_data, ev);
    }
    else
    {
        EPGE_DBG(("UpdateStateToApp: player_callback is NULL"));
    }
}

static STATUS CreatePlayer(PLAYER_OBJECT* player_obj_handle)
{
    STATUS  status      = ERROR;

    status = GetPlayerType(player_obj_handle->source.data.url, &player_obj_handle->player_data.player_type);

    if (status == OK)
    {
        status = APICreatePlayer(player_obj_handle->player_data.player_type,
                            &player_obj_handle->player_data.player_handle);
        if (status == OK)
        {
            player_obj_handle->player_state = PLAYER_STATE_CREATED;
            EPGE_DBG(("CreatePlayer: player_state[%d] player_handle[%d]",
                player_obj_handle->player_state, player_obj_handle->player_data.player_handle));
            /* Don't update f_player_http_session.player_http_instance_handle: it's update by ENGAPICreatePlayerInstance. */
            PLAYERBASE_RegisterEventHandlerSet(
                PLAYER_BASE_PLUGIN_TYPE_HTTP_PLAYER,
                f_player_http_event_handler_array );

            PLAYERBASE_RegisterPlayerInstanceHandleForPluginType(
                PLAYER_BASE_PLUGIN_TYPE_HTTP_PLAYER,
                player_obj_handle->player_data.player_handle );
        }
        else
        {
            EPGE_ERROR_DBG(("CreatePlayer: APICreatePlayer: status[0x%x]", status));
            UpdateErrorStatus(player_obj_handle, status);
            player_obj_handle->player_state = PLAYER_STATE_PLAYER_DESTROYED;
            FreePlayerData(player_obj_handle);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CreatePlayer: GetPlayerType returned status [0x%x]", status));
        UpdateErrorStatus(player_obj_handle, status);
    }
    return status;
}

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

static void FreePlayerData(PLAYER_OBJECT* player_obj_handle)
{
    EPGE_DBG(("FreePlayerData: player_obj_handle[%p]", player_obj_handle));
    memset(&player_obj_handle->player_data, 0, sizeof(PLAYER_DATA));
}

static void FreePlayerObject(PLAYER_OBJECT* player_obj_handle)
{
    EPGE_DBG(("FreePlayerObject: player_obj_handle[%p]", player_obj_handle));
    if (player_obj_handle->source.data.url != NULL)
    {
        APIFree(player_obj_handle->source.data.url);
    }
    memset(player_obj_handle, 0, sizeof(PLAYER_OBJECT));
}

static void ClearPlayerConfiguration(void)
{
    STATUS status = ERROR;

    VIDEOGUARD_CaOverrideClearModePermission(FALSE);

    /* Update stream state and decoder info in Engine.*/
    status = ENGAPIStreamStateHandleHttpPlayback(XCONNECTION_INVALID, NULL, FALSE);

    EPGE_DBG(("ClearPlayerConfiguration: ENGAPIStreamStateHandleHttpPlayback - status [0x%x]", status));
}

static void SetSessionParameter(PLAYER_OBJECT *player_obj_handle,
                                PLAYER_PARAMETER_TYPE param_type, PLAYER_PARAMETER *param)
{
    STATUS status = ERROR;

    if (NULL != player_obj_handle)
    {
        EPGE_DBG(("SetSessionParameter: param_type[%d]", param_type));

        status = APISetPlayerSessionParameter(  player_obj_handle->player_data.player_handle,
                                                player_obj_handle->player_data.session_handle,
                                                param_type,
                                                param);
        EPGE_DBG(("SetSessionParameter: APISetPlayerSessionParameter - status[%d]", status));
    }
    else
    {
        EPGE_ERROR_DBG(("SetSessionParameter: player_obj_handle is NULL"));
    }
}

static void UpdatePlayerSessionParams(PLAYER_OBJECT *player_obj_handle)
{
    PLAYER_PARAMETER_TYPE   param_type      = {0};
    CONTENT_FORMAT_TYPE     format          = 0;
    PLAYER_PARAMETER        player_param    = {0};

    if (NULL != player_obj_handle)
    {
        param_type = player_obj_handle->param_type;

        EPGE_DBG(("UpdatePlayerSessionParams: param_type[%d]", param_type));
        if (NULL != player_obj_handle->param)
        {
            switch(param_type)
            {
                case PLAYER_PARAM_TYPE_CONTENT_FORMAT:
                {
                    format = player_obj_handle->param->content_format.format;
                    EPGE_DBG(("UpdatePlayerSessionParams: format[%d]", format));
                    if(CONTENT_FORMAT_TYPE_MPEG2_TS_AUDIO_ONLY == format)
                    {
                        player_param.content_format.format = format;

                        SetSessionParameter(player_obj_handle, param_type, &player_param);
                    }
                }
                    break;

                default:
                    EPGE_DBG(("UpdatePlayerSessionParams:: default case: param_type[%d]", param_type));
            }
        }
        else
        {
            EPGE_DBG(("UpdatePlayerSessionParams: player_obj_handle->param is NULL"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("UpdatePlayerSessionParams: player_obj_handle is NULL"));
    }
}

static PLAYER_OBJECT *FindPlayerObjectByMpHandle( MEDIAPLAYER_SESSION_HANDLE http_player_mp_handle )
{
    UBYTE i = 0;
    PLAYER_OBJECT *player_object = NULL;

    for ( i = 0; i < EPGE_MAX_NO_PLAYER_OBJECTS; i++ )
    {
        if ( f_player_obj[i].player_http_session_info.player_http_handle_mp == http_player_mp_handle )
        {
            player_object = &f_player_obj[i];
        }
    }

    return player_object;
}

static STATUS CreatePlayerForPlaybackRequest(MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
                                             MEDIAPLAYER_START_PARAM *p_http_player_start_params)
{
    /*
     * What to do:
     *
     * 0. Register http player event handler list.
     * 1. Create a player instance first(callback func given as PLAYERHTTP_CallbackFunc)
     * 2. Set URL
     * 3. Conversion of speed info
     * 4. Start Playback
     *
     */
    STATUS status = NOT_OK;
    PLAYER_OBJECT *player_object = NULL;
    PLAYER_INSTANCE player_instance = PLAYER_INSTANCE_INVALID;
    SOURCE_DATA source_data = {0};
    SHORT numerator = 0;
    USHORT denominator = 0;

    do
    {
        if( p_http_player_start_params == NULL )
        {
            break;
        }

        /* 1. Create a player instance first */
        player_instance = ENGAPIPlayerCreateInstance(
            "123",
            NULL );

        if ( player_instance == PLAYER_INSTANCE_INVALID )
        {
            EPGE_ERROR_DBG(("[HTTP] Invalid player instance handle"));
            break;
        }
        else
        {
            f_player_http_session.player_http_instance_handle = player_instance;
        }

        /* 2. Set URL */
        player_object = GetPlayerFromInstance( f_player_http_session.player_http_instance_handle );
        player_object->player_http_session_info.player_http_handle_mp = http_player_MP_handle;
        player_object->player_http_session_info.player_http_instance_handle = player_instance;

        if ( player_object == NULL )
        {
            EPGE_ERROR_DBG(("[HTTP] Invalid player object"));
            break;
        }

        source_data.type = PLAYER_SOURCE_TYPE_URL;
        source_data.data.url = p_http_player_start_params->content_id;

        status = SetURL(
            player_object,
            &source_data );

        EPGE_DBG(("[HTTP] SetURL() = %d\n", status ));

        if ( status != OK )
        {
            break;
        }

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
        /* 3. Conversion of speed info */
        PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
            &numerator,
            &denominator,
            p_http_player_start_params->start_param.play_control_param.speed );
#endif
        player_object->seek_pos = p_http_player_start_params->start_param.play_control_param.position;

        EPGE_DBG(("[HTTP] speed = %d, position = %d",
           p_http_player_start_params->start_param.play_control_param.speed,
           p_http_player_start_params->start_param.play_control_param.position ));

        /* 4. Start Playback */
        status = ENGAPIPlayerPlay(
            player_object->player_http_session_info.player_http_instance_handle,
            numerator,
            denominator );

        EPGE_DBG(("[HTTP] ENGAPIPlayerPlay() = %d", status ));

    } while (0);

    /* Sync call. Return the status to MP */
    return status;

}

static void CachePlayerObject(PLAYER_OBJECT *player_obj_handle)
{
    STATUS status     = ERROR;
    USHORT url_length = 0;

    EPGE_DBG(("CachePlayerObject: player_obj_handle[%p] cache_player_obj_handle[%p]",
            player_obj_handle, &f_cache_player_obj.cache_player_obj));

    EPGE_DBG(("CachePlayerObject: Handle[%d:%d]", player_obj_handle->player_data.player_handle,
        player_obj_handle->player_data.session_handle));

    f_cache_player_obj.cache_player_obj = *player_obj_handle;

    APIStrLen(player_obj_handle->source.data.url, &url_length);
    f_cache_player_obj.cache_player_obj.source.data.url = (UBYTE*)APIMalloc(url_length);
    if (f_cache_player_obj.cache_player_obj.source.data.url != NULL)
    {
        status = APIStrCpy(f_cache_player_obj.cache_player_obj.source.data.url, player_obj_handle->source.data.url);
        if (status != OK)
        {
            APIFree(f_cache_player_obj.cache_player_obj.source.data.url);
            f_cache_player_obj.cache_player_obj.source.data.url = NULL;
            EPGE_ERROR_DBG(("CachePlayerObject: APIStrCpy: status [0x%x]", status));
        }
    }
}

#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
