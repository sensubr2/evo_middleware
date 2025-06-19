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
*  File Name           :  playerbase.c
*  Author              :  pxshu
*
*  Description         :  Implementations of commonly purposed functions for
*                          plugins of mediaplayer.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include <stdlib.h>
#include <stdio.h>

#include "type.h"
#include "device.h"
#if (defined FEATURE_CABLE_VOD || defined FEATURE_IP_VOD || defined FEATURE_IP_HTTP_TS_PLAYBACK || defined FEATURE_NONTS_PLAYBACK)
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

/* API includes */
#include "hditype.h"
#include "apitype.h"
#include "apievent.h"
#include "apiplay.h"
#include "apierror.h"
#include "appbase.h"
#include "api_vod.h"
#include "apicontext.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"

/* AppEngine includes */
#include "mediaplayer.h"
#include "playerbase.h"
#include "cfg.h"
#include "memcfg.h"
#include "dvbsim.h"

#include "memcfg.h"
#include "appeng_mutex.h"

/* For Logger */
#include "applog.h"

#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

#define PLAYER_BASE_MAX_CLIENTS ( EPGE_MAX_NUMBER_OF_CONTEXTS )

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_PLAYER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Internal data structures */

/* Definition of handler set for plugins */
typedef struct _PLAYER_BASE_EVENT_HANDLER_SET_LIST_
{
    ULONG player_instance_handle;                       /* player instance handler for plugin */
    PLAYER_BASE_PLUGIN_TYPE player_plugin_type;         /* plugin type */
    PLAYER_PLUGIN_EVENT_HANDLER *event_handler_array;   /* event handler list */
} PLAYER_BASE_PLUGIN_INFO;

/* plugin info array, containing handler sets */
static PLAYER_BASE_PLUGIN_INFO f_player_plugin_info[ PLAYER_BASE_MAX_CLIENTS ];

static PLAYER_BASE_PLUGIN_INFO *FindPluginInfoByType( PLAYER_BASE_PLUGIN_TYPE player_plugin_type );
static PLAYER_BASE_PLUGIN_INFO *FindPluginInfoByPlayerInstanceHandle( ULONG player_instance_handle );
static ULONG ExtractPlayerInstanceHandleFromMessagePayload( ULONG message_type, void *p_payload );
static STATUS HandleEvent( PLAYER_BASE_PLUGIN_INFO *p_player_plugin_instance, ULONG event, void *p_payload );

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
static void InitNotifyPayloadHeader( MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle, MEDIAPLAYER_NOTIFY_PAYLOAD *p_notify_payload );
#endif

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT

/* Inform errors to MediaPlayer */
BOOLEAN PLAYERBASE_InformErrorsToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_ERR_REASON error_reason,
    MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE remote_play_error_type )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        error_reason;
    notify_payload.event_payload.state_change_data.failure_reason_data.remote_error_type =
        remote_play_error_type;

    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform errors along with error code string to MediaPlayer */
BOOLEAN PLAYERBASE_InformErrorStringToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_ERR_REASON error_reason,
    char*   error_string,
    MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE remote_play_error_type )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        error_reason;
    strncpy((char *)notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason_str,(char *)error_string,strlen(error_string));
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason_str[strlen(error_string)] = '\0';
    notify_payload.event_payload.state_change_data.failure_reason_data.remote_error_type =
        remote_play_error_type;

    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform errors along with error code string and corresponding http response code to MediaPlayer */
BOOLEAN PLAYERBASE_InformErrorStringWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_ERROR_REASON_DATA *error_metadata_info )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload = {0};

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ERROR;
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s(&(notify_payload.event_payload.state_change_data.failure_reason_data), sizeof(MEDIAPLAYER_ERROR_REASON_DATA), error_metadata_info, sizeof(MEDIAPLAYER_ERROR_REASON_DATA));
#else
    memcpy(&(notify_payload.event_payload.state_change_data.failure_reason_data), error_metadata_info, sizeof(MEDIAPLAYER_ERROR_REASON_DATA));
#endif
    return MEDIAPLAYER_Notify( &notify_payload );
}


