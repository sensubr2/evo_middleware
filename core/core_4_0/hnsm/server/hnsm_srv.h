/*
    Copyright (c) NDS Limited 2013

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef __HNSM_SRV_H__ /* __HNSM_SRV_H__ */
#define __HNSM_SRV_H__

#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "hnsm_srv_list.h"
#include "hnsm_api.h"

#ifdef ENABLE_REF_API_SUPPORT
#include "xtv1_037.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiofs.h"
#include "device.h"
#include "apisvm.h"
#include "apidev.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "locator.h"
#include "systemutil_json.h"
#include "vws_json.h"
#include "vws_platform.h"
#include "vwss_sp.h"
#include "vws_common.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_devices.h"
#include "hnsm_srv_play_session.h"

#endif


#include "httpserver_api.h"
#include "content_util.h"
#include "ms.h"
#include "svm_remote_device.h"

/*This should be changed to use somthing from the SSM API which does not exist yet*/
#define HNSMS_UPNP_SERVICE_PARAM_MAX_LEN  (128)

/*This is Max URL length support made by horizontal client device*/
#define HNSM_URL_MAX_LENGTH               1024

/*This is Max QUERY URL PARAMS length support made by horizontal client device*/
#define HNSM_URL_QUERY_PARAMS_MAX_LENGTH         (256)

/*changing below to be taken from config already defined in SVM; max length should be defined
in one place and all modules should import the value*/
#define HNSM_REMOTE_DEVICE_IP_MAX_LENGTH         SVM_REMOTE_DEVICE_IP_MAX_LENGTH

#define HNSMS_MAX_NUM_IPCLINET  (MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS)

/* At a time one client can have two session.
 * client is allowed to create session before closing the existing active sesstion.
 */
#define HNSMS_MAX_NUM_SESSIONS_PER_CLIENT  (2)

#ifndef HNSMS_MAX_TRANSFER_SESSIONS
#define HNSMS_MAX_TRANSFER_SESSIONS     MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#endif



#ifndef HNSMS_MAX_SESSIONS
#define HNSMS_MAX_SESSIONS ((MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS + MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS) * HNSMS_MAX_NUM_SESSIONS_PER_CLIENT) + HNSMS_MAX_TRANSFER_SESSIONS
#endif

#ifndef HNSMS_SESSION_STOP_TIMEOUT
#define HNSMS_SESSION_STOP_TIMEOUT (10)
#endif

/*keepalive freq in seconds; client should be invoking keepalive URL every keep alive secs
for server to be aware of its heartbeat; used for ref playsessionm*/
#ifndef HNSMS_SESSION_KEEPALIVE_FREQ_SECS
#define HNSMS_SESSION_KEEPALIVE_FREQ_SECS   15
#endif


/*keepalive max time when client is considered dead
used for ref playsessionm*/
#ifndef HNSMS_SESSION_KEEPALIVE_SECS
#define HNSMS_SESSION_KEEPALIVE_SECS   60
#endif

/*timer to ensure hnsm receives a CB from MS for streaming
timeout provided in seconds; This is to ensure that client doesnot just
keep on consuming the hnsm sessions by making fake calls. Legitimate streaming request
must come within timeout secs from the client; used for ref playsessionm*/
#ifndef HNSMS_SESSION_STREAMING_START_SECS
#define HNSMS_SESSION_STREAMING_START_SECS     10
#endif

#define MAX_AVT_URL_SIZE    (512)

/* Default values for service ConnectionManager */
#define HNSM_UPNP_SERVICE_FILE_NAME_CM "dms_cm.xml"

/*Default values for service AVTransport */
#define HNSM_UPNP_SERVICE_FILE_NAME_AVT "dms_avt.xml"

/*Default values for service BMS */
#define HNSM_UPNP_SERVICE_FILE_NAME_BMS "dms_bms.xml"

#define HNSMS_UDN_ID_ILLEGAL             ((ULONG)(0x0000ffff))        /* illegal reuest identifier */

typedef ULONG HNSMS_SRV_UDN_ID;

typedef enum _E_UPNP_SERVICE_TYPE
{
     E_UPNP_SERVICE_TYPE_UNDEF,
     E_UPNP_SERVICE_TYPE_CM,
     E_UPNP_SERVICE_TYPE_AVT,
     E_UPNP_SERVICE_TYPE_BMS,
     E_UPNP_SERVICE_TYPE_VWS,
     E_UPNP_SERVICE_TYPE_LAST
} E_UPNP_SERVICE_TYPE;

