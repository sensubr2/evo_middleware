/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_ccs_put_resp.c
*  Author              :Naval
*  Originated          : 12 feb 2106
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module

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
#include "vwss_sp_ccs.h"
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
#include "vwss_sp_ccs_notification.h"

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
#include "xtvreviewbuffer.h"
#endif

#define DVB_CONTENT_PREFIX      "dvb://"
#define PVR_CONTEXT_PREFIX     "/pps/"


extern OS_EVENT *APP_EV_QUEUE;
static SYSTEM_STATUS ExtractLocatorFromInstanceID(SP_CCS_CONTEXT *ctx,LOCATOR *locator);

SYSTEM_STATUS  VWSS_ProcessSetSpeedRequest(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD *remote_action_payload = NULL;
    LOCATOR locator={0};
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION xconnection=XCONNECTION_INVALID;
    ULONG event=0;
    LONG speed=1000;
    UBYTE count=0;
    char num[3]={'\0'};
    BOOLEAN denominator=false;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLOCATOR xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("VWSS_ProcessSetSpeedRequest: %s\n", ctx->payload_params.playout_main_put_param.speed));

    while(ctx->payload_params.playout_main_put_param.speed[count] != '\0')
    {
        if(ctx->payload_params.playout_main_put_param.speed[count] == '-')
        {
            speed=-speed;
            count++;
        }
        else if(ctx->payload_params.playout_main_put_param.speed[count] >= '0' && ctx->payload_params.playout_main_put_param.speed[count] <= '9')
        {
            num[VWSS_LSB_PARAM]=ctx->payload_params.playout_main_put_param.speed[count];
            count++;
            if(ctx->payload_params.playout_main_put_param.speed[count] >= '0' && ctx->payload_params.playout_main_put_param.speed[count] <= '9')
            {
                num[VWSS_HSB_PARAM]=ctx->payload_params.playout_main_put_param.speed[count];
                count++;
            }
            if(denominator)
            {
                if(atoi(num)!=0)
                {
                    speed = speed/atoi(num);
                }
                else
                {
                    status = VWSS_API_STATUS_INVALID_PARAMETER;
                    break;
                }
            }
            else
            {
                speed=speed * atoi(num);
            }
        }
        else if(ctx->payload_params.playout_main_put_param.speed[count] == '\/')
        {
            count++;
            denominator=true;
            num[VWSS_LSB_PARAM]='\0';
            num[VWSS_HSB_PARAM]='\0';
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    }
    if(status == VWSS_API_STATUS_OK)
    {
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
        else
        {
            if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)
            {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        if ((RB_STATE_STARTED != XTVREVIEWBUFFER_GetRBSTATE() &&
                            RB_STATE_START_REQUESTED != XTVREVIEWBUFFER_GetRBSTATE()))
        {
            if (FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        }
        if(status == VWSS_API_STATUS_OK)
        {
            /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
            remote_action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));
            if(remote_action_payload != NULL)
            {

                remote_action_payload->action_type = REMOTE_ACTION_STREAMPLAYER_SET_SPEED;
                remote_action_payload->data.remote_play_params.playback_config.speed = speed;
                event=EV_VWSS_CCS_PLAYOUT_MAIN_SPEED;


                remote_action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
                remote_action_payload->data.remote_play_params.stream_type = stream_type;
                remote_action_payload->data.remote_play_params.locator = locator;
                if(OK != (status =OSQEasyPost((void *)&remote_action_payload,
                                             (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
                                            APP_EV_QUEUE,
                                            (UBYTE)OSGetTaskID(),
                                            (UBYTE)APP_TASK,event)))
                {
                    VWSS_LOG_ERROR(("VWSS_ProcessSetSpeedRequest OSQEasyPost  failed to App Q"));
                    /*Failure in API, hence data not not posted. So free it here only*/
                    APIFree(remote_action_payload);
                    remote_action_payload = NULL;
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

                }
            }
            else
            {
                VWSS_LOG_ERROR(("Memory allocation failure for action_payload !!!!"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        }
    }
    VWSS_LOG_INFO(("ProcessSetSpeedRequest -- Exit  STATUS[0x%x]", status));
    return status;

}

SYSTEM_STATUS  VWSS_ProcessSetPositionRequest(SP_CCS_CONTEXT * ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD *remote_action_payload = NULL;
    LOCATOR locator={0};
    STREAM_TYPE     stream_type = STREAM_TYPE_NONE;
    XCONNECTION     xconnection=XCONNECTION_INVALID;
    ULONG event=0;
    LONG position = 0;
    XDURATION real_duration = 0;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    XLOCATOR xlocator = {{{0}}};
    REVIEWBUFFER_START_STATE rbstart_error = REVIEWBUFFER_START_STATE_SUCCESS;
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("ParseipositionValue: %ld\n", ctx->payload_params.playout_main_put_param.position));

    if (OK != ENGAPIStreamStateGetCurrentDecoderLocatorEx(ctx->context_id, &locator))
    {
        VWSS_LOG_ERROR(("ENGAPIStreamStateGetCurrentDecoderLocator failed.."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if (XSTATUS_ERROR == ENGAPIStreamStateGetCurrentDecoderInfoEx(ctx->context_id, &xconnection, &stream_type))
    {
        VWSS_LOG_ERROR(("STREAM_GetStreamType failed."));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else if(NULL == (remote_action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD))))
    {
        VWSS_LOG_ERROR(("Memory allocation failure for action_payload !!!!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        if (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)
        {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
            if ((RB_STATE_STARTED != XTVREVIEWBUFFER_GetRBSTATE() &&
                                RB_STATE_START_REQUESTED != XTVREVIEWBUFFER_GetRBSTATE()))
            {
                if (FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rbstart_error, &xlocator))
                {
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        }
        if(status == VWSS_API_STATUS_OK)
        {

            if(XSTATUS_OK==ENGAPIStreamGetRealDuration(xconnection, &real_duration))
            {

                if(XSTATUS_OK==ENGAPIStreamStateGetPlayPosition(xconnection, &position))
                {
                    if (ctx->payload_params.playout_main_put_param.position*1000 + position  > real_duration)
                    {
                        VWSS_LOG_ERROR(("ProcessSetPositionRequest INVALID position\n"));
                        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                    }
                }
                else
                {
                    VWSS_LOG_ERROR(("ProcessSetPositionRequest ENGAPIStreamStateGetPlayPosition  failed  \n"));
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("ProcessSetPositionRequest ENGAPIStreamGetRealDuration  failed  \n"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }

            remote_action_payload->data.remote_play_params.playback_config.offset = XPOSITION_OFFSET_CURRENT;
            event=EV_VWSS_CCS_PLAYOUT_MAIN_POSITION;
            remote_action_payload->action_type = REMOTE_ACTION_STREAMPLAYER_SET_POSITION;
            remote_action_payload->data.remote_play_params.playback_config.position = ctx->payload_params.playout_main_put_param.position*1000 ;   /*sec to millsec */
            if((ctx->payload_params.playout_main_put_param.position) < 0)  /*if position is in backward direction from current play point*/
            {
                ctx->payload_params.playout_main_put_param.position = position + ctx->payload_params.playout_main_put_param.position*1000;
                remote_action_payload->data.remote_play_params.playback_config.offset=XPOSITION_OFFSET_START;
                remote_action_payload->data.remote_play_params.playback_config.position = ctx->payload_params.playout_main_put_param.position ;

            }
        }
        if((status == VWSS_API_STATUS_OK) && (remote_action_payload->data.remote_play_params.playback_config.position !=0) )  /*ignore position 0 as position is relative to current play position*/
        {
            remote_action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
            remote_action_payload->data.remote_play_params.stream_type = stream_type;
            remote_action_payload->data.remote_play_params.locator = locator;
            if(OK != (status =OSQEasyPost((void *)&remote_action_payload,
                      (UBYTE)sizeof(REMOTE_ACTION_PAYLOAD *),
                                APP_EV_QUEUE,
                                (UBYTE)OSGetTaskID(),
                                (UBYTE)APP_TASK,event)))
            {
                VWSS_LOG_ERROR(("ProcessSetSpeedAndPositionRequest OSQEasyPost  failed to App Q"));
                /*Failure in API, hence data not not posted. So free it here only*/
                APIFree(remote_action_payload);
                remote_action_payload = NULL;
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        else
        {
            /*Failure in API, hence data not not posted. So free it here only*/
            APIFree(remote_action_payload);
            remote_action_payload = NULL;
        }
    }

    VWSS_LOG_INFO(("ProcessPositionRequest -- Exit  STATUS[0x%x]", status));
    return status;

}


SYSTEM_STATUS  VWSS_ProcessSetVolumeAndMuteRequest(SP_CCS_CONTEXT *ctx)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    REMOTE_ACTION_PAYLOAD *action_payload = NULL;
    ULONG event=0;
    UBYTE vol_in_percentage = 0;
    BYTE min_level = 0;
    BYTE max_level = 0;
    BOOLEAN balance = 0;

        VWSS_LOG_FN_ENTRY();
        VWSS_LOG_INFO(( "VWSS_ProcessSetVolumeAndMuteRequest   volume level  %ld\n", ctx->payload_params.playout_main_put_param.volume_level));
        VWSS_LOG_INFO(("VWSS_ProcessSetVolumeAndMuteRequest mute  %d\n",ctx->payload_params.playout_main_put_param.mute));

        if(ctx->payload_params.playout_main_put_param.volume_level > 100 || ctx->payload_params.playout_main_put_param.volume_level < 0)   /*0 to 100 %*/
        {
              VWSS_LOG_ERROR(("VWSS_ProcessSetVolumeAndMuteRequest Invalid Value"));
              status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
            action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));

            if(action_payload != NULL)
            {
                action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
                event=EV_VWSS_CCS_PLAYOUT_MAIN_VOLUME;
                if(ctx->payload_params.playout_main_put_param.volume_level > 0 )
                {
                    action_payload->action_type = REMOTE_ACTION_SET_AUDIO_VOLUME;
                    /* EPG understands the percentage level and app also passes the same*/
                    action_payload->data.value = ctx->payload_params.playout_main_put_param.volume_level;

                }
                else
                {
                    action_payload->action_type = REMOTE_ACTION_SET_AUDIO_STATUS;
                    action_payload->data.enable=!ctx->payload_params.playout_main_put_param.mute;
                }
                if(OK != (status =OSQEasyPost((void *)&action_payload,
                                         (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
                                            APP_EV_QUEUE,
                                           (UBYTE)OSGetTaskID(),
                                           (UBYTE)APP_TASK,event)))
                {
                    VWSS_LOG_ERROR(("VWSS_ProcessSetVolumeAndMuteRequest OSQEasyPost  failed to App Q"));
                    /*Failure in API, hence data not not posted. So free it here only*/
                    APIFree(action_payload);
                    action_payload = NULL;
                    status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Memory allocation failure for action_payload !!!!"));
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
        }
        VWSS_LOG_INFO(("ProcessSetVolumeAndMuteRequest  -- Exit  STATUS[0x%x]", status));
        return status;
}
SYSTEM_STATUS  VWSS_ProcessStartPlayoutRequest(SP_CCS_CONTEXT *ctx)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    LOCATOR locator={0};
    REMOTE_ACTION_PAYLOAD *remote_action_payload = NULL;
    EPG_SERVICE_INFO serv_info = {{0}};

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(( "VWSS_ProcessStartPlayoutRequest position  %ld\n",ctx->payload_params.playout_main_put_param.position));
    VWSS_LOG_INFO((":VWSS_ProcessStartPlayoutRequest id %s\n",ctx->payload_params.playout_main_put_param.instance_id));

    /*sizeof(REMOTE_ACTION_PAYLOAD) is more than 128. So allocate from core heap and pass just the reference and free at handler*/
    remote_action_payload = (REMOTE_ACTION_PAYLOAD *)APIMalloc(sizeof(REMOTE_ACTION_PAYLOAD));

    if(remote_action_payload != NULL)
    {
        status = ExtractLocatorFromInstanceID(ctx,&locator);
        remote_action_payload->source = REMOTE_ACTION_SOURCE_COMPANION_DEVICE;
        remote_action_payload->data.remote_play_params.locator = locator;
        remote_action_payload->action_type = REMOTE_ACTION_STREAMPLAYER_PLAY_START;


        if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            remote_action_payload->data.remote_play_params.playback_config.position =  ctx->payload_params.playout_main_put_param.position*1000;
            remote_action_payload->data.remote_play_params.playback_config.offset=XPOSITION_OFFSET_START;
            remote_action_payload->data.remote_play_params.stream_type = STREAM_TYPE_PLAYBACK;
            locator.origin_type=ORIGIN_TYPE_LOCAL;

            if (XSTATUS_OK != ENGAPIXTVEIMIsValidXTVProgramID(
                    remote_action_payload->data.remote_play_params.locator.loc.xtv_prog_id))
            {
                VWSS_LOG_ERROR(("ProcessStartPlayoutRequest: invalid XProgram id"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }
        }
        else if (locator.loc_type == LOCATOR_TYPE_DVB_SERVICE )
        {
            remote_action_payload->data.remote_play_params.stream_type = STREAM_TYPE_LIVE;
        }
        if(status == VWSS_API_STATUS_OK)
        {
            if(OK != (status =OSQEasyPost((void *)&remote_action_payload,
                                             (UBYTE) sizeof(REMOTE_ACTION_PAYLOAD *),
                                            APP_EV_QUEUE,
                                            (UBYTE)OSGetTaskID(),
                                            (UBYTE)APP_TASK,(ULONG)EV_VWSS_CCS_PLAYOUT_MAIN)))
            {
                                            VWSS_LOG_ERROR(("OSQEasyPost  failed to App Q"));
                                            /*Failure in API, hence data not not posted. So free it here only*/
                                            APIFree(remote_action_payload);
                                            remote_action_payload = NULL;
                                            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;

            }
        }
        else
        {
            /*Failure in API, hence data not not posted. So free it here only*/
            APIFree(remote_action_payload);
            remote_action_payload = NULL;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Memory allocation failure for action_payload !!!!"));
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_INFO(("ProcessStartPlayoutRequest  -- Exit  STATUS[0x%x]", status));
    return status;


}

static SYSTEM_STATUS ExtractLocatorFromInstanceID(SP_CCS_CONTEXT *ctx,LOCATOR *locator)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE serv_ref_params_read = 0;
    LONG onid = 0;
    LONG tsid = 0;
    LONG svcid = 0;
    LONG xpid=0;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("ExtractLocatorFromInstanceID    %s\n",ctx->payload_params.playout_main_put_param.instance_id));


    /*Find out dvb if instance id contains dvb triplet*/
    if(strstr(ctx->payload_params.playout_main_put_param.instance_id,"dvb"))
    {

        locator->loc_type = LOCATOR_TYPE_DVB_SERVICE;
        sscanf((const char *)ctx->payload_params.playout_main_put_param.instance_id,DVB_CONTENT_PREFIX"%x.%x.%x",
                        (unsigned int *)&onid, (unsigned int *)&tsid,
                        (unsigned int *)&svcid);

        locator->loc.srv_ref.original_network_id=onid;
        locator->loc.srv_ref.transport_stream_id=tsid;
        locator->loc.srv_ref.service_id=svcid;


        VWSS_LOG_INFO(("ExtractLocatorFromInstanceID network Id =%04x transportId=%04x serviceId= %04x  lenght  %d\n",
                locator->loc.srv_ref.original_network_id,locator->loc.srv_ref.transport_stream_id,locator->loc.srv_ref.service_id,serv_ref_params_read));
    }
    else if(strstr(ctx->payload_params.playout_main_put_param.instance_id,"pps"))
    {
         locator->loc_type=LOCATOR_TYPE_XTV_EVENT;
         sscanf((const char *)ctx->payload_params.playout_main_put_param.instance_id,PVR_CONTEXT_PREFIX"%d",(unsigned int *)&xpid);
         locator->loc.xtv_prog_id=xpid;

         VWSS_LOG_INFO(("ExtractLocatorFromInstanceID xtv_prog_id =%ld \n",locator->loc.xtv_prog_id));
    }
    else
    {
        status =VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }
    VWSS_LOG_INFO(("ExtractLocatorFromInstanceID  -- Exit  STATUS[0x%x]", status));
    return status;
}


STATUS VWSS_CCS_SP_UpdatePinStatus(ULONG reason)
{
    STATUS status = OK;
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification=NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("\nVWSS_CCS_SP_UpdatePinStatus viewing_problem=%ld\n",reason));

    if((reason >= APPLICATION_STATUS_UPDATE_USER_PIN_REQUIRED_SERVICE_BLOCKED) &&
        (reason <= APPLICATION_STATUS_UPDATE_USER_PIN_CLEARED))
    {
            notification=VWS_alloc(sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));    /*Memory allocation is required as this is function arg for new thread*/
            if(notification !=NULL)
            {
                memset((void*)notification,0,sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
                strcpy((char*)notification->event_type,JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED);
                status=VWSS_ProcessPlayoutMainEventNotification((void *)notification);
               /*Client will free memory*/
            }
            else
            {
                VWSS_LOG_ERROR(("VWSS_CCS_SP_UpdatePinStatus: Malloc failed.."));
                status=ERROR;
            }
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_CCS_SP_UpdatePinStatus: Invalid Parameter.."));
        status=ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



