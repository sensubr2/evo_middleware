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
*  Task/Module Name    :  Media Player, Live Tune Agent Module                *
*  File Name           :  mp_live_agent.c                                     *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface to handle Live Tune        *
*                         functionality.                                      *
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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "stream.h"
#include "mediaplayer.h"
#include "mpagent.h"
#include "mpliveagent.h"
#include "xtvreviewbuffer.h"

/*For Logger*/
#include "appenglog.h"

#ifdef ENABLE_LP64_SUPPORT
#include <string.h>
#endif /* ENABLE_LP64_SUPPORT */

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        EPGE_MEDIAPLAYER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

typedef enum PLAY_TYPE_ENUM
{
    PLAY_TYPE_LIVE,
    PLAY_TYPE_RB,
    PLAY_TYPE_PVR,
    PLAY_TYPE_PVR_DEVICE,   /* added new play type to handle content identifier PED://PVR */
    PLAY_TYPE_MAX
} PLAY_TYPE;

typedef struct _CONTENT_URL_PREFIX_MAP
{
    BYTE* url_prefix_1;
    BYTE* url_prefix_2;
} CONTENT_URL_PREFIX_MAP;

/*--------------------------- STATIC DECLARATIONS -----------------------------*/
static MEDIAPLAYER_STATUS MPLiveAgentCheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                               _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS MPLiveAgentStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                               _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                               _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS MPLiveAgentStopPlay (_in_ MP_REQ_INFO *mp_req_info);

static MEDIAPLAYER_STATUS MPLiveAgentSetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                                _in_ LONG speed,
                                                _out_ MEDIAPLAYER_REQUEST_STATUS *req_status);

static MEDIAPLAYER_STATUS MPLiveAgentSetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                                   _in_ MEDIAPLAYER_OFFSET origin,
                                                   _in_ LONG position);

static MEDIAPLAYER_STATUS MPLiveAgentGetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                                _out_ LONG *speed);

static MEDIAPLAYER_STATUS MPLiveAgentGetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                                   _out_ LONG   *position);

static MEDIAPLAYER_STATUS MPLiveAgentGetDuration (_in_ MP_REQ_INFO *mp_req_info,
                                                   _out_ ULONG   *duration);

static MEDIAPLAYER_STATUS MPLiveAgentGetAudioTrackList(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list);

static MEDIAPLAYER_STATUS MPLiveAgentEnableAudioTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id);

static MEDIAPLAYER_STATUS MPLiveAgentGetNoOfAudioTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *audio_track_count);

static MEDIAPLAYER_STATUS MPLiveAgentGetAudioTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track);

static MEDIAPLAYER_STATUS MPLiveAgentGetTextTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track);

static MEDIAPLAYER_STATUS MPLiveAgentGetNoOfTextTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *text_tracks_count);

static MEDIAPLAYER_STATUS MPLiveAgentEnableTextTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id);

static MEDIAPLAYER_STATUS CheckConflict(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _out_ MP_RESPONSE_INFO *mp_response);

static MEDIAPLAYER_STATUS StartLive(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                    _out_ MP_RESPONSE_INFO *mp_response);
static MEDIAPLAYER_STATUS MPLiveAgentCatchUpWithLive (_in_ MP_REQ_INFO *mp_req_info,
                                                   _out_ XULONG   *conflict_handle);

static MEDIAPLAYER_STATUS StartPVRPlayback(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                           _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                           _out_ MP_RESPONSE_INFO *mp_response);

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static MEDIAPLAYER_STATUS MapRBStatetoMPRequestStatus(_in_ REVIEWBUFFER_START_STATE rb_start_state);
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

static PLAY_TYPE GetPlayType(BYTE *content_identifier);

static MEDIAPLAYER_STATUS ConvertXStatusToMPStatus(XSTATUS xstatus);

static MEDIAPLAYER_STATUS MPLiveAgentSetLanguageInAdvance(_in_ MP_REQ_INFO *mp_req_info,
                                    _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info);

static MEDIAPLAYER_STATUS MPLiveAgentQueryAgent(_in_ MEDIAPLAYER_QUERY_TYPE query_type,
                                                _in_ MEDIAPLAYER_START_PARAM *start_param,
                                                _out_ void *result);

static MP_AGENT_INTERFACES f_live_agent_functions = {
    MPLiveAgentCheckConflict,
    MPLiveAgentStartPlay,
    MPLiveAgentStopPlay,
    MPLiveAgentSetSpeed,
    MPLiveAgentSetPosition,
    MPLiveAgentGetSpeed,
    MPLiveAgentGetPosition,
    MPLiveAgentGetDuration,
    MPLiveAgentGetAudioTrackList,
    MPLiveAgentEnableAudioTrack,
    MPLiveAgentGetAudioTrackInfo,
    MPLiveAgentGetNoOfAudioTracks,
    MPLiveAgentGetTextTrackInfo,
    MPLiveAgentGetNoOfTextTracks,
    MPLiveAgentEnableTextTrack,
    MPLiveAgentCatchUpWithLive,
    NULL, /*  MP_AGENT_GET_AD_LIST                get_ad_list; */
    NULL, /*  MP_AGENT_GET_PLAY_STATUS_INFO       get_play_status_info; */
    NULL, /*  MP_AGENT_GET_METADATA               get_metadata; */
    MPLiveAgentSetLanguageInAdvance,
    NULL, /* MP_AGENT_GET_PLAY_BUFFER_PROGRESS_METADATA  get_play_buffer_progress_metadata;*/
    MPLiveAgentQueryAgent
};