#define IS_UPNP_DEVICE_VALID(type)  (((type >E_UPNP_SERVICE_TYPE_UNDEF) && (type <E_UPNP_SERVICE_TYPE_LAST)) ? TRUE: FALSE)

/* HNSMS event messages */
typedef enum _EV_HNSMS_SRV_MSG_TYPE
{
    EV_HNSMS_SRV_MSG_TYPE_UNDEFINED = 3,
    EV_HNSMS_SRV_MSG_TYPE_ACTION,
    EV_HNSMS_SRV_MSG_TYPE_TIMEOUT,
    EV_HNSMS_SRV_MSG_TYPE_SERVICE_RESPONSE,
    EV_HNSMS_SRV_MSG_TYPE_DEVICE_EVENT,
    EV_HNSMS_SRV_MSG_TYPE_PLAYER,
    EV_HNSMS_SRV_MSG_TYPE_SESSION_EVENT,
    EV_HNSMS_SRV_MSG_TYPE_PLAYER_ERROR,
    EV_HNSMS_SRV_MSG_TYPE_CREATE_PLAYSESSION,   /*request to create playsesson for ref: LS or CS or transfer*/
    EV_HNSMS_SRV_MSG_TYPE_KEEPALIVE_PLAYSESSION,/*request to keep the playsession alive(heartbeat from client)*/
    EV_HNSMS_SRV_MSG_TYPE_DELETE_PLAYSESSION, /*request to delete a playsession*/
    EV_HNSMS_SRV_MSG_TYPE_GET_PLAYSESSION,  /*request to retrieve the playsession params*/
    EV_HNSMS_SRV_MSG_TYPE_START_REQUEST, /* Horizontal client start request */
    EV_HNSMS_SRV_MSG_TYPE_NOTIFY_RB_STATUS,
    EV_HNSMS_SRV_MSG_TYPE_LAST
} EV_HNSMS_SRV_MSG_TYPE;


typedef enum _E_HNSMS_SESSION_STATE
{
   E_HNSMS_SESSION_STATE_UNDEFINED,
   E_HNSMS_SESSION_STATE_PREPARED,     /*used only for vertical client*/
   E_HNSMS_SESSION_STATE_VALIDATED,    /*used only for vertical client*/
   E_HNSMS_SESSION_STATE_INITAILISED,       /*used only for vertical client*/
   E_HNSMS_SESSION_STATE_STARTING_PENDING,
   E_HNSMS_SESSION_STATE_STARTING,
   E_HNSMS_SESSION_STATE_STARTED,
   E_HNSMS_SESSION_STATE_STOPING,
   E_HNSMS_SESSION_STATE_STOPPED,
   E_HNSMS_SESSION_STATE_LAST
}E_HNSMS_SESSION_STATE;

typedef enum _E_HNSMS_TRANSITION_TYPE
{
    E_HNSMS_TRANSITION_TYPE_NONE,
    E_HNSMS_TRANSITION_TYPE_TRANSITIONING,
    E_HNSMS_TRANSITION_TYPE_NONE_TO_LIVE,
    E_HNSMS_TRANSITION_TYPE_LIVE_TO_LIVE,
    E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_LIVE,
    E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE,
    E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE,
    E_HNSMS_TRANSITION_TYPE_LIVE_TO_RBPLAYBACK,
    E_HNSMS_TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK,
    E_HNSMS_TRANSITION_TYPE_LIVE_TO_PLAYBACK,
    E_HNSMS_TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK,
    E_HNSMS_TRANSITION_TYPE_NONE_TO_PLAYBACK,
} E_HNSMS_TRANSITION_TYPE;

typedef enum _E_HNSMS_STREAM_TYPE
{
    E_HNSMS_STREAM_TYPE_NONE,
    E_HNSMS_STREAM_TYPE_LIVE,
    E_HNSMS_STREAM_TYPE_PLAYBACK,
    E_HNSMS_STREAM_TYPE_REVIEWBUFFER_PLAYBACK,
    E_HNSMS_STREAM_TYPE_ALL
} E_HNSMS_STREAM_TYPE;

