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
*  File Name           :  playerbase.h
*  Author              :  pxshu
*
*  Description         :  Header file of playerbase.c
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/


#ifndef PLAYER_BASE_H
#define PLAYER_BASE_H

#if (defined FEATURE_CABLE_VOD || defined FEATURE_IP_VOD || defined FEATURE_IP_HTTP_TS_PLAYBACK || defined FEATURE_NONTS_PLAYBACK)

/* Player plugin types */
typedef enum
{
    PLAYER_BASE_PLUGIN_TYPE_NONE = 0,
    PLAYER_BASE_PLUGIN_TYPE_HTTP_PLAYER,
    PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER,
    PLAYER_BASE_PLUGIN_TYPE_LAST
} PLAYER_BASE_PLUGIN_TYPE;

/* Event handlers for certain event */
typedef STATUS ( *fpHandlePlayerPluginEvents)( void *p_payload );

/* Event handler pairs */
typedef struct _PLAYER_PLUGIN_EVENT_HANDLER_
{
    ULONG event;
    STATUS ( *fpHandlePlayerPluginEvents)( void *p_payload );
} PLAYER_PLUGIN_EVENT_HANDLER;

/* End of event handler list */
#define     EV_PLAYER_PLUGIN_END        (0xFFFFFFFF)

/**************************************************************************************
 *   Function: PLAYERBASE_RegisterEventHandlerSet
 *
 *   Description: Register a set of event handler to player base.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      PLAYER_BASE_PLUGIN_TYPE         : IN player plugin type.
 *      PLAYER_PLUGIN_EVENT_HANDLER*    : IN event handler set for that type of plugin.
 *
 ***************************************************************************************/
STATUS PLAYERBASE_RegisterEventHandlerSet(
    PLAYER_BASE_PLUGIN_TYPE player_plugin_type,
    PLAYER_PLUGIN_EVENT_HANDLER *p_event_handler_array );

/**************************************************************************************
 *   Function: PLAYERBASE_RegisterPlayerInstanceHandleForPluginType
 *
 *   Description: Register a player instance handle for a type of plugin. Only 1 player
 *                 instance is allowed to be registered for a certain plugin type
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      PLAYER_BASE_PLUGIN_TYPE         : IN player plugin type.
 *      ULONG                           : IN player instance handle.
 *
 ***************************************************************************************/
STATUS PLAYERBASE_RegisterPlayerInstanceHandleForPluginType(
    PLAYER_BASE_PLUGIN_TYPE player_plugin_type,
    ULONG new_player_instance_handle );

/**************************************************************************************
 *   Function: PLAYERBASE_EventHandler
 *
 *   Description: Entrance of event handler for all plugin events. Register this
 *                 function to appstate.c only.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      void*                           : IN event payload.
 *      ULONG                           : IN event.
 *
 ***************************************************************************************/
STATUS PLAYERBASE_EventHandler(
    ULONG event,
    void *p_payload );

/**************************************************************************************
 *   Function: PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed
 *
 *   Description: convert fractional speeds to integer speeds.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      SHORT                           : IN numerator.
 *      USHORT                          : IN denominator.
 *      LONG*                           : OUT integer speed
 *
 ***************************************************************************************/
STATUS PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed(
    SHORT numerator,
    USHORT denominator,
    LONG *p_speed );

/**************************************************************************************
 *   Function: PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed
 *
 *   Description: convert integer speeds to fractional speeds.
 *
 *   Returns:
 *     STATUS - OK if sucessful, ERROR otherwise.                      .
 *
 *   Parameters:
 *      SHORT*                          : OUT numerator.
 *      USHORT*                         : OUT denominator.
 *      LONG                            : IN integer speed
 *
 ***************************************************************************************/
STATUS PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
    SHORT *p_numerator,
    USHORT *p_denominator,
    LONG speed );

