/*****************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :
*  File Name           :  oipfpeer_videobroadcast.c
*  Author              :  Ravi Sarda
*
*  Description         :
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include "type.h"
#include <ebl.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include <slim/hbbtv/oipfpeer.h>

#include "hditype.h"
#include "apitype.h"
#include "apicagen.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "appbase.h"
#include "apiinit.h"
#include "apidld.h"
#include "apicontext.h"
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
#include "transportstream.h"
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"
#include "appevent.h"
#include "onsim.h"
#include "blocked.h"
#include "favourites.h"
#include "autofav.h"
#include "profile.h"
#include "servicequery.h"
#include "system.h"

#include <slim/hbbtv/oipf_externalevents.h>
#include <slim/basis/base.h>
#include <slim/hbbtv/oipfpeer.h>

#include "nfengine_intf.h"
#include "nfengine_inc.h"
#include "netappdef.h"

#include "netfrontdebug.h"
#include "netfronteventhandler.h"
#include "nfpeerhandler.h"
#include "nfvideo.h"

#include "servicelist.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_HBBTV_DBG(params)
#else
    #define NF_DBG(params)
#endif


#ifdef SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR

static TOIPFInstanceID f_oipf_instance                 = {0};
static STATUS SetRequestedChannel(VIDEOBROADCAST_OBJECT_DATA* in_user_data, OIPFSetChannelMethodEnum in_method, OIPFVideoBroadCastErrorStateEnum* out_error_state);
static STATUS SetSpecificChannel(slim_char *in_ccid, VIDEOBROADCAST_OBJECT_DATA* in_videobroadcast_object_data, OIPFVideoBroadCastErrorStateEnum* out_error_state);
static STATUS SelectService(LOCATOR* in_loc, VIDEOBROADCAST_OBJECT_DATA* in_videobroadcast_object_data, OIPFVideoBroadCastErrorStateEnum* out_error_state);
static STATUS ChangePlayState(VIDEOBROADCAST_OBJECT_DATA* in_user_data, OIPFVideoBroadCastPlaystateEnum in_play_state, OIPFVideoBroadCastErrorStateEnum* out_error_state);
static void SendFullScreenChangeEvent(TOIPFInstanceID *oipf_instance);

static void HandleChannelChangeCallback(CHANNEL_CHANGE_STATUS* channel_change_status, NDSVideoBroadcastData *in_instance);

TOIPFInstanceID *VIDEOBROADCAST_GetInstance(void)
{
    TOIPFInstanceID * instance = NULL;
    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = NULL;

    NF_ENTRY_DBG(("VIDEOBROADCAST_GetInstance"));

    videobroadcast_object_data = SERVICELIST_GetActiveObject();
    instance = &(videobroadcast_object_data->user_data);
    NF_DBG(("VIDEOBROADCAST_GetInstance: videobroadcast_object_data[%p], instance[%p]", videobroadcast_object_data, instance));

    NF_EXIT_DBG(("VIDEOBROADCAST_GetInstance"));

    return instance;
}

slim_int VIDEOBROADCAST_CreateInstance(TOIPFContext in_ctx, TOIPFInstanceID *in_video_broadcast)
{
    STATUS  status = ERROR;
    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = NULL;

    NF_ENTRY_DBG(("VIDEOBROADCAST_CreateInstance"));

    in_video_broadcast->fUserData = NULL;
    videobroadcast_object_data = SERVICELIST_CreateInstance((NDSVideoBroadcastData*)in_video_broadcast, HandleChannelChangeCallback);
    if (videobroadcast_object_data != NULL)
    {
        in_video_broadcast->fUserData = (slim_opaque)videobroadcast_object_data;
        status = OK;
    }
    else
    {
        NF_ERROR_DBG(("VIDEOBROADCAST_CreateInstance: videobroadcast_object_data is NULL"));
    }
    NF_DBG(("VIDEOBROADCAST_CreateInstance: videobroadcast_object_data[%p], status[0x%x]", videobroadcast_object_data, status));
    NF_EXIT_DBG(("VIDEOBROADCAST_CreateInstance"));
    return status;
}

void VIDEOBROADCAST_DiscardInstance(TOIPFContext in_ctx, TOIPFInstanceID *in_video_broadcast)
{
    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = NULL;

    NF_ENTRY_DBG(("VIDEOBROADCAST_DiscardInstance"));

    if (in_video_broadcast->fUserData != slim_nil)
    {
        videobroadcast_object_data = (VIDEOBROADCAST_OBJECT_DATA*)(in_video_broadcast->fUserData);
        SERVICELIST_DiscardInstance(videobroadcast_object_data);
        in_video_broadcast->fUserData = slim_nil;
    }
    else
    {
        NF_ERROR_DBG(("VIDEOBROADCAST_DiscardInstance: videobroadcast_object_data is NULL"));
    }
    NF_DBG(("VIDEOBROADCAST_DiscardInstance: videobroadcast_object_data[%p]", videobroadcast_object_data));
    NF_EXIT_DBG(("VIDEOBROADCAST_DiscardInstance"));
}


slim_int OIPFVideoBroadcast_UpdateScreenRectanglePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height)
{
    slim_int oipf_result   = SLIM_E_GENERIC;
    STATUS   status = ERROR;
    TRect rect;

    /* Initialize structure elements individualy to avoid ARM compilation Error */
    rect.fX = 0;
    rect.fY = 0;
    rect.fWidth = 0;
    rect.fHeight = 0;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_UpdateScreenRectanglePeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_UpdateScreenRectanglePeer: in_ctx[%p] in_instance[%p] in_x[%d] in_y[%d] in_width[%d] in_height[%d]",
        in_ctx, in_instance, in_x, in_y, in_width, in_height));

    if ((slim_nil != in_instance) && (0 <= in_x) && (0 <= in_y) && (0 < in_width) && (0 < in_height)
        && (NULL != in_instance->fUserData))
    {
        NF_DBG(("OIPFVideoBroadcast_UpdateScreenRectanglePeer: instance[%p]", in_instance->fUserData));
        oipf_result   = SLIM_E_OK;

        rect.fX = in_x;
        rect.fY = in_y;
        rect.fWidth = in_width;
        rect.fHeight = in_height;

        status = NFVIDEO_SetOutputWindow(&rect);

        if (OK != status)
        {
            NF_ERROR_DBG((
                "OIPFVideoBroadcast_UpdateScreenRectanglePeer: NFVIDEO_SetOutputWindow failed, Err[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_UpdateScreenRectanglePeer: Invalid arg(s)"));
    }

    NF_DBG(("OIPFVideoBroadcast_UpdateScreenRectanglePeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFVideoBroadcast_UpdateScreenRectanglePeer"));
    return(oipf_result);
}


