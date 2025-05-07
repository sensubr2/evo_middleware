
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


/* TODO: Need to check whether these can be defined in SSM_UPNP */
/** @brief Default value used for #SSM_UPNP_ServiceHdl */

#ifndef _HNSM_CLIENT_H /* _HNSM_CLIENT_H */
#define _HNSM_CLIENT_H

#ifndef HNSMC_MAX_SESSIONS
#define HNSMC_MAX_SESSIONS    2
#endif

#define HNSM_UPNP_RESPONSE_TIMEOUT 10u

#define HNSMC_INVALID_DEVICE_INDEX    HNSMC_MAX_REMOTE_DEVICES

#ifndef HNSMC_MAX_REMOTE_DEVICES
#define HNSMC_MAX_REMOTE_DEVICES  10u /*for now, no more than 10 devices on the network*/
#endif


#ifndef HNSMC_SESSION_STOP_TIMEOUT
#define HNSMC_SESSION_STOP_TIMEOUT (20)
#endif

#ifndef HNSMC_SESSION_KEEP_ALIVE
#define HNSMC_SESSION_KEEP_ALIVE (4)
#endif

#ifndef HNSMC_SESSION_START_TIMEOUT
#define HNSMC_SESSION_START_TIMEOUT (20)
#endif

#ifndef HNSMC_GETPOSITION_RESPONSE_TIMEOUT
#define HNSMC_GETPOSITION_RESPONSE_TIMEOUT (8)
#endif

#define HNSMC_MAX_SET_PARAMS 5


#define HNSM_CLNT_REMOTE_PROTOCOL_INFO  "*.*.*.X_NDS_PVR.client_version=1.0"

#define HNSM_XML_PREPARE_FOR_CONN_DIRECTION_OUTPUT  "Output"

#define HNSMC_DEVICE_STATUS_UNDEF   0
#define HNSMC_DEVICE_STATUS_NEW     1
#define HNSMC_DEVICE_STATUS_EXISTING    2


/*these are the error codes not exposed by SSM but transmitted by SSSM; These should map
directly to error values in upnp.h*/
#define HNSM_UPNP_SOCKET_ERROR           -208
#define HNSM_UPNP_SOCKET_BIND_ERROR      -203
#define HNSM_UPNP_SOCKET_CONNECT_ERROR   -204
#define HNSM_UPNP_E_CANCELLED            -210

/* NSM Client event messages */
typedef enum {
    EV_HNSMC_MSG_TYPE_UNDEFINED = 0,

    EV_HNSMC_MSG_UPNP_SERVICE_UPDATE,
    EV_HNSMC_MSG_UPNP_ACTION_RESULTS,
    EV_HNSMC_MSG_UPNP_STATE_VARIABLE_CHANGE,
    EV_HNSMC_MSG_TIMEOUT,

    EV_HNSMC_MSG_TYPE_LAST
} EV_HNSMC_MSG_TYPE;

/* NSM Client service types */
typedef enum {
    HNSMC_UPNP_SERVICE_TYPE_UNDEF,

    HNSMC_UPNP_SERVICE_TYPE_CM,
    HNSMC_UPNP_SERVICE_TYPE_AVT,

    HNSMC_UPNP_SERVICE_TYPE_LAST
} HNSMC_UPNP_SERVICE_TYPE;


/* HNSM Client states */
typedef enum{
    HNSMC_STATE_UNDEF,
    HNSMC_STATE_CREATING_PREPARE_FOR_CONNECTION_CALLED,
    HNSMC_STATE_CREATING_SETNEXTURI_CALLED,
    HNSMC_STATE_CREATED,
    HNSMC_STATE_STARTING_SETURI_CALLED,
    HNSMC_STATE_STARTING_SEEK_CALLED,
    HNSMC_STATE_STARTING_PLAY_CALLED,
    HNSMC_STATE_STARTING_PLAY_RESPONSE_RECEIVED,
    HNSMC_STATE_STARTED,
    HNSMC_STATE_STARTED_SPEED_CHANGE,
    HNSMC_STATE_STOPPING_STOP_CALLED,
    HNSMC_STATE_STOPPED,
    HNSMC_STATE_DESTROYING_CONNECTION_COMPLETE_CALLED,
    HNSMC_STATE_ERROR,
    HNSMC_STATE_INVALIDATED, /* Session invalidated as another session taken CM UD and using it - used in channel change */
    HNSMC_STATE_LAST
}HNSMC_STATE;


