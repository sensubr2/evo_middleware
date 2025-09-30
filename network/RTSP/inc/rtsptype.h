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
*  Project Name        :  METRO
*  Task/Module Name    : RTSP
*  File Name           :  rtsptype.h
*  Author              :  Mohammed Nazeel
*  Originated          :
*
*  Description         : RTSP data types used
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
*
******************************************************************************/


#ifndef RTSP_TYPE_H
#define RTSP_TYPE_H

#ifndef uint16_t
typedef    unsigned short int     uint16_t;     /* unsigned 16 bit integer */
#endif
#ifndef int16_t
typedef   short  int                   int16_t;  /*signed 16 bit integer */
#endif
#ifndef uint32_t
typedef    unsigned int       uint32_t;  /*unsigned 32 bit integer */
#endif
#ifndef int32_t
typedef    int                            int32_t;      /*signed 32 bit integer */
#endif
#ifndef char_t
typedef    char                         char_t;        /*plain 8 bit character */
#endif
#ifndef uint8_t
typedef    unsigned char           uint8_t;      /*unsigned 8 bit integer */
#endif
#ifndef int8_t
typedef    signed char                         int8_t;        /*signed 8 bit integer */
#endif
#ifndef bool
typedef enum _bool
{
_FALSE,
_TRUE
}bool;
#endif

#ifndef NULL
#define     NULL         ((void *)0)
#endif

typedef  void (*RTSP_RESPONSE_CB)(uint32_t session_handle, uint32_t event, uint16_t  status,void * parameter);
typedef void  (*RTSP_ALARM_CALL)(uint32_t session_handle, uint32_t time_period);

#define MAX_IP_ADDRESS_LENGTH (48) /*same as MAX_IP_DELIVERY_NAME_LENGTH from apitype.h */
#define MAX_IP_PORT_RANGE_LENGTH (48)

#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#if MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH > 1024
#error MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH should not exceed 1024 bytes
#endif
#define MAX_RTSP_URL_LENGTH        (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define MAX_RTSP_URL_LENGTH (256)
#endif

#define MAX_RTSP_USER_AGENT_LENGTH (25)
/* CQ899404 */
#define MAX_RTSP_MAC_ADDR_LENGTH (20)
#define MAX_RTSP_STB_ID_LENGTH (15)
#define SESSION_LENGTH (25)
#define SERVICE_NAME_LENGTH (100)
#define OFFERING_TYPE_LENGTH (100)
#define ASSETID_LENGTH (100)
#define MAX_RTSP_REQUIRE_STR_LENGTH (30)
#define MAX_RTSP_STRM_CTRL_PROTO_LENGTH (10)
#define MAX_RTSP_QAM_IP_ADDR_LEN (48) /*same as MAX_IP_DELIVERY_NAME_LENGTH from apitype.h */
#define MAX_RTSP_QAM_IP_PORT_RANGE_LEN (48)
/* CQ899404 */
#define MAX_ONDEMANDSESSIONID_LENGTH (50)
#define RTSP_DONT_CARE              (0xffffffff)
#define RTSP_INVALID_SESSION_HANDLE (0)

#define RTSP_NOT_OK (-1)


#define EV_RTSP_CREATE_SESSION          1001
#define EV_RTSP_DESTROY_SESSION         1002
#define EV_RTSP_START_PLAY              1005
#define EV_RTSP_PAUSE                   1006
#define EV_RTSP_RESUME_PLAY             1009
#define EV_RTSP_SET_SPEED               1010
#define EV_RTSP_GETPARAMETER            1011
#define EV_RTSP_PLAY_EX                 1013
#define EV_RTSP_END_OF_STREAM           1016
#define EV_RTSP_BEGIN_OF_STREAM         1017
#define EV_RTSP_POSITION_UPDATE         1019
#define EV_RTSP_SET_SCALE               1020
#define EV_RTSP_SET_POSITION            1022

/* Announce Events */

#define EV_RTSP_TICKET_EXPIRED          1023
#define EV_RTSP_SESSION_TERMINATED      1024
#define EV_RTSP_PLAYOUT_STALLED         1025
#define EV_RTSP_PLAYOUT_RESUMED         1026
#define EV_RTSP_SERVER_ISSUE            1027
#define EV_RTSP_UNKOWN_ISSUE            1028
#define EV_RTSP_NAT_TRAVERSAL           1029

