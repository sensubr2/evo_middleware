/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine - MediaPlayer                             *
*  Task/Module Name    :  Media Player, VOD content player Agent Module       *
*  File Name           :  mp_vod_player_agent.c                               *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface to handle VOD content      *
*                         playback functionality.                             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.01  $$Author:   vijayp  $$Date:   Jun 01 2013 15:56:06    $ *
*                                                                             *
******************************************************************************/
#include "type.h"

#if ( defined FEATURE_CABLE_VOD || defined FEATURE_IP_VOD )
#include <stdio.h>
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apierror.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicaprv.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appmgr.h"
#include "appbase.h"
#include "mediaplayer.h"
#include "mpagent.h"
#include "mpvodagent.h"
#include "playervod.h"

/*For Logger*/
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_MEDIAPLAYER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/*--------------------------- STATIC DECLARATIONS -----------------------------*/

static MEDIAPLAYER_STATUS MPVodAgentCheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS MPVodAgentStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS MPVodAgentStopPlay (_in_ MP_REQ_INFO *mp_req_info);

static MEDIAPLAYER_STATUS MPVodAgentSetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                          _in_ LONG speed,
                                          _out_ MEDIAPLAYER_REQUEST_STATUS *req_status);
static MEDIAPLAYER_STATUS MPVodAgentSetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                             _in_ MEDIAPLAYER_OFFSET origin,
                                             _in_ LONG position);
static MEDIAPLAYER_STATUS MPVodAgentGetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                          _out_ LONG *speed);
static MEDIAPLAYER_STATUS MPVodAgentGetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                             _out_ LONG   *position);
static MEDIAPLAYER_STATUS MPVodAgentGetDuration (_in_ MP_REQ_INFO *mp_req_info,
                                             _out_ ULONG   *duration);

static MEDIAPLAYER_STATUS MPVodAgentQueryAgent(_in_ MEDIAPLAYER_QUERY_TYPE query_type,
                                               _in_ MEDIAPLAYER_START_PARAM *start_param,
                                               _out_ void *result);

static MEDIAPLAYER_STATUS ConvertStatusToMPStatus(STATUS status);

static MP_AGENT_INTERFACES f_vod_agent_functions = {
    MPVodAgentCheckConflict,
    MPVodAgentStartPlay,
    MPVodAgentStopPlay,
    MPVodAgentSetSpeed,
    MPVodAgentSetPosition,
    MPVodAgentGetSpeed,
    MPVodAgentGetPosition,
    MPVodAgentGetDuration,
    NULL, /*  MP_AGENT_GET_AUDIO_TRACK_LIST       get_audio_track_list; */
    NULL, /*  MP_AGENT_ENABLE_AUDIO_TRACK         enable_audio_track; */
    NULL, /*  MP_AGENT_GET_AUDIO_TRACK_INFO       get_audio_track_info; */
    NULL, /*  MP_AGENT_GET_NUM_OF_AUDIO_TRACKS    get_number_of_audio_tracks; */
    NULL, /*  MP_AGENT_GET_TEXT_TRACK_INFO        get_text_track_info; */
    NULL, /*  MP_AGENT_GET_NUM_OF_TEXT_TRACKS     get_number_of_text_tracks; */
    NULL, /*  MP_AGENT_ENABLE_TEXT_TRACK          enable_text_track; */
    NULL, /*  MP_AGENT_CATCH_UP_WITH_LIVE         catch_up_with_live; */
    NULL, /*  MP_AGENT_GET_AD_LIST                get_ad_list; */
    NULL, /*  MP_AGENT_GET_PLAY_STATUS_INFO       get_play_status_info; */
    NULL, /*  MP_AGENT_GET_METADATA               get_metadata; */
    NULL, /*  MP_AGENT_SET_LANGUAGE_IN_ADVANCE    set_language_in_advance; */
    NULL, /*  MP_AGENT_GET_PLAY_BUFFER_PROGRESS_METADATA  get_play_buffer_progress_metadata; */
    MPVodAgentQueryAgent
};

/*=================== PUBLIC FUNCTIONS IMPLEMENTATION ========================*/

MEDIAPLAYER_STATUS MPVodAgent_Initialise(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPVodAgent_Initialise"));

    mp_status = MEDIAPLAYER_RegisterPlayerAgent(MP_AGENT_VOD_PLAYER,
                                    &f_vod_agent_functions);

    EPGE_EXIT_DBG(("MPVodAgent_Initialise"));
    return mp_status;
}

MEDIAPLAYER_STATUS MPVodAgent_Terminate(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPVodAgent_Terminate"));

    MEDIAPLAYER_DeRegisterPlayerAgent(MP_AGENT_VOD_PLAYER);

    EPGE_EXIT_DBG(("MPVodAgent_Terminate"));
    return mp_status;
}


/*=================== STATIC FUNCTIONS IMPLEMENTATION ========================*/

