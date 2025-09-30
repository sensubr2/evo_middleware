/*****************************************************************************
*  Copyright (c) 1996-2006  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  METRO
*  Task/Module Name    : RTSP CLIENT
*  File Name           :  rtspeng.h
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : The rtsp engine header file.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/

#ifndef RTSP_ENGINE_H
#define RTSP_ENGINE_H


typedef enum _state_machine
{
    SM_NONE,
    SM_INIT,
    SM_AUTHORISE,
    SM_READY,
    SM_SETUP,
    SM_RUNNING
} STATE_MACHINE;

typedef enum _state_machine_events
{
    EV_STATE_MACHINE_CREATE,
    EV_STATE_MACHINE_CONFIGURE,
    EV_STATE_MACHINE_INIT_SERVER_COMMN,
    EV_STATE_MACHINE_GET_ASSET_INFO,
    EV_STATE_MACHINE_SETUP,
    EV_STATE_MACHINE_PLAY,
    EV_STATE_MACHINE_PAUSE,
    EV_STATE_MACHINE_STOP,
    EV_STATE_MACHINE_DESTROY,
    EV_STATE_MACHINE_END_OF_STREAM,
    EV_STATE_MACHINE_BEGIN_OF_STREAM,
    EV_STATE_MACHINE_PING,
    EV_STATE_MACHINE_REQUEST_TIMER_EXPIRED,
    EV_STATE_MACHINE_NAT_TRAVERSAL,
    EV_STATE_MACHINE_ERROR,
    EV_STATE_MACHINE_SRM_PING,/* To keep the session alive, for eventis(SRM),PING command needs to be sent,for existing clients GET_PARAMETER command is used to ping the SRM */
    EV_STATE_MACHINE_UNKNOWN
}STATE_MACHINE_EVENTS;


typedef enum _announce_events
{
    ANNOUNCE_NO_EVENT,
    ANNOUNCE_EDGE_OF_STREAM,
    ANNOUNCE_END_OF_STREAM,
    ANNOUNCE_BEGIN_OF_STREAM,
    ANNOUNCE_TICKET_EXPIRY,
    ANNOUNCE_SESSION_TERMINATION,
    ANNOUNCE_PLAYOUT_STALLED,
    ANNOUNCE_PLAYOUT_RESUMED,
    ANNOUNCE_SERVER_ISSUE,
    ANNOUNCE_SERVER_INTERNAL_ISSUE,
    ANNOUNCE_BANDWIDTH_LIMIT_EXCEEDED,
    ANNOUNCE_SESSION_IN_PROGRESS,
    ANNOUNCE_DOWNSTREAM_FAILURE,
    ANNOUNCE_STREAM_MARKER_MISMATCH,
    ANNOUNCE_ENCRYPTION_ENGINE_FAILURE,
    ANNOUNCE_STREAM_BANDWIDTH_EXCEEDS,
    ANNOUNCE_DOWNSTREAM_DESTINATION_UNREACHABLE,
    ANNOUNCE_COMPONENT_ENCRYPTION_FAILURE,
    ANNOUNCE_ECMG_SESSION_FAILURE,
    ANNOUNCE_SESSION_TERMINATED_HEART_BEAT_MISSED,
    ANNOUNCE_SESSION_TERMINATED_ASSET_DELETED,
    ANNOUNCE_SESSION_TERMINATION_RESOURCE_UNAVAILABLE,
    ANNOUNCE_DATA_READ_ERROR,
    ANNOUNCE_CLIENT_SESSION_TERMINATED,
    ANNOUNCE_PLAYOUT_CANCELLED,
    ANNOUNCE_PLAYOUT_STARTED,
    ANNOUNCE_COMPULSORY_QUIT,
    ANNOUNCE_LOCATE_AT_CURRENT_LIVE,
    ANNOUNCE_SERVICE_NOT_SUBSCRIBED,
    ANNOUNCE_SESSION_EXPIRED,
    ANNOUNCE_BAD_FILE,
    ANNOUNCE_MISSING_FILE,
    ANNOUNCE_INSUFFICIENT_MDS_BANDWIDTH,
    ANNOUNCE_SERVER_RESOURCE_NOT_AVAILABLE,
    ANNOUNCE_SERVER_UNKNOWN_ERROR,
    /* CQ899404 */
    ANNOUNCE_SCALE_CHANGE,
    ANNOUNCE_STATE_CHANGE,
    /* CQ01258545 when SCTV RestartTV seachange VOD Server playback meets the LIVE point */
    ANNOUNCE_REACHED_LIVE
} ANNOUNCE_EVENTS;

/* Information about every RTSP session */