typedef enum{
    HNSMC_UPDATE_NONE,
    HNSMC_UPDATE_LICENSE,
    HNSMC_UPDATE_PMT,
    HNSMC_UPDATE_EIT_PF,
    HNSMC_UPDATE_SIGNAL_STATUS,
    HNSMC_UPDATE_CADRM_STATUS,
    HNSMC_UPDATE_CADRM_FINGER_PRINT,
    HNSMC_UPDATE_PR,
    HNSMC_UPDATE_ALL,
    HNSMC_UPDATE_MAX
}HNSMC_UPDATE_ID;

/*It should be mapped to NAV_MAX_STR_LEN*/
#define HNSM_MAX_IP_LEN (256)

typedef struct _HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD
{
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_UserTag user_tag;
    SYSTEM_STATUS ret_status;
    LONG error_code;
    SYSTEMUTIL_XML_Document_t action_result;
} HNSMC_MSG_UPNP_ACTION_RESULTS_PAYLOAD;


/*CAUTION; memory for license id tag and license blob is actusally obtained via core interface to get memory
FREED should be done similarly*/
typedef struct HNSM_LicenseData
{
    void* license_id_tag;
    ULONG license_id_size;
    void* license_blob_tag;
    ULONG license_blob_size;
}HNSM_LicenseData;


typedef struct HNSM_PMTData
{
    void* pmt_mem_tag;
}HNSM_PMTData;

typedef struct HNSM_EitPfData
{
    void* eit_pf_section_zero;
    ULONG eit_pf_section_zero_size;
    void* eit_pf_section_one;
    ULONG eit_pf_section_one_size;
}HNSM_EitPfData;

typedef struct _HNSMC_STREAM_FROM_HTTP_PARAMS
{
    HNSM_XML_VariableState     transportState_unhandled;
    HNSM_LicenseData license_data;
    HNSM_PMTData     pmt_data;
    HNSM_EitPfData   eit_pf_data;
    HNSM_MGW_STATUS  mgw_status;
    HNSM_CADRM_STATUS  ca_drm_status;
    HNSM_CADRM_FINGER_PRINT ca_drm_finger_print;
    HNSM_PR_STATUS pr_status;
}HNSMC_STREAM_FROM_HTTP_PARAMS;

typedef union _HNSMC_JOB_PARAMS
{
    HNSMC_STREAM_FROM_HTTP_PARAMS stream_from_http_job_params;
}HNSMC_JOB_PARAMS;
/* HNSM Client Session */

typedef struct _HNSMC_Session
{
    /* session info */
    UBYTE *content_id;

    UBYTE*  gateway_content_uri;

    UBYTE  device_UDN[HNSM_UPNP_DEVICE_UDN_LEN];

    LONG hnsmc_CMID;

    LONG hnsmc_AVTransportID;

    LONG hnsmc_RcsID;

    HNSMC_SESSION_HANDLE hnsmc_session_handle;

    HNSMC_JOB_TYPE hnsmc_job_type;

    HNSMC_JOB_PARAMS hnsmc_job_params;

    HNSMC_STATE hnsmc_session_state;

    HNSMC_EVENT_LISTENER listner_cb;

    HNSMC_USER_TAG user_tag;

    SYSTEMALARM_ALARM_HANDLE action_responce_timeout_alarm_hdl;

    SYSTEMALARM_ALARM_HANDLE get_position_action_responce_timeout_alarm_hdl;

    SYSTEMALARM_ALARM_HANDLE keep_alive_timeout_alarm_hdl;

    E_HNSM_XML_TRANSPORT_STATE transport_state;

    HNSMC_SSN_START_PARAMS ssn_start_params;

    ULONG xconn_id;

    HNSM_XCONN_STATE xconn_state; /*whether the xconn is configured or still pending for some resource*/

    HNSMC_SESSION_ERROR session_error;  /* Last known HNSMC_SESSION_ERROR */
} HNSMC_Session;

