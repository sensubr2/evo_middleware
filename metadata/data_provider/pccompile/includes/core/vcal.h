/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  VOD over IP
*  Task/Module Name    :  PLAYER
*  File Name           :  vcal.h
*  Author              :  Felix J
*  Originated          :  April 30, 2006
*
*  Description         :  VOD Client Abstraction Layer Header
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   natarajanb  $$Date:   Apr 24 2007 11:41:34  $
*
******************************************************************************/
#ifndef VCAL_H_INCLUDED
#define VCAL_H_INCLUDED

#define URL_SYNTAX_CHARACTERS_LEN (3 + 1) /* 3 = "://" used after the protocol in a URL, 1 = ":" to separate host_name/ip and port in URL */
#define MAX_SRM_URL_STRING_LENGTH (MAX_PROTOCOL_STR_LEN + URL_SYNTAX_CHARACTERS_LEN + MAX_SERV_STR_LEN+ MAX_PORT_STR_LEN + 1)
#define MAX_MAC_ADDRESS_STRING_LENGTH (32)
#define MAX_USER_AGENT_STRING_LENGTH (100)
#define MAX_ASSET_ID_STRING_LENGTH (100)
#define MAX_CONTROL_SESSION_ID_STRING_LENGTH (100)
#define MAX_OFFERING_ID_STRING_LENGTH (100)
#define MAX_ASSET_TYPE_STRING_LENGTH (100)
#define MAX_SERVICE_NAME_STRING_LENGTH (100)
#define MAX_SGW_URL_STRING_LENGTH (MAX_PROTOCOL_STR_LEN + URL_SYNTAX_CHARACTERS_LEN + MAX_SERV_STR_LEN+ MAX_PORT_STR_LEN + 1)
#define MAX_RTSP_URL_STRING_LENGTH (100)
#define MAX_IP_ADDRESS_STRING_LENGTH (20)
#define MAX_STRM_CTRL_PROTO_LENGTH   (10)
#define INVALID_VCAL_CLIENT_HANDLE (0xFFFFFFFF)
#define INVALID_VCAL_SPEED_VALUE   (0xFFF)
#define INVALID_VCAL_PTS_VALUE     (0xFFFFFFFF)

#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#if MW_SERVICES_STREAMING_REQUEST_MAX_URL_LENGTH > 1024
#error MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH should not exceed 1024 bytes
#endif
#define MAX_VOD_SERVER_URL_STRING_LEN        (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#define MAX_SERVICE_HEARTBEAT_URL_LEN        (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define MAX_VOD_SERVER_URL_STRING_LEN        (256)
#define MAX_SERVICE_HEARTBEAT_URL_LEN        (256)
#endif

#define MAX_HTTP_COOKIE_LENGTH (1024)
#define MAX_QAM_IP_ADDR_LENGTH (48) /*same as MAX_IP_DELIVERY_NAME_LENGTH from apitype.h */
#define MAX_QAM_IP_PORT_RANGE_LENGTH (48)
/* VCAL Status values */
#define VCAL_STATUS_IN_PROGRESS (0xF111)
/* VCAL Events for Asynchronous behaviour */

