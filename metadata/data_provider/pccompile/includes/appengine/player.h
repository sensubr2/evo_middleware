/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  App Engine
*  Task/Module Name    :  Player Interface
*  File Name           :  player.h
*  Author              :  Manmohan D
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef PLAYER_H
#define PLAYER_H

#include "apierror.h"
#include "mediaplayer.h"

#define PLAYER_INSTANCE_INVALID (NULL)

typedef enum _APP_PLAYER_STATE
{
    APP_PLAYER_STATE_PLAYING,
    APP_PLAYER_STATE_PAUSED,
    APP_PLAYER_STATE_CONNECTING,
    APP_PLAYER_STATE_BUFFERING,
    APP_PLAYER_STATE_FINISHED,
    APP_PLAYER_STATE_BEGINNING,
    APP_PLAYER_STATE_STOPPED,
    APP_PLAYER_STATE_ERROR

} APP_PLAYER_STATE;

typedef enum _PLAYER_UPDATE
{
    PLAYER_UPDATE_STATE_CHANGE = 0,
    PLAYER_UPDATE_SPEED_CHANGE,
    PLAYER_UPDATE_POS_CHANGE,
    PLAYER_UPDATE_MAX

} PLAYER_UPDATE;

typedef enum _SEEK_POS
{
    SEEK_POS_SET = 0,
    SEEK_POS_CUR,
    SEEK_POS_END
} SEEK_POS;

typedef enum _PLAYER_SOURCE_TYPE
{
    PLAYER_SOURCE_TYPE_URL,
    PLAYER_SOURCE_TYPE_MAX
} PLAYER_SOURCE_TYPE;

typedef struct _SOURCE_DATA
{
    PLAYER_SOURCE_TYPE type;
    union
    {
        UBYTE *url;
    } data;
}
SOURCE_DATA;

typedef void (*PLAYER_CALLBACK)(void* user_data, PLAYER_UPDATE player_update);

typedef void* PLAYER_INSTANCE;

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerCreateInstance
* Description   :   Creates an Instance
*
* Parameters    :   _in_ void* user_data
                :   _in_ PLAYER_CALLBACK clbk
* Changes       :
* Returns       :   PLAYER_INSTANCE
*
*****************************************************************************/
PLAYER_INSTANCE ENGAPIPlayerCreateInstance(_in_ void *user_data, _in_ PLAYER_CALLBACK clbk);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerPlay
* Description   :   Start the playback of the a/v stream
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
                :   _in_ SHORT speed_num
                :   _in_ SHORT speed_den
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerPlay(_in_ PLAYER_INSTANCE player_instance, _in_ SHORT speed_num, _in_ USHORT speed_den);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerStop
* Description   :   Stops the playback of the a/v stream
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerStop(_in_ PLAYER_INSTANCE instance);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerSeek
* Description   :   Seeks to new position in the a/v stream
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
                :   _in_ ULONG position
                :   _in_ SEEK_POS seek_pos
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerSeek(_in_ PLAYER_INSTANCE player_instance, _in_ ULONG position, _in_ SEEK_POS seek_pos );

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerDestroy
* Description   :   Destroys the player
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void ENGAPIPlayerDestroy(_in_ PLAYER_INSTANCE instance);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetUserData
* Description   :   Get the user_data from player_instance
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
* Changes       :
* Returns       :   void*
*
*****************************************************************************/
void* ENGAPIPlayerGetUserData(_in_ PLAYER_INSTANCE player_instance);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetState
* Description   :   Gets the player state
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
* Changes       :
* Returns       :   PLAYER_STATE
*
*****************************************************************************/
APP_PLAYER_STATE ENGAPIPlayerGetState(_in_ PLAYER_INSTANCE instance);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetError
* Description   :   Gets the player state
*
* Parameters    :   _in_ PLAYER_INSTANCE instance
* Changes       :
* Returns       :   Error
*
*****************************************************************************/
USHORT ENGAPIPlayerGetError(_in_ PLAYER_INSTANCE instance);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerSetSource
* Description   :   Sets the source of the a/v content to be played
*
* Parameters    :   _in_ PLAYER_INSTANCE player_instance
                :   _in_ SOURCE_DATA source_data
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerSetSource(_in_ PLAYER_INSTANCE player_instance, _in_ SOURCE_DATA* source_data);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetSpeed
* Description   :   Gets the current playback speed
*
* Parameters    :   _in_ PLAYER_INSTANCE player_instance
*                   _out_ SHORT numerator of speed value
*                   _out_ USHORT denominator of speed value
* Changes       :
* Returns       :   PLAYER_SPEED
*
*****************************************************************************/
STATUS ENGAPIPlayerGetSpeed(_in_ PLAYER_INSTANCE player_instance, _out_ SHORT *num, _out_ USHORT *den);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetPosition
* Description   :   Gets the current position of playback
*
* Parameters    :   _in_ void* user_data
                :   _out_ ULONG positon in milliseconds
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerGetPosition(_in_ PLAYER_INSTANCE player_instance, _out_ ULONG* position);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerGetDuration
* Description   :   Gets the duration of a/v content in milliseconds
*
* Parameters    :   _in_ PLAYER_INSTANCE player_instance
                :   _out_ ULONG duration in milliseconds
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerGetDuration(_in_ PLAYER_INSTANCE player_instance, _out_ ULONG* duration);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerSetSessionParameter
* Description   :   Sets the player session parameters
*
* Parameters    :   _in_ PLAYER_INSTANCE player_instance
*               :   _in_ PLAYER_PARAMETER_TYPE parameter type
*               :   _in_ PLAYER_PARAMETER parameter value
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerSetSessionParameter(_in_ PLAYER_INSTANCE player_instance, _in_ PLAYER_PARAMETER_TYPE param_type, _in_ PLAYER_PARAMETER *param);

