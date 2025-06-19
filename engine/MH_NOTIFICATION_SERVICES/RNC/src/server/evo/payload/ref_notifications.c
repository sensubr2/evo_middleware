/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider REF DEVICES API
*  Task/Module Name    : REF DEVICES
*  File Name           : ref_notifications.c
*  Author              : aruna
*
*  Description         : This file provides the interfaces to interact
*                        with the REF DEVICES API module to TMS
*
******************************************************************************/
    /* standard library includes */
#include "sqlite3.h"
#include "unistd.h"
#include "time.h"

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
#include "threadpool_api.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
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
#include "content_util.h"

#include "dvb.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "service_common.h"
#include "apidlddg.h"
/* APP ENGINE INCLUDES */
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "videoguard.h"
#include "dvbsim.h"
#include "storage.h"
#include "vws_mem.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "storage.h"
#include "storage_api.h"
#include "context.h"
#include "diagnostics.h"
#include "stream.h"
#include "system.h"

/* HDI includes */
#include "hditype.h"
#include "hdishim_transcoder.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"

#include "vws_platform.h"
#include "ref_notifications.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_devices_play_session.h"

#ifdef ENABLE_RCE_SUPPORT
#include "ceb_api.h"
#include "uplayer.h"
#endif

#if defined(ENABLE_REF_API_SUPPORT) && defined(ENABLE_CMAF_2_0)
#include "cmaf_ref_plugin.h"
#endif

#include "vws_cmn_cfg.h"
#include "lpsapi_common.h"
#include "dpp_pvr_api.h"
#include "vwss_ctx_cache.h"

#include "vwss_sp_ref_app_srv.h"

/* ENGAPIContextGetPrimaryContextID is declared in context.h of AppEngine, but core also
   has an include file with same name which gets included for Service Provider. Make file
   of SP takes core includes first, so context.h of appengine is not taken */
extern STATUS ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id);

/***************Static functions Declarations*****************************/

static SYSTEM_STATUS FramePlayoutObjectsJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddPlayoutObjectsInfoToJson(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS GetCommonInfo(SP_REF_DEVICES_CONTEXT *ctx);


static SYSTEM_STATUS AddPlayerStateItemType(STREAM_TYPE streamtype,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorStateObject(STREAM_TYPE stream_type,STREAM_STATE StreamState,SP_REF_DEVICES_CONTEXT *ctx,LONG speed);
static SYSTEM_STATUS AddInstanceToPlayOutMain(SP_REF_DEVICES_CONTEXT *ctx,LOCATOR *locator);

static SYSTEM_STATUS GetErrorState(SP_REF_DEVICES_CONTEXT *ctx,STREAM_TYPE stream_type,char* error_code,BOOLEAN *error_status,char* msg,BOOLEAN *input_object,char *input_required_type, ULONG *ca_error_code);
static SYSTEM_STATUS GetCAErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, char* error_code, BOOLEAN *error_status, char* msg,BOOLEAN *input_object,char *input_required_type,ULONG *ca_error_code);
static SYSTEM_STATUS GetTunerErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, char* error_code, BOOLEAN *error_status, char* msg,BOOLEAN *input_object);
static SYSTEM_STATUS AddPlayBackStateObject(BOOLEAN error_status,STREAM_TYPE stream_type,STREAM_STATE stream,LONG speed,SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddErrorObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx,char *error_code,char *osd_msg, ULONG ca_error_code);
static SYSTEM_STATUS AddInputRequiredObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx,char *error_code,char *osd_msg);

static SYSTEM_STATUS MapAudioTypeToString(AUDIO_COMPONENT_TYPE type, AUDIO_COMPONENT_CONTENT_TYPE content_type, _out_ UBYTE *audio_content_string);
static void GetTunerErrorSignalLoss(char* error_code, char* msg);
static void GetTunerErrorSignalError(char* error_code, char* msg);
static void GetTunerErrorNoPlayOut(char* error_code, char* msg);
static void GetTunerErrorTunerNonExistent(char* error_code, char* msg);
static SYSTEM_STATUS InitialiseSPNotificationContext(SP_REF_DEVICES_CONTEXT *ctx);

static SYSTEM_STATUS AddAudioTracksInfo(SP_REF_DEVICES_CONTEXT *ctx,XCONNECTION xconn);