/*=================== PUBLIC FUNCTIONS IMPLEMENTATION ========================*/

MEDIAPLAYER_STATUS MPLiveAgent_Initialise(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPLiveAgent_Initialise"));

    mp_status = MEDIAPLAYER_RegisterPlayerAgent(MP_AGENT_LIVE_TUNE,
                                    &f_live_agent_functions);

    EPGE_EXIT_DBG(("MPLiveAgent_Initialise"));
    return mp_status;
}

MEDIAPLAYER_STATUS MPLiveAgent_Terminate(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPLiveAgent_Terminate"));

    MEDIAPLAYER_DeRegisterPlayerAgent(MP_AGENT_LIVE_TUNE);

    EPGE_EXIT_DBG(("MPLiveAgent_Terminate"));
    return mp_status;
}


/*=================== STATIC FUNCTIONS IMPLEMENTATION ========================*/

static MEDIAPLAYER_STATUS MPLiveAgentCheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                                   _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_INVALID_PARAMETER;

    EPGE_ENTRY_DBG(("MPLiveAgentCheckConflict"));
    EPGE_DBG(("MPLiveAgentCheckConflict: called for [%s]", start_param->content_id));

    if((start_param == NULL) ||(mp_response == NULL))
    {
        return mp_status;
    }
    switch(GetPlayType(start_param->content_id))
    {
        case PLAY_TYPE_LIVE:
            mp_status = CheckConflict(start_param, mp_response);
            break;
        /* We need to update status to OK as local PVR playback is not required to check the conflict */
        case PLAY_TYPE_PVR:
        case PLAY_TYPE_PVR_DEVICE:
            mp_status = MP_STATUS_OK;
            break;
        default:
            EPGE_ERROR_DBG(("MPLiveAgentCheckConflict: INVALID PLAY TYPE"));
    }

    EPGE_DBG(("MPLiveAgentCheckConflict: Exit mp_status [%d]", mp_status));

    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                                   _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                   _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    EPGE_ENTRY_DBG(("MPLiveAgentStartPlay"));
    EPGE_DBG(("MPLiveAgentStartPlay: called for [%s]", start_param->content_id));

    switch(GetPlayType(start_param->content_id))
    {
        case PLAY_TYPE_LIVE:
            mp_status = StartLive(start_param, session_handle, mp_response);
            break;

        case PLAY_TYPE_PVR_DEVICE:
                /*  TODO:  currently we are not realizing device id but we have created new
                    playtype as PLAY_TYPE_PVR_DEVICE to handle this usecase. In future, we need to
                    realize playback based on device id. In such time,We can make use of this playtype.
                    Till then, we will call the same flow what is exist for PLAY_TYPE_PVR */
        case PLAY_TYPE_PVR:
            mp_status = StartPVRPlayback(start_param, session_handle, mp_response);
            break;
        default:
            EPGE_ERROR_DBG(("MPLiveAgentStartPlay: INVALID PLAY TYPE"));
    }

    EPGE_DBG(("MPLiveAgentStartPlay: Exit mp_status [%d]", mp_status));

    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentStopPlay (_in_ MP_REQ_INFO *mp_req_info)
{

    XSTATUS xstatus = XSTATUS_ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MPLiveAgentStopPlay"));

    xstatus = ENGAPIStreamStateStopDecoderUpdateMPInfo(mp_req_info->context_id, mp_req_info->session_handle);

    mp_status = ConvertXStatusToMPStatus(xstatus);

    if (MP_STATUS_OK == mp_status)
    {
        /* Stream State module will return OK even in Asynchronous transitions.
           Return ASYNC status to MP so that it would wait for required transition. */
        mp_status = MP_STATUS_ASYNC;
    }

    EPGE_DBG(("MPLiveAgentStopPlay: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPLiveAgentStopPlay"));
    return mp_status;
}

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
static MEDIAPLAYER_STATUS MapRBStatetoMPRequestStatus(_in_ REVIEWBUFFER_START_STATE rb_start_state)
{
    MEDIAPLAYER_REQUEST_STATUS ret_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;

    switch(rb_start_state)
    {
    case REVIEWBUFFER_START_STATE_SUCCESS:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_SUCCESS;
        break;
    case REVIEWBUFFER_START_STATE_HDD_POWER_OFF:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_HDD_POWER_OFF;
        break;
    case REVIEWBUFFER_START_STATE_PVR_NOT_ENABLED:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_PVR_NOT_ENABLED;
        break;
    case REVIEWBUFFER_START_STATE_CARD_ERROR:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_CARD_ERROR;
        break;
    case REVIEWBUFFER_START_STATE_XTV_NOT_SUPPORTED:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_XTV_NOT_SUPPORTED;
        break;
    case REVIEWBUFFER_START_STATE_LIVE_IN_FASTZAP:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_LIVE_IN_FASTZAP;
        break;
    case REVIEWBUFFER_START_STATE_EVENT_NOT_FOUND:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_EVENT_NOT_FOUND;
        break;
    case REVIEWBUFFER_START_STATE_NOT_ALLOWED_SERVICE:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_NOT_ALLOWED_SERVICE;
        break;
    case REVIEWBUFFER_START_STATE_UNKNOWN:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_UNKNOWN;
        break;
    default:
        ret_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;
    }

    return ret_status;
}
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

