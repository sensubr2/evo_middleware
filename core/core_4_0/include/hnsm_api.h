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

#ifndef _HNSM_API_H_
#define _HNSM_API_H_

/* status which HNSMC raises to its clients */
typedef enum
{
    HNSM_STATUS_UNDEF,
    HNSM_STATUS_SUCCESS,    /*successful return status*/
    HNSM_STATUS_PARAMETER_ERROR, /*Parameter validation failure */
    HNSM_STATUS_ERROR, /*generic return status for any kind of error*/
    HNSM_STATUS_FEATURE_NOT_AUTHORIZED,
    HNSM_STATUS_MAX_STREAMING_SESSIONS_USED,
    HNSM_STATUS_MAX_TRANSFER_SESSIONS_USED,
    HNSM_STATUS_CONTENT_ID_NOT_FOUND,
    HNSM_STATUS_CONTENT_ID_MISSING,
    HNSM_STATUS_INSTANCE_ID_NOT_FOUND,
    HNSM_STATUS_INSTANCE_ID_MISSING,
    HNSM_STATUS_SESSION_NOT_FOUND,
    HNSM_STATUS_LAST
}HNSM_STATUS;



#define _HNSM_IN_    /*indicates the input parameter*/
#define _HNSM_OUT_    /*indicates the output parameter*/
#define _HNSM_IN_OUT_  /*indicate the paramter is input and output both*/


#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
/* tag provided by caller to map any callbacks to its own session*/
typedef XULONG    HNSMC_USER_TAG;

/* hnsm client side session handle*/
typedef XULONG    HNSMC_SESSION_HANDLE;

/*
 * Session Events which HNSMC raises to its clients (HNSP plug-in in this case).
 */
typedef enum
{
	HNSMC_EVENT_UNDEF,
	HNSMC_EVENT_SESSION_CREATED, 	/*hnsm client session created as a result of session create request from upper layer*/
	HNSMC_EVENT_SESSION_STARTED, 	/*hnsm client session started as a result of session start request from upper layer;
									   server is doing necessary transitions for streaming*/
	HNSMC_EVENT_SESSION_PLAYING, 	/*hnsm client session playing; server is ready for streaming*/
    HNSMC_EVENT_SESSION_PLAY_SPEED,    /*hnsm client session speed change success and ready to notify*/
    HNSMC_EVENT_SESSION_STOPPED, 	/*hnsm client session stopped either because of session stop request
    									   from upper layers or due to some problem occurred at server side*/
	HNSMC_EVENT_SESSION_DESTROYED, 	/*hnsm client session destroyed as a result of session destroy request from upper layers*/
	HNSMC_EVENT_SESSION_RB_STARTED,
    HNSMC_EVENT_SESSION_RB_STOPPED, /*Hnsm client RB session is stopped */
	HNSMC_EVENT_SESSION_ERROR,
	HNSMC_EVENT_SESSION_PLAY_POSITION_RETRIEVED, /* current play position of playback */
	HNSMC_EVENT_LAST
} HNSMC_EVENT;

typedef struct
{
      XCHAR*    gateway_content_URI; 		/* URI formed by HNSM client for the content*/
      XLONG  connectionID; 				/*Connection ID received from gateway*/
      XULONG http_request_identifier; 	/*tag to identify the http request*/
} HNSMC_SSN_CREATED_EVENT_PAYLOAD;


typedef enum
{
	HNSMC_JOB_UNDEF,
	HNSMC_JOB_STREAM_FROM_HTTP, /*job type for live streaming from server*/
	HNSMC_JOB_LAST
} HNSMC_JOB_TYPE;

typedef enum
{
    HNSMC_SESSION_ERROR_UNDEF,
    HNSMC_SESSION_ERROR_MGW_NOT_RESPONDING,
    HNSMC_SESSION_ERROR_INTERNAL_ERROR,
    HNSMC_SESSION_ERROR_MGW_MAX_CONNECTIONS_REACHED,
    HNSMC_SESSION_ERROR_MGW_COMMUNICATION_PROBLEM,
    HNSMC_SESSION_ERROR_MGW_READ_DELAY_PROBLEM,
    HNSMC_SESSION_ERROR_LAST
} HNSMC_SESSION_ERROR;
typedef enum
{
    HNSMC_COMMAND_UNDEF,
    HNSMC_COMMAND_RB_START, /*cammond to start RB from server*/
    HNSMC_COMMAND_LAST
} HNSMC_COMMAND_TYPE;

typedef struct
{
      HNSMC_SESSION_ERROR ssn_error_reason_code;                 /*code to identify the kind of error occured at HNSM level*/
} HNSMC_SSN_ERROR_EVENT_PAYLOAD;

