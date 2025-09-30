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
*  Author              :Devendra Rao , Anil Chatty
*  Originated          : 28 june 2016
*
*  Description         : This file provides the remote action flavour of
*                        implementation for the REF DEVICES API
*                        where JEPG performs required actions.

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

#include "stream.h"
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
#include "lpsapi_util.h"

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
#include "xtvreviewbuffer.h"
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
#include "vwss_sp_ref_devices.h"
#include "vws_platform.h"

/*data provider includes*/
#include "dp_query.h"
#include "dp_db_planner.h"

extern OS_EVENT *APP_EV_QUEUE;

static SYSTEM_STATUS ExtractLocatorFromInstanceID(UBYTE *instance_id, LONG position, LOCATOR *locator);
static SYSTEM_STATUS postToAppEventQueue(REMOTE_ACTION_PAYLOAD *payload, ULONG event);
static SYSTEM_STATUS ValidatePosition(ULONG prog_id, LONG position);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static SYSTEM_STATUS mapRBStateToVWSStatus(REVIEWBUFFER_START_STATE rb_state);
#endif

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetSpeedRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS         status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    LOCATOR               locator = {0};
    STREAM_TYPE           stream_type = STREAM_TYPE_NONE;
    XCONNECTION           xconnection = XCONNECTION_INVALID;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLOCATOR                 xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("speed: %d", ctx->payload_params.playout_main_put_param.speed));

    if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocator failed.."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("STREAM_GetStreamType failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if((STREAM_TYPE_LIVE == stream_type) && (VWSS_SPEED_DECIMAL_VALUE_1X != ctx->payload_params.playout_main_put_param.speed)
             && (ctx->payload_params.playout_main_put_param.speed > 0))
    {
        VWSS_LOG_ERROR(("cannot fast forward on live."));
        status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
    }
    else
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        /*In case Review buffer playback failed speed cannot be set.
          Map the error code with the corresponding VWS status.*/
        if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type &&
            RB_STATE_STARTED != (rbstart_error = XTVREVIEWBUFFER_GetRBSTATE()) &&
            RB_STATE_START_REQUESTED != rbstart_error &&
            FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))
        {
            status = mapRBStateToVWSStatus(rbstart_error);
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        if(status == VWSS_API_STATUS_OK)
        {
            remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_SET_SPEED;
            remote_action_payload.data.remote_play_params.playback_config.speed = ctx->payload_params.playout_main_put_param.speed;


            remote_action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
            remote_action_payload.data.remote_play_params.stream_type = stream_type;
            remote_action_payload.data.remote_play_params.locator = locator;

            VWSS_LOG_INFO(( "posting speed to event queue"));
            status = postToAppEventQueue(&remote_action_payload, (ULONG)EV_VWSS_CCS_PLAYOUT_MAIN_SPEED);
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetPositionRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS         status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};
    LOCATOR               locator = {0};
    STREAM_TYPE           stream_type = STREAM_TYPE_NONE;
    XCONNECTION           xconnection=XCONNECTION_INVALID;
    LONG                  position = 0;
    LONG                  current_position = 0;
    XDURATION             real_duration = 0;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLOCATOR                 xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;
    RB_STATES                rb_state = RB_STATE_NONE;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    VWSS_LOG_FN_ENTRY();

    /*epg expects position value in milliseconds, converting seconds to millseconds */
    position = ctx->payload_params.playout_main_put_param.position * 1000L;

    VWSS_LOG_INFO(("passed position [%ld], position in milliseconds [%ld]",\
                    ctx->payload_params.playout_main_put_param.position, position));

    if(OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocatorEx failed"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderInfoEx failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(STREAM_TYPE_LIVE == stream_type)
    {/*changing position on broadcast live is not allowed.*/
        VWSS_LOG_ERROR(("cannot change position during broadcast live playback"));
        status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
    }
    else
    {

        VWSS_LOG_INFO(("stream_type [0x%x]", stream_type));

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        /*In case Review buffer playback failed position cannot be set.
          Map the error code with the corresponding VWS status.*/
        if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type &&
            RB_STATE_STARTED != (rb_state = XTVREVIEWBUFFER_GetRBSTATE()) &&
            RB_STATE_START_REQUESTED != rb_state &&
            FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))
        {
            status = mapRBStateToVWSStatus(rbstart_error);
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

        if(status == VWSS_API_STATUS_OK)
        {
            if(XSTATUS_OK != ENGAPIStreamGetRealDuration(xconnection, &real_duration))
            {
                VWSS_LOG_ERROR(("ENGAPIStreamGetRealDuration  failed"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
            {
                VWSS_LOG_INFO(("real_duration [%ld], passed position value in milliseconds [%ld]", real_duration,position));
                if(XSTATUS_OK != ENGAPIStreamStateGetPlayPosition(xconnection, &current_position))
                {
                    VWSS_LOG_ERROR(("ENGAPIStreamStateGetPlayPosition  failed"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
                else
                {

                    VWSS_LOG_INFO(("current_position [%ld], position to be set [%ld]", current_position,position));

                    if (position < 0 || position > real_duration)
                    {
                        VWSS_LOG_ERROR(("invalid position value."));
                        status = VWSS_API_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        remote_action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
                        remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_SET_POSITION;
                        remote_action_payload.data.remote_play_params.playback_config.offset = XPOSITION_OFFSET_START;
                        remote_action_payload.data.remote_play_params.playback_config.position = position;
                        remote_action_payload.data.remote_play_params.stream_type = stream_type;
                        remote_action_payload.data.remote_play_params.locator = locator;

                        VWSS_LOG_INFO(( "posting position to event queue"));
                        status = postToAppEventQueue(&remote_action_payload,(ULONG)EV_VWSS_CCS_PLAYOUT_MAIN_POSITION);
                     }
                }
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetVolumeAndMuteRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS         status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD action_payload_vLevel = {0};
    REMOTE_ACTION_PAYLOAD action_payload_mute = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(( "volume level  [%ld], mute  [%d]", ctx->payload_params.playout_main_put_param.volume_level
                                                     ,ctx->payload_params.playout_main_put_param.mute));
    /*0 to 100 %*/
    if(ctx->payload_params.playout_main_put_param.volume_level > REF_DEVICES_MAX_VOLUMELEVEL
        || ctx->payload_params.playout_main_put_param.volume_level < REF_DEVICES_MIN_VOLUMELEVEL)
    {
          VWSS_LOG_ERROR(("volume level not in range : [%d to %d] (includes %d and %d)"
            ,REF_DEVICES_MIN_VOLUMELEVEL,REF_DEVICES_MAX_VOLUMELEVEL,REF_DEVICES_MIN_VOLUMELEVEL,REF_DEVICES_MAX_VOLUMELEVEL));
          status = VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        action_payload_mute.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
        action_payload_vLevel.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;

        /*setting voluem level*/
        action_payload_vLevel.action_type = REMOTE_ACTION_SET_AUDIO_VOLUME;
        /* EPG understands the percentage level and app also passes the same*/
        action_payload_vLevel.data.value = ctx->payload_params.playout_main_put_param.volume_level;

        /*setting mute value*/
        action_payload_mute.action_type = REMOTE_ACTION_SET_AUDIO_STATUS;
        action_payload_mute.data.enable=!ctx->payload_params.playout_main_put_param.mute;

        VWSS_LOG_INFO(("posting volume level to event queue"));
        if(VWSS_API_STATUS_OK == (status = postToAppEventQueue(&action_payload_vLevel, (ULONG)EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME)))
        {
            VWSS_LOG_INFO(("posting volume status to event queue"));
            status = postToAppEventQueue(&action_payload_mute, (ULONG)EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME);
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ExtractLocatorFromInstanceID(UBYTE *instance_id, LONG position, LOCATOR *locator)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LONG          onid = 0;
    LONG          tsid = 0;
    LONG          svcid = 0;
    SHORT         sscanf_retrun_value = 0;
    char          sub_string[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN]={0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("instance_id %s",instance_id));

    /*Find out dvb if instance id contains dvb triplet*/
    if(ERR_IS_OK(strstr_s((char *)instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
       REF_DEVICES_DVB_CONTENT_PREFIX, strlen(REF_DEVICES_DVB_CONTENT_PREFIX), (char **)&sub_string)))
    {
        locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        sscanf_retrun_value = sscanf((const char *)instance_id,REF_DEVICES_DVB_CONTENT_PREFIX"%x.%x.%x",
                        (unsigned int *)&onid, (unsigned int *)&tsid,
                        (unsigned int *)&svcid);
        if(EOF == sscanf_retrun_value)
        {
            VWSS_LOG_ERROR(("error in scaning string."));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if(3 != sscanf_retrun_value)
        {
            VWSS_LOG_ERROR(("invalid DVB locator."));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else if(position > 0)
        {/*starting at an offset position on broadcast live is not allowed.*/
            VWSS_LOG_ERROR(("starting at an offset position on broadcast live is not allowed."));
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        }
        else
        {
            locator->loc.srv_ref.original_network_id=onid;
            locator->loc.srv_ref.transport_stream_id=tsid;
            locator->loc.srv_ref.service_id=svcid;
            VWSS_LOG_INFO(("network Id =%04x transportId=%04x serviceId= %04x",
                    locator->loc.srv_ref.original_network_id,
                    locator->loc.srv_ref.transport_stream_id,
                    locator->loc.srv_ref.service_id));
        }
    }
    else if(ERR_IS_OK(strstr_s((char *)instance_id, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,\
            REF_DEVICES_PVR_CONTEXT_PREFIX, strlen(REF_DEVICES_PVR_CONTEXT_PREFIX), (char **)&sub_string)))
    {
        if(OK != LPS_API_UTIL_GetLocatorFromCU(instance_id, locator))
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_ERROR(("invalid instance id [%s]",instance_id));
        }
        else if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
        {
            if(XSTATUS_OK != ENGAPIXTVEIMIsValidXTVProgramID(locator->loc.xtv_prog_id))
            {
                VWSS_LOG_ERROR(("invalid XProgram id [%d]",locator->loc.xtv_prog_id));
                status = VWSS_API_STATUS_INVALID_PARAMETER;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = ValidatePosition(locator->loc.xtv_prog_id, position)))
            {
                VWSS_LOG_ERROR(("ValidatePosition failed [0x%x]",status));
            }
        }

        VWSS_LOG_INFO(("CI[%s] xtv_prog_id =[%ld] loc_type[%d]",
                instance_id,
                locator->loc.xtv_prog_id,
                locator->loc_type));
    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("invalid instance id [%s]",instance_id));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessStartPlayoutRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LOCATOR locator={0};
    REMOTE_ACTION_PAYLOAD remote_action_payload = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("position [%ld], id [%s]",ctx->payload_params.playout_main_put_param.position,\
                    ctx->payload_params.playout_main_put_param.instance_id));

    if(VWSS_API_STATUS_OK == (status = ExtractLocatorFromInstanceID(ctx->payload_params.playout_main_put_param.instance_id,
                                        ctx->payload_params.playout_main_put_param.position*1000,
                                        &locator)))
    {
        remote_action_payload.source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
        remote_action_payload.data.remote_play_params.locator = locator;
        remote_action_payload.action_type = REMOTE_ACTION_STREAMPLAYER_PLAY_START;

        if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            remote_action_payload.data.remote_play_params.playback_config.position = ctx->payload_params.playout_main_put_param.position*1000;
            remote_action_payload.data.remote_play_params.playback_config.offset = XPOSITION_OFFSET_START;
            remote_action_payload.data.remote_play_params.stream_type = STREAM_TYPE_PLAYBACK;
            locator.origin_type = ORIGIN_TYPE_LOCAL;
        }
        else if (locator.loc_type == LOCATOR_TYPE_DVB_SERVICE )
        {
            remote_action_payload.data.remote_play_params.stream_type = STREAM_TYPE_LIVE;
        }

        VWSS_LOG_INFO(("posting playout main to event queue"));
        status = postToAppEventQueue(&remote_action_payload, (ULONG)EV_VWSS_CCS_PLAYOUT_MAIN);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*payload is assumed to be non-null*/
static SYSTEM_STATUS postToAppEventQueue(REMOTE_ACTION_PAYLOAD *payload, ULONG event)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD *remote_action_payload;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("posting event [0x%x]",event));

    /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
    if(NULL == (remote_action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD))))
    {
        VWSS_LOG_ERROR(("APIMalloc failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        *remote_action_payload = *payload;
        if(OK != (OSQEasyPost((void *)&remote_action_payload,
            (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
            APP_EV_QUEUE,
            (UBYTE)OSGetTaskID(),
            (UBYTE)APP_TASK, event)))
        {
            VWSS_LOG_ERROR(("OSQEasyPost  failed to App Q"));
            /*Failure in API, hence data not not posted. So free it here only*/
            APIFree(remote_action_payload);
            remote_action_payload = NULL;
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ValidatePosition(ULONG prog_id, LONG position)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    DBP_CONTENT_REQUEST         request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT  req_res = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_RES_PROP_VALUE  prop_val[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_PROPERTY        ppvr_property[] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG                       prop_id_list[]  = {EMD_PLANNER_PROP_RECORD_DURATION};
    ULONG                       real_duration = 0;
    UBYTE                       offset = 0;

    VWSS_LOG_FN_ENTRY();

    if(position < 0)
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("invalid position[%d]",position));
    }
    else if(0 == position)
    {/*start playback from beginning.*/
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("will start playback from beginning"));
    }
    else
    {
        /* Request properties */
        req_res.request = &request;
        request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];
        request.num_of_req_results = 1;
        request.prep_stmt_idx = PVRDB_SQL_PREPARE_STMT_GET_CDS_PROP_BY_PROGID;

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property,EMD_PLANNER_PROP_PROGRAMID,
            prog_id, request.filter_content.num_of_properties);

        /* Responce properties */
        req_res.result = &result;
        result.content_res_props = &prop_val[0];
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &real_duration, offset);

        if(SYSTEM_STATUS_IS_OK(status = DBP_GetContentPropertiesEx(&req_res)))
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            if(position <= *req_res.result->content_res_props->integer_value)
            {
                status = VWSS_API_STATUS_OK;
            }
        }
        else
        {
            status = VWSS_UTIL_MapDpToVwsApiStatus(status);
        }
        VWSS_LOG_INFO(("status[0x%x] prog_id[%lu] duration[%lu] position[%d]",
                       status, prog_id, *req_res.result->content_res_props->integer_value,position));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static SYSTEM_STATUS mapRBStateToVWSStatus(REVIEWBUFFER_START_STATE rb_state)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("rb_state [%d]",rb_state));

    switch(rb_state)
    {
        case REVIEWBUFFER_START_STATE_HDD_POWER_OFF:/*403*/
            status = VWSS_API_STATUS_SERVICE_UNAVAILABLE;
            break;
        case REVIEWBUFFER_START_STATE_PVR_NOT_ENABLED:/*403*/
        case REVIEWBUFFER_START_STATE_XTV_NOT_SUPPORTED:/*403*/
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUBSCRIBED;
            break;
        case REVIEWBUFFER_START_STATE_CARD_ERROR:/*403*/
            status = VWSS_API_STATUS_CA_ERROR;
            break;
        case REVIEWBUFFER_START_STATE_NOT_ALLOWED_SERVICE:/*403*/
            status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
            break;
        case REVIEWBUFFER_START_STATE_LIVE_IN_FASTZAP:/*500*/
        case REVIEWBUFFER_START_STATE_EVENT_NOT_FOUND:/*500*/
        case REVIEWBUFFER_START_STATE_UNKNOWN:/*500*/
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        default:
            /*unknown.RB state*/
            VWSS_LOG_WARN(("in 'default' case for rb_state [%d]",rb_state));
            break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetAudioTrackRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    return VWSS_API_STATUS_SERVICE_UNAVAILABLE;
}

SYSTEM_STATUS  VWSS_Ref_Devices_ProcessSetTextTrackRequest(SP_REF_DEVICES_CONTEXT *ctx)
{
    return VWSS_API_STATUS_SERVICE_UNAVAILABLE;
}