/* Inform playback status changes to MediaPlayer */
BOOLEAN PLAYERBASE_InformStatusChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE new_state )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = new_state;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        MEDIAPLAYER_ERR_REASON_NONE;

    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform Playback Start With Extra metadata Info to MediaPlayer */
BOOLEAN PLAYERBASE_InformPlayStartWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_PLAY_START_DATA *play_start_data )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload = {0};

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_VIDEO_COMPONENT_PRESENTED;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        MEDIAPLAYER_ERR_REASON_NONE;
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s(&(notify_payload.event_payload.state_change_data.extra_info.play_start_data), sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA), play_start_data, sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA));
#else
    memcpy(&(notify_payload.event_payload.state_change_data.extra_info.play_start_data), play_start_data, sizeof(MEDIAPLAYER_STATE_PLAY_START_DATA));
#endif
    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform Playback Stop With Extra metadata Info to MediaPlayer */
BOOLEAN PLAYERBASE_InformPlayStopWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_PLAY_STOP_DATA *play_stop_data )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload = {0};

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STOPPED;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        MEDIAPLAYER_ERR_REASON_NONE;
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s(&(notify_payload.event_payload.state_change_data.extra_info.play_stop_data), sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA), play_stop_data, sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA));
#else
    memcpy(&(notify_payload.event_payload.state_change_data.extra_info.play_stop_data), play_stop_data, sizeof(MEDIAPLAYER_STATE_PLAY_STOP_DATA));
#endif
    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform Playback Pause With Extra metadata Info to MediaPlayer */
BOOLEAN PLAYERBASE_InformPauseWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_PLAY_PAUSE_DATA *play_pause_data )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload = {0};

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PAUSE;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        MEDIAPLAYER_ERR_REASON_NONE;
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s(&(notify_payload.event_payload.state_change_data.extra_info.play_pause_data), sizeof(MEDIAPLAYER_STATE_PLAY_PAUSE_DATA), play_pause_data, sizeof(MEDIAPLAYER_STATE_PLAY_PAUSE_DATA));
#else
    memcpy(&(notify_payload.event_payload.state_change_data.extra_info.play_pause_data), play_pause_data, sizeof(MEDIAPLAYER_STATE_PLAY_PAUSE_DATA));
#endif
    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform current playback position events to MediaPlayer, including BOF/EOF reached events */
BOOLEAN PLAYERBASE_InformPositionChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_POSITION new_position_offset,
    LONG new_position )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE;
    notify_payload.event_payload.position_change_data.position_offset = new_position_offset;
    notify_payload.event_payload.position_change_data.position = new_position;

    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform current playback position events to MediaPlayer, including BOF/EOF reached events */
BOOLEAN PLAYERBASE_InformPositionChangesWithMetadataInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_POSITION new_position_offset,
    LONG new_position,
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_TYPE        pos_chng_direction,
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO *extra_pos_chng_info)
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload = {0};

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE;
    notify_payload.event_payload.position_change_data.position_offset = new_position_offset;
    notify_payload.event_payload.position_change_data.position = new_position;
    notify_payload.event_payload.position_change_data.position_chng_type = pos_chng_direction;
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s(&(notify_payload.event_payload.position_change_data.position_chng_extra_info), sizeof(MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO), extra_pos_chng_info, sizeof(MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO));
#else
    memcpy(&(notify_payload.event_payload.position_change_data.position_chng_extra_info), extra_pos_chng_info, sizeof(MEDIAPLAYER_NOTIFY_POSITION_CHANGE_EXTRA_INFO));
#endif
    return MEDIAPLAYER_Notify( &notify_payload );
}


/* Inform speed changes to MediaPlayer, including PAUSE */
BOOLEAN PLAYERBASE_InformSpeedChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    LONG new_speed )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE;
    notify_payload.event_payload.speed_change_data.speed = new_speed;

    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform ADStarted notification to MediaPlayer */