/**************************************************************************************
 *   Function: PLAYERBASE_InformErrorsToMP
 *
 *   Description: Inform errors happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_ERR_REASON          : IN error reason.
 *      MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE      : IN remote error reasons. only for network errors
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformErrorsToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_ERR_REASON error_reason,
    MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE remote_play_error_type );

/**************************************************************************************
 *   Function: PLAYERBASE_InformErrorStringToMP
 *
 *   Description: Inform errors and error code string happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_ERR_REASON          : IN error reason.
 *      MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE      : IN remote error reasons. only for network errors
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformErrorStringToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_ERR_REASON error_reason,
    char*   error_string,
    MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE remote_play_error_type);

/**************************************************************************************
 *   Function: PLAYERBASE_InformErrorStringWithMetadataInfoToMP
 *
 *   Description: Inform errors and error code string along with http response code
 *                happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE            : IN player instance handle.
 *      MEDIAPLAYER_ERROR_REASON_DATA         : IN player error metadata info.
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformErrorStringWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_ERROR_REASON_DATA *error_metadata_info);

/**************************************************************************************
 *   Function: PLAYERBASE_InformStatusChangesToMP
 *
 *   Description: Inform playback status changes happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise                      .
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_STATE               : IN new playback status.
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformStatusChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE new_state );

/**************************************************************************************
 *   Function: PLAYERBASE_InformPlayStartWithMetadataInfoToMP
 *
 *   Description: Inform playback start changes happened in plugins to mediaplayer with
 *                extra metadata information i.e. 1)Current bitrate, 2)FirstFrameRenderTime
 *                and 3)how much time taken from play initiate to first frame present.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise
 *
 *   Parameters:
 *     MEDIAPLAYER_SESSION_HANDLE          : IN player instance handle.
 *     MEDIAPLAYER_STATE_PLAY_START_DATA   : IN extra metadata info for PLAY_START_DATA.
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformPlayStartWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_PLAY_START_DATA *play_start_data );

/**************************************************************************************
 *   Function: PLAYERBASE_InformPlayStopWithMetadataInfoToMP
 *
 *   Description: Inform playback stop changes happened in plugins to mediaplayer with
 *                extra metadata information i.e. last playback position while stopping
 *                the playback.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise
 *
 *   Parameters:
 *     MEDIAPLAYER_SESSION_HANDLE         : IN player instance handle.
 *     MEDIAPLAYER_STATE_PLAY_STOP_DATA   : IN extra metadata info for PLAY_STOP_DATA.
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformPlayStopWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_PLAY_STOP_DATA *play_stop_data );

/**************************************************************************************
 *   Function: PLAYERBASE_InformPauseWithMetadataInfoToMP
 *
 *   Description: Inform playback pause changes happened in plugins to mediaplayer with
 *                extra metadata information i.e. last playback position while pausing
 *                the playback.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise
 *
 *   Parameters:
 *     MEDIAPLAYER_SESSION_HANDLE          : IN player instance handle.
 *     MEDIAPLAYER_STATE_PLAY_PAUSE_DATA   : IN extra metadata info for PLAY_PAUSE_DATA.
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformPauseWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_PLAY_PAUSE_DATA *play_pause_data );

/**************************************************************************************
 *   Function: PLAYERBASE_InformPositionChangesToMP
 *
 *   Description: Inform playback position changes happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_POSITION            : IN position type(BOF, EOF, CURRENT).
 *      LONG                            : IN new position
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformPositionChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_POSITION new_position_offset,
    LONG new_position );

/**************************************************************************************
 *   Function: PLAYERBASE_InformPositionChangesWithMetadataInfoToMP
 *
 *   Description: Inform playback position changes happened in plugins to mediaplayer
 *                with extra metadata info i.e. current bitrate while position change
 *                happens in forward/reverse direction.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE              : IN player instance handle.
 *      MEDIAPLAYER_POSITION                    : IN position type(BOF, EOF, CURRENT).
 *      LONG                                    : IN new position.
 *      MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE : IN position change direction
 *      MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO : IN Current bitrate info during
 *                                                      position change.
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformPositionChangesWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_POSITION new_position_offset,
    LONG new_position,
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE pos_chng_direction,
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO *extra_pos_chng_info );

/**************************************************************************************
 *   Function: PLAYERBASE_InformSpeedChangesToMP
 *
 *   Description: Inform playback speed changes happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      LONG                            : IN new speed
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformSpeedChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    LONG new_speed );

/**************************************************************************************
 *   Function: PLAYERBASE_InformADStartedToMP
 *
 *   Description: Inform AD playback started in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_NOTIFY_AD_STARTED_DATA   : IN AdStartedInfo
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformADStartedToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_NOTIFY_AD_STARTED_DATA *ad_start_info );

/**************************************************************************************
 *   Function: PLAYERBASE_InformNetworkStatusChangesToMP
 *
 *   Description: Inform network status changes happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      BOOLEAN                         : IN connection status: TRUE means connected
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformNetworkStatusChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    BOOLEAN is_connected );

/**************************************************************************************
 *   Function: PLAYERBASE_InformStreamStateToMP
 *
 *   Description: Inform stream status changes happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      PLAYER_STREAM_STATUS            : IN new stream status
 *
 ***************************************************************************************/
STATUS PLAYERBASE_InformStreamStateToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    PLAYER_STREAM_STATUS play_state_from_core );


/**************************************************************************************
 *   Function: PLAYERBASE_InformVideoProfileChangesToMP
 *
 *   Description: Inform video profile changes happened in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA * : IN new video profile
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformVideoProfileChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA* new_video_profile);


/**************************************************************************************
 *   Function: PLAYERBASE_InformABRAssetInfoToMP
 *
 *   Description: Inform ABR asset info in plugins to mediaplayer.
 *
 *   Returns:
 *     BOOLEAN - TRUE if consumed by mediaplayer. FALSE otherwise.
 *
 *   Parameters:
 *      MEDIAPLAYER_SESSION_HANDLE      : IN player instance handle.
 *      MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA * : IN ABR asset info
 *
 ***************************************************************************************/
BOOLEAN PLAYERBASE_InformABRAssetInfoToMP(
        MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
        MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA *abr_asset_info );

#endif /* PLAYER_BASE_H */
#endif