/* Reference base for VCAL events */
#define VCAL_OFFSET                     (0x4444000UL)
#define VCAL_EV_CLIENT_CREATION_STATUS  (VCAL_OFFSET + 1)
#define VCAL_EV_START_PLAY_STATUS       (VCAL_OFFSET + 2)
#define VCAL_EV_PAUSE_STATUS            (VCAL_OFFSET + 3)
#define VCAL_EV_CONTINUE_STATUS         (VCAL_OFFSET + 4)
#define VCAL_EV_FAST_FORWARD_STATUS     (VCAL_OFFSET + 5)
#define VCAL_EV_FAST_BACKWARD_STATUS    (VCAL_OFFSET + 6)
#define VCAL_EV_SET_PLAY_POSITION_STATUS (VCAL_OFFSET + 7)
#define VCAL_EV_GET_POSITION_STATUS      (VCAL_OFFSET + 8)
#define VCAL_EV_END_OF_STREAM            (VCAL_OFFSET + 9)
#define VCAL_EV_BEGIN_OF_STREAM          (VCAL_OFFSET + 10)
#define VCAL_EV_STOP_PLAY_STATUS         (VCAL_OFFSET + 11)
#define VCAL_EV_CLIENT_CLOSE_STATUS      (VCAL_OFFSET + 12)
#define VCAL_EV_SERVER_ANNOUNCE          (VCAL_OFFSET + 13)
#define VCAL_EV_VOD_SERVER_PING_STATUS (VCAL_OFFSET + 14)
#define VCAL_EV_SRM_PING_STATUS        (VCAL_OFFSET + 15)
/*CQ1258545: [CR][SCTV][Restart TV] Signaling -Restart TV playback meets the LIVE playback point-to Application*/
#define VCAL_EV_REACHED_LIVE_STATUS      (VCAL_OFFSET + 16)

#define VALID_MODULATION_INDEX(modulation_index) ((1 >= modulation_index)&&(5 <= modulation_index))

typedef void (*VCAL_NOTIFY_EVENT_CB)(ULONG client_handle,
                                     ULONG event,
                                     const void *event_payload,
                                     ULONG event_payload_size,
                                     STATUS status,
                                     USHORT player_error_code,
                                     USHORT extended_error_code,
                                     void *tag);

typedef enum
{
    ERROR_STATE = -1,
    STOP_STATE = 0,
    PLAY_STATE,
    PAUSE_STATE,
    FF_STATE,
    REWIND_STATE,
    BOS_STATE,
    EOS_STATE,
    INVALID_VCAL_CLIENT_STATE = 0xFFFFFFFF
}VCAL_CLIENT_STATE;

typedef struct vcal_pl_get_position
{
    ULONG position;
}VCAL_PL_GET_POSITION;

typedef enum
{
    BITBAND_IP_VOD_CLIENT = 0,
    TANDBERG_CABLE_VOD_CLIENT,
    CISCO_CABLE_VOD_CLIENT,
    TANDBERG_IP_VOD_CLIENT,
    EVENTIS_CABLE_VOD_CLIENT,
    HUAWEI_VOD_CLIENT,
    SEACHANGE_VOD_CLIENT,
    INVALID_VCAL_CLIENT_TYPE = 0xFFFFFFFF
}VCAL_CLIENT_TYPE;

typedef enum
{
    CONTENT_TYPE_ANY = 0,
    CONTENT_TYPE_FEATURE,
    CONTENT_TYPE_TRAILER,
    CONTENT_TYPE_TSTV /* The asset is a TSTV asset */
}VCAL_CONTENT_TYPE;

/* CQ899404, this is used to differentiate b/w CABLE and IP VOD client */
typedef enum
{
    CABLE_TYPE = 1,
    IP_TYPE
}VCAL_TRANSPORT_TYPE;

typedef struct
{
    ULONG group_id;
    UBYTE service_name[MAX_SERVICE_NAME_STRING_LENGTH];
    USHORT service_name_length;
    UBYTE   offering_id[MAX_OFFERING_ID_STRING_LENGTH];
    USHORT  offering_id_len;
    BYTE   stb_mac_addr[MAX_MAC_ADDRESS_STRING_LENGTH];
    BYTE   srm_url[MAX_SRM_URL_STRING_LENGTH];
    BYTE   sgw_url[MAX_SGW_URL_STRING_LENGTH];
    BYTE   user_agent[MAX_USER_AGENT_STRING_LENGTH];
    VCAL_CONTENT_TYPE content_type;
    UBYTE  srm_timeout;  /* Units in Seconds */
    BYTE   dest_ip_address[MAX_IP_ADDRESS_STRING_LENGTH];  /* for Get IP VOD */
    USHORT dest_port_number; /*for Get IP VOD */
}TANDBERG_VOD_CLIENT_CONFIG;

