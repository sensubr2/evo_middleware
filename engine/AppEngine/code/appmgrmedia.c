/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*           Test line pls. ignore this                                        *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name             :  AppEngine                                      *
*  Task/Module Name         :                                                 *
*  File Name                :  Appmgrmedia.c                                  *
*  Author                   :  BharathiS                                      *
*  Originated               :                                                 *
*                                                                             *
*  Description              :  Wrapper to isolate AppMgr structures           *
*                              and macros  from AppEngine                     *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision: 1.0    $$Author:   VijayP  $$Date:                            $ *
******************************************************************************/

#include "type.h"
#ifdef FEATURE_IP_HTTP_TS_PLAYBACK
#include "apitype.h"
#include "apigui.h"
#include "device.h"
/* XTV includes */
#include "xtv1_037.h"
#include "xtvtypes.h"

#include "apisienq.h"
#include "apisvm.h"
#include "apiplay.h"
#include "apicagen.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appmgr.h"
#include "appbase.h"
#include "appmgrmedia.h"
#include "appvod.h"
#include "dvbsim.h"
#include "stream.h"
#include "appmedia.h"

#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_APPMGRMEDIA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/****************************** Extern functions ******************************/

STATUS iADKMediaCreatePlayer(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA  *create_player_data =
                                (APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA *)data;

    if (create_player_data != NULL)
    {
        EPGE_DBG(("iADKMediaMediaCreatePlayer() Args = 0x%X, Type = %d",
                        create_player_data, create_player_data->player_type));

        switch (create_player_data->player_type)
        {
            case APPMGR_HTTP_PLAYER:
                player_data.player_type = HTTP_PLAYER;
                break;

            case APPMGR_HTTP_LO_PLAYER:
                player_data.player_type = HTTP_LO_PLAYER;
                break;

            /* To Do: Need to handle other players too here. */
            default:
                break;
        }

        EPGE_DBG(("iADKMediaCreatePlayer() before ENGAPIMediaCreatePlayer()"));

        status = ENGAPIMediaCreatePlayer(&player_data);

        *(create_player_data->player_handle) = player_data.player_handle;

        EPGE_DBG(("iADKMediaCreatePlayer() Status = %d ", status));
    }
    return status;
}

STATUS iADKMediaDestroyPlayer(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA  *destroy_player_data =
                                (APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA *)data;

    EPGE_DBG((" iADKMediaDestroyPlayer() entry "));

    if (destroy_player_data != NULL)
    {
        player_data.player_handle = destroy_player_data->player_handle;

        status = ENGAPIMediaDestroyPlayer(&player_data);
    }

    EPGE_DBG((" iADKMediaDestroyPlayer() exit status[%d]",status));

    return status;
}

STATUS iADKMediaCreatePlayerSessionEx(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMGR_GET_SESSION_HANDLE  *session_handle_data = (APPMGR_GET_SESSION_HANDLE *)data;

    if (session_handle_data != NULL)
    {
        EPGE_DBG((" iADKMediaCreatePlayerSessionEx() entry "
            "session_handle_data->player_handle [%u]", session_handle_data->player_handle));

        status = ENGAPIMediaCreatePlayerSessionEx(session_handle_data->player_handle,
                                                session_handle_data->session_handle);
    }

    EPGE_DBG((" iADKMediaCreatePlayerSessionEx() exit status[%d]",status));

    return status;
}

STATUS iADKMediaDestroyPlayerSession(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA  *destroy_plyr_ses_data =
                            (APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA *)data;

    EPGE_DBG((" iADKMediaDestroyPlayerSession() entry"));

    if (destroy_plyr_ses_data != NULL)
    {
        player_data.player_handle = destroy_plyr_ses_data->player_handle;
        player_data.session_handle = destroy_plyr_ses_data->session_handle;
        status = ENGAPIMediaDestroyPlayerSession(&player_data);
    }

    EPGE_DBG((" iADKMediaDestroyPlayerSession() exit status[%d]",status));

    return status;
}

STATUS iADKMediaSetSessionParameters(ULONG opId, void * data)
{
    STATUS status = ERROR;
    APPMGR_CB_SET_SESSION_PARAMETER_INFO *params = (APPMGR_CB_SET_SESSION_PARAMETER_INFO*)data;

    if (params != NULL)
    {
        EPGE_DBG((" iADKMediaSetSessionParameters(): params->param_type [%u]", params->param_type));

        status = ENGAPIMediaSetPlayerSessionParameter(params->player_handle,params->session_handle,
            params->param_type,(PLAYER_PARAMETER*)(&(params->player_param)));
    }

    EPGE_DBG(("iADKMediaSetSessionParameters: Exit status = %d",status));
    return status;
}