#define EV_RTSP_SERVER_INTERNAL_ISSUE     (1030)
#define EV_RTSP_BANDWIDTH_LIMIT_EXCEEDED  (1031)
#define EV_RTSP_SESSION_IN_PROGRESS       (1032)

#define EV_RTSP_DOWNSTREAM_FAILURE                      (1036)
#define EV_RTSP_STREAM_MARKER_MISMATCH                  (1037)
#define EV_RTSP_ENCRYPTION_ENGINE_FAILURE               (1038)
#define EV_RTSP_STREAM_BANDWIDTH_EXCEEDS                (1039)
#define EV_RTSP_DOWNSTREAM_DESTINATION_UNREACHABLE      (1040)
#define EV_COMPONENT_ENCRYPTION_FAILURE                 (1041)
#define EV_RTSP_ECMG_SESSION_FAILURE                    (1042)

#define EV_RTSP_SESSION_TERMINATED_HEART_BEAT_MISSED    (1043)
#define EV_RTSP_SESSION_TERMINATED_ASSET_DELETED        (1044)
#define EV_RTSP_SESSION_TERMINATED_RESOURCE_UNAVAILABLE (1045)
#define EV_RTSP_CLIENT_SESSION_TERMINATED               (1046)
#define EV_RTSP_DATA_READ_ERROR                         (1047)
#define EV_RTSP_PLAYOUT_CANCELLED                       (1048)
#define EV_RTSP_PLAYOUT_STARTED                         (1049)
#define EV_RTSP_COMPULSORY_QUIT                         (1050)
#define EV_RTSP_LOCATE_AT_CURRENT_LIVE                  (1051)
#define EV_RTSP_SERVICE_NOT_SUBSCRIBED                  (1052)
#define EV_RTSP_SESSION_EXPIRED                         (1053)
#define EV_RTSP_BAD_FILE                                (1054)
#define EV_RTSP_MISSING_FILE                            (1055)
#define EV_RTSP_INSUFFICIENT_MDS_BANDWIDTH              (1056)
#define EV_RTSP_SERVER_RESOURCE_NOT_AVAILABLE           (1057)
#define EV_RTSP_SERVER_UNKNOWN_ERROR                    (1058)
/* This event is used to get the current Playback window */
#define EV_RTSP_WINDOW_UPDATE                           (1059)
/*CQ1258545: [CR][SCTV][Restart TV] Signaling -Restart TV playback meets the LIVE playback point- to Application*/
#define EV_RTSP_REACHED_LIVE                            (1060)


typedef struct RTSP_CONTENT_URL
{
    char_t *rtsp_url;
    uint8_t priority;
}Content_URL;

typedef enum _control_channel_lifetime
{
    NEVER_CLOSE,
    CLOSE_PER_CALL
} CONTROL_CHANNEL_LIFETIME;

typedef enum _Server_Notify_Mech
{
    SEN_NOTIFICATION,
    AEN1_NOTIFICATION,
    AEN2_NOTIFICATION
} SERVER_NOTIFY_MECHANISM;

typedef enum _server_selection_logic
{
SERVER_PRIORITY,
SERVER_LOAD,
SERVER_PING_TIME
} SERVER_SELECTION_LOGIC;

typedef enum _stream_transport_method
{
UDP_AVP,
RAW_AVP,
RTP_AVP,
RTP_AVP_UDP,
RTP_AVP_TCP,
MP2T_DVBC_QAM, /* for GET CABLE VOD */
MP2T_DVBC_UDP,
RAW_RAW_UDP, /* Wenzhou - Huawei VOD */
MP2T_AVP_UDP /* CQ899404, for SCTV IP VOD */
} STREAM_TRANSPORT_METHOD;


typedef enum vendor_type
{
GENERIC_VENDOR ,
DBS_BIT_BAND ,
GET_TANDBERG_CISCO,
ASTER_TRAXIS_CISCO,
KBW_HARMONIC_EVENTIS,
WENZOUH_HUAWEI,
SCTV_SEACHANGE /* CQ899404 */
}VENDOR_TYPE;