typedef struct _HNSMC_devices
{
    UBYTE device_udn[HNSM_UPNP_DEVICE_UDN_LEN];
    SSM_UPNP_ServiceHdl device_CM_service_handle;
    SSM_UPNP_ServiceHdl device_AVT_service_handle;
    SSM_UPNP_ServiceHdl device_BMS_service_handle;
    ULONG device_unique_id;
    UBYTE device_ip_address[HNSM_MAX_IP_LEN];
    ULONG upnp_wrap_client_handle;
} HNSMC_devices;

typedef struct _HNSMC_MSG_TIMEOUT_PAYLOAD
{
    SYSTEMALARM_ALARM_HANDLE timeoutHdl;
    HNSMC_SESSION_HANDLE sessionHdl;
} HNSMC_MSG_TIMEOUT_PAYLOAD;


typedef struct _HNSMC_UPNP_STATE_CHANGE_PAYLOAD
{
    SSM_UPNP_ServiceHdl service_handle;
    SSM_UPNP_UserTag user_tag;
    size_t num_var;
    SYSTEMUTIL_XML_Document_t values;
} HNSMC_UPNP_STATE_CHANGE_PAYLOAD;



typedef struct _HNSMC_SESSION_CREATE_PAYLOAD
{
    HNSMC_SESSION_HANDLE hnsmc_session_handle;
       HNSMC_JOB_TYPE job_type;
}HNSMC_SESSION_CREATE_PAYLOAD;


typedef struct _HNSMC_SESSION_START_PAYLOAD
{
    HNSMC_SESSION_HANDLE hnsmc_session_handle;
   HNSMC_SSN_START_PARAMS hnsmc_session_start_params;
}HNSMC_SESSION_START_PAYLOAD;


typedef struct _HNSMC_SESSION_GENERIC_PAYLOAD
{
    HNSMC_SESSION_HANDLE hnsmc_session_handle;
}HNSMC_SESSION_GENERIC_PAYLOAD;

typedef struct _HNSMC_DISCOVERY_SESSION_UPDATE_PAYLOAD
{
    NAV_OPERATION_HANDLE discovery_session_handle;
    NAV_DISC_SESSION_STATUS disc_session_status;
}HNSMC_DISCOVERY_SESSION_UPDATE_PAYLOAD;


typedef struct _HNSMC_DEVICE_STATUS_UPDATE_PAYLOAD
{
    NAV_OPERATION_HANDLE discovery_session_handle;
    NAV_ULONG device_number;
    NAV_DEVICE_NOTIFY_TYPE ntfy_type;
    NAV_API_TYPE api_type;
    NAV_USHORT upnp_error_code;
}HNSMC_DEVICE_STATUS_UPDATE_PAYLOAD;

typedef struct _HNSMC_SESSION_PROPERTIES_PAYLOAD
{
    NAV_SESSION_TYPE session_type;
    NAV_SESSION_PROPERTY *properties;
    NAV_USHORT num_properties_requested;
    NAV_OPERATION_HANDLE  session_handle;
}HNSMC_SESSION_PROPERTIES_PAYLOAD;


typedef struct _HNSMC_SESSION_SET_PARAM_PAYLOAD
{
    HNSMC_SESSION_HANDLE hnsmc_session_handle;
    ULONG no_of_params;
    HNSMC_PARAMETER hnsmc_session_params[HNSMC_MAX_SET_PARAMS];
}HNSMC_SESSION_SET_PARAM_PAYLOAD;

typedef struct _HNSMC_SESSION_COMMAND_PAYLOAD
{
    HNSMC_SESSION_HANDLE hnsmc_session_handle;
    HNSMC_COMMAND_TYPE hnsmc_cmd_type;
}HNSMC_SESSION_COMMAND_PAYLOAD;

