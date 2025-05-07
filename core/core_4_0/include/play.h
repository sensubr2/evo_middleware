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
*  Project Name        :
*  Task/Module Name    : CORE 4.0
*  File Name           : play.h
*  Author              : Felix J.
*  Originated          : August 14, 2007
*
*  Description         : Player module internal data structures
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef PLAY_H
#define PLAY_H

#define MAX_PLAYERS 1

/* This value should be equal to the MAX_SESSIONS value
   of the PLAYER which supports the maximum number of sessions */
#define MAX_PLAYER_SESSIONS 1

#define ILLEGAL_HANDLE (0xFFFFFFFF)

#define INVALID_VOD_XCONN (-1)

/* Session Configuration */
#define TICKET_USAGE_FLAG   (0x00000001)
#define PAS_USAGE_FLAG      (0x00000002)
#define SRM_USAGE_FLAG      (0x00000004)
#define ICHANNEL_USAGE_FLAG (0x00000008)

/* CQ899404, format of MAC address to be returned */
typedef enum mac_address_format
{
    PLAIN_TEXT_FORMAT = 0, /* Example: D8D385BB4018 */
    IEEE_802_FORMAT        /* Example: D8:D3:85:BB:40:18 */
}MAC_ADDRESS_FORMAT;

typedef enum player_subtitle_control
{
    PLAYER_SUBTITLE_ENABLE = 0,
    PLAYER_SUBTITLE_DISABLE,
    PLAYER_SUBTITLE_RESUME,
    PLAYER_SUBTITLE_SUSPEND
}PLAYER_SUBTITLE_CONTROL;

typedef struct player_session_params
{
    MEMORY_TAG *playlist_buffer_tag;
    ULONG   playlist_buff_size;
    ULONG   session_configuration;
    UBYTE   *fecm;
    UBYTE   *assetID;
    USHORT  fecm_len;
    USHORT  assetID_len;
}PLAYER_SESSION_PARAMS;

typedef enum player_stream_op
{
    PLAYER_STREAM_OPERATION_PLAYBACK = 101,
    PLAYER_STREAM_OPERATION_RECORDING
}PLAYER_STREAM_OPERATION;

typedef enum _player_priv_parameter_type
{
    PLAYER_PRIV_PARAM_TYPE_PLAYER_TYPE,
    PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL,   /*Vod Server URL */
    PLAYER_PRIV_PARAM_TYPE_TUNING_INFO,
    PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF,
    PLAYER_PRIV_PARAM_TYPE_SSRC,
    PLAYER_PRIV_PARAM_TYPE_SRC_IP,
    PLAYER_PRIV_PARAM_TYPE_SRC_STRM_PORT,
    PLAYER_PRIV_PARAM_TYPE_DEST_IP,
    PLAYER_PRIV_PARAM_TYPE_DEST_PORT,
    PLAYER_PRIV_PARAM_TYPE_STRM_PROTOCOL,
    PLAYER_PRIV_PARAM_TYPE_FLAGS,
    PLAYER_PRIV_PARAM_TYPE_DELIVERY_INFO,
    PLAYER_PRIV_PARAM_TYPE_AVG_BITRATE, /* Avg bit rate is used by MS in HTTP streaming */
    PLAYER_PRIV_PARAM_TYPE_CONTENT_FORMAT,  /* Content format is used by MS in HTTP streaming */
    PLAYER_PRIV_PARAM_TYPE_CONTENT_URL,          /* Content url is used by MS in HTTP streaming */
    PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL_EX,    /* VOD Server URL , EX because PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL SUPPORTS
                                                    URL of size max UBYTE */
    PLAYER_PRIV_PARAM_TYPE_TSTV_WINDOW,  /* To query the TSTV window */
    PLAYER_PRIV_PARAM_TYPE_CONTENT_DURATION /* To query the content duration */
}PLAYER_PRIV_PARAMETER_TYPE;


typedef struct player_session_class
{
    ULONG   session_handle;
    BOOLEAN in_use;
    ULONG   vod_client_handle;
    ULONG   xconn;
    PLAYER_STREAM_STATUS  stream_status;
    PLAYER_STREAM_OPERATION stream_operation;
    SHORT   speed_numerator;
    USHORT  speed_denonminator;
    ULONG   position_in_msec;
    ULONG   session_configuration;
    MEMORY_TAG  content_url;
    ULONG       content_url_length;
    GENERIC_EVENT_REF   ev_ref;
    USHORT  player_error;
}PLAYER_SESSION_CLASS;