slim_bool OIPFVideoBroadcast_GetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    BOOLEAN is_fullscreen = FALSE;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetFullScreenPeer"));

    is_fullscreen = NFVIDEO_IsFullScreen();

    NF_EXIT_DBG(("OIPFVideoBroadcast_GetFullScreenPeer"));

    return is_fullscreen;
}


void OIPFVideoBroadcast_SetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen)
{
    slim_int oipf_result   = SLIM_E_GENERIC;
    STATUS   status = ERROR;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_SetFullScreenPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_SetFullScreenPeer: in_ctx[%p] in_instance[%p] in_fullscreen[%d]",
        in_ctx, in_instance, in_fullscreen));

    if ((slim_nil != in_instance) && (NULL != in_instance->fUserData))
    {
        NF_DBG(("OIPFVideoBroadcast_SetFullScreenPeer: player_instance[%p]", in_instance->fUserData));
        oipf_result   = SLIM_E_OK;
        status = ENGAPISystemEnableIOVideoWindows(FALSE, ((FALSE == in_fullscreen) ? TRUE : FALSE));

        if (OK == status)
        {
            if (slim_true == in_fullscreen)
            {
                SendFullScreenChangeEvent(&f_oipf_instance);
            }
        }
        else
        {
            NF_ERROR_DBG((
                "OIPFVideoBroadcast_SetFullScreenPeer: NFVIDEO_SetFullScreen failed, Err[%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_SetFullScreenPeer: NULL arg(s)"));
    }

    NF_DBG(("OIPFVideoBroadcast_SetFullScreenPeer: oipf_result[%d]", oipf_result));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SetFullScreenPeer"));

}

