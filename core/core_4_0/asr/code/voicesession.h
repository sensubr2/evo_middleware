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
*  Project Name        :  CORE
*  Task/Module Name    :  ASR
*  File Name           :  voicesession.h
*  Author              :  Vasundhara Kamat
*  Originated          :  Mar 17, 2017
*
*  Description         :  Header file for all Events and interfaces
*                           that enter the voice recognition task
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   Mar 17 2017 11:41:34  $
*
******************************************************************************/

#ifndef VOICESESSION_HEADER
#define VOICESESSION_HEADER

#ifndef VOICE_MAX_NUM_REQUESTS
#define VOICE_MAX_NUM_REQUESTS           (1)
#endif

#define VOICE_SESSION_INVALID_HANDLE                (0xFFFFFFFF)

#define APP_ID_LENGTH_MAX                           (64)
#define APP_KEY_LENGTH_MAX                          (129)
#define CLIENT_ID_LENGTH_MAX                        (11)
#define APP_NAME_LENGTH_MAX                         (32)
#define APP_VERSION_LENGTH_MAX                      (32)
#define DEVICE_MODEL_LENGTH_MAX                     (32)
#define NETWORK_TYPE_LENGTH_MAX                     (32)
#define SUBMODEL_LENGTH_MAX                         (32)
#define SUBSCRIBER_ID_LENGTH_MAX                    (32)



#define VOICE_PARAM_TYPE_DEVICE_NAME                0x00000001
#define VOICE_PARAM_TYPE_PREF_LANGUAGE_MODEL        0x00000002
#define VOICE_PARAM_TYPE_CLIENT_ID                  0x00000004
#define VOICE_PARAM_TYPE_APP_INFO                   0x00000008
#define VOICE_PARAM_TYPE_INTERIM_RESPONSE           0x00000010
#define VOICE_PARAM_TYPE_RAW_RESPONSE               0x00000020
#define VOICE_PARAM_TYPE_APP_NAME                   0x00000040
#define VOICE_PARAM_TYPE_APP_VERSION                0x00000080
#define VOICE_PARAM_TYPE_DEVICE_MODEL               0x00000100
#define VOICE_PARAM_TYPE_NETWORK_TYPE               0x00000200
#define VOICE_PARAM_TYPE_DEVICE_SUBMODEL            0x00000400
#define VOICE_PARAM_TYPE_SUBSCRIBER_ID              0x00000800

/* The below params are being set to voice recognition component */
/* VR_API_PARAM_TYPE_DEVICE_NAME */
/* VR_API_PARAM_TYPE_DICTATION_LANGUAGE */
/* VR_API_PARAM_TYPE_USER_ID */
/* VR_API_PARAM_TYPE_SERVER_SETUP */
/* VR_API_PARAM_TYPE_FILTER_STREAMING_RESPONSE */
/* VR_API_PARAM_TYPE_APP_NAME */
/* VR_API_PARAM_TYPE_APP_VERSION */
/* VR_API_PARAM_TYPE_DEVICE_MODEL */
/* VR_API_PARAM_TYPE_NETWORK_TYPE */
/* VR_API_PARAM_TYPE_DEVICE_SUBMODEL */
/* VR_API_PARAM_TYPE_REQUEST_TYPE */
/* VR_API_PARAM_TYPE_IN_CODEC */
/* VR_API_PARAM_TYPE_AUDIO_INFO */
/* VR_API_PARAM_TYPE_RESPONSE_CB */
/* VR_API_PARAM_TYPE_FINAL_RESPONSE_STATUS_CB */
#define VOICE_REQUEST_PARAM_MAX                       (15)    /* Maximum capability of params are being set to voice recognition component */

#define VOICE_DATA_DEVICE_RF4CE_STRING              "UEI-RCU"

typedef enum voice_session_state
{
    VOICE_SESSION_INVALID,
    VOICE_SESSION_STARTED,                  /* started session,start audio data processing */
    VOICE_SESSION_STOPPED,                  /* stopped session, stop further voice data */
    VOICE_SESSION_CANCELLED,                /* cancelled session */
    VOICE_SESSION_COMPLETED                 /* session completed */
}VOICE_SESSION_STATE;