typedef enum {
    HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_UNDEF,
    HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_TIMEOUT,
    HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_UPNP,
    HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_LAST
} HNSMC_GET_PLAYBACKINFO_ACTION_ERROR;

typedef struct
{
    XLONG position;
    XULONG duration;
    HNSMC_GET_PLAYBACKINFO_ACTION_ERROR error;
} HNSMC_AVT_POSITION_PAYLOAD;

typedef struct
{
      HNSMC_EVENT 		event; 			/*event posted to upper layers*/
      HNSMC_USER_TAG    user_tag; 		/*tag provided by user (during session create call)*/
      HNSM_STATUS       hnsm_status; 	/*status information for the event*/

      union
      {
          HNSMC_SSN_CREATED_EVENT_PAYLOAD hnsmc_ssn_created_pl;
          HNSMC_SSN_ERROR_EVENT_PAYLOAD hnsmc_ssn_error_pl;
          HNSMC_AVT_POSITION_PAYLOAD hnsmc_ssn_avt_pl;
      }event_payload;/*additional information pertaining to the posted event*/
} HNSMC_EVENT_PAYLOAD;

/*This is  a callback function provided to inform upper layers of relevant state changes or events happening at hnsm client side
for upper layers to take corresponding action*/
/*Input params include:*/
/* session_handle : is the hnsm client session handle on which the state change or event has occured*/
/* payload: contains the event alongwith additional information that hnsm client intends to pass to upper layer for the event*/
typedef void (*HNSMC_EVENT_LISTENER)(
						_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
						_HNSM_IN_ HNSMC_EVENT_PAYLOAD *payload);

typedef struct
{
	XUCHAR*                     content_id; 	  /*content identifier of the content to be streamed from server*/
	XLONG                       speed;            /*speed at which content should be played*/
    XULONG                      position;         /*position at which content should be played from*/
	HNSMC_USER_TAG 			    user_tag; 		  /*upper layer user tag; to be passed back for any callback
												       from hnsm client for any mapping needed at upper layers*/
	HNSMC_EVENT_LISTENER	    listener_cb_func; /*callback function which upper layer wants to be called for any
												       notifications from hnsm client*/
} HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS;

typedef struct
{
	HNSMC_JOB_TYPE job_type; /*kind of job for which session is to be created*/
	union
	{
		HNSMC_STREAM_FROM_HTTP_SSN_CREATE_PARAMS  stream_from_http_ssn_create_params; /*input parameters for stream from http job*/
	}ssn_create_params;

} HNSMC_SSN_CREATE_PARAMS;


typedef struct
{
    XLONG speed;    /*speed at which content should be played*/
    UBYTE origin;
    XLONG position; /*position at which content should be played from*/
} HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS;

typedef struct
{
	HNSMC_JOB_TYPE job_type; /*kind of job for which session is to be started*/

	union
	{
		HNSMC_STREAM_FROM_HTTP_SSN_START_PARAMS  stream_from_http_ssn_start_params; /*input parameters for stream from http job*/
	}ssn_start_params;

} HNSMC_SSN_START_PARAMS;

typedef enum
{
    HNSMC_PARAMETER_TYPE_UNDEF,
    HNSMC_PARAMETER_TYPE_XCONN_ID, /* id for the xconnection created;  xconneciton ID to be set to HNSM client
    									  as soon as xconnection is created by unified player plugin*/
    HNSMC_PARAMETER_TYPE_VG_SESSION_OPENED, /*Specific to IPC, to process dependent pending events
               after VG session open*/
    HNSMC_PARAMETER_TYPE_SET_SPEED,
    HNSMC_PARAMETER_TYPE_GET_PLAYBACKINFO,
    HNSMC_PARAMETER_TYPE_SET_POSITION,
    HNSMC_PARAMETER_TYPE_LAST
}HNSMC_PARAMETER_TYPE;

typedef struct
{
    XLONG position;
    UBYTE offset;
} HNSMC_SET_POSITION_PARAMS;

typedef struct
{
    HNSMC_PARAMETER_TYPE hnsmc_param_type; /*parameter to be set for HNSM client session*/
    union
    {
        XULONG int_value; /*value of parameter*/
        XLONG speed_value; /*value of speed parameter*/
        HNSMC_SET_POSITION_PARAMS position_value;
    }hnsmc_param_value;

}HNSMC_PARAMETER;


/*
 * Create a new session.
 * A session is a request to stream a certain resource (identified by the uri) from
 * a certain gateway.
 * Notifications about the session will be sent via the supplied callback.
 * This is an ASYNC interface but this function returns a session handle immediately
 * (or a non-OK status if a failure occurs -- for example, too many sessions already exist).
 * Note, however, that a session is not considered to be created (and therefore
 * should not be acted upon, except for being destroyed) until
 * HNSMC_EVENT_SESSION_CREATED is received.
 * Alternatively, if some failure occurs before the CREATED notification is sent,
 * HNSM_CLNT_SESSION_EVENT_DESTROYED will be sent, to allow the client to perform
 * any cleanup which may be necessary for this Session.
 */