static SYSTEM_STATUS AddPlayPosition(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection);
static SYSTEM_STATUS AddPlaySpeed(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection, LONG *speedValue);
static SYSTEM_STATUS AddPrimaryRequestJSONResponse(SP_REF_DEVICES_CONTEXT *ctx);
static SYSTEM_STATUS AddParentalRating(SP_REF_DEVICES_CONTEXT *ctx);

static APP_CA_MSG_PRIORITY_AND_TEXT f_err_no[VWSS_TOTAL_ERROR_NUM] = VWSS_ERROR_TABLE;

typedef struct _REF_DEVICES_TUNER_ERROR_STATUS
{
    STREAM_TYPE stream_type;
    TUNING_STATUS tuning_status;
    void (*get_tuning_error_state_func)(char* error_code, char* msg);
} REF_DEVICES_TUNER_ERROR_STATUS;


/*
      As part of Error notification we are not including Video track, Audio Track, subtitle track ,
      BOF and EOF
*/
SYSTEM_STATUS Ref_Notification_FrameNotificationJSONResp(char *buffer)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SP_REF_DEVICES_CONTEXT ctx = {0};
    VWSS_SP_REQUEST_PARAMS request_params={{0},NULL,0,NULL,0,NULL,0,NULL,NULL};
    UBYTE uri[VWSS_MAX_URI_LENGHT]={0};

    VWSS_LOG_FN_ENTRY();
   do
    {
        ctx.request_params=&request_params;
        request_params.path=uri;

        if (!SYSTEM_STATUS_IS_OK(status = InitialiseSPNotificationContext(&ctx)))
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("InitJsonContext failed.."));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx.json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = GetCommonInfo(&ctx)))
        {
            VWSS_LOG_ERROR(("GetCommonInfo failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = FramePlayoutObjectsJSONResponse(&ctx)))
        {
            VWSS_LOG_ERROR(("FramePlayoutObjectsJSONResponse failed.."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx.json_resp)))
        {
             VWSS_LOG_ERROR(("VWS_JSON_EndObject failed.."));
             status = VWSS_API_STATUS_ERROR;
             break;
        }
        memcpy_s(buffer,JSON_RESP_BUFFER_SIZE,ctx.json_resp.buffer, strlen(ctx.json_resp.buffer));

    }while (0);

    if (!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&ctx.json_resp)))
    {
        VWSS_LOG_ERROR(("TermJsonContext failed"));
        status = VWSS_API_STATUS_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FramePlayoutObjectsJSONResponse(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status =
            VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_PLAYERSTATE)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = AddPlayoutObjectsInfoToJson(ctx)))
    {
        VWSS_LOG_ERROR(("AddPlayoutObjectsInfoToJson failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
    }

    VWSS_LOG_INFO(("FramePlayoutObjectsJSONResponse -- Exit  STATUS[0x%x]", status));
    return status;
}


static SYSTEM_STATUS AddPlayoutObjectsInfoToJson(SP_REF_DEVICES_CONTEXT *ctx)
{
    XCONNECTION     xconnection = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    STREAM_STATE    current_stream_state = STREAM_STATE_NONE;
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    LONG            speed = (LONG)0;

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification)
    {
        status = ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconnection, &stream_type);
        stream_type = ctx->payload_params.ref_devices_notifcation_params.stream_type;
        VWSS_LOG_INFO(("notification, updating stream_type[%d]",stream_type));
    }
    else if (XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(
                ctx->context_id, &xconnection, &stream_type))
    {
                /* In case of error, stream is not running, hence not returning error.
                     But instead returning player state as none at the end*/
                VWSS_LOG_ERROR(("STREAM_GetStreamType failed."));
                stream_type = STREAM_TYPE_NONE;
    }

    VWSS_LOG_INFO(("status[0x%x], stream_type [%d]",status,stream_type));

    if (!SYSTEM_STATUS_IS_OK(status = AddPlayerStateItemType(stream_type, ctx)))
    {
        VWSS_LOG_ERROR(("AddPlayerStateItemType failed."));
    }
    else if (STREAM_TYPE_NONE != stream_type
             && !SYSTEM_STATUS_IS_OK(status = AddPlayPosition(ctx,stream_type,xconnection)))
    {
        VWSS_LOG_ERROR(("AddPlayPosition failed."));
    }
    else if (STREAM_TYPE_NONE != stream_type
             && !SYSTEM_STATUS_IS_OK(status = AddPlaySpeed(ctx,stream_type,xconnection,&speed)))
    {
        VWSS_LOG_ERROR(("AddPlaySpeed failed."));
    }else if ( XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderStreamState(ctx->context_id, &current_stream_state))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderStreamState failed."));
        status= VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(status = AddErrorStateObject(stream_type, current_stream_state, ctx, speed)))
        {
             VWSS_LOG_ERROR(("AddErrorStateObject failed."));
        }
        else {
            if (STREAM_TYPE_NONE != stream_type && !SYSTEM_STATUS_IS_OK(status = AddAudioTracksInfo(ctx, xconnection)))
            {
                    VWSS_LOG_ERROR(("AddAudioTracksInfo failed."));
            }
        }
    }
     VWSS_LOG_FN_EXIT(status);
     return status;
}