OIPFVideoBroadCastPlaystateEnum OIPFVideoBroadcast_GetPlayStatePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{

    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = NULL;
    OIPFVideoBroadCastPlaystateEnum play_state = OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED;

    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetPlayStatePeer"));
    if (in_instance->fUserData != slim_nil)
    {
        videobroadcast_object_data = (VIDEOBROADCAST_OBJECT_DATA*)(in_instance->fUserData);
        play_state = videobroadcast_object_data->play_state;
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_GetPlayStatePeer: videobroadcast_object_data is NULL"));
    }
    NF_DBG(("OIPFVideoBroadcast_GetPlayStatePeer: play_state[%d]", play_state));
    NF_EXIT_DBG(("OIPFVideoBroadcast_GetPlayStatePeer"));

    return play_state;
}

slim_int OIPFVideoBroadcast_CreateChannelCCIDDirectPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_dsd, slim_int in_sid, OIPFString* out_ccid)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_CreateChannelCCIDDirectPeer"));
    *out_ccid = slim_nil;
    NF_EXIT_DBG(("OIPFVideoBroadcast_CreateChannelCCIDDirectPeer"));
    return SLIM_E_GENERIC;
}

slim_int OIPFVideoBroadcast_CreateChannelCCIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_idType, slim_int in_onid, slim_int in_tsid, slim_int in_sid, slim_int in_sourceId, slim_char* in_ipBroadcastID, OIPFString *out_ccid)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_CreateChannelCCIDPeer"));
    *out_ccid = slim_nil;
    NF_EXIT_DBG(("OIPFVideoBroadcast_CreateChannelCCIDPeer"));
    return SLIM_E_GENERIC;
}

slim_int OIPFVideoBroadcast_GetCurrentChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_ccID)
{
    STATUS status = ERROR;
    slim_int ret_val = SLIM_E_GENERIC;
    slim_char ccid [MAX_CCID_LEN] = {0};

    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetCurrentChannelPeer"));
    status = SERVICELIST_GetCurrentChannelccid(ccid);
    if (status == OK)
    {
        if(out_ccID != NULL)
        {
            *out_ccID = OIPF_AllocateString(ccid, slim_strlen(ccid));
            ret_val = SLIM_E_OK;
        }
        else
        {
            NF_ERROR_DBG(("OIPFVideoBroadcast_GetCurrentChannelPeer: out_ccID is NULL"));
        }
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_GetCurrentChannelPeer: SERVICELIST_GetCurrentChannelccid returned ERROR"));
    }
    NF_EXIT_DBG(("OIPFVideoBroadcast_GetCurrentChannelPeer"));
    return ret_val;
}