static MEDIAPLAYER_STATUS MPVodAgentCheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPVodAgentCheckConflict"));
    EPGE_EXIT_DBG(("MPVodAgentCheckConflict"));
    return mp_status;

}
static MEDIAPLAYER_STATUS MPVodAgentStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                   _out_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _out_ MP_RESPONSE_INFO *mp_response)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPVodAgentStartPlay"));

    status = PLAYERVOD_Play(session_handle, start_param);

    switch (start_param->start_param.vod_play_param.delivery_info.tag)
    {
        case APPMGR_CABLE_DELIVERY_TAG:
            mp_response->content_type = MEDIAPLAYER_CONTENT_TYPE_CABLEVOD;
            break;
        case APPMGR_IP_DELIVERY_TAG:
            mp_response->content_type = MEDIAPLAYER_CONTENT_TYPE_IPVOD;
            break;
        default:
            /* No other Delivery Tag is supported. */
            break;
    }

    if (OK == status)
    {
        mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_INITIATED;
    }
    else if (STATUS_ASYNCHRONOUS == status)
    {
        mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_PENDING;
    }
    else
    {
        mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
    }
    
    mp_status = ConvertStatusToMPStatus(status);

    EPGE_DBG(("MPVodAgentStartPlay: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPVodAgentStartPlay"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentStopPlay (_in_ MP_REQ_INFO *mp_req_info)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPVodAgentStopPlay"));

    status = PLAYERVOD_Stop(mp_req_info->session_handle);

    mp_status = ConvertStatusToMPStatus(status);
    EPGE_DBG(("MPVodAgentStopPlay: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPVodAgentStopPlay"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentSetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                          _in_ LONG speed,
                                          _out_ MEDIAPLAYER_REQUEST_STATUS *req_status)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPVodAgentSetSpeed"));

    status = PLAYERVOD_SetSpeed(mp_req_info->session_handle, speed);

    mp_status = ConvertStatusToMPStatus(status);
    EPGE_DBG(("MPVodAgentSetSpeed: Exit mp_status [%d]", mp_status));

    *req_status = MEDIAPLAYER_REQUEST_STATUS_SUCCESS;
    EPGE_EXIT_DBG(("MPVodAgentSetSpeed"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentSetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                            _in_ MEDIAPLAYER_OFFSET origin,
                                            _in_ LONG position)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPVodAgentSetPosition"));

    status = PLAYERVOD_SetPosition(mp_req_info->session_handle, origin, position);

    mp_status = ConvertStatusToMPStatus(status);
    EPGE_DBG(("MPVodAgentSetPosition: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPVodAgentSetPosition"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentGetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                         _out_ LONG *speed)
{

    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPVodAgentGetSpeed"));

    status = PLAYERVOD_GetSpeed(mp_req_info->session_handle, speed);

    mp_status = ConvertStatusToMPStatus(status);
    EPGE_DBG(("MPVodAgentGetSpeed: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPVodAgentGetSpeed"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentGetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                            _out_ LONG   *position)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPVodAgentGetPosition"));

    status = PLAYERVOD_GetPosition(mp_req_info->session_handle, position);

    mp_status = ConvertStatusToMPStatus(status);
    EPGE_DBG(("MPVodAgentGetPosition: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPVodAgentGetPosition"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentGetDuration (_in_ MP_REQ_INFO *mp_req_info,
                                            _out_ ULONG   *duration)
{

    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPVodAgentGetDuration"));

    /* There's no support for GetDuration() from VOD plug-in. */
    mp_status = MP_STATUS_OPERATION_NOT_SUPPORTED;

    EPGE_EXIT_DBG(("MPVodAgentGetDuration"));
    return mp_status;
}

static MEDIAPLAYER_STATUS ConvertStatusToMPStatus(STATUS status)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    switch (status)
    {
        case OK:
            mp_status = MP_STATUS_OK;
            break;

        case ERROR:
            mp_status = MP_STATUS_ERROR;
            break;

        case STATUS_ASYNCHRONOUS:
            mp_status = MP_STATUS_ASYNC;
            break;

        default:
            mp_status = MP_STATUS_ERROR;
            break;
    }

    return mp_status;
}

static MEDIAPLAYER_STATUS MPVodAgentQueryAgent(_in_ MEDIAPLAYER_QUERY_TYPE query_type,
                                               _in_ MEDIAPLAYER_START_PARAM *start_param,
                                               _out_ void *result)
{
    STATUS status = MP_STATUS_OK;
    if ((NULL == start_param) || (NULL == result))
    {
        status = MP_STATUS_INVALID_PARAMETER;
    }
    else if (query_type == MP_QUERY_CONTENT_TYPE)
    {
        switch (start_param->start_param.vod_play_param.delivery_info.tag)
        {
        case APPMGR_CABLE_DELIVERY_TAG:
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_CABLEVOD;
            break;
        case APPMGR_IP_DELIVERY_TAG:
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_IPVOD;
            break;
        default:
            /* There is nothing much we can do here, Any value is 'wrong' */
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_LAST;
            break;
        }
    }
    else
    {
        status = MP_STATUS_INVALID_PARAMETER;
    }
    return status;
}

#endif /* #if ( defined FEATURE_CABLE_VOD || defined FEATURE_IP_VOD ) */