typedef struct player_class
{
    /* Attributes */
    ULONG   player_handle;
    PLAYER_TYPE player_type;
    ULONG   player_sessions_in_use;
    ULONG   player_max_number_sessions;
    PL_CLIENT_CALLBACK_FUNC         cbFunc;        /* Callback function which should be invoked on notifying event to client */

    /* Methods */
    STATUS (*CreatePlayer)(struct player_class *player_object, ULONG handle);
    STATUS (*PlayerGetType)(struct player_class *player_object, PLAYER_TYPE *type);
    STATUS (*PlayerAcquireSessionObject)(struct player_class *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object);
    STATUS (*PlayerReleaseSessionObject)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object);
    STATUS (*PlayerGetSessionObject)(struct player_class *player_object, ULONG session_handle, PLAYER_SESSION_CLASS **session_object);
    STATUS (*PlayerSessionCreate)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, SESSION_CREATE_INFO info);
    STATUS (*PlayerSessionCreateAndStart)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object);
    STATUS (*PlayerSetSessionParams)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, PLAYER_PARAMETER_TYPE parameter_type,PLAYER_PARAMETER *parameter_info);
    STATUS (*PlayerStartPlay)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, GENERIC_EVENT_REF ev_ref, ULONG start_pos, ULONG stop_pos, MEMORY_TAG url, USHORT url_length, SHORT speed_num, USHORT speed_den, PLAY_PARAMS download_dir);
    STATUS (*PlayerNotifyPositionToVerifier)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, ULONG xconnection, ULONG position, int speed);
    STATUS (*PlayerReadyToPlay)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, ULONG xconnection);
    STATUS (*PlayerGenericMessageHandler)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, void *payload);
    STATUS (*PlayerGetParameter)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, PLAYER_PRIV_PARAMETER_TYPE param_type, void *payload);
    STATUS (*PlayerSetPosition)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, ULONG offset, UBYTE whence, SHORT speed_numerator, USHORT speed_denominator);
    STATUS (*PlayerSetSpeed)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, SHORT speed_numerator, USHORT speed_denominator, ULONG position);
    STATUS (*PlayerGetPosition)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, ULONG *position_in_msecs);
    STATUS (*PlayerGetSpeed)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, SHORT *speed_num, USHORT *speed_den);
    STATUS (*PlayerGetError)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object, USHORT *player_error);
    STATUS (*PlayerGetStreamStatus)(struct player_class *player_object,  PLAYER_SESSION_CLASS *session_object, PLAYER_STREAM_STATUS *stream_status);
    STATUS (*PlayerStopPlay)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object);
    STATUS (*PlayerSessionDestroy)(struct player_class *player_object, PLAYER_SESSION_CLASS *session_object);
    STATUS (*DestroyPlayer)(struct player_class *player_object);
    STATUS (*PlayerRegisterCallback)(struct player_class *player_object, PL_CLIENT_CALLBACK_FUNC nCallbackfn);
    STATUS (*PlayerUnRegisterCallback)(struct player_class *player_object);
    STATUS (*PlayerGetPlayStatusInfo)(struct player_class *player_object,  PLAYER_SESSION_CLASS *session_object, PLAY_STATUS_INFO *play_status_metadata);
}PLAYER_CLASS;

typedef struct pl_player_generic_message
{
    ULONG player_handle;
    ULONG session_handle;
    MEMORY_TAG generic_payload;
}PL_PLAYER_GENERIC_MESSAGE;

typedef struct player_session_list
{
    PLAYER_SESSION_CLASS *session_object;
}PLAYER_SESSION_LIST;

typedef struct player_list
{
    ULONG    player_handle;
    PLAYER_CLASS *player_object;
    PLAYER_SESSION_LIST session_list[MAX_PLAYER_SESSIONS];
}PLAYER_LIST;

typedef struct player_generic_msg_payload
{
    ULONG event;
    void *event_payload;
    ULONG event_payload_size;
    STATUS status;
    USHORT player_error_code;
    USHORT extended_error_code;
}PLAYER_GENERIC_MSG_PAYLOAD;

