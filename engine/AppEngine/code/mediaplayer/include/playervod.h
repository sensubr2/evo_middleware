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
*  Task/Module Name    :  SCTV NGB-H
*  File Name           :  playervod.h
*  Author              :  pxshu
*
*  Description         :  Header file of playervod.c
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef PLAYER_VOD_H
#define PLAYER_VOD_H

#if ( defined FEATURE_CABLE_VOD || defined FEATURE_IP_VOD )

/**************************************************************************************
 *   Function: PLAYERVOD_Play
 *
 *   Description: Initiate a playback request.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE  : IN player_handle for error reportings.
 *      MEDIAPLAYER_START_PARAM*    : IN Parameters for new playback.
 *
 ***************************************************************************************/
STATUS PLAYERVOD_Play(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    MEDIAPLAYER_START_PARAM *p_vod_player_start_params );

/**************************************************************************************
 *   Function: PLAYERVOD_Stop
 *
 *   Description: Stop a playback.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE  : IN player_handle for error reportings.
 *
 ***************************************************************************************/
STATUS PLAYERVOD_Stop(
    MEDIAPLAYER_SESSION_HANDLE player_instance );

/**************************************************************************************
 *   Function: PLAYERVOD_SetSpeed
 *
 *   Description: Set speed for current playback session.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE  : IN player_handle for error reportings.
 *      ULONG                       : IN new speed
 *
 ***************************************************************************************/
STATUS PLAYERVOD_SetSpeed(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    ULONG new_speed );

/**************************************************************************************
 *   Function: PLAYERVOD_GetSpeed
 *
 *   Description: Get speed for current playback session.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE  : IN player_handle for error reportings.
 *      LONG*                       : OUT current playback speed
 *
 ***************************************************************************************/
STATUS PLAYERVOD_GetSpeed(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    LONG *p_vod_player_speed );

/**************************************************************************************
 *   Function: PLAYERVOD_SetPosition
 *
 *   Description: Seek to certain position for current playback session.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE  : IN player_handle for error reportings.
 *      UBYTE                       : IN seek type
 *      ULONG                       : IN new position to start playback
 *
 ***************************************************************************************/
STATUS PLAYERVOD_SetPosition(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    UBYTE vod_player_pos_whence,
    ULONG vod_player_pos_offset );

/**************************************************************************************
 *   Function: PLAYERVOD_GetPosition
 *
 *   Description: Get certain playback position
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE  : IN player_handle for error reportings.
 *      ULONG*                      : OUT current playback position
 *
 ***************************************************************************************/
STATUS PLAYERVOD_GetPosition(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    ULONG *p_vod_player_position );

/**************************************************************************************
 *   Function: PLAYERVOD_NotifyEventsToPlugin
 *
 *   Description: Notify events to MediaPlayer
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_NOTIFY_PAYLOAD* : IN notification message body.
 *
 ***************************************************************************************/
BOOLEAN PLAYERVOD_NotifyEventsToPlugin( MEDIAPLAYER_NOTIFY_PAYLOAD *p_payload );

#endif
#endif