typedef struct _HNSMC_ACTION_RESULT_USER_TAG
{
    /* session info */
    HNSMC_SESSION_HANDLE session_handle;
    HNSM_XML_ActionType action_type;
    ULONG cookie; /* for query actions*/
}HNSMC_ACTION_RESULT_USER_TAG;

HNSM_INT_STATUS HNSMC_PerformStartParamsValidation(
                                        _HNSM_IN_ HNSMC_SSN_START_PARAMS* session_params);

HNSM_INT_STATUS HNSMC_PerformCreateParamsValidation(
                                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params);

HNSM_INT_STATUS HNSMC_SessionDestroyRequest(
                        _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle);

HNSM_INT_STATUS HNSMC_Init(void);


void HNSMC_StartSession(
            _HNSM_IN_ HNSMC_SESSION_START_PAYLOAD* ssn_start_pl);

void HNSMC_CreateSession(
                    _HNSM_IN_  HNSMC_SESSION_CREATE_PAYLOAD* ssn_create_pl);

void HNSMC_HandlePerformActionFailure(
                            _HNSM_IN_ HNSM_XML_ActionType action_type,
                            _HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS  HNSMC_PerformPrepareForConnectionAction(
                                            _HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_ValidateStreamFromHTTPSessionStartState(HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_ValidateStreamFromHTTPSessionStopState(HNSMC_Session* hnsmc_session);


HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobStop(
                                    HNSMC_Session* hnsmc_session);


HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobStart(
                                    HNSMC_Session* hnsmc_session,
                                    HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS* ssn_start_params);


HNSM_INT_STATUS HNSMC_PerformStreamFromHTTPJobCreate(HNSMC_SESSION_HANDLE ssn_handle);


SSM_UPNP_ServiceHdl HNSMC_GetConnectionManangerServiceHandle(
                                                            _HNSM_IN_ const UBYTE *device_UDN);

SSM_UPNP_ServiceHdl HNSMC_GetAVTransportServiceHandle(
                                                        _HNSM_IN_ const UBYTE *device_UDN);

SSM_UPNP_ServiceHdl HNSMC_GetServiceHandle(
                        _HNSM_IN_ const HNSMC_Session *session,
                        _HNSM_IN_ HNSM_XML_ActionType action_type);

HNSM_INT_STATUS HNSMC_SessionStartRequest(
                        _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                        _HNSM_IN_ HNSMC_SSN_START_PARAMS* ssn_start_params);

HNSM_INT_STATUS HNSMC_SessionCreateRequest(
                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params,
                        _HNSM_IN_ HNSMC_Session* hnsmc_session);

HNSM_INT_STATUS HNSMC_AllocateSession(
                        _HNSM_IN_ HNSMC_SSN_CREATE_PARAMS* session_params,
                        _HNSM_OUT_ HNSMC_Session** new_session);

void HNSMC_ReceiveMessage(ULONG event, void *payload);
HNSM_INT_STATUS HNSMC_SessionExecuteCommandRequest(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                            _HNSM_IN_ HNSMC_COMMAND_TYPE cmd_type);

SSM_UPNP_ServiceHdl HNSMC_GetBMSServiceHandle(_HNSM_IN_ const UBYTE *device_UDN);

SSM_UPNP_ClientHdl HNSMC_GetBMSClientHandle(_HNSM_IN_ const UBYTE *device_UDN);

/******** HNSM CLIENT FILE API*********/
void HNSMC_SetSessionState(
    _HNSM_IN_ HNSMC_Session *pSession,
    _HNSM_IN_ HNSMC_STATE state);

HNSM_INT_STATUS HNSMC_PerformCMConnectionCompleteAction(
                                                    _HNSM_IN_ HNSMC_Session* hnsmc_session);
void HNSMC_FormListenerCallbackEventPayload(
                                            _HNSM_IN_ HNSMC_EVENT event,
                                            _HNSM_IN_ HNSMC_Session *session,
                                            _HNSM_IN_ void* aux_data,
                                            _HNSM_OUT_ HNSMC_EVENT_PAYLOAD* event_pl);
HNSM_INT_STATUS HNSMC_PerformSetURIAction(HNSMC_Session *session, BOOLEAN isSetNext) ;

void HNSMC_DestroySession(
                       _HNSM_IN_ HNSMC_SESSION_GENERIC_PAYLOAD* ssn_destroy_pl,
                       _HNSM_IN_ HNSMC_Session* hnsmc_session_in);

void HNSMC_DestroyAllSessionsWithCMid (
                                    _HNSM_IN_ HNSMC_Session *session,
                                    _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);

STATUS HNSMC_Session_Init(void);

void HNSMC_UpnpActionResultsCallback(
                                     _HNSM_IN_ SSM_UPNP_ClientHdl client_handle,
                                     _HNSM_IN_ SSM_UPNP_ServiceHdl service_handle,
                                     _HNSM_IN_ SSM_UPNP_UserTag user_tag,
                                     _HNSM_IN_ SYSTEM_STATUS ret_status,
                                     _HNSM_IN_ int32_t error_code,
                                     _HNSM_IN_ const char *error_text,
                                     _HNSM_IN_ SYSTEMUTIL_XML_Document_t action_result);

void HNSMC_TransportStateTransitioning(
                                        _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                        _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);

void HNSMC_TransportStateStopped(
                                _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);

void HNSMC_TransportStatePlaying(
                                _HNSM_IN_ HNSMC_Session* hnsmc_session,
                                _HNSM_IN_ SYSTEM_EXCEPTION_Type exception);

void HNSMC_FindDeviceIndexByUDN(const UBYTE device_udn[], ULONG* device_idx);

void HNSMC_Device_GetIPAddress(
                                _HNSM_IN_ UBYTE *device_UDN,
                                _HNSM_OUT_ UBYTE* ip_address);

inline SSM_UPNP_ClientHdl getHNSMC_ClientHandle(void);

/*END */
HNSM_INT_STATUS HNSMC_SessionStopRequest(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle);


NAV_API_STATUS  HNSMC_GetSessionPropertiesCallBackFn
                                         (NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested);

NAV_API_STATUS  HNSMC_GetSessionPropertiesDummyCallBackFn
                                         (NAV_SESSION_TYPE session_type,
                                          NAV_OPERATION_HANDLE  session_handle,
                                          NAV_SESSION_PROPERTY *properties,
                                          NAV_USHORT num_properties_requested);

void HNSMC_RetrieveDevices(uint32_t num_of_devices);

SSM_UPNP_ClientHdl HNSMC_GetClientHandle(_HNSM_IN_ const HNSMC_Session *session);

HNSM_INT_STATUS HNSMC_SessionSetParamRequest(
                            _HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                            _HNSM_IN_ ULONG no_of_params,
                            _HNSM_IN_ HNSMC_PARAMETER* hnsmc_params);

HNSM_INT_STATUS HNSMC_PerformSetParamsValidation(
                            _HNSM_IN_ ULONG no_of_params,
                            _HNSM_IN_ HNSMC_PARAMETER* hnsmc_params);


void HNSM_GetServiceRefFromGatewayContentURI(UBYTE* gateway_content_uri, SERVICE_REF *serv_ref);

void HNSMC_HandleInternalError(_HNSM_IN_ HNSMC_Session *session);

void HNSMC_HandleSSMError(_HNSM_IN_ LONG error_code,  _HNSM_IN_ HNSMC_Session *session);

void HNSMC_TransportPlaySpeedChange(
                            _HNSM_IN_ HNSMC_Session* hnsmc_session);

void HNSMC_FormListenerCallbackPlaybackinfoEventPayload(
                            _HNSM_IN_ HNSMC_Session* hnsmc_session, _HNSM_IN_ HNSM_XML_AVT_PLAY_Res *media_info);


#endif /*_HNSM_CLIENT_H_*/