BOOLEAN PLAYERBASE_InformADStartedToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_NOTIFY_AD_STARTED_DATA *ad_start_info )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_AD_STARTED;
    notify_payload.event_payload.ad_started_data.start_position = ad_start_info->start_position;
    notify_payload.event_payload.ad_started_data.duration = ad_start_info->duration;

    return MEDIAPLAYER_Notify( &notify_payload );
}


/* Inform network connection status changes to MediaPlayer, including network connection resumed/cable unplugged */
BOOLEAN PLAYERBASE_InformNetworkStatusChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    BOOLEAN is_connected )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle,  &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE;
    notify_payload.event_payload.network_status.connected = is_connected;

    return MEDIAPLAYER_Notify( &notify_payload );
}

/* Inform stream status changes to MediaPlayer */
STATUS PLAYERBASE_InformStreamStateToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    PLAYER_STREAM_STATUS play_state_from_core )
{
    STATUS status = OK;

    switch( play_state_from_core )
    {
    case STREAM_PLAY:
    case STREAM_FF:
    case STREAM_REWIND:
        PLAYERBASE_InformStatusChangesToMP(
            plugin_instance_handle,
            MEDIAPLAYER_STATE_PLAY_STARTED );
        break;
    case STREAM_PAUSED:
        PLAYERBASE_InformStatusChangesToMP(
            plugin_instance_handle,
            MEDIAPLAYER_STATE_PAUSE );
        break;
    case STREAM_STOPPED:
        /*  DO NOT notify MEDIAPLAYER_STATE_PLAY_STOPPED on STREAM_STOPPED event.
            PLAY_STOPPED shall be notified only after the player is destroyed, 
            so that Mediaplayer can start the next play request. 
            Otherwise subsequent player creation may fail. */
        #if 0
        PLAYERBASE_InformStatusChangesToMP(
            plugin_instance_handle,
            MEDIAPLAYER_STATE_PLAY_STOPPED );
        #endif
        break;
    case STREAM_REACHED_END:
        PLAYERBASE_InformPositionChangesToMP(
            plugin_instance_handle,
            MEDIAPLAYER_POSITION_EOF,
            0 );
        break;
    case STREAM_REACHED_START:
        PLAYERBASE_InformPositionChangesToMP(
            plugin_instance_handle,
            MEDIAPLAYER_POSITION_BOF,
            0 );
        break;
    case STREAM_ERROR:
        PLAYERBASE_InformErrorsToMP(
            plugin_instance_handle,
            MEDIAPLAYER_ERR_REASON_UNKNOWN,
            0 );
        break;
    case STREAM_REACHED_LIVE_PLAY_POINT: /* N/A for VOD, only for TSTV */
    default:
        status = NOT_OK;
        break;
    }

    return status;
}

/* Inform video profile changes to MediaPlayer */
BOOLEAN PLAYERBASE_InformVideoProfileChangesToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA* new_video_profile )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload;

    InitNotifyPayloadHeader( plugin_instance_handle,  &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_VIDEO_PROFILE_CHANGE;

    memcpy(&(notify_payload.event_payload.video_profile), new_video_profile, sizeof(MEDIAPLAYER_NOTIFY_VIDEO_PROFILE_CHANGE_DATA) );

    return MEDIAPLAYER_Notify( &notify_payload );
}

BOOLEAN PLAYERBASE_InformABRAssetInfoToMP(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA *abr_asset_info )
{
    MEDIAPLAYER_NOTIFY_PAYLOAD notify_payload = {0};

    InitNotifyPayloadHeader( plugin_instance_handle, &notify_payload );

    notify_payload.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
    notify_payload.content_type = notify_payload.content_type;
    notify_payload.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_ABR_ASSET_INFO;
    notify_payload.event_payload.state_change_data.failure_reason_data.failure_reason =
        MEDIAPLAYER_ERR_REASON_NONE;
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s(&(notify_payload.event_payload.state_change_data.extra_info.abr_asset_info), sizeof(MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA), abr_asset_info, sizeof(MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA));
#else
    memcpy(&(notify_payload.event_payload.state_change_data.extra_info.abr_asset_info), abr_asset_info, sizeof(MEDIAPLAYER_STATE_ABR_ASSET_INFO_DATA));
#endif
    return MEDIAPLAYER_Notify( &notify_payload );
}