/* Generic player functions */
STATUS PlayerGetError(PLAYER_CLASS *player_object,
                      PLAYER_SESSION_CLASS *session_object,
                      USHORT *player_error);

STATUS PlayerGetType(PLAYER_CLASS *player_object,
                     PLAYER_TYPE *type);

STATUS PlayerGetSpeed(PLAYER_CLASS *player_object,
                      PLAYER_SESSION_CLASS *session_object,
                      SHORT *speed_num, USHORT *speed_den);

STATUS PlayerGetStreamStatus(PLAYER_CLASS *player_object,
                             PLAYER_SESSION_CLASS *session_object,
                             PLAYER_STREAM_STATUS *stream_status);

STATUS PlayerRegisterCallback(PLAYER_CLASS *player_object, 
                                 PL_CLIENT_CALLBACK_FUNC nCallbackfn);

STATUS PlayerUnRegisterCallback(PLAYER_CLASS *player_object);


USHORT PlayerNotifyPositionToVerifier(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      ULONG xconnection,
                                      ULONG position,
                                      int speed);

STATUS PLAYER_FindSessionByXConnection(ULONG xconnection,
                                      PLAYER_CLASS **player_object,
                                      PLAYER_SESSION_CLASS **session_object);

STATUS PLAYER_FindSessionByStreamOperation(PLAYER_STREAM_OPERATION stream_op,
                                           PLAYER_CLASS **player_object,
                                           PLAYER_SESSION_CLASS **session_object);

STATUS PlayerGetInterfaceStatus(void);

STATUS PLAYER_GetParameter(PLAYER_CLASS *player_object,
                           PLAYER_SESSION_CLASS *session_object,
                           PLAYER_PRIV_PARAMETER_TYPE player_param_type,
                           void *payload);

STATUS PLAYER_PostGenericMsgPlayerTask(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                       ULONG event,
                                       STATUS ret_status);

void PlayerSubtitleControl(PLAYER_CLASS *player_object,
                           PLAYER_SESSION_CLASS *session_object,
                           PLAYER_SUBTITLE_CONTROL sub_control);

STATUS GetPlayerObjectFromType(PLAYER_TYPE type, PLAYER_CLASS **object);

void HandlePlayerSessionCreationFailure(PLAYER_CLASS *player_object,
                                                PLAYER_SESSION_CLASS *session_object,
                                                USHORT player_error_code);
/*******************************************************************************
 *  Function Name : PlayerReportLastErrorToDiag
 *  Description   : Reports the player errors for error diagnostic record.
 *
 *  Parameters    : Input:  USHORT error
 *
 *  Returns       :
 ******************************************************************************/
void PlayerReportLastErrorToDiag(USHORT error);

void ReportVODServerErrorToDiag(USHORT error);
void ReportSRMServerErrorToDiag(USHORT error);
void ReportHTTPServerErrorToDiag(USHORT error);

BOOLEAN Util_IsTimedOut(ULONG start_ticks, ULONG total_ticks);

void UpdatePlayerInfotoAMS( PLAYER_STREAM_STATUS  mode, ULONG   xconn);

/* CQ899404 */
STATUS GetStbMacAddress(UBYTE *stb_mac_address, MAC_ADDRESS_FORMAT format);

/* ULive01284910 */
BOOLEAN IsSameSpeedInSameState(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, SHORT speed_numerator);
void PostSetSpeedSuccess(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);

/* ULive01725143 */
/*******************************************************************************
 *  Function Name : IsPASError
 *  Description   : Returns TRUE if player_error_code is PAS related
 *
 *  Parameters    : Input:  USHORT player_error_code
 *
 *  Returns       : TRUE/FALSE
 ******************************************************************************/
BOOLEAN IsPASError(USHORT player_error_code);

/*******************************************************************************
 *  Function Name : ReportPASErrorToDiag
 *  Description   : Reports PAS error to diagnostic for application to read
 *
 *  Parameters    : Input:  USHORT error
 *
 *  Returns       : None
 ******************************************************************************/
void ReportPASErrorToDiag(USHORT error);


#endif /* !PLAY_H */

