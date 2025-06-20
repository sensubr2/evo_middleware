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
*  Task/Module Name    :  Media Player, Player Agent interfaces prototypes    *
*  File Name           :  mediaplayer_agents.h                                *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player's interface that defines data          *
*                         strcutures and functions that would be internally   *
*                         used in mediaplayer module and its agents.          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.01  $$Author:   vijayp  $$Date:   Jun 01 2013 15:56:06    $ *
*                                                                             *
******************************************************************************/

#ifndef _MEDIAPLAYER_AGENT_H_
#define _MEDIAPLAYER_AGENT_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

#define MP_AGENT_INVALID  (0xFFFF)

typedef enum _MEDIAPLAYER_STATUS
{
    MP_STATUS_OK = 0,
    MP_STATUS_ASYNC,
    MP_STATUS_ERROR = 0xFF00,
    MP_STATUS_INVALID_PARAMETER,
    MP_STATUS_INVALID_REQUEST,
    MP_STATUS_INVALID_SOURCE,
    MP_STATUS_INVALID_SESSION,
    MP_STATUS_REQ_FAILED,
    MP_STATUS_CONTENT_NOT_SUPPORTED,
    MP_STATUS_OPERATION_NOT_SUPPORTED,
    MP_STATUS_RESOURCE_UNAVAILABLE,
    MP_STATUS_MAX_CLIENT_LIMIT_EXCEEDED,
    MP_STATUS_MAX_SESSION_LIMIT_EXCEEDED,
    MP_STATUS_RB_STATE_HDD_POWER_OFF,
    MP_STATUS_RB_STATE_PVR_NOT_ENABLED,
    MP_STATUS_RB_STATE_CARD_ERROR,
    MP_STATUS_RB_STATE_XTV_NOT_SUPPORTED,
    MP_STATUS_RB_STATE_LIVE_IN_FASTZAP,
    MP_STATUS_RB_STATE_EVENT_NOT_FOUND,
    MP_STATUS_RB_STATE_NOT_ALLOWED_SERVICE,
    MP_STATUS_RB_STATE_UNKNOWN
} MEDIAPLAYER_STATUS;

/**
 * For non-contextual query or probe to agent the following
 * enumerates the kinds of query. As of writing this only
 * needed to derive the content type start param.
 */
typedef enum _MEDIAPLAYER_QUERY_TYPE
{
    MP_QUERY_CONTENT_TYPE = 1, /* MEDIAPLAYER_CONTENT_TYPE, pass */
    MP_QUERY_TYPE_MAX,
} MEDIAPLAYER_QUERY_TYPE;

typedef struct _MEDIAPLAYER_REQ_INFO
{
    MEDIAPLAYER_SESSION_HANDLE session_handle;
    CONTEXT_ID context_id;
} MP_REQ_INFO;

typedef struct _MEDIAPLAYER_RESPONSE_INFO
{
    MEDIAPLAYER_CONTENT_TYPE content_type;
    MEDIAPLAYER_PLAY_REQUEST request_state;
    MEDIAPLAYER_ERROR_REASON_DATA failure_reason_data;
} MP_RESPONSE_INFO;

typedef MEDIAPLAYER_STATUS (*MP_AGENT_CHECK_CONFLICT) (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                       _out_ MP_RESPONSE_INFO *mp_response);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_START_PLAY) (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                       _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                       _out_ MP_RESPONSE_INFO *mp_response);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_STOP_PLAY) (_in_ MP_REQ_INFO *mp_req_info);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_SET_SPEED) (_in_ MP_REQ_INFO *mp_req_info,
                                      _in_ LONG speed,
                                      _out_ MEDIAPLAYER_REQUEST_STATUS *req_status);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_SET_POSITION) (_in_ MP_REQ_INFO *mp_req_info,
                                         _in_ MEDIAPLAYER_OFFSET origin,
                                         _in_ LONG   position);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_SPEED) (_in_ MP_REQ_INFO *mp_req_info,
                                      _out_ LONG *speed);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_POSITION) (_in_ MP_REQ_INFO *mp_req_info,
                                         _out_ LONG   *position);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_CONTENT_DURATION) (_in_ MP_REQ_INFO *mp_req_info,
                                                 _out_ ULONG   *duration);
typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_AUDIO_TRACK_LIST) (_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_AD_LIST) (_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_AD_LIST *ad_list);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_METADATA) (_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_METADATA *metadata);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_PLAY_BUFFER_PROGRESS_METADATA) (_in_ MP_REQ_INFO *mp_req_info,
    _out_ MEDIAPLAYER_BUFFER_PROGRESS_METADATA *plbk_buffer_progress_metadata);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_ENABLE_AUDIO_TRACK) (_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_AUDIO_TRACK_INFO) (_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track_info);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_NUM_OF_AUDIO_TRACKS) (_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *audio_track_count);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_TEXT_TRACK_INFO) (_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track_info);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_NUM_OF_TEXT_TRACKS) (_in_ MP_REQ_INFO *mp_req_info,
    _out_ USHORT *text_track_count);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_ENABLE_TEXT_TRACK) (_in_ MP_REQ_INFO *mp_req_info,
    _in_ USHORT text_track_id);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_CATCH_UP_WITH_LIVE) (_in_ MP_REQ_INFO *mp_req_info,
                                                 _out_ XULONG   *conflict_handle);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_GET_PLAY_STATUS_INFO) (_in_ MP_REQ_INFO *mp_req_info,
                                                 _out_ MEDIAPLAYER_PLAY_STATUS_INFO *play_status_info);

typedef MEDIAPLAYER_STATUS (*MP_AGENT_SET_LANGUAGE_IN_ADVANCE) (_in_ MP_REQ_INFO *mp_req_info,
                                _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info);

/**
 * Currently used to probe an agent to find content type of a player session from its start
 * param. Can serve as a bridge to non-contextual query to agents. Also the second _in_ param
 * can be moved to a void* to increase the utility of this bridge function.
 */
typedef MEDIAPLAYER_STATUS (*MP_AGENT_QUERY_AGENT) (_in_ MEDIAPLAYER_QUERY_TYPE meta_info_type,
                                                    _in_ MEDIAPLAYER_START_PARAM *start_param,
                                                    _out_ void *result);

typedef enum _MP_AGENT_ENUM
{
    MP_AGENT_LIVE_TUNE = 0,
    MP_AGENT_VOD_PLAYER,
    MP_AGENT_HTTP_PLAYER,

    /* Add any new player agents before this 'count' enum value */
    MP_AGENTS_MAX /* This is not Agent ID. Used as count for declaring Array*/
} MP_AGENT;

typedef struct _MP_AGENT_INTERFACES
{
    MP_AGENT_CHECK_CONFLICT             check_conflict;
    MP_AGENT_START_PLAY                 start_play;
    MP_AGENT_STOP_PLAY                  stop_play;
    MP_AGENT_SET_SPEED                  set_speed;
    MP_AGENT_SET_POSITION               set_position;
    MP_AGENT_GET_SPEED                  get_speed;
    MP_AGENT_GET_POSITION               get_position;
    MP_AGENT_GET_CONTENT_DURATION       get_duration;
    MP_AGENT_GET_AUDIO_TRACK_LIST       get_audio_track_list;
    MP_AGENT_ENABLE_AUDIO_TRACK         enable_audio_track;
    MP_AGENT_GET_AUDIO_TRACK_INFO       get_audio_track_info;
    MP_AGENT_GET_NUM_OF_AUDIO_TRACKS    get_number_of_audio_tracks;
    MP_AGENT_GET_TEXT_TRACK_INFO        get_text_track_info;
    MP_AGENT_GET_NUM_OF_TEXT_TRACKS     get_number_of_text_tracks;
    MP_AGENT_ENABLE_TEXT_TRACK          enable_text_track;
    MP_AGENT_CATCH_UP_WITH_LIVE         catch_up_with_live;
    MP_AGENT_GET_AD_LIST                get_ad_list;
    MP_AGENT_GET_PLAY_STATUS_INFO       get_play_status_info;
    MP_AGENT_GET_METADATA               get_metadata;
    MP_AGENT_SET_LANGUAGE_IN_ADVANCE    set_language_in_advance;
    MP_AGENT_GET_PLAY_BUFFER_PROGRESS_METADATA  get_play_buffer_progress_metadata;
    MP_AGENT_QUERY_AGENT                query_agent;
} MP_AGENT_INTERFACES;

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/******************************************************************************
*  Function Name : MEDIAPLAYER_RegisterPlayerAgent
******************************************************************************/
/*!
*  \brief       To register Mediaplayer Agent with Mediaplayer. There would be
*               individual player agents to perform Live Tune, Recorded Content
*               playback, VOD / HTTP content playabck.
*
*  \param[in]   agent_type - Type of Media Player Agent.
*
*  \return      OK - successful
*               ERROR - failure
*
******************************************************************************/
MEDIAPLAYER_STATUS MEDIAPLAYER_RegisterPlayerAgent(_in_ MP_AGENT agent_type,
                                       _in_ MP_AGENT_INTERFACES *agent_functions);

/******************************************************************************
*  Function Name : MEDIAPLAYER_DeRegisterPlayerAgent
******************************************************************************/
/*!
*  \brief       To deregister Mediaplayer Agent from Mediaplayer.
*
*  \param[in]   agent_type - Type of Media Player Agent.
*
*  \return      None
*
******************************************************************************/
void MEDIAPLAYER_DeRegisterPlayerAgent(_in_ MP_AGENT agent_type);

#endif /* _MEDIAPLAYER_AGENT_H_ */