typedef enum voice_streaming_state
{
    VOICE_STREAMING_INVALID,
    VOICE_STREAMING_CONNECTED,           /* connected with vr server */
    VOICE_STREAMING_STARTED,             /* start of voice streaming */
    VOICE_STREAMING_PAUSED,              /* state of voice streaming pause */
    VOICE_STREAMING_COMPLETED            /* voice streaming completed */
}VOICE_STREAMING_STATE;

typedef enum voice_response_state
{
    VOICE_RESPONSE_INVALID,
    VOICE_RESPONSE_PARTIAL,             /* voice response state as partial */
    VOICE_RESPONSE_COMPLETED            /* voice response state as completed */
}VOICE_RESPONSE_STATE;

typedef struct voice_param_app_info
{
    UBYTE   app_id[APP_ID_LENGTH_MAX];                              /* Application ID */
    UBYTE   app_key[APP_KEY_LENGTH_MAX];                             /* Application Key */
} VOICE_PARAM_APP_INFO;

typedef struct voice_request_info
{
    BOOLEAN                     interm_response;                          /* Interm response TRUE or FALSE */
    VOICE_DATA_DEVICE_NAME      device_name;                              /* Type of device */
    ULONG                       param_mask;                               /* Type of param */
    ISO639                      language_model;                           /* language model */
    VOICE_PARAM_APP_INFO        app_info;                                 /* App id and key */
    UBYTE                       client_id[CLIENT_ID_LENGTH_MAX];          /* client id */
    UBYTE                       app_name[APP_NAME_LENGTH_MAX];            /* application name */
    UBYTE                       app_version[APP_VERSION_LENGTH_MAX];      /* application version */
    UBYTE                       device_model[DEVICE_MODEL_LENGTH_MAX];    /* Device model */
    UBYTE                       network_type[NETWORK_TYPE_LENGTH_MAX];    /* Network type */
    UBYTE                       device_submodel[SUBMODEL_LENGTH_MAX];     /* Device submode */
    UBYTE                       subscriber_id[SUBSCRIBER_ID_LENGTH_MAX];  /*Subscriber id */
}VOICE_REQUEST_INFO;

typedef struct voice_session
{
    USHORT                          response_len;       /* Length of response data */
    BOOLEAN                         in_use;             /* Session used/unused */
    BOOLEAN                         is_valid_audio;     /* True if VOICE_EV_CONFIRM_OF_SPEECH event is received */
    VOICE_SESSION_STATE             session_state;      /* State of the voice session */
    VOICE_STREAMING_STATE           streaming_state;    /* State of the voice streaming to VR */
    VOICE_RESPONSE_STATE            response_state;     /* state of VR response */
    ULONG                           request_id;         /* voice recognition client request id */
    ULONG                           request_handle;     /* request handle from VR plugin */
    ULONG                           response_id;        /* voice recognition client response id  */
    ULONG                           response_handle;    /* VR response buffer handle */
    AUDIO_DATA_SOURCE_HANDLE        src_handle;         /* voice data source */
    VOICE_RESPONSE_CB               callback;           /* client response callback */
    VOICE_REQUEST_INFO              request_param;
}VOICE_SESSION;

void VoiceSessionInit(void);
STATUS VoiceSessionRequestObj(VOICE_SESSION **session_obj);
STATUS VoiceSessionGetObjByResponseId(ULONG response_id, VOICE_SESSION **session_obj);
STATUS VoiceSessionGetObjByReqId(ULONG req_id, VOICE_SESSION **session_obj);
STATUS VoiceSessionGetObjByReqHandle(ULONG request_handle, VOICE_SESSION **session_obj);
void VoiceSessionReleaseObj(VOICE_SESSION *session_obj);
STATUS VoiceSessionReleaseObjByReqId(ULONG req_id);

#endif /* #ifndef VOICESESSION_HEADER */