static SYSTEM_STATUS MapAudioTypeToString(AUDIO_COMPONENT_TYPE type, AUDIO_COMPONENT_CONTENT_TYPE content_type, _out_ UBYTE *audio_content_string)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    VWSS_LOG_FN_ENTRY();

    switch (type)
    {
        case AC3_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_DOLBY)))?
                    VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case AC3_PLUS_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_DOLBY_PLUS)))?
                        VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case MPEG_TWO_AAC_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_AAC)))?
                        VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case MPEG_FOUR_AAC_AUDIO:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_HE_AAC)))?
                        VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
        case MPEG_ONE_AUDIO:
        case MPEG_TWO_AUDIO:
        case MPEG_FOUR_AUDIO:
        /* Mostly code wouldnt land over here, because in NO AUDIO case no of audio tracks would be zero */
        case NO_AUDIO:
        default:
            status = (ERR_IS_NOTOK(strcpy_s((char *)audio_content_string, VWS_MAX_AUDIO_CONTENT_LENGTH, JSON_REF_DEVICE_AUDIO_MPEG)))?
                    VWSS_API_STATUS_INTERNAL_SERVER_ERROR : VWSS_API_STATUS_OK;
            break;
    }

    VWSS_LOG_INFO(("MapAudioTypeToString  -type[%d] content_type[%d]- audio_content_string[%s]",
        type, content_type, audio_content_string));
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddAudioTracksInfo(SP_REF_DEVICES_CONTEXT *ctx,XCONNECTION xconn)
{
    ENGINE_AUDIO_DESC engine_audio_desc = {0};
    UBYTE audio_content_buf[VWS_TEMP_STRING_LENGTH_32B]={0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    USHORT audio_tracks_count = 0;
    USHORT active_idx = 0;
    USHORT idx= 0;
    BOOLEAN is_audio_active = TRUE;

    VWSS_LOG_FN_ENTRY();

    xstatus = ENGAPIStreamGetAudioTrackCount(&audio_tracks_count, xconn);
    if ((xstatus == XSTATUS_OK) && (audio_tracks_count > 0))
    {
        if (XSTATUS_OK != (ENGAPIStreamGetActiveAudioTrack(&active_idx, xconn)))
        {
            is_audio_active = FALSE;
            VWSS_LOG_WARN(("ENGAPIStreamGetActiveAudioTrack failed,may be audio is disbaled "));
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_REF_DEVICE_AUDIO_TRACKS)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartArray failed."));
            status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            if(EPGE_MAX_NUM_AUDIO_LANGUGES_PER_SERVICE < audio_tracks_count )
            {
                audio_tracks_count = EPGE_MAX_NUM_AUDIO_LANGUGES_PER_SERVICE;
            }

            for (idx=0; idx < audio_tracks_count; idx++)
            {
                if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, NULL)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
                }
                else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))
                {
                    VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
                }
                else if (XSTATUS_OK == (xstatus = ENGAPIStreamGetAudioTrackDesc(idx, &engine_audio_desc, xconn)))
                {
                    APPBASE_Itoa(idx, (UBYTE *)&(audio_content_buf), DECIMAL_BASE);

                    if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_FIELD_ID, (const char*)audio_content_buf)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_REF_DEVICE_ITEM_KIND, JSON_REF_DEVICE_AUDIO_MAIN)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_REF_DEVICE_ITEM_LANGUAGE, (const char*)engine_audio_desc.lang.lang)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON
                        (&ctx->json_resp, JSON_REF_DEVICE_ITEM_ENABLED, (((is_audio_active) && (idx == active_idx))?TRUE:FALSE))))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = MapAudioTypeToString
                        (engine_audio_desc.type, engine_audio_desc.content_type, audio_content_buf)))
                    {
                        VWSS_LOG_ERROR(("MapAudioTypeToString failed."));
                    }
                    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON
                        (&ctx->json_resp, JSON_RESULT_FIELD_AUDIO_TYPE, (const char*)audio_content_buf)))
                    {
                        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed."));
                    }
                    else if (SYSTEM_STATUS_IS_OK(VWSS_UTIL_MapLangCodeToLanguageName
                        (engine_audio_desc.lang.lang, audio_content_buf)))
                    {
                        status = VWS_Format_String_Property_To_JSON
                            (&ctx->json_resp, JSON_REF_DEVICE_ITEM_LABEL, (const char*)audio_content_buf);
                    }

                }
                if ((SYSTEM_STATUS_IS_OK(status)) && (xstatus == XSTATUS_OK))
                {
                    status = VWS_JSON_EndObject(&ctx->json_resp);
                }
                else
                {
                    VWSS_LOG_ERROR(("Error occured during JSON frame or ENGAPIStreamGetAudioTrackDesc failed "));
                    status = VWSS_API_STATUS_ERROR;
                    break;
                }
            }
        }
        if (SYSTEM_STATUS_IS_OK(status))
        {
            status = VWS_JSON_EndArray(&ctx->json_resp);
        }
    }
    else if (xstatus != XSTATUS_OK)
    {
        VWSS_LOG_ERROR(("ENGAPIStreamGetAudioTrackCount failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
static SYSTEM_STATUS AddPlayPosition(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection)
{
    LONG position = 0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_OFFSET)
    {
            position=ctx->payload_params.ref_devices_notifcation_params.position;
            VWSS_LOG_INFO(("using notification position position[%ld]",position));
    }
    else if (STREAM_TYPE_NONE == stream_type
            && XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(
                    ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed. xconnection[%d], stream_type[%d]",xconnection,stream_type));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (XSTATUS_OK != ENGAPIStreamStateGetPlayPosition(xconnection, &position))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamGetPlayPosition failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
         /*position is in second from start time  as per VDSCP API 09 doc*/
          status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, JSON_STRING_POSITION, position/1000);
          VWSS_LOG_INFO(("status[0x%x], position/1000 [%ld]",status,position/1000));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddParentalRating(SP_REF_DEVICES_CONTEXT *ctx)
{
    UBYTE rating=0;
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    STREAM_TYPE stream_type_dummy = STREAM_TYPE_NONE;
    XCONNECTION xconnection = XCONNECTION_INVALID;

    VWSS_LOG_FN_ENTRY();
    if(OK == ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconnection, &stream_type_dummy))
    {
        if (OK == ENGAPIVideoguardGetCAStatus (ctx->context_id,&ca_status))
        {
            if (ca_status.msg_number == APP_CA_MSG_PARENTAL_RATING_EXCEEDED)
            {
                /*  VIDEOGUARD_GetParentalRating returns OK if ENABLE_MW_PARENTAL_HANDLING is enabled
                    and EV_CA_MW_PARENTAL_RATING event is received from mediacas or vgc */
                if (OK == VIDEOGUARD_GetParentalRating((TAG)ctx->context_id, &rating))
                {
                    status = VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp, JSON_STRING_PARENTAL_RATING, rating);
                    VWSS_LOG_INFO(("status[0x%x], rating [%ld]",status,rating));
                    if(status == VWS_STATUS_OK)
                    {
                        status = VWSS_API_STATUS_OK;
                    }
                }
            }
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddPlaySpeed(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type, XCONNECTION xconnection, LONG *speedValue)
{
    LONG speed = 0;
    char speed_str[VWSS_SPEED_STRING_LENGTH]={0};
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (ctx->payload_params.ref_devices_notifcation_params.notification == E_XPVR_NOTIFY_SPEED)
    {
        speed= ctx->payload_params.ref_devices_notifcation_params.speed;
        VWSS_LOG_INFO(("using notification speed speed[%ld]",speed));
    }
    else if (STREAM_TYPE_NONE == stream_type
            && XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(
                    ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed. xconnection[%d], stream_type[%d]",xconnection,stream_type));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (XSTATUS_OK != ENGAPIStreamStateGetSpeed(xconnection, &speed))   /*Without HDD this call may return error*/
    {
        VWSS_LOG_WARN(("ENGAPIStreamStateGetSpeed failed "));
        /* Setting Normal speed 1000 for Stream Type LIVE*/
        if (stream_type == STREAM_TYPE_LIVE)
        {
            speed = 1000;
            VWSS_LOG_WARN(("using default speed value [%d]",speed));
        }
        else
        {
            VWSS_LOG_ERROR(("ENGAPIStreamStateGetSpeed failed. xconnection[%d], stream_type[%d]",xconnection,stream_type));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (speed >=1000 || speed<=-1000 || speed==0)
        {
            speed=speed/1000;
            sprintf(speed_str, "%ld",speed);
        }
        else
        {
            speed=1000/speed;
            if (speed < 0)
            {
                sprintf(speed_str, "-1/%d",abs(speed));
            }
            else
            {
               sprintf(speed_str, "1/%d",abs(speed));
            }
        }

        if (speedValue)
        {
            *speedValue = speed;
        }
        status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_PLAYBACK_SPEED, speed_str);
        VWSS_LOG_INFO(("status[0x%x], speed_str[%s]",status,speed_str));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/*PLAYBACK STATE as per VDSCP API09

STOPPED
TRANSITIONING
PLAYING (playbackSpeed provides the real speed)
PAUSED
ERROR
*/
static SYSTEM_STATUS AddErrorStateObject(STREAM_TYPE stream_type,STREAM_STATE stream,SP_REF_DEVICES_CONTEXT *ctx,LONG speed)
{
    SYSTEM_STATUS status  = VWSS_API_STATUS_OK;
    char error_code[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
    char input_required_type[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
    BOOLEAN error_status=false,input_object=false;
    char osd_msg[VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT]={0};
    ULONG ca_error_code = 0;

    VWSS_LOG_FN_ENTRY();

    status = GetErrorState(ctx,stream_type,error_code,&error_status,osd_msg,&input_object,input_required_type,&ca_error_code);
    if (status == VWSS_API_STATUS_OK)
    {
        status=AddPlayBackStateObject(error_status,stream_type,stream,speed,ctx);
    }

    if ((input_object == true) && (status == VWSS_API_STATUS_OK))
    {
        status = AddInputRequiredObjectToPlayerState(ctx,input_required_type,osd_msg);
    }
    if ((error_status == true) && (status == VWSS_API_STATUS_OK))
    {
        status = AddErrorObjectToPlayerState(ctx,error_code,osd_msg,ca_error_code);
    }

    VWSS_LOG_INFO(("AddPlayBackEOFAndErrorStateObject -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddInputRequiredObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx,char *input_required_code,char *osd_msg)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_PIN_ENTRY_REQUIRED)))        /*pinEntryRequired : */
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_MESSAGE,osd_msg)))   /*"message"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_MSG_TYPE,input_required_code)))   /*type:NUMBERENTRY"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))                    /*   } End of pinEntryRequired */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status=VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("AddErrorObjectToPlayerState  -- Exit  STATUS[0x%x]", status));
    return status;
}


static SYSTEM_STATUS AddPlayBackStateObject(BOOLEAN error_status,STREAM_TYPE stream_type,STREAM_STATE stream,LONG speed,SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    char stream_state[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT]={0};
        VWSS_LOG_FN_ENTRY();
    strcpy_s(stream_state,VWS_TEMP_STRING_LENGTH_16B,"ERROR");
      /*Determine state if it not error state as stream state from Engine doesnot give error state for  CA/DRM/signal error*/
    if (error_status == false)
    {
        switch (stream)
        {
            case STREAM_STATE_STARTED:
                    if ((speed == 0) && (stream_type != STREAM_TYPE_LIVE))
                {
                    strcpy_s(stream_state,VWS_TEMP_STRING_LENGTH_16B,"PAUSED");
                }
                else
                {
                    strcpy_s(stream_state,VWS_TEMP_STRING_LENGTH_16B,"PLAYING");
                }
            break;
            case STREAM_STATE_STOPPED:
                strcpy_s(stream_state,VWS_TEMP_STRING_LENGTH_16B,"STOPPED");
            break;
            case STREAM_STATE_START_FAILED:
            case STREAM_STATE_STOP_FAILED:
            case STREAM_STATE_NONE:
                strcpy_s(stream_state,VWS_TEMP_STRING_LENGTH_16B,"ERROR");
            break;
            case STREAM_STATE_STARTING:
            case STREAM_STATE_STOPPING:
            case STREAM_STATE_CREATED:
                strcpy_s(stream_state,VWS_TEMP_STRING_LENGTH_16B,"TRANSITIONING");
            break;
            default:
                status=VWSS_API_STATUS_ERROR;
            break;
        }
    }

    if (status == VWSS_API_STATUS_OK)
    {
        if (!SYSTEM_STATUS_IS_OK(status =VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_PLAYBACK_STATE, (const char*)stream_state) ))
            {
            VWSS_LOG_ERROR(("VWS_Format_string_Property_To_JSON."));
                    status = VWSS_API_STATUS_ERROR;
            }
        else
        {
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_INFO(("AddPlayBackStateObject-- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS AddErrorObjectToPlayerState(SP_REF_DEVICES_CONTEXT *ctx,char *error_code,char *osd_msg, ULONG ca_error_code)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&ctx->json_resp, JSON_STRING_ERROR)))        /*error : */
    {
        VWSS_LOG_ERROR(("VWS_JSON_AddItem failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&ctx->json_resp)))                  /*  { */
    {
        VWSS_LOG_ERROR(("VWS_JSON_StartObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_STRING_CODE,error_code)))   /*"code" : "ERROR_CA"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status =  VWS_Format_Uint32_Property_To_JSON(&ctx->json_resp,JSON_STRING_CA_ERROR_CODE,(uint32_t)ca_error_code)))   /*"code" : "ERROR_CA"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_DvbString_Property_To_JSON(&ctx->json_resp,JSON_STRING_MESSAGE,osd_msg)))   /*osd message"*/
    {
        VWSS_LOG_ERROR(("VWS_Format_DvbString_Property_To_JSON."));
        status = VWSS_API_STATUS_ERROR;
    }
    /*
    Parental rating will be added to the error object only if we have parental rating exceeded error.
    AddParentalRating() returns ERROR only if JSON property addition fails.
    In all other cases, the function returns OK.
    */
    else if (!SYSTEM_STATUS_IS_OK(status = AddParentalRating(ctx)))
    {
        VWSS_LOG_ERROR(("AddParentalRating failed."));
        status = VWSS_API_STATUS_ERROR;
    }

    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&ctx->json_resp)))                        /* } End of error */
    {
        VWSS_LOG_ERROR(("VWS_JSON_EndObject failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        status=VWSS_API_STATUS_OK;
    }
    VWSS_LOG_INFO(("AddErrorObjectToPlayerState  -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetErrorState(SP_REF_DEVICES_CONTEXT *ctx,STREAM_TYPE stream_type,char* error_code,BOOLEAN *error_status,char* msg,BOOLEAN *input_object,char *input_required_type, ULONG *ca_error_code)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(status = GetCAErrorState(ctx, stream_type, error_code, error_status,
                                                                            msg, input_object,input_required_type,ca_error_code)))
    {
        VWSS_LOG_ERROR(("GetCAErrorState Falied"));
    }
        /*Tuner status will have higher priotity as CA will be authorized again after signal restore*/
    else if (!SYSTEM_STATUS_IS_OK(status = GetTunerErrorState(ctx, stream_type, error_code, error_status,
                                                                            msg, input_object)))
    {
        VWSS_LOG_ERROR(("GetTunerErrorState Falied"));
    }

    VWSS_LOG_INFO(("GetErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static SYSTEM_STATUS GetCAErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type,
                                        char* error_code, BOOLEAN *error_status,
                                        char* msg,BOOLEAN *input_object,char *input_required_type,ULONG *ca_error_code)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    VIDEOGUARD_CA_STATUS  ca_status={0};
    int i=0;
    int msg_len=VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT;
    BOOLEAN is_current_service_scrambled=FALSE;

    VWSS_LOG_FN_ENTRY();

    is_current_service_scrambled = VIDEOGUARD_IsCurrentServiceScrambled();
    /* Don't add CA error for FTA services */
    if(is_current_service_scrambled == FALSE)
    {
        status = VWSS_API_STATUS_OK;
        return status;
    }

    if (OK !=ENGAPIVideoguardGetCAStatus (ctx->context_id,&ca_status))
    {
        VWSS_LOG_ERROR(("ENGAPIVideoguardGetCAStatus failed."));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        for (i=0;i<VWSS_CA_TOTAL_ERROR_NUM; ++i)
        {
            if (f_err_no[i].msg_number == ca_status.msg_number)
            {
                if ((ca_status.msg_number == APP_CA_MSG_PARENTAL_RATING_EXCEEDED) ||    /*These CA error will be come under input required object not error object*/
                        (ca_status.msg_number == APP_CA_MSG_SPENDING_LIMIT_EXCEEDED) ||
                         (ca_status.msg_number == APP_CA_MSG_CHANNEL_BLOCKED) ||
                         (ca_status.msg_number == APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED))
                {
                    *input_object=true;
                    strcpy_s(input_required_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,VWSS_REF_DEVICES_INPUT_OBJECT_NUMENTRY);
                }
                *error_status=true;
                strcpy_s(error_code,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,VWSS_REF_DEVICES_ERROR_OBJECT_CA);
                if (msg_len>strlen((const char*)f_err_no[i].msg_text))
                {
                    msg_len=strlen((const char*)f_err_no[i].msg_text);
                }
                memcpy_s(msg,VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT,f_err_no[i].msg_text,msg_len);
                *ca_error_code = ca_status.msg_number;
            }
        }
    }

    VWSS_LOG_INFO(("GetCAErrorState -- Exit  STATUS[0x%x] msg  :%s", status,msg));
    return status;
}

static SYSTEM_STATUS GetTunerErrorState(SP_REF_DEVICES_CONTEXT *ctx, STREAM_TYPE stream_type,
                                            char* error_code, BOOLEAN *error_status,
                                            char* msg,BOOLEAN *input_object)
{
    SYSTEM_STATUS status=VWSS_API_STATUS_OK;
    TUNING_STATUS tuning_status=TUNING_STATUS_LOCKED;
    TUNING_STATUS l_index = 0;
    REF_DEVICES_TUNER_ERROR_STATUS tuner_error_status[] = {
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_LIVE, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_NOT_LOCKED, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_SERVICE_UNAVAILABLE, GetTunerErrorSignalLoss},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_NOT_AVAILABLE, GetTunerErrorSignalError},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_LOCKED, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_SERVICE_RUNNING, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TS_ID_MISMATCH, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TUNING_ALT_FREQ, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_DELIVERY_NOT_FOUNT_IN_NIT, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_PMT_PID_UNAVAILABLE, GetTunerErrorNoPlayOut},
                                        {STREAM_TYPE_NONE, TUNING_STATUS_TUNER_NON_EXISTENT, GetTunerErrorTunerNonExistent}
                                                };

    VWSS_LOG_FN_ENTRY();

    if (OK != ENGAPITransportStreamGetContextTuningStatus(ctx->context_id, &tuning_status))
    {
         VWSS_LOG_ERROR(("ENGAPITransportStreamGetContextTuningStatus."));
                         status = VWSS_API_STATUS_ERROR;
    }
    else if (stream_type == STREAM_TYPE_NONE || stream_type == STREAM_TYPE_LIVE)
    {
        for (l_index = 0; l_index < NELEMENTS(tuner_error_status); l_index++)
        {
            if (tuner_error_status[l_index].stream_type == stream_type &&
                tuner_error_status[l_index].tuning_status == tuning_status)
            {
                *input_object=false;
                *error_status=true;
                /*Reset as there could be CA error also along with signal loss but signal loss has priority*/
                memset_s((char *)error_code, VWSS_MAX_PLAYERSTATE_ITEM_LENGHT, 0, VWSS_MAX_PLAYERSTATE_ITEM_LENGHT);
                memset_s((char *)msg, VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT, 0, VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT);
                tuner_error_status[l_index].get_tuning_error_state_func(error_code, msg);
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_INFO(("GetTunerErrorState -- Exit  STATUS[0x%x]", status));
    return status;
}

static void GetTunerErrorSignalLoss(char* error_code, char* msg)
{
    strcpy_s((char *)error_code,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT, VWSS_REF_DEVICES_ERROR_OBJECT_SIGNAL_LOSS);
    memcpy_s(msg,VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT,f_err_no[VWSS_SIGNAL_LOSS_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_SIGNAL_LOSS_ERROR_INDEX].msg_text));
}

static void GetTunerErrorSignalError(char* error_code, char* msg)
{
    strcpy_s((char *)error_code, VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,VWSS_REF_DEVICES_ERROR_OBJECT_SIGNAL);
    memcpy_s(msg,VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT,f_err_no[VWSS_SIGNAL_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_SIGNAL_ERROR_INDEX].msg_text));
}

static void GetTunerErrorNoPlayOut(char* error_code, char* msg)
{
    strcpy_s((char * )error_code, VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,VWSS_REF_DEVICES_ERROR_OBJECT_NO_PLAYOUT);
    memcpy_s(msg,VWSS_MAX_PLAYERSTATE_ERROR_STRING_LENGHT,f_err_no[VWSS_NO_PLAYOUT_ERROR_INDEX].msg_text, strlen((const char*)f_err_no[VWSS_NO_PLAYOUT_ERROR_INDEX].msg_text));
}

static void GetTunerErrorTunerNonExistent(char* error_code, char* msg)
{
    /* Currently nothing has been defined */
}

/*Itemtype as per VSDCP API 09 doc

LINEARTV  -> Broadcast content
RECORDING -> Recorded content (could be local or cDVR)
DOWNLOADEDVOD -> Downloaded content (local)
LINEAROTT -> Linear OTT from head end
VODOTT -> VOD from head end
REVIEWBUFFER -> Review buffer is being played.
CATCHUP -> Catchup content
RESTART -> Restart TV
TIMESHIFT -> Time shift TV
*/
static SYSTEM_STATUS AddPlayerStateItemType(STREAM_TYPE stream,SP_REF_DEVICES_CONTEXT *ctx)
{
     SYSTEM_STATUS status = VWSS_API_STATUS_OK;
     char stream_type[VWSS_MAX_PLAYERSTATE_ITEM_LENGHT] = {0};
     LOCATOR locator = {0};
     BOOLEAN is_download = FALSE;

    VWSS_LOG_FN_ENTRY();
    switch (stream)
    {
        case STREAM_TYPE_LIVE:
            strcpy_s(stream_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,"LINEARTV");
            break;
        case STREAM_TYPE_PLAYBACK:
            if (ctx->payload_params.ref_devices_notifcation_params.notification)
            {
                memcpy_s(&locator,sizeof(LOCATOR),&(ctx->payload_params.ref_devices_notifcation_params.locator),sizeof(LOCATOR));
            }
            else
            {
                if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
                {
                    VWSS_LOG_ERROR((" AddPlayerStateItemType, ENGAPIStreamStateGetCurrentDecoderLocator failed.."));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            if (status == VWSS_API_STATUS_OK)
            {
                if (XSTATUS_OK != ENGAPIXtvEimIsDownloadEvent(&locator,&is_download))                 /*Verify if it is PDL event or not */
                {
                    VWSS_LOG_ERROR((" AddPlayerStateItemType, ENGAPIXtvEimIsDownloadEvent"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                else if (is_download)
                {
                    strcpy_s(stream_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,"DOWNLOADEDVOD");
                }
                else
                {
                    strcpy_s(stream_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,"RECORDING");
                }
            }
            break;
        case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
            strcpy_s(stream_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,"REVIEWBUFFER");
            break;
        case STREAM_TYPE_NONE :
            strcpy_s(stream_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT, "NONE");
            break;
        default:
        status=VWSS_API_STATUS_ERROR;
        break;
    }

    if (status == VWSS_API_STATUS_OK)
    {
       status = VWS_Format_String_Property_To_JSON(&ctx->json_resp,JSON_REF_DEVICE_ITEM_TYPE, (char*)stream_type);
    }
    VWSS_LOG_INFO(("AddPlayerStateItemType -- Exit  STATUS[0x%x]", status));
     return status;
}


static SYSTEM_STATUS GetCommonInfo(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (IsRefDeviceRequestTypePrimary(ctx->ref_devices_req_type))
    {
        if (OK != ENGAPIContextGetPrimaryContextID(&ctx->context_id))
        {
            VWSS_LOG_ERROR(("ENGAPIContextGetPrimaryContextID failed."));
            status = VWSS_API_STATUS_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS InitialiseSPNotificationContext(SP_REF_DEVICES_CONTEXT *ctx)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE uri[VWSS_MAX_URI_LENGHT]={0};
    UBYTE ChipsetId[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&ctx->json_resp)))
        {
            VWSS_LOG_ERROR(("InitialiseJSONContext failed.."));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetDeviceId(ChipsetId )))
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed.."));
            break;
        }
        else
        {
            sprintf((char*)uri,"http:/%s/%s/%s/%s",REF_DEVICES,ChipsetId,REF_DEVICES_PLAYOUT,REF_DEVICES_PLAYOUT_MAIN);
            ctx->json_resp.respCb = NULL;
            ctx->json_resp.userData = NULL;
            ctx->ref_devices_req_type=REF_DEVICES_REQ_TYPE_MAIN_PLAYOUT;
            memcpy_s(ctx->request_params->path,VWSS_MAX_URI_LENGHT,uri,sizeof(uri));
        }
    }while (0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