typedef enum _asset_type
{
ASSET_ANY,
ASSET_FEATURE,
ASSET_TRAILER,
ASSET_TSTV
}ASSET_TYPE;


typedef struct get_vod_params
{

char_t  mac_addr[MAX_RTSP_MAC_ADDR_LENGTH];
char_t service_name[SERVICE_NAME_LENGTH];
char_t offering_type[OFFERING_TYPE_LENGTH];
uint32_t node_id;
}GET_VOD_PARAMS;

typedef struct aster_vod_params
{
char_t  stb_id[MAX_RTSP_STB_ID_LENGTH];
char_t asset_id[ASSETID_LENGTH];
uint32_t vod_serving_area_id;
}ASTER_VOD_PARAMS;

/* CQ899404, both KBW and SCTV VOD are NGOD complaint */
typedef struct NGOD_vod_params
{
uint16_t session_timeout;
uint32_t client_id;
uint32_t vod_serving_area_id;
uint32_t stb_serial_no;
uint32_t seq_no;
uint32_t presentationDuration;
char_t purchase_token[ASSETID_LENGTH];
char_t require_str_s1[MAX_RTSP_REQUIRE_STR_LENGTH];/* the require string as specified in the rtsp doc for VOD & SRM has to be sent in requests like setup, teardown etc */
char_t require_str_c1[MAX_RTSP_REQUIRE_STR_LENGTH];/* the require string as specified in the rtsp doc for VOD & SRM has to be sent in requests like play, pause etc */
char_t mac_addr[MAX_RTSP_MAC_ADDR_LENGTH];
char_t gateway_mac_address[MAX_RTSP_MAC_ADDR_LENGTH]; /* VOD server's Gateway MAC address */
}NGOD_VOD_PARAMS;

/*ULive01105460*/
typedef struct huawei_vod_params
{
char_t ip_addr[MAX_RTSP_QAM_IP_ADDR_LEN]; /* VOD QAM (for Cable VOD)/STB IP Address (for IP VOD) */
char_t ip_port_range[MAX_RTSP_QAM_IP_PORT_RANGE_LEN]; /* VOD QAM port range (for Cable VOD)/ STB client port (for IP VOD)*/
uint16_t session_timeout;
}HUAWEI_VOD_PARAMS;

typedef struct vendor_spec_cfg
{
VENDOR_TYPE vendor_type;
union
{
GET_VOD_PARAMS gv_params;
ASTER_VOD_PARAMS av_params;
HUAWEI_VOD_PARAMS huawei_params;
/* CQ899404 */
NGOD_VOD_PARAMS ngodv_params;
}cfg_params;
} VENDOR_SPECIFIC_CFG;


typedef struct gv_info
{
char control_session[SESSION_LENGTH];
char vod_server_url[MAX_RTSP_URL_LENGTH];
uint32_t tuning_freq;
uint32_t symbol_rate;
uint8_t modulation;
uint16_t ts_id;
uint8_t svc_id;
uint8_t fec_outer;
uint8_t fec_inner;
}GET_VOD_INFO;

typedef struct av_info
{
uint32_t tuning_freq;
uint32_t symbol_rate;
uint8_t modulation;
uint16_t ts_id;
uint8_t svc_id;
uint8_t fec_outer;
uint8_t fec_inner;
}ASTER_VOD_INFO;

/* CQ899404, common structure for KBW and SCTV VOD */
typedef struct ngodv_info
{
char vod_server_url[MAX_RTSP_URL_LENGTH];
char control_session[SESSION_LENGTH];
uint32_t tuning_freq;
uint32_t symbol_rate;
uint8_t modulation;
char  ondemand_session_id[MAX_ONDEMANDSESSIONID_LENGTH];
uint16_t svc_id; /* program no */
uint8_t fec_outer;
uint8_t fec_inner;
}NGOD_VOD_INFO;


typedef union vendor_spec_data
{
GET_VOD_INFO gv_info;
ASTER_VOD_INFO av_info;
NGOD_VOD_INFO ngodv_info;
}VENDOR_SPECIFIC_DATA;


typedef struct dplay
{
bool dplay_reqd;
char  *session_id;
uint16_t session_timeout;
}DIRECT_PLAY;


typedef enum socktype
{
UDP_TYPE,
TCP_TYPE
}SOCK_TYPE;