HNSM_STATUS XMW_HNSMC_SessionCreate(
					_HNSM_IN_	HNSMC_SSN_CREATE_PARAMS* ssn_create_params,
					_HNSM_OUT_ HNSMC_SESSION_HANDLE* hnsmc_session_handle);


/*
* Start a session already created.  This interface is used by unified player plugin to start the session
* on which HNSMC_EVENT_SESSION_CREATED notification is already provided.
* This is an ASYNC interface which will do post to HNSM task. Session will be started in hnsm context.
* Once session is started successfully, it is informed via a registered callback with event
* HNSMC_EVENT_SESSION_STARTED. */
HNSM_STATUS XMW_HNSMC_SessionStart(
					_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
					_HNSM_IN_ HNSMC_SSN_START_PARAMS* ssn_start_params);


/*
 * Stop a session already started.
 * This is an ASYNC interface which will do post to HNSM task. Session will be stopped in hnsm context.
 * Once session is stopped successfully, it is informed via a registered callback with event
 * HNSMC_EVENT_SESSION_STOPPED
 */
HNSM_STATUS XMW_HNSMC_SessionStop(
					_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle);


/*
 * Destroy a session already stopped.
*  This is an ASYNC interface which will do post to HNSM task. Session will be destroyed in hnsm context.
 * Once session is destroyed successfully, it is informed via a registered callback with event
 * HNSMC_EVENT_SESSION_DESTROYED
 */
HNSM_STATUS XMW_HNSMC_SessionDestroy(
				_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle);


/*
*  This interface is used to set any parameters for the session once it is already created.
 * This is a SYNC interface which will set the parameter value for the session immediately
 */
HNSM_STATUS XMW_HNSMC_SetSessionParams(
							_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
							_HNSM_IN_ XULONG no_of_params,
							_HNSM_IN_ HNSMC_PARAMETER* hnsmc_params);

/*
*  This interface is used to send cammond to mediagateway it is already created.
 * This is a ASYNC interface which will set the parameter value for the session immediately
 */
 HNSM_STATUS XMW_HNSMC_SessionExecuteCommand(_HNSM_IN_ HNSMC_SESSION_HANDLE hnsmc_session_handle,
                                             _HNSM_IN_ HNSMC_COMMAND_TYPE cmd_type);

#endif  /*Media gateway client related interfaces END*/

#ifdef ENABLE_MEDIA_GATEWAY

typedef XULONG HNSMS_SESSION_HANDLE;
#define HNSMS_SESSION_HANDLE_ILLEGAL 0xffffffffu


/* HNSMS transport state*/
typedef enum
{
       HNSMS_TRANSPORT_STATE_UNDEF,
       HNSMS_TRANSPORT_STATE_STOPPED,
       HNSMS_TRANSPORT_STATE_STARTED,
       HNSMS_TRANSPORT_STATE_PLAYING,
       HNSMS_TRANSPORT_STATE_NO_MEDIA_PRESENT,
       HNSMS_TRANSPORT_STATE_LAST
}HNSMS_TRANSPORT_STATE;

typedef enum
{
    HNSMS_RB_STATUS_UNDEF,
    HNSMS_RB_STATUS_RB_STARTED,
    HNSMS_RB_STATUS_RB_STOPPED,
    HNSMS_RB_STATUS_LAST
}HNSMS_RB_STATUS;

/*This function will be used by unified player plugin to notify transport state to HNSM Server*/
/*Input params inclide:
SessionHandle: HNSMS Session Handle
TransportState is Transfer state that will be notified to HNSMS server from Unified Player plug-in.
Ex: STOPPED,
TRANSITIONING,
PLAYING
*/
HNSM_STATUS XMW_HNSMS_NotifyTransportState
                        (HNSMS_SESSION_HANDLE SessionHandle,
                        HNSMS_TRANSPORT_STATE TransportState);

HNSM_STATUS XMW_HNSMS_NotifyRBStatus
                        (HNSMS_SESSION_HANDLE SessionHandle,
                        HNSMS_RB_STATUS RBStatus);

#endif  /*ENABLE_MEDIA_GATEWAY*/

/*This API shall be removed once proper refactoring is done for connection ID clean up, call from AppEngine also need to be removed*/
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
void XMW_HNSMC_ClearConnectionID(void);
#endif /*ENABLE_MEDIA_GATEWAY_CLIENT*/

#endif /*_HNSM_API_H_*/
