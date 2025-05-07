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
*  Project Name        : VOD over CABLE
*  Task/Module Name    : PLAYER
*  File Name           : hwei_bo.h
*  Author              : Madhusudhan N
*  Originated          :
*
*  Description         : Interface definition for the module that handles all
*                        interactions between the STB & the Huawei Authorization
*                        Control Server (ACS).
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef HUAWEI_ACS_H
#define HUAWEI_ACS_H

#define ACS_EV_INIT_STATUS (1)
#define ACS_EV_HEARTBEAT_STATUS (2)

typedef STATUS (*ACS_INIT_CB)(ULONG event, void *payload, ULONG payload_size, void *tag);

typedef ACS_INIT_CB HEARTBEAT_STATUS_CB;

typedef struct _acs_init_parameters
{
    UBYTE *eds_url; /* reserved for future */
}ACS_INIT_PARAMETERS;

typedef enum _acs_start_heartbeat_type
{
    ACS_START_HEARTBEAT_TYPE_PLAYOUT_STARTED = 1,/* Heart-beat type for Playout start*/
    ACS_START_HEARTBEAT_TYPE_ERROR, /* Heart-beat type for Error in  Playout start*/
    ACS_START_HEARTBEAT_TYPE_INVALID = 0xFFFFFFFF /**/
}ACS_START_HEARTBEAT_TYPE;

/*Madhu : Please don't modify the values of the below Enum as it is based on Huawei Spec */
typedef enum _heartbeat_reason
{
    ACS_HEARTBEAT_NO_REASON = 1000,
    ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_INVALID_ASSETS_FROM_SERVER = 1001, /*Playback failed to start as the server returned Invalid Asset*/
    ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_STB_FAILURE = 1002,                /*Playback failed to start as STB failed to decode  the steam for some reason */
    ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_RTSP_COMM_ERROR = 1003,            /*Playback failed to start as STB failed to communicate with the RTSP server */
    ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_REDIRECTION_FAILS = 1004,          /*Playback failed to start as the RTSP redirection failed  */
    ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_INSUFFICIENT_MEMORY = 1005,        /*Playback failed to start as there was insufficient Memory */
    ACS_HEARTBEAT_PLAYOUT_START_ERROR_REASON_INSUFFICIENT_SERVER_BANDWIDTH = 1006, /* Playback failed to start as the server reported insufficient bandwidth */

    ACS_PLAYOUT_END_REASON_EOF = 2001,  /* Playback was stopped on reaching EOF */
    ACS_PLAYOUT_END_REASON_BOF = 2002,  /* Playback was stopped on reaching BOF */
    ACS_PLAYOUT_END_REASON_USER_STOPPED = 2003, /* User stopped the playback in between */
    ACS_PLAYOUT_END_REASON_ABNORMAL_TERMINATION = 2004, /* Playback was abnormally terminated */

    ACS_HEARTBEAT_REASON_INVALID = 0xFFFFFFFF
}HEARTBEAT_REASON;

typedef enum _acs_init_status_code
{
    ACS_INIT_STATUS_OK_LINK_UP, /* ACS Init status code for Link UP*/
    ACS_INIT_STATUS_OK_LINK_DOWN, /* ACS Init status code for Link DOWN */
    ACS_INIT_STATUS_NOT_OK /* ACS init failed */
}ACS_INIT_STATUS_CODE;

/* Payload for ACS init status */
typedef struct _pl_acs_init_status
{
    ACS_INIT_STATUS_CODE status;
}PL_ACS_INIT_STATUS;

typedef enum _acs_heartbeat_status_code
{
    ACS_HEARTBEAT_STATUS_STARTED, /* ACS heart-beat daemon started */
    ACS_HEARTBEAT_STATUS_IN_PROGRESS,/* ACS heart-beat in progress  */
    ACS_HEARTBEAT_STATUS_ENDED,/* ACS heart-beat daemon ended */
    ACS_HEARTBEAT_STATUS_ERROR /* ACS heart-beat daemon error in heart-beats   */
}ACS_HEARTBEAT_STATUS_CODE;

/* Payload for ACS heart-beat status */
typedef struct _pl_acs_heartbeat_status
{
    ACS_HEARTBEAT_STATUS_CODE code;
}PL_ACS_HEARTBEAT_STATUS;

typedef struct _acs_run_heartbeat_daemon_params
{
    UBYTE *session_id_cookie; /* JSESSIONID i.e the heartbeat cookie */
    UBYTE *heartbeat_url;     /* Heart-beat URL */
    ULONG heartbeat_interval_in_ms; /* Heart-beat interva in MS */
    ACS_START_HEARTBEAT_TYPE hb_type; /* Heart-beat type */
    HEARTBEAT_REASON reason; /* Heart-beat reason */
    HEARTBEAT_STATUS_CB status_cb; /* Heart-beat status callback function */
    void *tag; /* TAG passed in the callback */
}ACS_RUN_HEARTBEAT_DAEMON_PARAMS;

STATUS ACS_Initialize(ACS_INIT_PARAMETERS *params, ACS_INIT_CB acs_init_status_callback, void *tag);

STATUS ACS_RunHeartbeatDaemon(ACS_RUN_HEARTBEAT_DAEMON_PARAMS *run_params);

STATUS ACS_StopHeartbeatDaemon(HEARTBEAT_REASON reason);

STATUS ACS_Terminate(void);

#endif


