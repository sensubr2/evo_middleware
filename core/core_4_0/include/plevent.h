/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  PLAYER
*  File Name           :  plevent.h
*  Author              :  J Harish Prabhu
*  Originated          :  15/01/05
*
*  Description         :  Header file for all the events that are internal to
*                      :  Player module.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef PLEVENT_HEADER
#define PLEVENT_HEADER

#define PLAYER_EV_INT_BASE                      (0x000FF000UL)

#define PLAYER_EV_CREATE_PLAYER                 (PLAYER_EV_INT_BASE + 1)
#define PLAYER_EV_DESTROY_PLAYER                (PLAYER_EV_INT_BASE + 2)
#define PLAYER_EV_SESSION_CREATE                (PLAYER_EV_INT_BASE + 3)
#define PLAYER_EV_SESSION_DESTROY               (PLAYER_EV_INT_BASE + 4)
#define PLAYER_EV_START_PLAY                    (PLAYER_EV_INT_BASE + 5)
#define PLAYER_EV_STOP_PLAY                     (PLAYER_EV_INT_BASE + 6)
#define PLAYER_EV_SET_POSITION                  (PLAYER_EV_INT_BASE + 7)
#define PLAYER_EV_SET_SPEED                     (PLAYER_EV_INT_BASE + 8)
#define PLAYER_EV_CREATE_PLAYER_RESPONSE        (PLAYER_EV_INT_BASE + 9)
#define PLAYER_EV_DESTROY_PLAYER_RESPONSE       (PLAYER_EV_INT_BASE + 10)
#define PLAYER_EV_GET_SESSION_HANDLE            (PLAYER_EV_INT_BASE + 11)
#define PLAYER_EV_GET_SESSION_HANDLE_RESPONSE   (PLAYER_EV_INT_BASE + 12)
#define PLAYER_EV_GET_POSITION_RESPONSE         (PLAYER_EV_INT_BASE + 13)
#define PLAYER_EV_GET_SPEED_RESPONSE            (PLAYER_EV_INT_BASE + 14)
#define PLAYER_EV_GET_POSITION                  (PLAYER_EV_INT_BASE + 15)
#define PLAYER_EV_GET_SPEED                     (PLAYER_EV_INT_BASE + 16)
#define PLAYER_EV_GET_STREAM_STATUS             (PLAYER_EV_INT_BASE + 17)
#define PLAYER_EV_GET_STREAM_STATUS_RESPONSE    (PLAYER_EV_INT_BASE + 18)
#define PLAYER_EV_GET_ERROR                     (PLAYER_EV_INT_BASE + 19)
#define PLAYER_EV_GET_ERROR_RESPONSE            (PLAYER_EV_INT_BASE + 20)
#define PLAYER_EV_GENERIC_MESSAGE               (PLAYER_EV_INT_BASE + 21)
#define PLAYER_EV_GET_PARAMETER                 (PLAYER_EV_INT_BASE + 22)
#define PLAYER_EV_GET_PARAMETER_RESPONSE        (PLAYER_EV_INT_BASE + 23)
#define PLAYER_EV_SET_SESSION_PARAMS            (PLAYER_EV_INT_BASE + 24)
#define PLAYER_EV_SET_SESSION_PARAMS_RESPONSE   (PLAYER_EV_INT_BASE + 25)
#define PLAYER_EV_SESSION_CREATE_AND_START      (PLAYER_EV_INT_BASE + 26)
/*CR ULive01504118*/
#define PLAYER_EV_OBJECT_HEADER_ACQUIRED        (PLAYER_EV_INT_BASE + 27)
#define PLAYER_EV_OBJECT_ACQUIRED               (PLAYER_EV_INT_BASE + 28)
#define PLAYER_EV_OBJECT_NOT_ACQUIRED           (PLAYER_EV_INT_BASE + 29)
#define PLAYER_EV_REGISTER_EVENT_CALLBACK       (PLAYER_EV_INT_BASE + 30)
#define PLAYER_EV_UNREGISTER_EVENT_CALLBACK       (PLAYER_EV_INT_BASE + 31)
#define PLAYER_EV_GET_XCONN                     (PLAYER_EV_INT_BASE + 32)
#define PLAYER_EV_GET_XCONN_RESPONSE            (PLAYER_EV_INT_BASE + 33)
#define PLAYER_EV_GET_PLAY_STATUS_INFO          (PLAYER_EV_INT_BASE + 34)
#define PLAYER_EV_GET_PLAY_STATUS_INFO_RESPONSE (PLAYER_EV_INT_BASE + 35)

typedef struct pl_player_create_player
{
    PLAYER_TYPE player_type;
}PL_PLAYER_CREATE_PLAYER;

typedef struct pl_player_create_player_response
{
    ULONG   player_handle;
    USHORT  status;
}PL_PLAYER_CREATE_PLAYER_RESPONSE;

typedef struct pl_player_get_parameter
{
    ULONG player_handle;
    ULONG session_handle;
    PLAYER_PRIV_PARAMETER_TYPE param_type;
    PLAYER_PARAMETER *parameter;
}PL_PLAYER_GET_PARAMETER;

typedef struct pl_player_get_parameter_response
{
    ULONG   player_handle;
    ULONG   session_handle;
    USHORT  status;
}PL_PLAYER_GET_PARAMETER_RESPONSE;