static MEDIAPLAYER_STATUS MPLiveAgentSetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                               _in_ LONG speed,
                               _out_ MEDIAPLAYER_REQUEST_STATUS *req_status)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    PLAY_ERR_STATE play_err_state = PLAY_ERR_STATE_NONE;
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
    REVIEWBUFFER_START_STATE rb_start_state = REVIEWBUFFER_START_STATE_UNKNOWN;
    XLOCATOR xlocator = {{{0}}};
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

    EPGE_ENTRY_DBG(("MPLiveAgentSetSpeed"));

    *req_status = MEDIAPLAYER_REQUEST_STATUS_SUCCESS;
    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconnection, &stream_type);

    if (XSTATUS_OK != xstatus)
    {
        EPGE_ERROR_DBG(("MPLiveAgentSetSpeed: ENGAPIStreamStateGetCurrentDecoderInfoEx failed. "));
        mp_status = MP_STATUS_OPERATION_NOT_SUPPORTED;
    }
    else if ((STREAM_TYPE_LIVE == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type))
    {
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        if (FALSE == XTVREVIEWBUFFER_IsRBStartAllowed(&rb_start_state, &xlocator))
        {
            mp_status = ERROR;
            *req_status = MapRBStatetoMPRequestStatus(rb_start_state);
        }
        else
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */
        {
            /* Mediaplayer speeds are in par with XTV standards. Need not convert. */
            if (XSTATUS_OK == ENGAPIStreamStateSetSpeed(xconnection, speed, &play_err_state))
            {
                mp_status = MP_STATUS_OK;
            }
        }
    }
    else if (STREAM_TYPE_PLAYBACK == stream_type)
    {
        /* Mediaplayer speeds are in par with XTV standards. Need not convert. */
        if (XSTATUS_OK == ENGAPIStreamStateSetSpeed(xconnection, speed, &play_err_state))
        {
            mp_status = MP_STATUS_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MPLiveAgentSetSpeed: Invalid Stream Type. Speed can't be set for this stream. "));
        mp_status = MP_STATUS_OPERATION_NOT_SUPPORTED;
    }

    EPGE_DBG(("MPLiveAgentSetSpeed: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPLiveAgentSetSpeed"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentSetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                                   _in_ MEDIAPLAYER_OFFSET origin,
                                                   _in_ LONG position)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPLiveAgentSetPosition"));
    EPGE_DBG(("MPLiveAgentSetPosition: is called with position [%ld] msec, Origin offset [%d] for session [%d]",
                        position, origin, mp_req_info->session_handle));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconnection, &stream_type);

    if ((XSTATUS_OK == xstatus) &&
        ((STREAM_TYPE_PLAYBACK == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)))
    {
        xstatus = ENGAPIStreamStateSetPlayPosition(xconnection, origin, position);

        if (XSTATUS_OK == xstatus)
        {
            mp_status = MP_STATUS_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MPLiveAgentSetPosition: Invalid Stream Type. Position can't be set for this stream. "));
        mp_status = MP_STATUS_OPERATION_NOT_SUPPORTED;
    }

    EPGE_DBG(("MPLiveAgentSetPosition: Exit mp_status [%d]", mp_status));

    EPGE_EXIT_DBG(("MPLiveAgentSetPosition"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetSpeed (_in_ MP_REQ_INFO *mp_req_info,
                                                _out_ LONG *speed)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPLiveAgentGetSpeed"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconnection, &stream_type);

    if ((XSTATUS_OK == xstatus) &&
        ((STREAM_TYPE_PLAYBACK == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)))
    {
        xstatus = ENGAPIStreamGetSpeed(xconnection, speed);

        if (XSTATUS_OK == xstatus)
        {
            mp_status = MP_STATUS_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MPLiveAgentGetSpeed: Invalid Stream Type. Speed can't be fetched for this stream. "));
    }

    EPGE_DBG(("MPLiveAgentGetSpeed: Exit mp_status [%d], speed [%d]", mp_status, *speed));

    EPGE_EXIT_DBG(("MPLiveAgentGetSpeed"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetPosition (_in_ MP_REQ_INFO *mp_req_info,
                                                   _out_ LONG   *position)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPLiveAgentGetPosition"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconnection, &stream_type);

    if ((XSTATUS_OK == xstatus) &&
        ((STREAM_TYPE_PLAYBACK == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)))
    {
        xstatus = ENGAPIStreamStateGetPlayPosition(xconnection, position);

        if (XSTATUS_OK == xstatus)
        {
            mp_status = MP_STATUS_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MPLiveAgentGetPosition: Invalid Stream Type. Play position can't be fetched for this stream. "));
    }

    EPGE_DBG(("MPLiveAgentGetPosition: Exit mp_status [%d], Current play position - [%ld] msec", mp_status, *position));

    EPGE_EXIT_DBG(("MPLiveAgentGetPosition"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetDuration (_in_ MP_REQ_INFO *mp_req_info,
                                                   _out_ ULONG   *duration)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    XCONNECTION rbXconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("MPLiveAgentGetDuration"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconnection, &stream_type);

    if ((XSTATUS_OK == xstatus) &&
        ((STREAM_TYPE_PLAYBACK == stream_type) || (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type)))
    {
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
        xstatus = ENGAPIstreamStateGetIPCRBDuration(duration);
#else
        xstatus = ENGAPIStreamGetRealDuration(xconnection, duration);
#endif
        if (XSTATUS_OK == xstatus)
        {
            mp_status = MP_STATUS_OK;
        }
    }
#ifdef FEATURE_MEDIA_GATEWAY
    else if((XSTATUS_OK == xstatus) &&(STREAM_TYPE_LIVE == stream_type))
    {
        xstatus = ENGAPIStreamstateCompareLiveLocWithRBLoc(mp_req_info->context_id);

        if(XSTATUS_OK == xstatus)
        {
            XTVREVIEWBUFFER_GetRBXconnection(&rbXconn);
            xstatus = ENGAPIStreamGetRealDuration(rbXconn, duration);
            if (XSTATUS_OK == xstatus)
            {
                mp_status = MP_STATUS_OK;
            }
        }
        else
        {
            EPGE_DBG(("MPLiveAgentGetDuration: ENGAPILIVELocCompareWithRBLoc failed"));
            *duration = XDURATION_NULL;
        }
    }
#endif
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
    else if ((XSTATUS_OK == xstatus) && (STREAM_TYPE_LIVE == stream_type))
    {
        xstatus = ENGAPIstreamStateGetIPCRBDuration(duration);
        if (XSTATUS_OK == xstatus)
        {
            mp_status = MP_STATUS_OK;
        }
    }
#endif
    else
    {
        EPGE_ERROR_DBG(("MPLiveAgentGetDuration: Invalid Stream Type. Content duration can't be fetched for this stream. "));
    }

    EPGE_DBG(("MPLiveAgentGetDuration: Exit mp_status [%d], Content duration - [%u] msec", mp_status, *duration));

    EPGE_EXIT_DBG(("MPLiveAgentGetDuration"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetAudioTrackList(_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    AUDIO_DESC_EX       audio_desc[MAX_AUDIO_TRACK_COUNT] = {0};
    USHORT              audio_tracks_count = MAX_AUDIO_TRACK_COUNT, active_idx = 0;
    USHORT              idx = 0;
    XCONNECTION         xconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("MPLiveAgentGetAudioTrackList"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, NULL);
    xstatus |= ENGAPIStreamGetAudioTrackList(audio_desc, &audio_tracks_count, &active_idx, xconn);
    if (XSTATUS_OK == xstatus)
    {
        audio_track_list->length = audio_tracks_count;
        for (idx = 0; idx < audio_tracks_count; idx++)
        {
            audio_track_list->audio_track[idx].id = idx;
            strcpy(audio_track_list->audio_track[idx].kind, AUDIO_TRACK_KIND_MAIN);
            audio_track_list->audio_track[idx].label[0] = 0;
#ifdef SAFEC_LIB_SUPPORT
            memcpy_s(audio_track_list->audio_track[idx].language,
                (rsize_t)MAX_ISO_LANG_LEN, audio_desc[idx].lang.lang, (rsize_t)MAX_ISO_LANG_LEN);
#else
            memcpy(audio_track_list->audio_track[idx].language,
                audio_desc[idx].lang.lang, MAX_ISO_LANG_LEN);
#endif

            audio_track_list->audio_track[idx].enabled = (idx == active_idx) ? TRUE : FALSE;
        }
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPLiveAgentGetAudioTrackList"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetNoOfAudioTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *audio_tracks_count)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPLiveAgentGetNoOfAudioTracks"));

    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }
    else if (XSTATUS_OK != ENGAPIStreamGetAudioTrackCount(audio_tracks_count, xconn))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetAudioTrackCount: Failed "));
    }
    else
    {
        mp_status = MP_STATUS_OK;
    }

    EPGE_DBG(("MPLiveAgentGetNoOfAudioTracks mp_status %ld audio_tracks_count %d",
        mp_status, *audio_tracks_count));

    EPGE_EXIT_DBG(("MPLiveAgentGetNoOfAudioTracks"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetAudioTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track)
{
    ENGINE_AUDIO_DESC   engine_audio_desc = {0};
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
    USHORT              active_idx  = 0xFF; /* Invalid index */

    EPGE_ENTRY_DBG(("MPLiveAgentGetAudioTrackInfo"));

    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }
    else if (XSTATUS_OK != ENGAPIStreamGetAudioTrackDesc(audio_track_id, &engine_audio_desc, xconn))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetAudioTrackDesc: Failed "));
    }
    else
    {
        audio_track->id = audio_track_id;
        strcpy(audio_track->kind, AUDIO_TRACK_KIND_MAIN);
        audio_track->label[0] = 0;
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s(audio_track->language, (rsize_t)MAX_ISO_LANG_LEN,
            engine_audio_desc.lang.lang, (rsize_t)MAX_ISO_LANG_LEN);
#else
        memcpy(audio_track->language, engine_audio_desc.lang.lang, MAX_ISO_LANG_LEN);
#endif

        ENGAPIStreamGetActiveAudioTrack(&active_idx, xconn);
        audio_track->enabled = (audio_track_id == active_idx) ? TRUE : FALSE;
        audio_track->audio_comp_type = engine_audio_desc.type;

        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPLiveAgentGetAudioTrackInfo"));
    return mp_status;
}
static MEDIAPLAYER_STATUS MPLiveAgentGetNoOfTextTracks(_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *text_tracks_count)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPLiveAgentGetNoOfTextTracks"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }

    else if (XSTATUS_OK != ENGAPIStreamGetSubtitleTrackCount(text_tracks_count, xconn))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetTextTrackCount: Failed "));
    }
    else
    {
        mp_status = MP_STATUS_OK;
    }
#endif

    EPGE_DBG(("MPLiveAgentGetNoOfTextTracks mp_status %ld text_tracks_count %d",
        mp_status, *text_tracks_count));

    EPGE_EXIT_DBG(("MPLiveAgentGetNoOfTextTracks"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentGetTextTrackInfo(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track)
{
    ENGINE_SUBTITLE_PROPERTIES  subt_prop = {0};
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
    USHORT              active_idx  = 0xFF; /* Invalid index */

    EPGE_ENTRY_DBG(("MPLiveAgentGetTextTrackInfo"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    if (XSTATUS_OK != ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx: Failed "));
    }
    else if (XSTATUS_OK != ENGAPIStreamGetSubtitleTrackProperties(text_track_id, xconn, &subt_prop))
    {
        EPGE_ERROR_DBG(("ENGAPIStreamGetTextTrackDesc: Failed "));
    }
    else
    {
        text_track->id = text_track_id;
        strcpy(text_track->kind, TEXT_TRACK_KIND_MAIN);
        text_track->label[0] = 0;
#ifdef SAFEC_LIB_SUPPORT
        memcpy_s(text_track->language, (rsize_t)MAX_ISO_LANG_LEN,
            subt_prop.iso_lang.lang, (rsize_t)MAX_ISO_LANG_LEN);
#else
        memcpy(text_track->language, subt_prop.iso_lang.lang, MAX_ISO_LANG_LEN);
#endif

        ENGAPIStreamGetActiveSubtitleTrack(&active_idx, xconn);
        text_track->enabled = (text_track_id == active_idx) ? TRUE : FALSE;

        text_track->standard = subt_prop.info.standard;

        text_track->sub_type = subt_prop.info.sub_type;
        mp_status = MP_STATUS_OK;
    }
#endif

    EPGE_EXIT_DBG(("MPLiveAgentGetTextTrackInfo"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentEnableTextTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;


    EPGE_ENTRY_DBG(("MPLiveAgentEnableTextTrack"));

#ifdef FEATURE_ALL_SUBTITLING_SERVICES
    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type);
    xstatus |= ENGAPIStreamSetActiveSubtitleTrack(text_track_id, xconn);
    if (XSTATUS_OK == xstatus)
    {
        mp_status = MP_STATUS_OK;
    }
#endif

    EPGE_EXIT_DBG(("MPLiveAgentEnableTextTrack"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentCatchUpWithLive (_in_ MP_REQ_INFO *mp_req_info,
                                                   _out_ XULONG   *conflict_handle)

{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("MPLiveAgentCatchUpWithLive"));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconnection, &stream_type);

    if ((XSTATUS_OK == xstatus) && (STREAM_TYPE_REVIEWBUFFER_PLAYBACK == stream_type))
    {
#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
        xstatus  = ENGAPIStreamStateCatchLiveEx(mp_req_info->session_handle, mp_req_info->context_id, conflict_handle);
        if (XSTATUS_OK == xstatus)
        {
            mp_status = MP_STATUS_OK;
        }
#endif
    }
    else
    {
        EPGE_ERROR_DBG(("MPLiveAgentCatchUpWithLive: Invalid Stream Type. "
            "CatchUp With live is not possible as current stream is not RB playback "));
    }

    EPGE_DBG(("MPLiveAgentCatchUpWithLive: Exit mp_status [%d], conflict_handle - [%u] ",
                mp_status, *conflict_handle));

    EPGE_EXIT_DBG(("MPLiveAgentCatchUpWithLive"));
    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentSetLanguageInAdvance(_in_ MP_REQ_INFO *mp_req_info,
                                    _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    STREAM_TYPE         next_stream_type = STREAM_TYPE_NONE;
    STREAM_COMPONENT_OVERRIDE_INFO stream_comp_override_info = {{{0}}, 0};
    int str_operation_ret_status = 0;

    EPGE_ENTRY_DBG(("MPLiveAgentSetLanguageInAdvance"));

#ifdef SAFEC_LIB_SUPPORT
    if (ERR_IS_OK(strcmp_s(override_language_info->content_type,MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_LINEAR,&str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    if (0 == strncmp(override_language_info->content_type,MEDIAPLAYER_CONTENT_TYPE_LINEAR,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif
	{
		next_stream_type = STREAM_TYPE_LIVE;
		xstatus = XSTATUS_OK;
	}
#ifdef SAFEC_LIB_SUPPORT
    else if (ERR_IS_OK(strcmp_s(override_language_info->content_type,MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_TSTV_RESTART, &str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    else if (0 == strncmp(override_language_info->content_type,MEDIAPLAYER_CONTENT_TYPE_TSTV_RESTART,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif

    {
        next_stream_type = STREAM_TYPE_HTTP_PLAYBACK;
        xstatus = XSTATUS_OK;
    }
#ifdef SAFEC_LIB_SUPPORT
    else if (ERR_IS_OK(strcmp_s(override_language_info->content_type, MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH,
        MEDIAPLAYER_CONTENT_TYPE_PVR, &str_operation_ret_status))
        && (!str_operation_ret_status))
#else
    else if (0 == strncmp(override_language_info->content_type, MEDIAPLAYER_CONTENT_TYPE_PVR,
        MEDIAPLAYER_MAX_CONTENT_TYPE_LENGTH))
#endif
    {
        next_stream_type = STREAM_TYPE_PLAYBACK;
        xstatus = XSTATUS_OK;
    }
    else
    {
        EPGE_DBG(("Not Supported Content Type !!!"));
    }

    if (xstatus == XSTATUS_OK)
    {
        /* Cache the selected audio language from banner in advance to override over
            the preference with selection of index */
#ifdef SAFEC_LIB_SUPPORT
        memset_s(&stream_comp_override_info, sizeof(STREAM_COMPONENT_OVERRIDE_INFO), 0,
            sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy_s (stream_comp_override_info.override_lang.lang, sizeof(ISO639),
            override_language_info->audio_language.lang, sizeof(ISO639));
#else
        memset(&stream_comp_override_info, 0, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy (stream_comp_override_info.override_lang.lang,
            override_language_info->audio_language.lang, sizeof(ISO639));
#endif
        stream_comp_override_info.componenet_type = CA_STREAM_TYPE_AUDIO_MASK;
        /*[IPDTH-30792]: There can be use cases, Live & Restart content can have same language
        with multiple audio types (ex:- English & English Dolby). To retain the audio language
        with type, passing selection type as COMPONENT_OVERRIDE_SELECTION_BY_TYPE instead of
        COMPONENT_OVERRIDE_SELECTION_BY_INDEX*/
        stream_comp_override_info.selction_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
        stream_comp_override_info.subcomponent_type = override_language_info->audio_type;
        xstatus |= ENGAPIStreamSelectOverrideLanguageInAdvance(&stream_comp_override_info,
            &override_language_info->audio_language, next_stream_type);

        /* Cache the selected subtitle language from banner in advance to override over
            the preference with selection of index */
#ifdef SAFEC_LIB_SUPPORT
        memset_s(&stream_comp_override_info, sizeof(STREAM_COMPONENT_OVERRIDE_INFO), 0,
            sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy_s (stream_comp_override_info.override_lang.lang, sizeof(ISO639),
            override_language_info->subtitle_language.lang, sizeof(ISO639));
#else
        memset(&stream_comp_override_info, 0, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
        strncpy(stream_comp_override_info.override_lang.lang,
            override_language_info->subtitle_language.lang, sizeof(ISO639));
#endif
        stream_comp_override_info.componenet_type = CA_STREAM_TYPE_SUBTITLES_MASK;
        stream_comp_override_info.selction_type = COMPONENT_OVERRIDE_SELECTION_BY_TYPE;
        stream_comp_override_info.subtitle_info.standard = override_language_info->subtitle_info.standard;
        stream_comp_override_info.subtitle_info.sub_type = override_language_info->subtitle_info.sub_type;
        xstatus |= ENGAPIStreamSelectOverrideLanguageInAdvance(&stream_comp_override_info,
            &override_language_info->subtitle_language, next_stream_type);
    }

    if (XSTATUS_OK == xstatus)
    {
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPLiveAgentSetLanguageInAdvance"));
    return mp_status;
}


static MEDIAPLAYER_STATUS MPLiveAgentEnableAudioTrack(_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id)
{
    MEDIAPLAYER_STATUS  mp_status = MP_STATUS_ERROR;
    XSTATUS             xstatus = XSTATUS_ERROR;
    XCONNECTION         xconn = XCONNECTION_INVALID;
    STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
    STREAM_COMPONENT_OVERRIDE_INFO stream_comp_override_info;
    ISO639 language;

    EPGE_ENTRY_DBG(("MPLiveAgentEnableAudioTrack"));

    memset(&stream_comp_override_info, 0, sizeof(STREAM_COMPONENT_OVERRIDE_INFO));
    memset(&language, 0, sizeof(ISO639));

    xstatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(mp_req_info->context_id, &xconn, &stream_type);

    stream_comp_override_info.index = audio_track_id;
    stream_comp_override_info.componenet_type = CT_AUDIO;
    stream_comp_override_info.selction_type = COMPONENT_OVERRIDE_SELECTION_BY_INDEX;

    EPGE_DBG(("MPLiveAgentEnableAudioTrack: xconn[%d] audio_track_id[%d] context_id[%d]", xconn, audio_track_id, mp_req_info->context_id));

    /* Application selection from banner is always a override over the preference with selection of index */
    xstatus |= ENGAPIStreamSelectOverrideLanguage(xconn, &stream_comp_override_info, &language);
    if (XSTATUS_OK == xstatus)
    {
        mp_status = MP_STATUS_OK;
    }

    EPGE_EXIT_DBG(("MPLiveAgentEnableAudioTrack"));
    return mp_status;
}
static MEDIAPLAYER_STATUS CheckConflict (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                     _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    EPGE_CONFLICT_PARAM conflict_param = {{0},0};

    EPGE_DBG(("CheckConflict: content_id[%s]", start_param->content_id));

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
        status = APPBASE_GetLocatorFromCU(start_param->content_id, &conflict_param.locator);
#endif
     if (OK != status)
    {
            /*  Either if FEATURE_UNIFIED_CONTENT_IDENTIFIER is not enabled, or Content Util module
                failed to parse Content Identifier for Locator. Form a locator for tuning.
                DVB URL FORMAT : dvb://onid.tsid.serviceid */
            if (3 != sscanf((char *)start_param->content_id + strlen(MEDIAPLAYER_DVB_CONTENT_PREFIX_1), "%hx.%hx.%hx",
                        &conflict_param.locator.loc.srv_ref.original_network_id,
                        &conflict_param.locator.loc.srv_ref.transport_stream_id,
                        &conflict_param.locator.loc.srv_ref.service_id))
            {
                mp_status = MP_STATUS_INVALID_PARAMETER;
                mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_CONTENT_NOT_FOUND;
                mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND;
            }
            conflict_param.locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    }
    if (MP_STATUS_OK == mp_status)
    {
        conflict_param.context_id = start_param->context_id;
        xstatus = ENGAPIStreamStateCheckTunerConflicts(&conflict_param);

        mp_response->content_type = MEDIAPLAYER_CONTENT_TYPE_LIVE;
        mp_response->failure_reason_data.remote_error_type = LOCALISATION;

        if (XSTATUS_NOT_AVAILABLE == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_RESOURCE_CONFLICT;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE;
            mp_status = MP_STATUS_RESOURCE_UNAVAILABLE;
        }
        else
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_NONE;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
        }
    }
    EPGE_DBG(("CheckConflict: Exit mp_status [%d], content_type [%d], failure_reason_data [%d, %d]",
            mp_status, mp_response->content_type, mp_response->failure_reason_data.remote_error_type,
            mp_response->failure_reason_data.failure_reason));

    return mp_status;
}
static MEDIAPLAYER_STATUS StartLive (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                     _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                     _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    EPGE_TUNE_PARAM tune_param = {{0},0};

    EPGE_DBG(("StartLive: Live is started for [%s]", start_param->content_id));

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    status = APPBASE_GetLocatorFromCU(start_param->content_id, &tune_param.locator);
#endif

    if (OK != status)
    {
            /*  Either if FEATURE_UNIFIED_CONTENT_IDENTIFIER is not enabled, or Content Util module
                failed to parse Content Identifier for Locator. Form a locator for tuning.
                DVB URL FORMAT : dvb://onid.tsid.serviceid */
            if (3 != sscanf((char *)start_param->content_id + strlen(MEDIAPLAYER_DVB_CONTENT_PREFIX_1), "%hx.%hx.%hx",
                        &tune_param.locator.loc.srv_ref.original_network_id,
                        &tune_param.locator.loc.srv_ref.transport_stream_id,
                        &tune_param.locator.loc.srv_ref.service_id))
            {
                mp_status = MP_STATUS_INVALID_PARAMETER;
            }
            tune_param.locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    }

    if (MP_STATUS_OK == mp_status)
    {
        tune_param.session_handle = session_handle;
        tune_param.context_id = start_param->context_id;
        tune_param.force_tune = start_param->start_param.tune_param.force_tune;
        tune_param.is_conversion_required = TRUE;

        xstatus = ENGAPIStreamStateLiveTuneEx(&tune_param);

        mp_response->content_type = MEDIAPLAYER_CONTENT_TYPE_LIVE;
        mp_response->failure_reason_data.remote_error_type = LOCALISATION;

        if (XSTATUS_OK == xstatus)
        {
            switch (tune_param.tune_state)
            {
                case TUNE_STATE_INITIATED:
                    mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_INITIATED;
                    mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
                    mp_status = MP_STATUS_ASYNC;
                    break;
                case TUNE_STATE_SKIPPED:
                    mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_SKIPPED;
                    mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
                    mp_status = MP_STATUS_OK;
                    break;
                case TUNE_STATE_PENDING:
                    mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_PENDING;
                    mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
                    mp_status = MP_STATUS_ASYNC;
                    break;
                default:
                    break;
            }
        }
        else if (TS_NOT_FOUND_IN_NETWORK == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_CONTENT_NOT_FOUND;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else if (XSTATUS_NOT_AVAILABLE == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_RESOURCE_CONFLICT;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE;
            mp_status = MP_STATUS_RESOURCE_UNAVAILABLE;
        }
        else if (SWAP_IN_PROGRESS == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_SWAP_IN_PROGESS;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_SWAP_IN_PROGRESS;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else if (ILLEGAL_FEATURE == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_ILLEGAL_FEATURE;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else if (XSTATUS_ERROR == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_REASON_UNKNOWN;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_UNKNOWN;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else if (XPVR_ERR_UNKOWN_SERVICE == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_REASON_UNKNOWN_SERVICE;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_PLAYER_ERROR_UNKNOWN_SERVICE;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_UNKNOWN;
            mp_status = MP_STATUS_ERROR;
            EPGE_DBG(("StartLive unknown xstatus [%d]",xstatus));
        }
    }

    EPGE_DBG(("StartLive: Exit mp_status [%d], content_type [%d], failure_reason_data [%d, %d]",
            mp_status, mp_response->content_type, mp_response->failure_reason_data.remote_error_type,
            mp_response->failure_reason_data.failure_reason));

    return mp_status;
}

static MEDIAPLAYER_STATUS StartPVRPlayback (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                               _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                               _out_ MP_RESPONSE_INFO *mp_response)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    EPGE_PLAYBACK_PARAM playback_param = {0};

    EPGE_DBG(("StartPVRPlayback: PVR playback is started for [%s]", start_param->content_id));

    /* Construct the Locator */
#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    status = APPBASE_GetLocatorFromCU(start_param->content_id, &playback_param.xtv_event_locator);
#endif
    if (OK != status)
    {
        /*  Either if FEATURE_UNIFIED_CONTENT_IDENTIFIER is not enabled, or Content Util module
            failed to parse Content Identifier for Locator. Form a locator for tuning.
            PVR URL FORMAT : pvr://<xprogId> */
        if (1 != sscanf((char *)start_param->content_id, "pvr://%u",
                    &playback_param.xtv_event_locator.loc.xtv_prog_id))
        {
            mp_status = MP_STATUS_INVALID_PARAMETER;
        }
        playback_param.xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        playback_param.xtv_event_locator.origin_type = ORIGIN_TYPE_LOCAL;    /* Only for local disk content playback. */
        /* To Do: Extend it to MRDVR playback too. */
    }

    if (MP_STATUS_OK == mp_status)
    {
        playback_param.context_id = start_param->context_id;
        playback_param.position = start_param->start_param.play_control_param.position;
        playback_param.session_handle = session_handle;
        xstatus = ENGAPIStreamStateStartPlayBackEx(&playback_param);
        mp_response->content_type = MEDIAPLAYER_CONTENT_TYPE_HDDPLAY;
        if (XSTATUS_OK == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_INITIATED;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
            mp_status = MP_STATUS_ASYNC;
        }
        else if (SWAP_IN_PROGRESS == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_SWAP_IN_PROGRESS;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else if (XSTATUS_EHDD_NOT_ENABLED == xstatus)
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_EHDD_NOT_ENABLED;
            mp_status = MP_STATUS_REQ_FAILED;
        }
        else
        {
            mp_response->request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
            mp_response->failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_UNKNOWN;
            mp_status = MP_STATUS_REQ_FAILED;
        }
    }

    EPGE_DBG(("StartPVRPlayback: Exit mp_status [%d], content_type [%d], failure_reason_data [%d, %d]",
        mp_status, mp_response->content_type, mp_response->failure_reason_data.remote_error_type,
        mp_response->failure_reason_data.failure_reason));

    return mp_status;
}

static PLAY_TYPE GetPlayType(BYTE *content_identifier)
{
    PLAY_TYPE play_type = PLAY_TYPE_LIVE;

    CONTENT_URL_PREFIX_MAP content_url[] = { /* These must be in the order of PLAY_TYPE enum values */
        {MEDIAPLAYER_DVB_CONTENT_PREFIX_1, MEDIAPLAYER_DVB_CONTENT_PREFIX_2}, /* PLAY_TYPE_LIVE */
        {MEDIAPLAYER_RB_CONTENT_PREFIX_1,  MEDIAPLAYER_RB_CONTENT_PREFIX_2}, /* PLAY_TYPE_RB */
        {MEDIAPLAYER_PVR_CONTENT_PREFIX_1, MEDIAPLAYER_PVR_CONTENT_PREFIX_2},  /* PLAY_TYPE_PVR */
        {MEDIAPLAYER_PVR_CONTENT_PREFIX_1, MEDIAPLAYER_PVR_DEVICE_CONTENT_PREFIX_2}  /* PLAY_TYPE_PVR_DEVICE */
    };

    for (play_type = 0; play_type < PLAY_TYPE_MAX; play_type++)
    {
        /* Identify the Play Type with the prefix of the content_identifier */
        if  ((strstr((char *)content_identifier, (char*)content_url[play_type].url_prefix_1) == (char *)content_identifier)
            || (strstr((char *)content_identifier, (char*)content_url[play_type].url_prefix_2) == (char *)content_identifier))
        {
            break;
        }
    }

    EPGE_DBG(("Live Agent GetPlayType(): play_type [%d]", play_type));
    return play_type;
}

static MEDIAPLAYER_STATUS ConvertXStatusToMPStatus(XSTATUS xstatus)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    switch (xstatus)
    {
        case XSTATUS_OK:
            mp_status = MP_STATUS_OK;
            break;

        case XSTATUS_ERROR:
            mp_status = MP_STATUS_ERROR;
            break;

        case XSTATUS_ASYNCHRONOUS:
            mp_status = MP_STATUS_ASYNC;
            break;

        default:
            mp_status = MP_STATUS_ERROR;
            break;
    }

    return mp_status;
}

static MEDIAPLAYER_STATUS MPLiveAgentQueryAgent(_in_ MEDIAPLAYER_QUERY_TYPE query_type,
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
        switch (GetPlayType((BYTE*)(start_param->content_id)))
        {
        case PLAY_TYPE_LIVE:
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_LIVE;
            break;

        case PLAY_TYPE_PVR_DEVICE:
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_HDDPLAY;
            break;

        case PLAY_TYPE_PVR:
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_HDDPLAY;
            break;

        default:
            *(MEDIAPLAYER_CONTENT_TYPE*) result = MEDIAPLAYER_CONTENT_TYPE_LIVE;
        }
    }
    else
    {
        status = MP_STATUS_INVALID_PARAMETER;
    }
    return status;
}