void OIPFVideoBroadcast_SetChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFSetChannelMethodEnum in_method,
                                       slim_char *in_ccid, slim_bool in_trickplay, slim_char *in_contentAccessDescriptorURL, slim_int in_offset)
{
    STATUS status = OK;
    OIPFVideoBroadCastPlaystateEnum play_state = OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED;
    OIPFVideoBroadCastErrorStateEnum error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_NONE;
    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = NULL;
    CHANNEL_CHANGE_STATUS payload = {NULL, {0}, slim_false, OIPF_VIDEOBROADCAST_ERRORSTATE_NONE};

    NF_ENTRY_DBG(("OIPFVideoBroadcast_SetChannelPeer"));
    NF_PARAM_DBG(("OIPFVideoBroadcast_SetChannelPeer: in_ctx[%p], in_instance[%p], in_method[%d], in_ccid[%s], in_trickplay[%d], in_contentAccessDescriptorURL[%s], in_offset[%d]",
                in_ctx, in_instance, in_method, in_ccid, in_trickplay, in_contentAccessDescriptorURL, in_offset));
    if (in_instance->fUserData != slim_nil)
    {
        videobroadcast_object_data = (VIDEOBROADCAST_OBJECT_DATA*)(in_instance->fUserData);
        play_state = videobroadcast_object_data->play_state;
        NF_DBG(("OIPFVideoBroadcast_SetChannelPeer: play_state[%d]", play_state));
        /*if the object is in unrealized state, then change the state to presenting or connecting.*/
        if (play_state == OIPF_VIDEOBROADCAST_PLAYSTATE_UNREALIZED)
        {
            if (in_method == OIPF_SETCHANNEL_BINDCURRENT)
            {
                status = ChangePlayState(videobroadcast_object_data, OIPF_VIDEOBROADCAST_PLAYSTATE_PRESENTING, &error_state);
            }
            else
            {
                status = ChangePlayState(videobroadcast_object_data, OIPF_VIDEOBROADCAST_PLAYSTATE_CONNECTING, &error_state);
            }
            if (status != OK)
            {
                NF_ERROR_DBG(("OIPFVideoBroadcast_SetChannelPeer: Another object is already active, request can not be completed.error_state[%d]", error_state));
            }
        }

        if (status == OK)
        {
            switch(in_method)
            {
            case OIPF_SETCHANNEL_SPECIFIC:
                status = SetSpecificChannel(in_ccid, videobroadcast_object_data, &error_state);
                break;

            case OIPF_SETCHANNEL_NEXT:
            case OIPF_SETCHANNEL_PREVIOUS:
                status = SetRequestedChannel(videobroadcast_object_data, in_method, &error_state);
                break;

            default:
                break;
            }
        }

        if (error_state == OIPF_VIDEOBROADCAST_ERRORSTATE_NONE)
        {
            NF_DBG(("OIPFVideoBroadcast_SetChannelPeer: Channel change succeeded."));
            payload.channel_change_success = slim_true;
        }

        else
        {
            NF_ERROR_DBG(("OIPFVideoBroadcast_SetChannelPeer: Channel change failed, error_state = [%d].", error_state));
            payload.error_state = error_state;
            payload.channel_change_success = slim_false;
        }

        videobroadcast_object_data->user_data = *in_instance;
        APIStrCpy(payload.in_ccid, in_ccid);
        payload.video_broadcast_data = videobroadcast_object_data;
        ENGAPISystemSendSelfEvent(AP_EV_ITV_CHANNEL_CHANGE, &payload, sizeof(CHANNEL_CHANGE_STATUS));
    }
    else
    {
        NF_ERROR_DBG(("OIPFVideoBroadcast_SetChannelPeer: in_instance->fUserData is NULL"));
    }
    NF_EXIT_DBG(("OIPFVideoBroadcast_SetChannelPeer"));
}

static void HandleChannelChangeCallback(CHANNEL_CHANGE_STATUS* channel_change_status, NDSVideoBroadcastData *in_instance)
{
    VIDEOBROADCAST_OBJECT_DATA* videobroadcast_object_data = slim_nil;
    STATUS status = ERROR;

    NF_DBG(("HandleChannelChangeCallback "));

    videobroadcast_object_data = (VIDEOBROADCAST_OBJECT_DATA*)(in_instance->fUserData);
    if(channel_change_status != NULL && videobroadcast_object_data != NULL)
    {
        videobroadcast_object_data->is_tune_in_progress = FALSE;
        if (channel_change_status->channel_change_success)
        {
            ENGAPISystemEnableVideoPlane(TRUE);
            /*Creates a ChannelChangeSucceeded and fires it at a specified VideoBroadcast object*/
            OIPFVideoBroadcast_GenerateChannelChangeSucceeded (0, in_instance,
                                                                channel_change_status->in_ccid);
            NF_DBG(("HandleChannelChangeCallback: OIPFVideoBroadcast_GenerateChannelChangeSucceeded: in_ccid[%s]", channel_change_status->in_ccid));
            if (videobroadcast_object_data->play_state == OIPF_VIDEOBROADCAST_PLAYSTATE_CONNECTING)
            {
                status = SERVICELIST_SetObjectState(videobroadcast_object_data, OIPF_VIDEOBROADCAST_PLAYSTATE_PRESENTING);
                if (status == OK)
                {
                    OIPFVideoBroadcast_GeneratePlayStateChange(0, in_instance, videobroadcast_object_data->play_state, channel_change_status->error_state);
                    NF_DBG(("HandleChannelChangeCallback: OIPFVideoBroadcast_GeneratePlayStateChange: in_ccid[%s], play_state[%d], error_state[%d]",
                                channel_change_status->in_ccid, videobroadcast_object_data->play_state, channel_change_status->error_state));

                }
            }
        }
        else
        {
            /*Creates a ChannelChangeError event and fires it at a specified VideoBroadcast object*/
            OIPFVideoBroadcast_GenerateChannelChangeError(0, in_instance,
                                  channel_change_status->in_ccid, channel_change_status->error_state);
            NF_DBG(("HandleChannelChangeCallback: OIPFVideoBroadcast_GenerateChannelChangeError: in_ccid[%s], error_state[%d]",
                        channel_change_status->in_ccid, channel_change_status->error_state));
        }
    }
    NF_DBG(("Exit HandleChannelChangeCallback"));

}

