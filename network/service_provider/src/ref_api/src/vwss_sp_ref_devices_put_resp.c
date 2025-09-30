/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF DEVICES API
*  Task/Module Name    : SP DEVICES
*  File Name           : vwss_sp_ref_devices_put_resp.c
*  Author              : Devendra Rao , Anil Chatty
*  Originated          : 28 june 2016
*
*  Description         : This file provides the Open UI flavour of
*                        implementation for the REF DEVICES API
*                         where Middleware performs required actions.

*
******************************************************************************/
/* standard library includes */
#include "time.h"
#include "sqlite3.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "apitype.h"
#include "apievent.h"
#include "apierror.h"
#include "apippm.h"
#include "apiplay.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "ucos.h"
#include "coretask.h"

#ifdef FEATURE_WIFI_AUTO_SWITCH_SUPPORT
#include "xtvcontrol.h"
#include "pluggabledevice.h"
#include "wifi.h"
#endif

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "dp_db_planner.h"
#include "dpa_json_ref.h"
#include "vwss_sp_ref_devices.h"
#include "vws_platform.h"
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "service_common.h"
#include "purchase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "istorage.h"
#include "mediaplayer.h"
#include "stream.h"

static MEDIAPLAYER_CLIENT_HANDLE f_mp_client_handle = (MEDIAPLAYER_CLIENT_HANDLE)0;
static CONTEXT_ID f_mp_context_id = (CONTEXT_ID)0;

static SYSTEM_STATUS InitializeMediaPlayer(void);
static void MediaPlayerCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
    MEDIAPLAYER_NOTIFY_PAYLOAD* payload);


SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetSpeedRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    return VWSS_API_STATUS_SERVICE_UNAVAILABLE;
}
SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetPositionRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    return VWSS_API_STATUS_SERVICE_UNAVAILABLE;
}

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetVolumeAndMuteRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    BOOLEAN is_mute = FALSE;

    VWSS_LOG_FN_ENTRY();

    if((ctx->payload_params.playout_main_put_param.volume_level > REF_DEVICES_MAX_VOLUMELEVEL) ||\
       (ctx->payload_params.playout_main_put_param.volume_level < REF_DEVICES_MIN_VOLUMELEVEL))
    {
        VWSS_LOG_ERROR(("volume level not in range:[%d to %d] input:%d", REF_DEVICES_MIN_VOLUMELEVEL, REF_DEVICES_MAX_VOLUMELEVEL, ctx->payload_params.playout_main_put_param.volume_level));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ENGAPISystemGetMuteState(&is_mute);

        if (is_mute != ctx->payload_params.playout_main_put_param.mute)
        {
            status = ENGAPISystemSetMuteState (ctx->payload_params.playout_main_put_param.mute, 0);
        }
        else
        {
            status = ENGAPIStorageSetAudioVolume(ctx->payload_params.playout_main_put_param.volume_level, TRUE);
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessStartPlayoutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    MEDIAPLAYER_START_PARAM start_param = {{0},0};
    MEDIAPLAYER_PLAY_REQUEST request_state = MEDIAPLAYER_PLAY_REQUEST_NONE;
    MEDIAPLAYER_SESSION_HANDLE session_handle = INVALID_PLAYER_SESSION_HANDLE;
    SHORT print_count = 0;
    STATUS status = ERROR;
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    USHORT onid = 0;
    USHORT tsid = 0;
    USHORT sid = 0;
    USHORT num_of_fields = 0;
    UBYTE extra_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = "";

    VWSS_LOG_FN_ENTRY();

    if (!ctx)
    {
        VWSS_LOG_ERROR(("Invalid Parameter"));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if ( strstr((const char *)ctx->payload_params.playout_main_put_param.instance_id, REF_PVR_PREFIX)){
         /*Do nothing for PVR*/
         /*Appropriate parameter count validation to be added once all playback usecases completed*/
    } else {
         num_of_fields = sscanf((const char *)ctx->payload_params.playout_main_put_param.instance_id, CHANNEL_ID_DVB_HEX_PATH,
                                            &onid, &tsid, &sid,extra_str);
         if(MAX_NUM_OF_DVB_TRIPLET_FIELDS != num_of_fields)
         {
             VWSS_LOG_ERROR(("content_instance id is not in proper format : \
                            num_of_fields :[%d], extra_str(can be empty):[%s]",
                            num_of_fields,extra_str));
         ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
         goto Exit;
         }
	}

    if (!SYSTEM_STATUS_IS_OK(InitializeMediaPlayer()))
    {
        VWSS_LOG_ERROR(("media player init failed."));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    VWSS_LOG_INFO(("position [%ld], id [%s]", ctx->payload_params.playout_main_put_param.position,
        ctx->payload_params.playout_main_put_param.instance_id));

    print_count = (SHORT)snprintf((char *)start_param.content_id,MEDIAPLAYER_MAX_URL_LENGTH, "%s",
        ctx->payload_params.playout_main_put_param.instance_id);
    if (print_count < 0 || print_count >= MEDIAPLAYER_MAX_URL_LENGTH)
    {
        VWSS_LOG_ERROR(("error in copying content id count [%d]", print_count));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }
    start_param.param_type = MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE;
    start_param.start_param.tune_param.force_tune = TRUE;
    start_param.context_id = f_mp_context_id;
    VWSS_LOG_INFO(("copied content_id uri [%s]", start_param.content_id));

#if defined(ENABLE_ANDROID_SUPPORT) && defined(ENABLE_IBSI_SUPPORT)
    if((tsid == 0xFF) && (onid == 0xFF) && (sid == 0xFF))
    {
        int         status     = OK;
        CONTEXT_ID  context_id = CONTEXT_ID_INVALID;

        VWSS_LOG_INFO(("Before calling stop play"));

        if(OK == (status = ENGAPIContextGetPrimaryContextID(&context_id)))
        {
            if(INVALID_PLAYER_SESSION_HANDLE != (session_handle = STREAMSTATE_GetDecoderSessionHandle(context_id)))
            {
                if(OK != (status = ENGAPIMEDIAPLAYERStopPlay(session_handle)))
                {
                    VWSS_LOG_ERROR(("status %d, session_handle %d", status, session_handle));
                }
                VWSS_LOG_INFO(("status %d, session_handle %d", status, session_handle));
            }
            else
            {
                VWSS_LOG_ERROR(("session_handle %d", session_handle));
            }
        }
        else
        {
            VWSS_LOG_ERROR(("status %d", status));
        }
    }
    else
#endif /* ENABLE_ANDROID_SUPPORT */
    {
#ifdef ENABLE_CMAF_2_0
    status = ENGAPIMEDIAPLAYERStartPlay(&start_param, f_mp_client_handle, &session_handle, &request_state);
#else
    status = ENGAPIMEDIAPLAYERStartPlay(&start_param, &session_handle, &request_state);
#endif
    }

    if (OK != status)
    {
        ret_status = VWSS_API_STATUS_ENGINE_ERROR;
        goto Exit;
    }

    ret_status = VWSS_API_STATUS_OK;
    switch (request_state)
    {
    case MEDIAPLAYER_PLAY_REQUEST_SKIPPED:
    case MEDIAPLAYER_PLAY_REQUEST_FAILED:
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        break;
    case MEDIAPLAYER_PLAY_REQUEST_RESOURCE_CONFLICT:
        ret_status = VWSS_API_STATUS_FORBIDDEN;
        break;
    case MEDIAPLAYER_PLAY_REQUEST_PENDING:
    case MEDIAPLAYER_PLAY_REQUEST_INITIATED:
    default:
          ret_status = VWSS_API_STATUS_OK;
          break;
    }

    VWSS_LOG_INFO(("client handle [%d], context id [%d], tune status [%d] request_state [%d]",
        f_mp_client_handle,start_param.context_id,status,request_state));

Exit:
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}


SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetAudioTrackRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS         status = VWSS_API_STATUS_OK;
    XSTATUS               xstatus = XSTATUS_ERROR;
    USHORT                audio_tracks_count = 0;
    XCONNECTION           xconn = XCONNECTION_INVALID;
    STREAM_TYPE           stream_type = STREAM_TYPE_NONE;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(( "audio_track_id [%ld], enabled  [%d]", ctx->payload_params.playout_main_put_param.audio_track_id
                                                     ,ctx->payload_params.playout_main_put_param.enabled));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconn, &stream_type);
    xstatus = ENGAPIStreamGetAudioTrackCount(&audio_tracks_count, xconn);

    if(XSTATUS_OK == xstatus)
    {
        if(ctx->payload_params.playout_main_put_param.audio_track_id > audio_tracks_count)
        {
              VWSS_LOG_ERROR(("Invalid audio track id"));
              status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            if(XSTATUS_ERROR == ENGAPIStreamSetActiveAudioTrack(ctx->payload_params.playout_main_put_param.audio_track_id,xconn))
            {
                VWSS_LOG_ERROR(("Setting audio track failed"));
                status = VWSS_API_STATUS_ENGINE_ERROR;
            }
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Getting audio track info failed"));
        status = VWSS_API_STATUS_ENGINE_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_Ref_Devices_ProcessSetTextTrackRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS         status = VWSS_API_STATUS_OK;
    XSTATUS               xstatus = XSTATUS_ERROR;
    USHORT                text_tracks_count = 0;
    XCONNECTION           xconn = XCONNECTION_INVALID;
    STREAM_TYPE           stream_type = STREAM_TYPE_NONE;
    int                   str_operation_ret_status = EOK;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(( "text_track_id [%ld] text_track_mode [%s]", ctx->payload_params.playout_main_put_param.text_track_id,
        ctx->payload_params.playout_main_put_param.text_track_mode));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconn, &stream_type);

    if (ERR_IS_OK(strcmp_s(JSON_REF_DEVICE_SUBTITLE_SHOWING, sizeof(JSON_REF_DEVICE_SUBTITLE_SHOWING),
        (const char*)ctx->payload_params.playout_main_put_param.text_track_mode, &str_operation_ret_status)) && (0 == str_operation_ret_status))
    {
        xstatus = ENGAPIStreamGetSubtitleTrackCount(&text_tracks_count, xconn);

        if (XSTATUS_OK == xstatus)
        {
            if (ctx->payload_params.playout_main_put_param.text_track_id > text_tracks_count)
            {
                  VWSS_LOG_ERROR(("Invalid text track id"));
                  status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                APIDisplaySubtitles(TRUE, xconn);
                if (XSTATUS_ERROR == ENGAPIStreamSetActiveSubtitleTrack(ctx->payload_params.playout_main_put_param.text_track_id, xconn))
                {
                    VWSS_LOG_ERROR(("Setting text track failed"));
                    status = VWSS_API_STATUS_ENGINE_ERROR;
                }
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Getting text track info failed"));
            status = VWSS_API_STATUS_ENGINE_ERROR;
        }
    }
    else
    {
        APIDisplaySubtitles(FALSE, xconn);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



static void MediaPlayerCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle,
    MEDIAPLAYER_NOTIFY_PAYLOAD *payload)
{
    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("in MediaPlayerCallback callback clientHandle[%d]", clientHandle));

    VWSS_LOG_FN_EXIT((VWSS_API_STATUS_OK));
}

static SYSTEM_STATUS InitializeMediaPlayer(void)
{
    MEDIAPLAYER_CONTEXT_INFO platform_context[EPGE_MAX_NUMBER_OF_CONTEXTS]={{0},};
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_ERROR;
    STATUS status = ERROR;
    USHORT num_contexts = 0, idx = 0;

    VWSS_LOG_FN_ENTRY();
    if (!f_mp_client_handle)
    {
        status = ENGAPIMEDIAPLAYERRegisterClient("REF_API", MediaPlayerCallback,
            &f_mp_client_handle);
    }
    else
    {
        status = OK;
    }
    VWSS_LOG_INFO(("ENGAPIMEDIAPLAYERRegisterClient status:%d", status));

    if (!f_mp_context_id && status == OK)
    {
        status = ENGAPIMEDIAPLAYERGetContextInfoList(platform_context, &num_contexts);
        if (status == OK)
        {
            for (idx = 0; idx < num_contexts; ++idx)
            {
                VWSS_LOG_INFO(("MediaPlayer:contextId:%d s_primary_context:%d",
                    platform_context[idx].context_id,
                    platform_context[idx].is_primary_context));
                if (platform_context[idx].is_primary_context)
                {
                    f_mp_context_id = platform_context[idx].context_id;
                    ret_status = VWSS_API_STATUS_OK;
                    break;
                }
            }
        }
    }
    else if (status == OK)
    {
        ret_status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT((ret_status));
    return ret_status;
}
