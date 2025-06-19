/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for Media Module                   *
*  File Name           :  appmedia.h                                          *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for Media Module.                        *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#ifndef _APPMEDIA_H_
#define _APPMEDIA_H_

typedef struct
{
    PLAYER_TYPE player_type;
    ULONG player_handle;
    ULONG session_handle;
    ULONG start_pos;
    ULONG stop_pos;
    ULONG position;
    SHORT speed_num;
    USHORT speed_den;
}
MEDIA_PLAYER_DATA;

/*Function Prototypes*/

/*****************************************************************************
* Function Name :   ENGAPIMediaCreatePlayer
* Description   :   Creates the Media player
*
* Parameters    :   _in_out_ MEDIA_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaCreatePlayer(_out_ MEDIA_PLAYER_DATA *data);

/*****************************************************************************
* Function Name :   ENGAPIMediaDestroyPlayer
* Description   :   Destroys the Media player
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaDestroyPlayer(_in_ MEDIA_PLAYER_DATA *data);

/*****************************************************************************
* Function Name :   ENGAPIMediaDestroyPlayerSession
* Description   :   Destroys the Media session
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA*data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaDestroyPlayerSession(_in_ MEDIA_PLAYER_DATA*data);

/*****************************************************************************
* Function Name :   ENGAPIMediaSetPlayerSessionParameter
* Description   :   Sets Player session parameter with CORE.
*
* Parameters    :   _in_ ULONG player_handle,
*                   _in_ ULONG session_handle,
*                   _in_ PLAYER_PARAMETER_TYPE parameter_type,
*                   _in_ PLAYER_PARAMETER *parameter
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaSetPlayerSessionParameter(_in_ ULONG player_handle, _in_ ULONG session_handle,
                                            _in_ PLAYER_PARAMETER_TYPE parameter_type,
                                            _in_ PLAYER_PARAMETER *parameter);

/*****************************************************************************
* Function Name :   ENGAPIMediaStartPlay
* Description   :   Starts playing from the Media server
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA *data,
*                   _in_ UBYTE *contentLocation,_in_ ULONG start_position,
*                   _in_ ULONG stop_position
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaStartPlay(_in_ MEDIA_PLAYER_DATA *data, _in_ UBYTE *contentLocation,
    _in_ USHORT contentLocation_len, _in_ EVENT_REF *args_event_ref, 
    _in_ ULONG start_position,_in_ ULONG stop_position);

/*****************************************************************************
* Function Name :   ENGAPIMediaStopPlay
* Description   :   Stops playback
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA*data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaStopPlay(_in_ MEDIA_PLAYER_DATA*data);

/*****************************************************************************
* Function Name :   ENGAPIMediaSetPosition
* Description   :   Sets the position in the stream to play from
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA *data,_in_ UBYTE whence
*                   _in_ ULONG offset
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaSetPosition(_in_ MEDIA_PLAYER_DATA*data,_in_ UBYTE  whence,_in_ ULONG offset);

/*****************************************************************************
* Function Name :   ENGAPIMediaSetSpeed
* Description   :   Sets the speed at which the stream should be played
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA *data,_in_ ULONG pos
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaSetSpeed(_in_ MEDIA_PLAYER_DATA*data,_in_ ULONG pos);

/*****************************************************************************
* Function Name :   ENGAPIMediaGetPosition
* Description   :   Gets the current stream position
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA*data,_in_ ULONG *pos_in_ms
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaGetPosition(_in_ MEDIA_PLAYER_DATA*data,_out_ ULONG *pos_in_ms);
/*****************************************************************************
* Function Name :   ENGAPIMediaGetDuration
* Description   :   Gets the current stream duration
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA*data,_in_ ULONG *dur_in_ms
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaGetDuration(_in_ MEDIA_PLAYER_DATA *data,_out_ ULONG *dur_in_ms);

/*****************************************************************************
* Function Name :   ENGAPIMediaGetSpeed
* Description   :   Gets the stream speed
*
* Parameters    :   _in_out_ MEDIA_PLAYER_DATA*data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaGetSpeed(_in_out_ MEDIA_PLAYER_DATA*data);

/*****************************************************************************
* Function Name :   ENGAPIMediaGetPlayerStreamStatus
* Description   :   Gets the status of stream
*
* Parameters    :   _in_ MEDIA_PLAYER_DATA*data,
*                   _out_ PLAYER_STREAM_STATUS *stream_status
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaGetPlayerStreamStatus(_in_ MEDIA_PLAYER_DATA*data,
                                        _out_ PLAYER_STREAM_STATUS *stream_status);

/*****************************************************************************
* Function Name :   ENGAPIMediaCreatePlayerSessionEx
* Description   :   Creates Player Session
*
* Parameters    :   _in_ ULONG player_handle, _out_ ULONG *session_handle
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaCreatePlayerSessionEx(_in_ ULONG player_handle, _out_ ULONG *session_handle);

/*****************************************************************************
* Function Name :   ENGAPIMediaStartPlayerSession
* Description   :   Starts player session
*
* Parameters    :   _in_ ULONG player_handle, _in_  ULONG session_handle
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIMediaStartPlayerSession(_in_ ULONG player_handle, _in_  ULONG session_handle);

/*****************************************************************************
* Function Name :   ENGAPIMediaGetErrorGroupCode
* Description   :   function is used to get the error group code from the 
						reported error. 
*
* Parameters    :   IN -  error_code
*               :   OUT - group_code 
* Changes       :
* Returns       :   status 
*
*****************************************************************************/
STATUS ENGAPIMediaGetErrorGroupCode(_in_ USHORT error_code,_out_ USHORT* group_code);

#endif /* _APPMEDIA_H_ */