typedef enum vcal_playlist_file_type
{
    VCAL_BITBAND_ASX_PLAYLIST_FILE = 0
}VCAL_PLAYLIST_FILE_TYPE;

typedef struct vcal_param_playlist_file
{
    BYTE   *playlist_buffer;
    ULONG   playlist_buff_size;
    VCAL_PLAYLIST_FILE_TYPE playlist_type;
}VCAL_PARAM_PLAYLIST_FILE;

typedef struct bb_ip_vod_client_config
{
    BYTE   url[MAX_RTSP_URL_STRING_LENGTH];
    BYTE   dest_ip_address[MAX_IP_ADDRESS_STRING_LENGTH];
    VCAL_PARAM_PLAYLIST_FILE playlist_file;
    USHORT dest_port_number;
    ULONG ssrc;
}BITBAND_IP_VOD_CLIENT_CONFIG;

typedef struct _aster_cable_vod_config
{
    ULONG  group_id;
    UBYTE  offering_id[MAX_OFFERING_ID_STRING_LENGTH];
    USHORT offering_id_len;
    BYTE   stb_mac_addr[MAX_MAC_ADDRESS_STRING_LENGTH];
    BYTE   srm_url[MAX_SRM_URL_STRING_LENGTH];
    BYTE   user_agent[MAX_USER_AGENT_STRING_LENGTH];
    BYTE   sgw_url[MAX_SGW_URL_STRING_LENGTH];
    UBYTE  srm_timeout;  /* Units in Seconds */
}ASTER_CABLE_VOD_CONFIG;

typedef struct _eventis_cable_vod_config
{
    ULONG group_id; /* service group id */
    ULONG client_id; /* smart card id including the checksum digit */
    ULONG stb_serial_no;
    UBYTE purchase_token[MAX_ASSET_ID_STRING_LENGTH]; /* nothing but the asset id provided as string */
    BYTE  user_agent[MAX_USER_AGENT_STRING_LENGTH];
    BYTE  StreamControlProto[MAX_STRM_CTRL_PROTO_LENGTH]; /* protocol for stream ctrl i.e rtsp */
    BYTE  srm_url[MAX_SRM_URL_STRING_LENGTH];
    UBYTE srm_timeout;  /* Units in Seconds */
}EVENTIS_CABLE_VOD_CONFIG;

typedef struct _huawei_vod_config
{
    UBYTE user_agent[MAX_USER_AGENT_STRING_LENGTH]; /* User-Agent String */
    UBYTE vod_server_url[MAX_VOD_SERVER_URL_STRING_LEN]; /* VOD Server URL */
    UBYTE http_cookie[MAX_HTTP_COOKIE_LENGTH];/* Http Coike (JSESSIONID )*/
    UBYTE service_heart_beat_url[MAX_SERVICE_HEARTBEAT_URL_LEN];/* HTTP heart-beat URL*/
    UBYTE ip_addr[MAX_QAM_IP_ADDR_LENGTH];/* VOD QAM (for Cable VOD)/STB IP Address (for IP VOD) */
    UBYTE ip_port_range[MAX_QAM_IP_PORT_RANGE_LENGTH];/* VOD QAM port range (for Cable VOD)/STB client port (for IP VOD)*/
    ULONG service_heartbeat_interval; /* HTTP heart-beat interval */
    VCAL_CONTENT_TYPE content_type; /* Added for TSTV */
    VCAL_TRANSPORT_TYPE transport_type; /* tells us whether it is a Cable or IP VOD */  
}HUAWEI_VOD_CONFIG;