/*This contains the bitmask of the kind of request recieved on the session*/
typedef enum _E_HNSMS_SESSION_INFO
{
    E_HNSMS_SESSION_INFO_UNDEF,
    /*E_HNSMS_SESSION_INFO_VERTICAL_DEV and E_HNSMS_SESSION_INFO_HORIZONTAL_DEV
    denote the device from where the request is originating*/
    E_HNSMS_SESSION_INFO_VERTICAL_DEV = 0x0001,
    E_HNSMS_SESSION_INFO_HORIZONTAL_DEV = 0x0002,
    /*E_HNSMS_SESSION_INFO_PASSTHRU or E_HNSMS_SESSION_INFO_TRANSCODE denotes the mode in wchich
    we want  to transmit the content*/
    E_HNSMS_SESSION_INFO_PASSTHRU = 0x0004,
    E_HNSMS_SESSION_INFO_TRANSCODE = 0x0008,
    /*E_HNSMS_SESSION_INFO_PVR or E_HNSMS_SESSION_INFO_LIVE denotes the kind of content
    on whcih we want to perform operation*/
    E_HNSMS_SESSION_INFO_PVR = 0x0010,
    E_HNSMS_SESSION_INFO_LIVE = 0x0020,
    /*E_HNSMS_SESSION_INFO_TRANSFER denotes the kind of operation we want to perform*/
    E_HNSMS_SESSION_INFO_TRANSFER = 0x0040,
    E_HNSMS_SESSION_INFO_PLAYSESSION_STARTED = 0x0080, /*for REF; if playsession has been created*/
    E_HNSMS_SESSION_INFO_PLAYSESSION_STOPPED = 0x0100, /*for REF; if playsession has been torn*/
    E_HNSMS_SESSION_INFO_STREAMING_START_TIMER_RUNNING = 0X0200, /*for ref; waiting for DLNA MT stream start*/
    E_HNSMS_SESSION_INFO_KEEPALIVE_TIMER_RUNNING = 0X0400, /*for ref; client heartbeat timer*/
    E_HNSMS_SESSION_INFO_WAIT_FOR_TEARDOWN = 0X0800,/*for ref; wait for teardown to happen before freeing the session*/
    E_HNSMS_SESSSION_INFO_DLNAMT_HONORED = 0X1000, /*flag maintains if atleast one dlna mt request has been honored*/
    E_HNSMS_SESSION_INFO_LAST
} E_HNSMS_SESSION_INFO;

#define HNSMS_CLEAR_TIMER_INFO(session_info)        (session_info &= \
                        ~(E_HNSMS_SESSION_INFO_STREAMING_START_TIMER_RUNNING\
                        | E_HNSMS_SESSION_INFO_KEEPALIVE_TIMER_RUNNING))


#define HNSMS_ISSET_TIMER_INFO(session_info)        (session_info & \
                        (E_HNSMS_SESSION_INFO_STREAMING_START_TIMER_RUNNING\
                        | E_HNSMS_SESSION_INFO_KEEPALIVE_TIMER_RUNNING))

#define HNSMS_CLEAR_DLNA_INFO(session_info)        (session_info &= \
                        ~(E_HNSMS_SESSION_INFO_VERTICAL_DEV\
                        | E_HNSMS_SESSION_INFO_HORIZONTAL_DEV\
                        | E_HNSMS_SESSION_INFO_PASSTHRU\
                        | E_HNSMS_SESSION_INFO_TRANSCODE\
                        | E_HNSMS_SESSION_INFO_PVR\
                        | E_HNSMS_SESSION_INFO_LIVE\
                        | E_HNSMS_SESSION_INFO_TRANSFER))



/*UPnP service parametres*/
typedef struct _HNSMS_SERVICE_PARAMS
{
    BYTE domain[HNSMS_UPNP_SERVICE_PARAM_MAX_LEN];
    BYTE name[HNSMS_UPNP_SERVICE_PARAM_MAX_LEN];
    ULONG ver;
}HNSMS_SERVICE_PARAMS;

typedef struct _HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD
{
    SSM_UPNP_ServiceHdl service_handle;
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_result;
    void *cookie;
} HNSMS_SRV_MSG_UPNP_ACTION_PAYLOAD;


typedef struct {
    UBYTE device_udn[HNSM_UPNP_DEVICE_UDN_LEN+1u];
    HNSMS_SRV_UDN_ID udn_id;
    UBYTE num_of_active_sessions;
} HNSMS_ClientDeviceUdnInfo;

typedef struct _HNSMS_SESSION_PLAYER_EVENT_PAYLOAD
{
    HNSMS_SESSION_HANDLE session_handle;
    HNSMS_TRANSPORT_STATE    state; /*!<  The new session state.(For vertical device)  */
    LONG speed;                     /*!<  play speed.(For vertical device)  */
    HNSM_JOB_TYPE jobType;
    ULONG player_notify_session_state; /*!< uplayer state .(For horizontal device)  */
}HNSMS_SESSION_PLAYER_EVENT_PAYLOAD;