typedef struct server_information
{
    uint32_t  ip_address;
    uint8_t configured;
    uint16_t server_port;
    char_t rtsp_url[MAX_RTSP_URL_LENGTH];
    uint32_t ttl;
    uint32_t server_load;
    int32_t test_sock;
/* Additional Information here */
}SERVER_INFORMATION;



typedef struct _METHOD_HANDLER
{
uint16_t method;
const uint16_t *method_headers;
}METHOD_HANDLER;
typedef enum auth_status_
{
AUTH_NOT_REQUIRED,
AUTH_INIT,
AUTH_CHALLENGED,
AUTH_CHALLENGE_ACCEPTED,
AUTH_SUCCESS,
AUTH_FAILURE
}AUTHORISE_STATUS;


typedef struct _rtsp_play_queue
{
	uint32_t return_event;
	uint32_t sequence;
	uint32_t request_timer_id;
	RTSP_COMMAND command;

}RTSP_PLAY_QUEUE;

typedef struct tstv_window_info
{
    uint32_t window_start_time;
    uint32_t window_end_time;
}TSTV_WINDOW_INFO;

typedef struct _RTSP_INFO
{
	SERVER_INFORMATION  server_info[MAX_NUMBER_OF_SERVERS];
	RTSP_COMMAND last_command;
	STREAM_STATE stream_state;
	STATE_MACHINE state;
	AUTHORISE_STATUS auth_status;
	AUTHORISE_DATA auth_data;
	RTSP_RESPONSE_CB rtsp_resp_CB;
	RTSP_CONFG_PARAMS configuration;
	RTSP_ALARM_CALL alarm_func;
	const METHOD_HANDLER *request_handler;
	const METHOD_HANDLER *response_handler;
	VENDOR_SPECIFIC_DATA vs_data;
	RTSP_PLAY_QUEUE rpq[MAX_SIZE_OF_PLAY_QUEUE];
	uint8_t active_rpq_entry;
	const void *req_header_handler;
	const void *resp_header_handler;
	uint16_t session_timeout;
	int32_t nat_socket;
	uint16_t nat_server_port;
	uint32_t nat_timer;
	uint16_t nat_packets_send;
	bool nat_firewall_pinched;
	uint32_t ping_timer_id;
	uint32_t request_timer_id;
	uint32_t position_timer_id;
	uint32_t notice_code;
	uint32_t current_return_event;
	uint32_t start_position;
	uint32_t end_position;
	uint32_t current_play_position;
	uint32_t presentationDuration;
	uint32_t response_status_code;
	int32_t scale_num;
	uint32_t scale_denom;
	int8_t speed_num;
	uint8_t speed_denom;
	uint32_t sequence;
	uint32_t server_sequence;
	uint32_t ssrc;
	uint8_t backup_index;
	uint16_t num_streams;
	char_t audio_track_url[MAX_RTSP_URL_LENGTH];
	char_t video_track_url[MAX_RTSP_URL_LENGTH];
	char_t control_track_url[MAX_RTSP_URL_LENGTH];
	char_t session_id[SESSION_LENGTH];
	char_t user_agent[MAX_RTSP_USER_AGENT_LENGTH];
	uint8_t send_describe;
	ANNOUNCE_EVENTS announce_event;
    TSTV_WINDOW_INFO tstv_window;
    ASSET_TYPE asset_type;
    /* CQ899404, pause_start is required in SCTV Restart TV,
       this variable indicates our RTSP client to send PLAY followed
       by PAUSE when user enters into Restart TV by pressing PAUSE*/
    uint8_t pause_start;
} RTSP_INFO;




/* Information about every RTSP session */
typedef struct _rtsp_session
{
    int32_t  rtsp_socket_desc;
    RTSP_INFO rtsp_info;
    uint8_t in_progress;
    uint32_t  session_handle;
    uint8_t current_server;
    uint8_t is_switching;
	uint8_t invalid_message_count;

}RTSP_SESSION;

typedef struct _HEADER_HANDLER
{
uint16_t header;
uint16_t (*Handler)( RTSP_SESSION * session, char_t  *command_line );
}HEADER_HANDLER;


typedef struct _backup_rtsp_info
{
    uint8_t is_used;
    int32_t scale_num;
    uint32_t scale_denom;
    int8_t speed_num;
    uint8_t speed_denom;
    uint32_t ssrc;
} BACKUP_RTSP_INFO;


typedef enum _server_mess_type
{
UNKNOWN_RESPONSE,
RESPONSE_TO_REQUEST,
ANNOUNCEMENT,
RESPONSE_AND_ANNOUNCE
}SERVER_MESS_TYPE;

void RtspInitPlayQueue(RTSP_SESSION *session);
bool IsPlayQueueEmpty(RTSP_SESSION * session);
uint16_t RtspClientAutherisationInit(uint32_t session_handle);


#endif /* RTSP_ENGINE_H*/