/* CQ899404, for SCTV VOD */
typedef struct _seachange_vod_config
{
    UBYTE user_agent[MAX_USER_AGENT_STRING_LENGTH]; /* User-Agent String */
    UBYTE vod_server_url[MAX_VOD_SERVER_URL_STRING_LEN]; /* VOD Server URL */
    ULONG group_id; /* service group id */
    ULONG stb_serial_no; /* STB serial number */
    ULONG content_duration; /* Presentation duration */
    UBYTE   stb_mac_addr[MAX_MAC_ADDRESS_STRING_LENGTH]; /* STB MAC address */
    UBYTE   dest_ip_address[MAX_IP_ADDRESS_STRING_LENGTH];  /* for SCTV IP VOD */
    USHORT dest_port_number; /*for SCTV IP VOD */
    VCAL_TRANSPORT_TYPE transport_type; /* tells us whether it is a Cable or IP VOD */
    UBYTE gateway_mac_address[MAX_MAC_ADDRESS_STRING_LENGTH]; /* VOD server's gateway MAC address, required only in SCTV IP VOD */
}SEACHANGE_VOD_CONFIG;


typedef struct vcal_client_config
{
    VCAL_NOTIFY_EVENT_CB vcal_event_cb;
    VCAL_CLIENT_TYPE client_type;
    union
    {
        TANDBERG_VOD_CLIENT_CONFIG tdg_config_params;
        BITBAND_IP_VOD_CLIENT_CONFIG bb_config_params;
        ASTER_CABLE_VOD_CONFIG aster_config_params;
        EVENTIS_CABLE_VOD_CONFIG eventis_config_params;
        HUAWEI_VOD_CONFIG huawei_config_params;
        SEACHANGE_VOD_CONFIG    seachange_config_params;
    }config;
}VCAL_CLIENT_CONFIG;

typedef enum vcal_parameter_type
{
    VCAL_PARAM_TYPE_VOD_PLAYLIST = 0,
    VCAL_PARAM_TYPE_VOD_CONTENT_URL,
    VCAL_PARAM_TYPE_VOD_PLAYLIST_FILE,
    VCAL_PARAM_TYPE_CONTENT_DURATION,
    VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS,
    VCAL_PARAM_TYPE_CABLE_VOD_CONTROL_SESSION_ID,
    VCAL_PARAM_TYPE_VOD_EVENT_REFERENCE,
    VCAL_PARAM_TYPE_VCAL_CLIENT_TYPE,
    VCAL_PARAM_TYPE_VOD_SSRC,
    VCAL_PARAM_TYPE_VCAL_MODULATION,
    VCAL_PARAM_TYPE_VCAL_TUNING_FREQUENCY,
    VCAL_PARAM_TYPE_VCAL_SYMBOL_RATE,
    VCAL_PARAM_TYPE_VCAL_TS_ID,
    VCAL_PARAM_TYPE_VCAL_SVC_ID,
    VCAL_PARAM_TYPE_VCAL_FEC_OUTER,
    VCAL_PARAM_TYPE_VCAL_FEC_INNER,
    VCAL_PARAM_TYPE_VCAL_TSTV_WINDOW
}VCAL_PARAMETER_TYPE;

typedef struct vcal_param_vod_playlist_details
{
   UBYTE *plst_buffer;
   ULONG plst_len;
}VCAL_PARAM_VOD_PLAYLIST_DETAILS;

typedef struct vcal_param_content_url
{
    UBYTE *content_url;
    UBYTE content_url_length;
    UBYTE priority;
}VCAL_PARAM_CONTENT_URL;

/* carries TSTV window start and end time */
typedef struct vcal_param_tstv_window_info
{
    ULONG window_start_time; /* window start time in EPOCH (Seconds since JAN 1st 1970 )*/
    ULONG window_end_time;   /* window end time in EPOCH (Seconds since JAN 1st 1970 )*/
}VCAL_PARAM_TSTV_WINDOW_INFO;

typedef struct vcal_param_cable_vod_control_session_id
{
    BYTE *control_session_id;
    USHORT control_session_id_length;
}VCAL_PARAM_CABLE_VOD_CONTROL_SESSION_ID;

typedef struct vcal_param_vod_event_reference
{
    USHORT network_id;
    USHORT transport_stream_id;
    USHORT service_id;
    USHORT event_id;
}VCAL_PARAM_VOD_EVENT_REFERENCE;