typedef struct _HNSMS_SESSION_NOTIFY_RB_STATUS_PAYLOAD
{
    HNSMS_SESSION_HANDLE session_handle;
    HNSM_JOB_TYPE jobType;
    HNSMS_RB_STATUS rb_status;
}HNSMS_SESSION_NOTIFY_RB_STATUS_PAYLOAD;

typedef struct
{
    SYSTEMALARM_ALARM_HANDLE timeoutHdl;
    uint32_t user_data;
} HNSM_SRV_MSG_TIMEOUT_PAYLOAD;

#ifdef ENABLE_REF_API_SUPPORT

typedef struct _HNSMS_SESSION_CREATE_PLAYSESSION_RESPONSE
{
    HNSMS_PLAY_SESSION_RESPONSE* play_session_resp;
    HNSM_STATUS hnsm_status;
}HNSMS_SESSION_CREATE_PLAYSESSION_RESPONSE;

typedef struct _HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD
{
    SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS* param; /*pointer to the context params to be set
                                                to HNSM session; since this is used while sync post,
                                                pointer is user rather than the whole structure*/
    UBYTE client_ip[HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];

    HNSMS_SESSION_CREATE_PLAYSESSION_RESPONSE*  create_resp;

}HNSMS_SESSION_CREATE_PLAYSESSION_PAYLOAD;


typedef struct _HNSMS_SESSION_KEEPALIVE_PLAYSESSION_RESPONSE
{
    HNSM_STATUS hnsm_status;
}HNSMS_SESSION_KEEPALIVE_PLAYSESSION_RESPONSE;

typedef struct _HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD
{
    HNSMS_SESSION_HANDLE hnsm_ssn_handle;
    UBYTE client_ip[HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];

    HNSMS_SESSION_KEEPALIVE_PLAYSESSION_RESPONSE* keepalive_resp;

}HNSMS_SESSION_KEEPALIVE_PLAYSESSION_PAYLOAD;

typedef struct _HNSMS_SESSION_DELETE_PLAYSESSION_RESPONSE
{
    HNSM_STATUS hnsm_status;
}HNSMS_SESSION_DELETE_PLAYSESSION_RESPONSE;

typedef struct _HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD
{
    HNSMS_SESSION_HANDLE hnsm_ssn_handle;
    UBYTE client_ip[HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];
    HNSM_PLAY_POSITION_INFO play_position_info;
    HNSMS_SESSION_DELETE_PLAYSESSION_RESPONSE* delete_playsession_resp;
}HNSMS_SESSION_DELETE_PLAYSESSION_PAYLOAD;


typedef struct _HNSMS_SESSION_GET_PLAYSESSION_RESPONSE
{
    HNSMS_PLAY_SESSION_RESPONSE* play_session_resp;
    HNSM_INT_STATUS hnsm_status;
}HNSMS_SESSION_GET_PLAYSESSION_RESPONSE;


typedef struct _HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD
{
    HNSMS_SESSION_HANDLE hnsm_ssn_handle;
    UBYTE client_ip[HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];

    HNSMS_SESSION_GET_PLAYSESSION_RESPONSE* get_playsession_resp;
}HNSMS_SESSION_GET_PLAYSESSION_PAYLOAD;


#endif

typedef enum _E_HNSMS_SESSION_ERROR_TYPE
{
   E_HNSMS_SESSION_ERROR_TYPE_UNDEFINED,
   E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT,
   E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED,
   E_HNSMS_SESSION_ERROR_TYPE_COMMUNICATION,
   E_HNSMS_SESSION_ERROR_TYPE_PLAYER,
   E_HNSMS_SESSION_ERROR_TYPE_WRITE_DELAY,
   E_HNSMS_SESSION_ERROR_TYPE_LAST
}E_HNSMS_SESSION_ERROR_TYPE;