/*****************************************************************************
*
* Function Name :   ENGAPIPlayerClearSessionParameter
* Description   :   Clears the player session parameters
*
* Parameters    :   _in_ PLAYER_INSTANCE player_instance
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIPlayerClearSessionParameter(_in_ PLAYER_INSTANCE player_instance);

/*****************************************************************************
*
* Function Name :   PLAYER_EventHandler
* Description   :   Handles the internal events
*
* Parameters    :   _in_ ULONG event
                :   _in_ void* payload
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYER_EventHandler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   PLAYER_HandleStreamStopped
* Description   :   Handles the stream stopped notification
*
* Parameters    :   void
* Changes       :
* Returns       :   void
*
*****************************************************************************/
void PLAYER_HandleStreamStopped(void);

/*****************************************************************************
*
* Function Name :   ENGAPIRegisterPlayercallback
* Description   :   Handles the stream stopped notification
*
* Parameters    :   _in_ PLAYER_INSTANCE player_instance
                :   _in_ PLAYER_CALLBACK clbk
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS ENGAPIRegisterPlayercallback(_in_ PLAYER_INSTANCE player_instance, _in_ PLAYER_CALLBACK clbk);

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_Play
* Description   :   Start the playback of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE: MP handle
                :   _in_ MEDIAPLAYER_START_PARAM: Start playback parameters
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_Play(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
    MEDIAPLAYER_START_PARAM *p_http_player_start_params );

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_Stop
* Description   :   Stop the playback of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE MP handle
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_Stop(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle );

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_SetSpeed
* Description   :   Set speed of the playback of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE MP handle
                :   _in_ ULONG speed_num
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_SetSpeed(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
    ULONG new_speed );

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_GetSpeed
* Description   :   Get the playback speed of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE instance
                :   _in_ LONG* speed_num
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_GetSpeed(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
    LONG *p_http_player_speed );

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_SetPosition
* Description   :   Set the playback position of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE MP handle
                :   _in_ UBYTE position_whence
                :   _in_ ULONG position_offset
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_SetPosition(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
    UBYTE http_player_pos_whence,
    ULONG http_player_pos_offset );

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_GetPosition
* Description   :   Get the playback position of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE MP handle
                :   _in_ ULONG* current_playback_position
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_GetPosition(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
    ULONG *p_http_player_position );

/*****************************************************************************
*
* Function Name :   PLAYERHTTP_GetDuration
* Description   :   Get the asset duration of the a/v stream from MediaPlayer
*
* Parameters    :   _in_ MEDIAPLAYER_SESSION_HANDLE MP handle
                :   _in_ ULONG* asset_duration
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS PLAYERHTTP_GetDuration(
    MEDIAPLAYER_SESSION_HANDLE http_player_MP_handle,
    ULONG *p_http_asset_duration );

#endif /* !PLAYER_H */