#endif

/* Register an event handler SET for specified type of plugin */
STATUS PLAYERBASE_RegisterEventHandlerSet(
    PLAYER_BASE_PLUGIN_TYPE player_plugin_type,
    PLAYER_PLUGIN_EVENT_HANDLER *p_event_handler_array )
{
    PLAYER_BASE_PLUGIN_INFO *player_plugin_info = NULL;
    STATUS status = NOT_OK;

    do
    {
        /* Sanity Check */
        if ( player_plugin_type < PLAYER_BASE_PLUGIN_TYPE_NONE ||
             player_plugin_type > PLAYER_BASE_PLUGIN_TYPE_LAST )
        {
            break;
        }

        player_plugin_info = FindPluginInfoByType( player_plugin_type );

        /* Find registered event handler per given event */
        if ( NULL != player_plugin_info )
        {
            player_plugin_info->event_handler_array = p_event_handler_array;
            if (NULL == p_event_handler_array)
            {   /* De-registering the handler, so reset the plugin type too. */
                player_plugin_info->player_plugin_type = PLAYER_BASE_PLUGIN_TYPE_NONE;
            }
            status = OK;
        }
        else
        {
            /* Not found. Register it to an empty slot */
            player_plugin_info = FindPluginInfoByType( PLAYER_BASE_PLUGIN_TYPE_NONE );

            /* Find registered event handler per given event */
            if ( NULL != player_plugin_info )
            {
                player_plugin_info->player_plugin_type = player_plugin_type;
                player_plugin_info->event_handler_array = p_event_handler_array;
                status = OK;
            }
        }
    } while (0);

    return status;
}

/* Register the player instance for specified type of plugin. Only 1 instance is allowed for each type of plugin */
/* Player instance handle itself is enough to distinguish plugin type */
STATUS PLAYERBASE_RegisterPlayerInstanceHandleForPluginType(
    PLAYER_BASE_PLUGIN_TYPE player_plugin_type,
    ULONG new_player_instance_handle )
{
    STATUS status = NOT_OK;
    PLAYER_BASE_PLUGIN_INFO *player_plugin_info = NULL;

    player_plugin_info = FindPluginInfoByType( player_plugin_type );

    if ( NULL != player_plugin_info )
    {
        player_plugin_info->player_instance_handle = new_player_instance_handle;
        status = OK;
    }

    return status;
}