STATUS iADKMediaStartPlayerSession(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMRE_SESSION_START_PLAYER_SESSION *session_data =
                                    (APPMRE_SESSION_START_PLAYER_SESSION *)data;

    EPGE_DBG((" iADKMediaStartPlayerSession() entry"));

    if (session_data != NULL)
    {
        status = ENGAPIMediaStartPlayerSession(session_data->player_handle,
                                                    session_data->session_handle);
    }

    EPGE_DBG((" iADKMediaStartPlayerSession() exit status[%d]",status));

    return status;
}

STATUS iADKMediaStartPlay(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    EVENT_REF ev_ref = {0};
    APPMGR_CB_IPPLAYER_START_PLAY_DATA  *start_play_data =
                                        (APPMGR_CB_IPPLAYER_START_PLAY_DATA *)data;

    EPGE_DBG((" iADKMediaStartPlay() entry"));

    if (start_play_data != NULL)
    {
        EPGE_DBG((" iADKMediaStartPlay() player_handle[%d], session_handle[%d]"
            " start_play_data->contentLocation = %s ", start_play_data->player_handle,
                start_play_data->session_handle,start_play_data->contentLocation));

        player_data.player_handle = start_play_data->player_handle;
        player_data.session_handle = start_play_data->session_handle;

        player_data.speed_num = start_play_data->speed_num;
        player_data.speed_den = start_play_data->speed_den;

        status = ENGAPIMediaStartPlay(&player_data,start_play_data->contentLocation,
            start_play_data->contentLocation_len,&ev_ref,
            start_play_data->start_position, start_play_data->stop_position);
    }

    EPGE_DBG((" iADKMediaStartPlay() exit status[%d]",status));

    return status;
}

STATUS iADKMediaStopPlay(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_STOP_PLAY_DATA *stop_play_data =
                                        (APPMGR_CB_IPPLAYER_STOP_PLAY_DATA *)data;

    EPGE_DBG((" iADKMediaStopPlay() entry"));

    if (stop_play_data != NULL)
    {
        player_data.player_handle = stop_play_data->player_handle;
        player_data.session_handle = stop_play_data->session_handle;
        status = ENGAPIMediaStopPlay(&player_data);
    }

    EPGE_DBG((" iADKMediaStopPlay() exit status[%d]",status));

    return status;
}

STATUS iADKMediaSetPosition(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_SET_POSITION_DATA *set_position_data =
                                    (APPMGR_CB_IPPLAYER_SET_POSITION_DATA *)data;

    EPGE_DBG((" iADKMediaSetPosition() entry"));

    if (set_position_data != NULL)
    {
        player_data.player_handle = set_position_data->player_handle;
        player_data.session_handle = set_position_data->session_handle;
        status = ENGAPIMediaSetPosition(&player_data, set_position_data->whence, set_position_data->offset);
    }

    EPGE_DBG((" iADKMediaSetPosition() exit status[%d]",status));

    return status;
}

STATUS iADKMediaSetSpeed(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_SET_SPEED_DATA *set_speed_data =
                                        (APPMGR_CB_IPPLAYER_SET_SPEED_DATA *)data;

    EPGE_DBG((" iADKMediaSetSpeed() entry"));

    if (set_speed_data != NULL)
    {
        player_data.player_handle = set_speed_data->player_handle;
        player_data.session_handle = set_speed_data->session_handle;
        player_data.speed_num = set_speed_data->speed_numerator;
        player_data.speed_den = set_speed_data->speed_denominator;

        status = ENGAPIMediaSetSpeed(&player_data, set_speed_data->position);
    }

    EPGE_DBG((" iADKMediaSetSpeed() exit status[%d]",status));

    return status;
}

STATUS iADKMediaGetPosition(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_GET_POSITION_DATA  *get_pos_data =
                                    (APPMGR_CB_IPPLAYER_GET_POSITION_DATA *)data;

    EPGE_DBG((" iADKMediaGetPosition() player_handle = %d, session_handle = %d",
                        get_pos_data->player_handle,get_pos_data->session_handle));

    if (get_pos_data != NULL)
    {
        player_data.player_handle = get_pos_data->player_handle;
        player_data.session_handle = get_pos_data->session_handle;
        status = ENGAPIMediaGetPosition(&player_data, get_pos_data->postion_in_msecs);
    }

    EPGE_DBG((" iADKMediaGetPosition() exit status[%d]",status));

    return status;
}