typedef struct vcal_param_cable_vod_tuning_details
{
    ULONG tuning_freq;
    ULONG symbol_rate;
    UBYTE modulation;
    UBYTE fec_outer;
    UBYTE fec_inner;
    USHORT ts_id;
    USHORT service_id;
}VCAL_PARAM_CABLE_VOD_TUNING_DETAILS;

STATUS VCALInit(void);

STATUS VCALCreateClient(ULONG *client_handle, VCAL_CLIENT_CONFIG *client_config, void *tag);

/* Synchronous */
STATUS VCALSetParameter(ULONG client_handle,
                        VCAL_PARAMETER_TYPE param_type,
                        void *param);
/* Synchronous */
STATUS VCALGetParameter(ULONG client_handle,
                        VCAL_PARAMETER_TYPE param_type,
                        void *param);

STATUS VCALStartPlay(ULONG client_handle,
                     UBYTE plst_entry_num,
                     ULONG position,
                     LONG scale,
                     USHORT *player_error_code,
                     UBYTE *extended_error_info,
                     void *tag);
/* Synchronous */
STATUS VCALPendOnBufferThreshold(ULONG client_handle,
                                 ULONG buffer_threshold_in_bytes,
                                 BOOLEAN check_eos_bos,
                                 USHORT *player_error_code,
                                 UBYTE *extended_error_info,
                                 ULONG time_out);

/* Synchronous */
STATUS VCALPendOnState(ULONG client_handle,
                       VCAL_CLIENT_STATE state_to_wait_for,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       ULONG time_out);

STATUS VCALPause(ULONG client_handle,
                 USHORT *player_error_code,
                 UBYTE *extended_error_info,
                 void *tag);

STATUS VCALContinue(ULONG client_handle,
                    ULONG pts_32,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info,
                    void *tag);

STATUS VCALFastForward(ULONG client_handle,
                       LONG scale,
                       ULONG pts_32,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       void *tag);

STATUS VCALFastBackward(ULONG client_handle,
                        LONG scale,
                        ULONG pts_32,
                        USHORT *player_error_code,
                        UBYTE *extended_error_info,
                        void *tag);

STATUS VCALSetPlayPosition(ULONG client_handle,
                           ULONG position,
                           SHORT speed_numerator,
                           USHORT speed_denominator,
                           USHORT *player_error_code,
                           UBYTE *extended_error_info,
                           void *tag);

/* Synchronous - Asynchronous call - Can act both ways */
STATUS VCALGetPlayPosition(ULONG client_handle,
                           ULONG *position,
                           ULONG pts_32,
                           BOOLEAN by_pts,
                           USHORT *player_error_code,
                           UBYTE *extended_error_info,
                           void *tag);

/* Synchronous call */
STATUS VCALGetScale(ULONG client_handle,
                    LONG *scale,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info);

/* Synchronous call */
STATUS VCALGetError(ULONG client_handle, USHORT *play_error_code);

/* Synchronous call */
STATUS VCALGetClientState(ULONG client_handle,
                          VCAL_CLIENT_STATE *client_state,
                          USHORT *player_error_code,
                          UBYTE *extended_error_info);
/* Synchronous call */
BOOLEAN VCALIsEndOfPlayList(ULONG client_handle,
                            USHORT *player_error_code,
                            UBYTE *extended_error_info);
/* Synchronous call */
ULONG VCALGetBufferDataSize(ULONG client_handle, USHORT *play_error_code);

/* Synchronous call */
LONG VCALReadData(ULONG client_handle, UBYTE *buffer, ULONG size);

STATUS VCALStopPlay(ULONG client_handle,
                    USHORT *player_error_code,
                    UBYTE *extended_error_info,
                    void *tag);

STATUS VCALCloseClient(ULONG client_handle,
                       USHORT *player_error_code,
                       UBYTE *extended_error_info,
                       void *tag);

#endif /* VCAL_H_INCLUDED */