/* Main entrance of event handlers for plugin events */
/* Only register this hook to appstate.c */
STATUS PLAYERBASE_EventHandler( ULONG event, void *p_payload )
{
    ULONG player_instance_handle = 0;
    STATUS status = STATUS_DEFER_DEFAULT;
    PLAYER_BASE_PLUGIN_INFO *player_plugin = NULL;

    MEDIAPLAYER_MODULE_LOCK;

    /* Special cases: Cannot get player instance handler from payload */
    if ( event == EV_VOD_NODE_GROUP_ID_ACQ_STATUS ||
        event == EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS )
    {
        /* Only VOD plugin has to process SGD related messages */
        player_plugin = FindPluginInfoByType( PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER );

        if ((player_plugin == NULL) || (player_plugin->player_instance_handle == INVALID_PLAYER_CLIENT_HANDLE))
        {

            /* Special case: VOD plugin has not been registered. This means, we're in bootup, or
             *  we're not in VOD playback mode:
             *
             * 1. VOD play() will lead to register player instance handle to PLAYERBASE, thus player_plugin->player_instance_handle
             *    will not be NULL, and it will set player_plugin->player_plugin_type to PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER.
             * 2. VOD destroy_player_instance() will reset player_plugin->player_instance_handle to NULL.
             * 3. Before first time VOD play() is called, there would be no player_plugin with member 
             *    player_plugin_type PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER.
             */
             
            /* Let DVBSIM handle this */
            EPGE_DBG(("[PLAYER_BASE] SGD response %08X re-directed to DVBSIM module", event));
            DVBSIM_HandleSGDCompleted();
        }
    }
    else
    {
        /* Extract the player instance handle */
        player_instance_handle =
            ExtractPlayerInstanceHandleFromMessagePayload( event, p_payload );

        player_plugin = FindPluginInfoByPlayerInstanceHandle( player_instance_handle );


    }

    if ( NULL != player_plugin )
    {
        /* Distribute to different handlers */
        status = HandleEvent( player_plugin, event, p_payload );

        EPGE_DBG(("[PLAYER_BASE] event = %08X, status = %d", event, status));
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    return status;

}

/* Convert speed from fractional forms to integer forms */
STATUS PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed( SHORT numerator, USHORT denominator, LONG *p_speed )
{
    STATUS status = OK;

    do
    {
        if ( p_speed == NULL || ( denominator == 0 ) )
        {
            status = NOT_OK;
            break;
        }

        if ( numerator == 0 )
        {
            /* Special case */
            *p_speed = 0;
        }
        else if ( numerator == 1 || numerator == -1 )
        {
            /* [-1000, 1]&[1,1000] */
            *p_speed = ( 1000 / denominator ) * numerator;
        }
        else if ( denominator == 1 )
        {
            /* [-inf, -1001]&[1001, +inf] */
            *p_speed = ( 1000 * numerator );
        }
        else
        {
            /* Not supported format */
            status = NOT_OK;
        }

        EPGE_DBG(("PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed: numerator [%d], denominator [%d], "
            "speed [%ld] ", numerator, denominator, *p_speed));
    } while (0);

    return status;
}

/* Convert speed from integer form to fractional form */
STATUS PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed( SHORT *p_numerator, USHORT *p_denominator, LONG speed )
{
    STATUS status = NOT_OK;

    do
    {
        if ( p_numerator == NULL || p_denominator == NULL )
        {
            break;
        }

        if ( speed == 0 )
        {
            /* numerator equals to 0, denominator equals to 0 */
            *p_denominator = 1;

            *p_numerator = 0;
        }
        else if ( abs( speed ) <= 1000 )
        {
            /* numerator equals to 1, denominator greater than 1 */
            *p_denominator = (USHORT)( 1000 / abs( speed )     );

            *p_numerator = ( speed > 0 )?( 1 ):( -1 );
        }
        else
        {
            /* numerator greater than 1, denominator equals to 1 */
            *p_denominator = 1;

            *p_numerator = ( SHORT )( speed / 1000 );
        }

        status = OK;
        EPGE_DBG(("PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed: speed [%ld], "
            "numerator [%d], denominator [%d]", speed, *p_numerator, *p_denominator));

    } while (0);

    return status;
}

/* Find a plugin info struct by plugin type */
static PLAYER_BASE_PLUGIN_INFO *FindPluginInfoByType(
    PLAYER_BASE_PLUGIN_TYPE player_plugin_type )
{
    UBYTE i = 0;
    PLAYER_BASE_PLUGIN_INFO *plugin = NULL;

    for ( i = 0; i < PLAYER_BASE_MAX_CLIENTS; i++ )
    {
        if ( f_player_plugin_info[i].player_plugin_type == player_plugin_type )
        {
            plugin = &f_player_plugin_info[i];
            break;
        }
    }

    return plugin;
}

/* Find a plugin info struct by player instance handle */
static PLAYER_BASE_PLUGIN_INFO *FindPluginInfoByPlayerInstanceHandle(
    ULONG player_instance_handle )
{
    UBYTE i = 0;
    PLAYER_BASE_PLUGIN_INFO *plugin = NULL;

    for ( i = 0; i < PLAYER_BASE_MAX_CLIENTS; i++ )
    {
        if ( f_player_plugin_info[i].player_instance_handle == player_instance_handle
            && f_player_plugin_info[i].player_plugin_type != PLAYER_BASE_PLUGIN_TYPE_NONE )
        {
            plugin = &f_player_plugin_info[i];
            break;
        }
    }

    return plugin;
}

/* Extract 'player_instance_handle' from payload of EV_PLAYER_xxx series events */
static ULONG ExtractPlayerInstanceHandleFromMessagePayload( ULONG message_type, void *p_payload )
{
    ULONG player_instance_handle = 0;

    if ( p_payload != NULL )
    {
        /* In fact for all messages we're interested in, the player handle is always placed to 1st place
           in those message payload data structure definitions.
           Retrival could be like this: *((ULONG*)p_payload) */
        switch( message_type )
        {
        case EV_PLAYER_SESSION_CREATE_SUCCESS:
            player_instance_handle = ((PL_PLAYER_SESSION_CREATE_SUCCESS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SESSION_CREATE_FAILURE:
            player_instance_handle = ((PL_PLAYER_SESSION_CREATE_FAILURE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SESSION_DESTROY_SUCCESS:
            player_instance_handle = ((PL_PLAYER_SESSION_DESTROY_SUCCESS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SESSION_DESTROY_FAILURE:
            player_instance_handle = ((PL_PLAYER_SESSION_DESTROY_FAILURE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_PLAY_SUCCESS:
            player_instance_handle = ((PL_PLAYER_PLAY_SUCCESS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_PLAY_FAILURE:
            player_instance_handle = ((PL_PLAYER_PLAY_FAILURE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_STOP_SUCCESS:
            player_instance_handle = ((PL_PLAYER_STOP_SUCCESS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_STOP_FAILURE:
            player_instance_handle = ((PL_PLAYER_STOP_FAILURE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SET_SPEED_SUCCESS:
            player_instance_handle = ((PL_PLAYER_SET_SPEED_SUCCESS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SET_SPEED_FAILURE:
            player_instance_handle = ((PL_PLAYER_SET_SPEED_FAILURE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SET_POSITION_SUCCESS:
            player_instance_handle = ((PL_PLAYER_SET_POSITION_SUCCESS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_SET_POSITION_FAILURE:
            player_instance_handle = ((PL_PLAYER_SET_POSITION_FAILURE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_STREAM_STATUS_CHANGE:
            player_instance_handle = ((PL_PLAYER_STREAM_STATUS_CHANGE*)p_payload)->player_handle;
            break;
        case EV_PLAYER_BUFFER_STATUS:
            player_instance_handle = ((PL_PLAYER_BUFFER_STATUS*)p_payload)->player_handle;
            break;
        case EV_PLAYER_HEARTBEAT_STATUS:
            player_instance_handle = ((PL_PLAYER_HEARTBEAT_STATUS*)p_payload)->player_handle;
            break;
        default:
            break;
        }
    }

    return player_instance_handle;
}

/* Actual event handler: match the event with elements in our handler list, then process it with proper handler */
static STATUS HandleEvent( PLAYER_BASE_PLUGIN_INFO *p_player_plugin_instance, ULONG event, void *p_payload )
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PLAYER_PLUGIN_EVENT_HANDLER    *player_event_handler = NULL;

    if ( p_player_plugin_instance != NULL && p_payload != NULL )
    {
        player_event_handler = p_player_plugin_instance->event_handler_array;

        while ( player_event_handler != NULL && player_event_handler->event != EV_PLAYER_PLUGIN_END )
        {
            if ( player_event_handler->event == event )
            {
                /* Proper handler found. Process the event with this handler */
                status = player_event_handler->fpHandlePlayerPluginEvents( p_payload );
                break;
            }

            player_event_handler++;
        }
    }

    return status;
}

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT

/* Initialize a MEDIAPLAYER_NOTIFY_PAYLOAD structure */
static void InitNotifyPayloadHeader(
    MEDIAPLAYER_SESSION_HANDLE plugin_instance_handle,
    MEDIAPLAYER_NOTIFY_PAYLOAD *p_notify_payload )
{
    if ( p_notify_payload != NULL )
    {
        p_notify_payload->session_handle = plugin_instance_handle;
        p_notify_payload->event_type = MEDIAPLAYER_NOTIFY_EVENT_LAST;

    }
}
#endif /* ENGINE_ENABLE_MEDIAPLAYER_SUPPORT */

#endif /* FEATURE_CABLE_VOD || FEATURE_IP_VOD || FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