STATUS iADKMediaGetDuration(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_GET_DURATION_DATA  *get_dur_data =
                                    (APPMGR_CB_IPPLAYER_GET_DURATION_DATA *)data;

    EPGE_DBG((" iADKMediaGetDuration() player_handle = %d, session_handle = %d",
                        get_dur_data->player_handle,get_dur_data->session_handle));

    if (get_dur_data != NULL)
    {
        player_data.player_handle = get_dur_data->player_handle;
        player_data.session_handle = get_dur_data->session_handle;
        status = ENGAPIMediaGetDuration(&player_data, get_dur_data->duration_in_msecs);
    }

    EPGE_DBG((" iADKMediaGetDuration() exit status[%d]",status));

    return status;
}

STATUS iADKMediaGetSpeed(ULONG opId, void *data)
{
    STATUS status = ERROR;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_GET_SPEED_DATA  *get_speed_data =
                                        (APPMGR_CB_IPPLAYER_GET_SPEED_DATA *)data;
    if (get_speed_data != NULL)
    {
        EPGE_DBG((" iADKMediaGetSpeed() player_handle = %d, session_handle = %d",
                    get_speed_data->player_handle,get_speed_data->session_handle));

        player_data.player_handle = get_speed_data->player_handle;
        player_data.session_handle = get_speed_data->session_handle;
        status = ENGAPIMediaGetSpeed(&player_data);
        *(get_speed_data->numerator) = player_data.speed_num;
        *(get_speed_data->denominator) = player_data.speed_den;
    }

    EPGE_DBG((" iADKMediaGetSpeed() exit status[%d]",status));

    return status;
}

STATUS iADKMediaGetPlayerStreamStatus(ULONG opId, void *data)
{
    STATUS status = ERROR;
    PLAYER_STREAM_STATUS stream_status = STREAM_NOT_STARTED;
    MEDIA_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA  *get_plyr_strm_status =
                        (APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA *)data;

    EPGE_DBG((" iADKMediaGetPlayerStreamStatus() entry"));

    if (get_plyr_strm_status != NULL)
    {
        player_data.player_handle = get_plyr_strm_status->player_handle;
        player_data.session_handle = get_plyr_strm_status->session_handle;
        status = ENGAPIMediaGetPlayerStreamStatus(&player_data, &stream_status);

        EPGE_DBG((" iADKMediaGetPlayerStreamStatus() status of "
            "ENGAPIMediaGetPlayerStreamStatus = %d, stream_status = %d", status, stream_status));

        if(status == OK)
        {
            *(get_plyr_strm_status->stream_status) = stream_status;
        }
    }

    EPGE_DBG((" iADKMediaGetPlayerStreamStatus() exit status[%d]", status));

    return status;
}

STATUS iADKMediaGetPlayerErrorGroupCode(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMGR_CB_IPPLAYER_ERROR_INFO* error_info   = (APPMGR_CB_IPPLAYER_ERROR_INFO*)data;

    if (error_info != NULL)
    {
        EPGE_DBG(("iADKGetPlayerErrorGroupCode error_info->error_code= 0x%x", error_info->error_code));
        status = ENGAPIMediaGetErrorGroupCode(error_info->error_code, &(error_info->group_code));
        EPGE_DBG(("iADKGetPlayerErrorGroupCode()  Status = %d, error_info->group_code=0x%x", status, error_info->group_code));
    }
    else
    {
        EPGE_ERROR_DBG(("error_info is NULL"));
    }
    return status;
}

STATUS iADKMediaUpdatePlaybackInfo(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO_DATA *http_playback_info =
                                (APPMGR_CB_PLAYER_UPDATE_PLAYBACK_INFO_DATA*)data;

    if (http_playback_info != NULL)
    {
        EPGE_DBG(("iADKMediaUpdatePlaybackInfo: Svc_Ref [%d, %d, %d], Xconn [%u], "
            "is_playback_starting [%d]", http_playback_info->svc_ref.service_id,
            http_playback_info->svc_ref.transport_stream_id, http_playback_info->svc_ref.original_network_id,
            http_playback_info->xconnection, http_playback_info->is_playback_starting));

        status = ENGAPIStreamStateHandleHttpPlayback(http_playback_info->xconnection,
                    &http_playback_info->svc_ref, http_playback_info->is_playback_starting);

        EPGE_DBG(("iADKMediaUpdatePlaybackInfo: ENGAPIStreamStateHandleHttpPlayback()"
                    " returned status = %u", status));
    }
    else
    {
        EPGE_ERROR_DBG(("http_playback_info is NULL"));
    }
    return status;
}

#endif /* FEATURE_IP_HTTP_TS_PLAYBACK */