static STATUS ChangePlayState(VIDEOBROADCAST_OBJECT_DATA* in_user_data,
                                OIPFVideoBroadCastPlaystateEnum in_play_state,
                                OIPFVideoBroadCastErrorStateEnum* out_error_state)
{
    STATUS status = ERROR;
    /* ToDo: declare payload; */

    status = SERVICELIST_SetObjectState(in_user_data, in_play_state);
    if (status != OK)
    {
        NF_ERROR_DBG(("ChangePlayState: Another object is already active, request can not be completed."));

        /*need to handle if any other object is already active.*/
        *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_TUNER_LOCKED;
    }
    else
    {
        *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_NONE;
        /* ENGAPISystemSendSelfEvent(AP_EV_ITV_PLAY_STATE_CHANGE, &payload); */
    }

    return status;
}

static STATUS SelectService(LOCATOR* in_loc, VIDEOBROADCAST_OBJECT_DATA* in_videobroadcast_object_data, OIPFVideoBroadCastErrorStateEnum* out_error_state)
{
    XSTATUS status = XSTATUS_ERROR;
    TUNE_STATE tune_state  = TUNE_STATE_NONE;
    ULONG    conf_handle = 0;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;

    NF_DBG(("SelectService "));

    *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_NONE;

    if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
    {
        status = ENGAPIStreamStateLiveTune(in_loc, &conf_handle, FALSE, &tune_state, TRUE, context_id);
    }

    switch(status)
    {
        case XSTATUS_OK:
        {
            switch (tune_state)
            {
                case TUNE_STATE_SKIPPED:
                     *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_SWITCH_INTERRUPTED;
                     break;
                case TUNE_STATE_PENDING:
                case TUNE_STATE_INITIATED:
                    in_videobroadcast_object_data->is_tune_in_progress = TRUE;
                    *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_NONE;
                    break;
                default:
                    break;
            }
            break;
        }

        case XSTATUS_ERROR:
            *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_UNIDENTIFIED;
            break;

        case ILLEGAL_FEATURE:
            *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_UNSUPPORTED;
            break;

        case XSTATUS_NOT_AVAILABLE:
            /* immediate live tuner conflict */
            *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_TUNER_LOCKED;
            break;

        case NO_DELIVERY_DESC_FOR_REGION:
            *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_UNKNOWN;
            break;

        default:
            break;
    }
    NF_DBG(("SelectService: Status [0x%x] tune_state[%d] out_error_state[%d]", status,tune_state, *out_error_state));
    return status;
}