typedef struct pl_player_destroy_player_response
{
    ULONG   player_handle;
    USHORT  status;
}PL_PLAYER_DESTROY_PLAYER_RESPONSE;

typedef struct pl_player_get_stream_status_response
{
    ULONG   player_handle;
    PLAYER_STREAM_STATUS    stream_status;
    USHORT  status;
}PL_PLAYER_GET_STREAM_STATUS_RESPONSE;

typedef struct pl_player_get_speed_response
{
    ULONG   player_handle;
    SHORT   speed_num;
    USHORT  speed_den;
    USHORT  status;
}PL_PLAYER_GET_SPEED_RESPONSE;

typedef struct pl_player_get_position_response
{
    ULONG   player_handle;
    ULONG   position; /* Will be in milliseconds for VOD and EPOCH time (secs since JAN 1st 1970) for TSTV */
    USHORT  status;
}PL_PLAYER_GET_POSITION_RESPONSE;

typedef struct pl_player_destroy_player
{
    ULONG player_handle;
}PL_PLAYER_DESTROY_PLAYER;

typedef struct pl_player_get_session_handle
{
    ULONG player_handle;
}PL_PLAYER_GET_SESSION_HANDLE;

typedef struct pl_player_get_session_handle_response
{
    ULONG   session_handle;
    USHORT  status;
}PL_PLAYER_GET_SESSION_HANDLE_RESPONSE;

typedef struct pl_player_session_create
{
     ULONG    player_handle; /* Identifies Player */
     ULONG    session_handle;  /* Identifies Session */
     SESSION_CREATE_INFO info; /* Session creation info */
 }PL_PLAYER_SESSION_CREATE;

typedef struct pl_player_session_create_and_start
{
     ULONG    player_handle; /* Identifies Player */
     ULONG    session_handle;  /* Identifies Session */
 }PL_PLAYER_SESSION_CREATE_AND_START;

typedef struct pl_player_set_session_parameter
{
    ULONG player_handle;
    ULONG session_handle;
    PLAYER_PARAMETER_TYPE param_type;
    PLAYER_PARAMETER *parameter;
}PL_PLAYER_SET_SESSION_PARAMETER;

typedef struct pl_player_set_session_parameter_response
{
    ULONG   player_handle;
    ULONG   session_handle;
    USHORT  status;
}PL_PLAYER_SET_SESSION_PARAMETER_RESPONSE;
typedef struct pl_player_session_destroy
{
     ULONG  player_handle;
     ULONG  session_handle;
 }PL_PLAYER_SESSION_DESTROY;

typedef struct pl_player_start_play
{
    ULONG   player_handle;
    ULONG   session_handle;
    GENERIC_EVENT_REF ev_ref;
    ULONG   start_pos;
    ULONG   stop_pos;
    SHORT   speed_num;
    USHORT  speed_den;
    MEMORY_TAG content_url;
    USHORT   content_url_length;
    PLAY_PARAMS  play_params;
} PL_PLAYER_START_PLAY;

typedef struct pl_player_stop_play
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_STOP_PLAY;

typedef struct pl_player_get_position
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_GET_POSITION;

typedef struct pl_player_get_stream_status
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_GET_STREAM_STATUS;

typedef struct pl_player_get_speed
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_GET_SPEED;

typedef struct pl_player_get_error
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_GET_ERROR;

typedef struct pl_player_get_error_response
{
    ULONG    player_handle;
    ULONG    session_handle;
    USHORT   player_error;
    USHORT   status;
}PL_PLAYER_GET_ERROR_RESPONSE;
typedef struct pl_player_set_position
{
    ULONG    player_handle;/* Identifies Player */
    ULONG    session_handle; /* Identifies Session */
    ULONG    offset;        /* Position */
    UBYTE    whence;        /* Whence */
}PL_PLAYER_SET_POSITION;

typedef struct pl_player_set_speed
{
    ULONG    player_handle;   /* Identifies Player */
    ULONG    session_handle;    /* Identifies Session */
    SHORT    speed_numerator;  /* Speed num */
    USHORT   speed_denominator;/* Speed denom. */
    ULONG    position;          /* Stop position for pause; start position for others operations */
}PL_PLAYER_SET_SPEED;

typedef struct pl_player_register_client
{
    ULONG                      player_handle;/* Identifies Player */
    PL_CLIENT_CALLBACK_FUNC    register_client; /* client callback function */
}PL_PLAYER_REGISTER_CLIENT;


typedef struct pl_player_unregister_client
{
    ULONG                      player_handle; /* Identifies Session */
}PL_PLAYER_UNREGISTER_CLIENT;


typedef struct pl_player_get_xconn
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_GET_XCONN;


typedef struct pl_player_get_xconn_response
{
    ULONG   player_handle;
    ULONG   xconn;
    USHORT  status;
}PL_PLAYER_GET_XCONN_RESPONSE;


typedef struct pl_player_get_play_status_info_response
{
    USHORT      status;
    ULONG       player_handle;
    PLAY_STATUS_INFO play_status_metadata;
}PL_PLAYER_GET_PLAY_STATUS_INFO_RESPONSE;

typedef struct pl_player_get_play_status_info
{
    ULONG    player_handle;
    ULONG    session_handle;
}PL_PLAYER_GET_PLAY_STATUS_INFO;

#endif /* PLEVENT_HEADER */