typedef struct _sgw
{
bool is_auth_reqd;
char_t sgw_url[MAX_RTSP_URL_LENGTH];
}SGW_PARAMS;


typedef enum pos_update_method
{
QUERY_SERVER,
USE_TIMER
}POSITION_UPDATE_METHOD;

typedef struct pos_update_params
{
POSITION_UPDATE_METHOD pos_upd_meth;
union
{
uint32_t timer_resolution;
}pos_parameters;
}POSITION_UPDATE_PARAMS;

/* This payload contains the start_time and end_time of the Playback window */
typedef struct payload_playback_window_params
{
uint32_t start_time;
uint32_t end_time;
}PAYLOAD_PLAYBACK_WINDOW_PARAMS;

typedef struct _client_details
{
uint16_t client_port; /* client port to be used for streaming */
char_t client_ip_port_range[MAX_IP_PORT_RANGE_LENGTH]; /* added for port or port range. uint_16_t can be deprecated */
char_t client_ip[MAX_IP_ADDRESS_LENGTH];/*added to add my ip address from VCAL client*/
}CLIENT_DETAILS;

typedef enum _nat_traversal_algorithm
{
SYMMETRIC_RTP
}NAT_TRAVERSAL_ALGORITM;

typedef struct _nat_traversal
{
bool is_nat_required;    /* Enable / disable NAT*/
NAT_TRAVERSAL_ALGORITM nat_algorith; /* Algorith used */
uint16_t firewall_packet_frequency_min;  /*specify the time gap */
uint16_t firewall_packet_frequency_max;
uint16_t firewall_packet_retries;       /* No of retries of firewall packets */
}NAT_TRAVERSAL;


/*******  TBD : This list of cfg params is getting too lengthy...
******** Find the ones which are static for a image or build.
******** And move them to a rtsp.cfg file ******/


typedef struct _rtsp_confg_params
{
Content_URL * urls;  /* list of urls with priority if any*/
uint8_t url_count;   /* no of urls */
uint8_t * asx_file;
uint16_t asx_file_size;
CLIENT_DETAILS client_details;
bool is_synchronous; /* whether the api is synchronous or not flag */
SERVER_NOTIFY_MECHANISM     notify_mech;  /* Not used . Neglect it */
bool alt_srvr_switching;  /* Flag to notify if switching from one server to another is required */
uint16_t  retries;  /* General retries count. used for network */
SOCK_TYPE sock_type;
CONTROL_CHANNEL_LIFETIME  life_time; /* whether to close TCP channel per call or keep it alive for entire session */
uint8_t  response_timeout;  /* Time to wait for rtsp response. if timeout , error is returned */
SERVER_SELECTION_LOGIC ssl; /* Server Selection Logic if there are multiple servers available */
STREAM_TRANSPORT_METHOD stm; /* The transport layer streaming method to be used */
char_t  user_agent[MAX_RTSP_USER_AGENT_LENGTH];         /* the user agent name */
uint32_t ssrc;
bool use_ssrc;               /* use SSRC as a part of transport header. SSRC value will be generated by rtsp client */
VENDOR_SPECIFIC_CFG vsc_params; /* Vendor specific configuration parameters*/
DIRECT_PLAY dplay;  /* This is a special case when the session is already setup via SRM.. only stream control is allowed */
SGW_PARAMS sgw_params; /* This has to used when there is a secure gateway */
POSITION_UPDATE_PARAMS pos_up_params;
NAT_TRAVERSAL nat_traversal;
char_t stream_ctrl_proto[MAX_RTSP_STRM_CTRL_PROTO_LENGTH];/* stream ctrl protocol (rtsp) has to be specified in the setup request for eventis client */
ASSET_TYPE asset_type; /* Type of asset being played */
}   RTSP_CONFG_PARAMS;

#define RTSP_RELATIVE_POSITION        0x01
#define RTSP_ABSOLUTE_POSITION       0x02

typedef enum _position_relative
{
POS_BEGINNING,
POS_CURRENT,
POS_END,
} POSITION_RELATIVE;

typedef struct _play_ex
{
uint32_t position;
int32_t offset;
uint32_t duration;
int32_t scale_num;
uint32_t scale_denom;
uint32_t flag;
uint32_t ssrc;
} PLAY_EX;