static STATUS SetSpecificChannel(slim_char *in_ccid, VIDEOBROADCAST_OBJECT_DATA* in_videobroadcast_object_data, OIPFVideoBroadCastErrorStateEnum* out_error_state)
{
    STATUS status = ERROR;
    LOCATOR loc = {0};

    if(in_videobroadcast_object_data->is_tune_in_progress == FALSE)
    {
        loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        SERVICELIST_GetServiceRefByCcid(in_ccid, &loc.loc.srv_ref);
        if (TRUE == ONSIM_IsOtherNetworkServicesSupported())
        {
            loc.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;

        }
        status = SelectService(&loc, in_videobroadcast_object_data, out_error_state);
    }
    else
    {
        *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_SWITCH_INTERRUPTED;
    }

    NF_DBG(("SetSpecificChannel: out_error_state[%d], is_tune_pending[%d]", *out_error_state, in_videobroadcast_object_data->is_tune_in_progress));
    return status;
}

static STATUS SetRequestedChannel(VIDEOBROADCAST_OBJECT_DATA* in_user_data, OIPFSetChannelMethodEnum in_method, OIPFVideoBroadCastErrorStateEnum* out_error_state)
{
    STATUS status = ERROR;
    LOCATOR loc = {0};
    USHORT srv_index = 0;
    BOOLEAN ch_found = FALSE;
    UBYTE list_id = 0;
    ULONG list_len = 0;

    NF_DBG(("OIPFVideoBroadcast_SetChannelPeer: is_tune_in_progress[%d]", in_user_data->is_tune_in_progress));
    if(in_user_data->is_tune_in_progress == FALSE)
    {
        list_id = in_user_data->serv_list.list_id;
        list_len = in_user_data->serv_list.list_size;

        NF_DBG(("OIPFVideoBroadcast_SetChannelPeer: SetRequestedChannel list_id = %d  list_len = %d",list_id, list_len));
        status = ENGAPIStreamStateGetCurrentDecoderLocator(&loc);
        NF_DBG(("OIPFVideoBroadcast_SetChannelPeer: status = [%d], serviceRef = [%d, %d, %d]",status, loc.loc.srv_ref.original_network_id,
                                             loc.loc.srv_ref.transport_stream_id,
                                             loc.loc.srv_ref.service_id));

        /*check if currently tuned channel is present in service list.*/
        ch_found = SERVICELIST_FindService(&loc, list_id, &srv_index);

        NF_DBG(("SERVICELIST_FindService return ch_found = %d  srv_index = %d",ch_found, srv_index));
        if (ch_found == TRUE)
        {
            if (in_method == OIPF_SETCHANNEL_PREVIOUS)
            {
                srv_index = (srv_index)? (srv_index - 1):(list_len -1);
                NF_DBG( ("OIPFVideoBroadcast_SetChannelPeer: OIPF_SETCHANNEL_PREVIOUS srv_index = [%d]", srv_index));
            }

            else if (in_method == OIPF_SETCHANNEL_NEXT)
            {
                srv_index = ((srv_index + 1) == list_len)? 0: srv_index+1;
                NF_DBG( ("OIPFVideoBroadcast_SetChannelPeer: OIPF_SETCHANNEL_NEXT srv_index = [%d]", srv_index));
            }

            status = SERVICELIST_GetServicelocAtIndex(list_id, srv_index, &loc);
            NF_DBG(("OIPFVideoBroadcast_SetChannelPeer: SERVICELIST_GetServicelocAtIndex returns status = [%d]", status));

            /*select requested service.*/
            status = SelectService(&loc, in_user_data, out_error_state);
        }
    }
    else
    {
            *out_error_state = OIPF_VIDEOBROADCAST_ERRORSTATE_CHANNEL_SWITCH_INTERRUPTED;
    }
    NF_DBG(("SetRequestedChannel: out_error_state[%d], is_tune_in_progress[%d]", *out_error_state, in_user_data->is_tune_in_progress));
    return status;
}