/****************************************************************************/
/**   HNSM_SRV Sessions Types                                               **/
/****************************************************************************/
typedef struct _HNSMS_Session
{

    E_HNSMS_SESSION_INFO SessionInfo;       /* Horizontal or vertical */

    HNSMS_SESSION_HANDLE SessionHandle;

    LONG ConnectionID;                      /* Used only for vertical */

    LONG AVTransportID;                     /* Used only for vertical */

    PLAYER_SESSION_HANDLE player_session_handle;

    E_HNSMS_SESSION_STATE hnsms_session_state;

    E_HNSM_XML_TRANSPORT_STATE hnsms_xml_transport_state; /* Used only for vertical */

    ULONG client_id;

    HNSMS_SRV_UDN_ID udn_id;                              /* Used only for vertical */

    ULONG http_request_identifier;                        /* Used only for vertical */

    ULONG drm_session_id;

    UBYTE src_url [HNSM_URL_MAX_LENGTH];    /* URI Coming from Vertical/Horizontal clients */

    UBYTE http_query_params [HNSM_URL_QUERY_PARAMS_MAX_LENGTH];/* Query params from Horizontal clients */

    UBYTE horizontal_dev_ip_addr[HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];

    CONTEXT_ID context_id;

    /*keep a list of all pending actions : getposition,getspeed,getduration,setAVTUri,SetNextUri*/
    /*a list of queries per session.*/
    SYSTEMALARM_ALARM_HANDLE    timeOutAlarmHdl;

    E_HNSMS_SESSION_ERROR_TYPE    session_error;

    ULONG                         error_reason;

    BOOLEAN notify_ms_session_cancelled;  /* Used only for Horizontal clients */
    MS_STATUS  ms_error; /*Error to be notified to MS if the above flag is set*/

    /*after connection complete called wait for vrp destroyed notification inorder to destroy the nsm session and send action results */
/*a list of queries per session.*/
    HNSMS_LIST* qAsync_action_list;               /*keep a list of all pending actions : getposition,getspeed,getduration,setAVTUri,SetNextUri*/
    E_HNSMS_TRANSITION_TYPE transition_type;
    E_HNSMS_STREAM_TYPE stream_type;
    LONG playSpeed;
    ULONG playPosition;
    ULONG rb_handle;

#ifdef ENABLE_REF_API_SUPPORT
    SP_REF_DEVICES_PLAY_SESSIONS_POST_PARAMS param;
    LONG keep_alive_rate;
    HNSM_PLAY_SESSION_GET_AUD_RESPONSE get_audio_resp;
    HNSM_PLAY_POSITION_INFO play_position_info;
    HNSM_PLAY_SESSION_GET_SUBTITLE_RESPONSE get_subt_resp;
#endif
}HNSMS_Session;

/* ADDED FOR US8602 BY GAURAVB */

typedef struct _HNSMS_PLAYER_ERROR_PAYLOAD
{
    HNSMS_Session *session;
    LONG reason;
}HNSMS_PLAYER_ERROR_PAYLOAD;

/*for each query in the list : keep the query id, the service handle the node of the request,the node of the result and the cookie.*/
typedef struct _HNSMS_SRV_AsyncActionData{
    SYSTEMUTIL_XML_Node_t action_result;
    SYSTEMUTIL_XML_Node_t action_request;
    void *cookie;
    HNSM_XML_ActionType action_type;
    union
    {
        LONG                    query_id;
        PLAYER_SESSION_HANDLE   create_id;
    } key;
}HNSMS_SRV_AsyncActionData;


HNSM_INT_STATUS HNSMS_Init(void);
HNSM_INT_STATUS HNSMS_Term(void);
HNSM_INT_STATUS HNSMS_SessionInitialize( _HNSM_IN_OUT_ HNSMS_Session* pSession,
                                         _HNSM_IN_ LONG Connection_ID);
void HNSMS_SessionFree( _HNSM_IN_ HNSMS_Session *pSession);
HNSMS_Session * HNSMS_SessionGetByConnectionID(_HNSM_IN_ LONG connection_id);
HNSMS_Session * HNSMS_SessionGetByClientID(_HNSM_IN_ ULONG client_id);
HNSMS_Session * HNSMS_SessionGetByAVTransportID(_HNSM_IN_ LONG av_transport_id);
HNSMS_Session * HNSMS_SessionGetPendingSessionByClientUDNID(_HNSM_IN_ ULONG client_udn_id);
HNSMS_ClientDeviceUdnInfo* HNSMS_GetclientDeviceByUdnId (ULONG udn_id);
HNSMS_ClientDeviceUdnInfo* HNSMS_GetclientDeviceByUdn (UBYTE* client_udn);
void HNSMS_FreeClientUDNInfo(_HNSM_IN_ const ULONG client_udn_id);
SSM_UPNP_ListenerHdl HNSMS_GetServiceHandle(E_UPNP_SERVICE_TYPE type);
void HNSMS_ReceiveMessage (ULONG event, void* p_payload);
HNSM_INT_STATUS HNSMS_StartService(void);
HNSM_INT_STATUS HNSMS_StopService(void);
HNSMS_SRV_UDN_ID HNSMS_GetUdnId(_HNSM_IN_ const UBYTE * device_udn);
void HNSMS_NotifyStateVariable(_HNSM_IN_ const HNSM_XML_VariableState *state,_HNSM_IN_ ULONG  n_variables);
USHORT HNSMS_GetMaxTransferSessions(void);

#endif /* __HNSM_SRV_H__ */