typedef enum _rtsp_config_param_type
{
    CLIENT_PORT_USED,
    SERVER_NOTIFY,
    ALT_SERVER_SWITCHING,
    RTSP_RETRIES,
    PING_INTERVAL,
    CONTROL_CHANNEL_LIFE,
    RESPONSE_TIMEOUT,
    SYNC_ASYNC_FLAG
} PARAM_TYPE;

typedef enum url_action{
  RTSP_URL_ADD,
  RTSP_URL_UPDATE,
  RTSP_URL_REMOVE,
  RTSP_URL_REMOVE_ALL,
  } URL_ACTION;

typedef enum _stream_state
{
    STREAM_UNKNOWN,
    STREAM_PLAYING,
    STREAM_PAUSE,
    STREAM_FAST_FORWARD,
    STREAM_FAST_BACKWARD,
    STREAM_STOPPED_AT_END,
    STREAM_STOPPED_AT_BEGIN,
    STREAM_STOP
} STREAM_STATE;

typedef enum info_type
{
RTSP_STATE,
RTSP_SCALE,
RTSP_SPEED,
SERVER_IP,
SESSION_ID,
SESSION_TIMEOUT,
SSRC,
VENDOR_SPECIFIC_PARAMETERS,
CONTENT_DURATION,
SERVER_ERROR_CODE
} INFO_TYPE;


typedef enum _rtsp_errors
{
     RTSP_ERR_OK,
     RTSP_ERR_MESSAGE_SENDING_FAILED,
     RTSP_ERR_URL_INVALID,
     RTSP_ERR_ASX_FILE_INVALID,
     RTSP_ERR_CLIENT_ERROR,
     RTSP_ERR_SERVER_ERROR,
     RTSP_ERR_SOCKET_ERROR,
     RTSP_ERR_PARAM_ERROR,
     RTSP_ERR_INVALID_SESSION,
     RTSP_ERR_INVALID_REQUEST,
     RTSP_ERR_INVALID_RANGE,
     RTSP_ERR_BIND_FAILED,
     RTSP_ERR_CONNECTION_FAILED,
     RTSP_ERR_SGW_PROXY_CONNECTION_FAILED,
     RTSP_ERR_INVALID_POINTER,
     RTSP_ERR_REQ_TIMED_OUT,
     RTSP_ERR_OS_ERR,
     RTSP_ERR_MAX_SESSIONS,
     RTSP_ERR_AUTHORIZATION_FAILED,
     RTSP_ERR_REDIRECT,
     RTSP_ERR_NAT_TRAVERSAL_FAILED,
     RTSP_ERR_INVALID_ASSET,
     RTSP_ERR_INVALID_SERVICE_GROUP,
     RTSP_ERR_NO_BANDWIDH,
     RTSP_ERR_NOT_SUPPORTED,
     RTSP_ERR_SERVER_NAME_RES_FAILED,
     RTSP_ERR_PROXY_NAME_RES_FAILED,
     RTSP_ERR_PROXY_REQUEST_TIMED_OUT,
     RTSP_ERR_PROXY_UNKNOWN,
     RTSP_ERR_SRM_AUTHORIZATION_FAIL,
     RTSP_ERR_PRECONDITION_FAILURE,
     RTSP_ERR_PAYMENT_REQUIRED,
     RTSP_SELF_DEFINED_ERROR,
     RTSP_ERR_UNAUTHORIZED,
     RTSP_CLIENT_ERR_ASSET_NOT_FOUND,					/* ULive01709629 */
     RTSP_CLIENT_ERR_PARAM_NOT_UNDERSTOOD,
     RTSP_CLIENT_ERR_INVALID_SESSION,
     RTSP_CLIENT_ERR_INVALID_METHOD,
     RTSP_CLIENT_ERR_HEADER_INVALID_RANGE,
     RTSP_CLIENT_ERR_UNSUPPORTED_TRANSPORT,
     RTSP_SERVER_ERR_INTERNAL_ERROR,
     RTSP_SERVER_ERR_VERSION_NOT_SUPPORTED,
     RTSP_SERVER_ERR_SERVICE_UNAVAILABLE
} RTSP_ERRORS;


#endif /*RTSP_TYPE_H*/