static void SendFullScreenChangeEvent(TOIPFInstanceID *oipf_instance)
{
    ITV_FULL_SCREEN_CHANGE full_screen_change = {0};
    STATUS                 status             = ERROR;

    NF_DBG(("SendFullScreenChangeEvent: oipf_instance[%p]", oipf_instance));
    memset(&full_screen_change, 0, sizeof(ITV_FULL_SCREEN_CHANGE));
    full_screen_change.instance = oipf_instance;

    status = ENGAPISystemSendSelfEvent(AP_EV_ITV_FULL_SCREEN_CHANGE, (void*)&full_screen_change, sizeof(ITV_FULL_SCREEN_CHANGE));
    if (OK != status)
    {
        NF_ERROR_DBG(("SendFullScreenChangeEvent: ENGAPISystemSendSelfEvent failed, status[%d]", status));
    }
}

#endif /*SLIM_CONFIG_USE_HBBTV_VBO_BASIC_BEHAVIOR*/


#ifdef SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT
OIPFVideoBroadcastRecordingStateEnum OIPFVideoBroadcast_GetRecordingStatePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_getRecordingState"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_getRecordingState"));
    return OIPF_VIDEOBROADCAST_RECORDING_UNREALIZED;
}

slim_int OIPFVideoBroadcast_GetPlaybackOffsetPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_getPlaybackOffset"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_getPlaybackOffset"));
    return 1;
}

slim_int OIPFVideoBroadcast_GetMaxOffsetPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_getMaxOffset"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_getMaxOffset"));
    return 10;
}

slim_int OIPFVideoBroadcast_GetPlayPostionPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_getPlayPostion"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_getPlayPostion"));
    return 1000;
}

slim_double OIPFVideoBroadcast_GetPlaySpeedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_getPlaySpeed"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_getPlaySpeed"));
    return 1.0;
}

slim_int OIPFVideoBroadcast_GetNumPlaySpeedsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetNumPlaySpeedsPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_GetNumPlaySpeedsPeer"));
    return 5;
}

slim_double OIPFVideoBroadcast_GetPlaySpeedForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index)
{
    slim_double speeds = 0;
    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetPlaySpeedForIndexPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_GetPlaySpeedForIndexPeer"));
    return speeds;
}

slim_int OIPFVideoBroadcast_RecordNowPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_duration, OIPFString *out_recordingID)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_RecordNowPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_RecordNowPeer"));
    return SLIM_E_GENERIC;
}

void OIPFVideoBroadcast_StopRecordingPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_StopRecordingPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_StopRecordingPeer"));
    return;
}

slim_bool OIPFVideoBroadcast_PausePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_PausePeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_PausePeer"));
    return slim_false;
}

void OIPFVideoBroadcast_StopPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_StopPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_StopPeer"));
}

void OIPFVideoBroadcast_ReleasePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_ReleasePeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_ReleasePeer"));
}

slim_int OIPFVideoBroadcast_GetVolumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_GetVolumePeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_GetVolumePeer"));
    return 0;
}

slim_int OIPFVideoBroadcast_SetVolumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_SetVolumePeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SetVolumePeer"));
    return SLIM_E_GENERIC;
}

slim_bool OIPFVideoBroadcast_ResumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_ResumePeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_ResumePeer"));
    return slim_false;
}

slim_bool OIPFVideoBroadcast_SetSpeedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_SetSpeedPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SetSpeedPeer"));
    return slim_false;
}

slim_bool OIPFVideoBroadcast_SeekPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_offset, OIPFVideoBroadcastSeekOriginEnum in_reference)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_SeekPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SeekPeer"));
    return slim_false;
}

slim_bool OIPFVideoBroadcast_StopTimeshiftPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_stopTimeshift"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_stopTimeshift"));
    return slim_false;
}

slim_int OIPFVideoBroadcast_SetStreamEventFilterPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_targetUrl, slim_char *in_eventName, slim_bool in_enable)
{
    NF_ENTRY_DBG(("OIPFVideoBroadcast_SetStreamEventFilterPeer"));
    NF_EXIT_DBG(("OIPFVideoBroadcast_SetStreamEventFilterPeer"));
    return SLIM_E_GENERIC;
}

#endif /* SLIM_CONFIG_USE_HBBTV_VIDEOBROADCAST_EXT_RECORDING_TIMESHIFT */

#endif  /*SLIM_CONFIG_USE_HBBTV*/

