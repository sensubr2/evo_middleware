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
*  File Name           :  playervod.c
*  Author              :  pxshu
*
*  Description         :  Implementations of VOD player plugin for mediaplayer.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#include <string.h> /* for strcmp */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#if (defined(FEATURE_CABLE_VOD) || defined (FEATURE_IP_VOD))

/* API includes */
#include "hditype.h"
#include "apitype.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"
#include "apierror.h"
#include "api_vod.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "appmgr.h"
#include "appbase.h"
#include "dvbsim.h"
#include "stream.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"

#include "dlna.h"
#include "clientdef.h"
#include "mediaplayer.h"
#include "playerbase.h"
#include "playervod.h"
/* For Logger */
#include "applog.h"

#define     PLAYER_VOD_INVALID_HANDLE               (0xFFFFFFFF)
#define     PLAYER_VOD_SERVER_URL_MAX_LEN           (512)

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_PLAYER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* VOD plugin state. for internal use only */
typedef enum
{
    PLAYER_VOD_STATE_GUARD = 0,                         /* First element in ENUM */
    PLAYER_VOD_STATE_INIT,                              /* Initial state for plugin */
    PLAYER_VOD_STATE_START_REQUESTED,                   /* MP requested new playback request once player instance does not exist */
    PLAYER_VOD_STATE_SGD_SUCCESS,                       /* SGD success */
    PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS,             /* Succeeded create player instance by APICreatePlayer() */
    PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS,     /* Only session handle is created by APICreateSessionEx() */
    PLAYER_VOD_STATE_START_PLAYER_SESSION_REQUESTED,    /* Session Start requested with SRM by APIStartPlayerSession() */
    PLAYER_VOD_STATE_START_PLAYER_SESSION_SUCCESS,      /* Session Started with SRM by EV_PLAYER_CREATE_SESSION_SUCCESS */
    PLAYER_VOD_STATE_START_PLAY_REQUESTED,              /* Play from VoD server requested by APIStartPlay() */
    PLAYER_VOD_STATE_START_PLAY_SUCCESS,                /* Play from VoD server sucess by EV_PLAYER_PLAY_SUCCESS */
    PLAYER_VOD_STATE_BUFFERING,                         /* Buffering events. On EV_PLAYER_BUFFERING */
    PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS,              /* VoD play started on STB on E_XPVR_NOTIFY_LIVE_STARTED */
    PLAYER_VOD_STATE_STOP_PLAY_REQUESTED,               /* VoD play stop requested by APIStopPlay() */
    PLAYER_VOD_STATE_STOP_PLAY_SUCCESS,                 /* VoD play stop success on STB on EV_PLAYER_STOP_SUCCESS */
    PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED,  /* VoD player session destruction requested by APIDestroyPlayerSession() */
    PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_SUCCESS,    /* VoD player session destroyed. On EV_PLAYER_SESSION_DESTROY_SUCCESS */
    PLAYER_VOD_STATE_DESTROY_PLAYER_SUCCESS,            /* VoD player instance destroyed successfully by APIDestroyPlayer() */

    PLAYER_VOD_STATE_END                                /* Last element in ENUM */
} PLAYER_VOD_STATE;

/* All handles of VOD plugin */
typedef struct
{
    ULONG vod_player_handle;                            /* player instance handle */
    ULONG vod_player_session_handle;                    /* player session handle */
    MEDIAPLAYER_SESSION_HANDLE vod_player_mp_handle;    /* handler from mediaplayer. used for events notifications */
} PLAYER_VOD_HANDLES;

/* All playback info related attributes for VOD */
typedef struct
{
    PLAYER_VOD_STATE vod_player_status;                 /* Internal status of VOD plugin */
    /* can be extended for start position, duration, or some intermediate status etc. */
} PLAYER_VOD_PLAYBACK_STATE;

/* Session info for VOD plugin */
typedef struct
{
    MEDIAPLAYER_START_PARAM vod_player_start_params;    /* Start params of VOD playback request */
    PLAYER_TYPE vod_player_type;                        /* VOD player type(IP/CABLE) */
    PLAYER_VOD_HANDLES vod_player_handles;              /* Handles of VOD plugin */
    PLAYER_VOD_PLAYBACK_STATE vod_player_playback_state;/* Playback related info */
    BOOLEAN  is_starting_pb_on_existing_player;         /* Are we reusing the same player instance to restart a play request? */
} PLAYER_VOD_SESSION_INFO;

/* Data structure for APIGetPlayerSessionParameter() */
typedef struct
{
    ULONG player_handle;                                /* Player instance handle */
    ULONG session_handle;                               /* Player session handle */
    PLAYER_PARAMETER player_param_type;                 /* Player parameter contents */
} PLAYER_VOD_GET_SESSION_PARAMETER_INFO;

/* Session info for VOD plugin. Only 1 session is allowed now */
static PLAYER_VOD_SESSION_INFO f_player_vod_session;

/* VOD Server URL string.Stored here because the IPC part frees that string inside start parameter
    once after PLAYERVOD_Play() returns */
static UBYTE vod_server_url_from_mp[PLAYER_VOD_SERVER_URL_MAX_LEN];

static void StoreNewStartConfigParams( MEDIAPLAYER_START_PARAM *p_new_play_request );
static STATUS IsCableVodPlayer( BOOLEAN *p_is_cable_vod_player );
static STATUS InitiateSGD( BOOLEAN is_force_tune_for_SGD, ULONG *p_vod_service_group_id );
static STATUS SetSessionParams( void );
static STATUS SetVendorSpecificParams( void );
static STATUS SetSeachangeCableVodParams( void );
static STATUS ActualPlayback( BOOLEAN is_reuse_current_player_instance );
static STATUS ActualStopPlay( void );
static STATUS CreateVODPlayerInstace( void );
static STATUS DestroyVODPlayerInstance( void );
static STATUS CreateNWFPlaybackDeliveryParams( PLAYER_PARAMETER_DELIVERY_INFO *p_delivery_info, IP_DELIVERY_DESC_EX *p_delivery_params );
static STATUS RegisterVODEventRef( GENERIC_EVENT_REF *p_vod_event_ref );
static STATUS DeRegisterVODEventRef( void );
static STATUS HandlePlayerVODGroupID( void *p_payload );
static STATUS HandlePlayerVODEventInfo( void *p_payload );
static STATUS HandlePlayerSessionCreateSuccess(void* p_payload );
static STATUS HandlePlayerStreamPlaySuccess( void *p_payload );
static STATUS HandlePlayerStreamStopSuccess( void *p_payload );
static STATUS HandlePlayerSessionDestroySuccess( void *p_payload );
static STATUS HandlePlayerSetSpeedSuccess( void* p_payload );
static STATUS HandlePlayerSetPositionSuccess( void *p_payload );
static STATUS HandlePlayerSessionCreateFailure( void *p_payload );
static STATUS HandlePlayerStreamPlayFailure( void *p_payload );
static STATUS HandlePlayerStreamStopFailure( void*  p_payload );
static STATUS HandlePlayerSessionDestroyFailure( void*  p_payload );
static STATUS HandlePlayerSetSpeedFailure( void* p_payload );
static STATUS HandlePlayerSetPositionFailure( void* p_payload );
static STATUS HandlePlayerStreamStatusChange( void* p_payload );
static STATUS HandlePlayerBufferStatus( void* p_payload );
static STATUS HandleHeartBeatStatus( void *p_payload );
static STATUS SetCurrentState( PLAYER_VOD_STATE new_state );
static PLAYER_VOD_STATE GetCurrentState( void );

/* Event handlers for VOD events */
static PLAYER_PLUGIN_EVENT_HANDLER f_player_vod_handlers[] =
{
    /* EVENT                                            HANDLER                                   */
    { EV_VOD_NODE_GROUP_ID_ACQ_STATUS,                  HandlePlayerVODGroupID                    },
    { EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS,              HandlePlayerVODEventInfo                  },
    { EV_PLAYER_SESSION_CREATE_SUCCESS,                 HandlePlayerSessionCreateSuccess          },
    { EV_PLAYER_SESSION_CREATE_FAILURE,                 HandlePlayerSessionCreateFailure          },
    { EV_PLAYER_SESSION_DESTROY_SUCCESS,                HandlePlayerSessionDestroySuccess         },
    { EV_PLAYER_SESSION_DESTROY_FAILURE,                HandlePlayerSessionDestroyFailure         },
    { EV_PLAYER_PLAY_SUCCESS,                           HandlePlayerStreamPlaySuccess             },
    { EV_PLAYER_PLAY_FAILURE,                           HandlePlayerStreamPlayFailure             },
    { EV_PLAYER_STOP_SUCCESS,                           HandlePlayerStreamStopSuccess             },
    { EV_PLAYER_STOP_FAILURE,                           HandlePlayerStreamStopFailure             },
    { EV_PLAYER_SET_SPEED_SUCCESS,                      HandlePlayerSetSpeedSuccess               },
    { EV_PLAYER_SET_SPEED_FAILURE,                      HandlePlayerSetSpeedFailure               },
    { EV_PLAYER_SET_POSITION_SUCCESS,                   HandlePlayerSetPositionSuccess            },
    { EV_PLAYER_SET_POSITION_FAILURE,                   HandlePlayerSetPositionFailure            },
    { EV_PLAYER_STREAM_STATUS_CHANGE,                   HandlePlayerStreamStatusChange            },
    { EV_PLAYER_BUFFER_STATUS,                          HandlePlayerBufferStatus                  },
    { EV_PLAYER_HEARTBEAT_STATUS,                       HandleHeartBeatStatus                     },
    { EV_PLAYER_PLUGIN_END,                             NULL                                      },
    /* NOTICE: MAKE SURE THIS EVENT MAPPING LIST ENDS WITH EVENT 'EV_PLAYER_PLUGIN_END'           */
};

/******************************************************************************
 *
 *      Interfaces for MediaPlayer
 *
 *****************************************************************************/
STATUS PLAYERVOD_Play(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    MEDIAPLAYER_START_PARAM *p_vod_player_start_params )
{

    STATUS status = NOT_OK;
    BOOLEAN is_cable_vod_player = FALSE;
    ULONG vod_service_group_id = 0;

    EPGE_ENTRY_DBG(("PLAYERVOD_Play"));

    do
    {
        /* Start a new playback request when player instance does not exist at all */
        if ( GetCurrentState() < PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS ||
             GetCurrentState() > PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS )
        {
            /* Store the MP handle */
            f_player_vod_session.vod_player_handles.vod_player_mp_handle = player_instance;

            StoreNewStartConfigParams( p_vod_player_start_params );

            /* FSM: PLAYER_VOD_STATE_INIT->PLAYER_VOD_STATE_START_REQUESTED */
            SetCurrentState( PLAYER_VOD_STATE_START_REQUESTED );

            /* Register event handlers first */
            PLAYERBASE_RegisterEventHandlerSet(
                PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER,
                f_player_vod_handlers );

            if ( IsCableVodPlayer( &is_cable_vod_player ) != OK )
            {
                /* NOT VOD player */
                EPGE_DBG(("[VOD] PLAYERVOD_Play(): Not VOD player"));
                break;
            }

            if( is_cable_vod_player == TRUE )
            {
                f_player_vod_session.vod_player_type = VOD_CABLE_PLAYER;

                EPGE_DBG(("[VOD] PLAYERVOD_Play(): CABLE VOD: sgd_force_acq = %d",
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.sgd_force_acq ));

                status = InitiateSGD(
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.sgd_force_acq,
                    &vod_service_group_id );

                if ( status == OK )
                {
                    /* FSM: PLAYER_VOD_STATE_START_REQUESTED->PLAYER_VOD_STATE_SGD_SUCCESS */
                    SetCurrentState( PLAYER_VOD_STATE_SGD_SUCCESS );
                    EPGE_DBG(("[VOD] PLAYERVOD_Play(): service_group_id = %d", vod_service_group_id ));
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id = vod_service_group_id;
                }
            }
            else
            {
                /* Not necessary to get group_id for IPVOD */
                /* MEDIAPLAYER_VOD_PARAM::vod_service_group_id */
                EPGE_DBG(("[VOD] PLAYERVOD_Play(): IP VOD: service_group_id = %d",
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id));

                f_player_vod_session.vod_player_type = VOD_IP_PLAYER;
                status = OK;
            }

            if ( status == STATUS_ASYNCHRONOUS )
            {
                /* Rest of work will be done once SGD returns barker_ts_id successful */
                /* Tell MP with OK status since MP won't care about SGD is acquired in async or sync way */
                status = OK;
                EPGE_DBG(("[VOD] PLAYERVOD_Play(): Async SGD"));
                break;
            }
            else if ( status == OK )
            {
                EPGE_DBG(("[VOD] PLAYERVOD_Play(): SGD success. Playback will begin now"));
                /* Code reaches here means group_id along with serv_ref is available in CORE's cache. Proceed with them */
                /* Do the rest things.. */
                /* No player instance to reuse now */
                status = ActualPlayback( FALSE );
            }
            else
            {
                /* Notify caller the failure */
                EPGE_DBG(("[VOD] PLAYERVOD_Play(): error = %d", status ));
                break; /*not needed here actually*/
            }

        }
        else
        {
            EPGE_DBG(("[VOD] PLAYERVOD_Play(): Starting another playback request"));
            /* New playback request during playback is in progress */
            vod_service_group_id =
                f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id;

            /* Store start params in case of ASYNC case */
            StoreNewStartConfigParams( p_vod_player_start_params );

            /* Restore vod_service_group_id now */
            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id =
                vod_service_group_id;

            /* Starting new playback session during current session is playing contents */
            f_player_vod_session.is_starting_pb_on_existing_player = TRUE;

            status = ActualStopPlay();
        }

    } while (0);

    EPGE_DBG(("[VOD] PLAYERVOD_Play() returned %d", status ));

    EPGE_EXIT_DBG(("PLAYERVOD_Play"));

    return status;

}

STATUS PLAYERVOD_Stop(
    MEDIAPLAYER_SESSION_HANDLE player_instance )
{
    STATUS status = NOT_OK;

    status = ActualStopPlay();

    EPGE_DBG(("[VOD] PLAYERVOD_Stop() returned %d", status ));

    return status;
}

STATUS PLAYERVOD_SetSpeed(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    ULONG new_speed )
{
    STATUS status = NOT_OK;
    SHORT numerator = 0;
    USHORT denominator = 0;

    do
    {
        /* Set speed is not allowed For states where player session handle is INVALID or 
        where the play stop is requested */       
        if ( GetCurrentState() < PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS || 
            GetCurrentState() >= PLAYER_VOD_STATE_STOP_PLAY_REQUESTED )
        {   
             break;
        }

        PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
            &numerator,
            &denominator,
            new_speed );

        EPGE_DBG(("[VOD] SetSpeed(): speed = %d, numerator = %d, denominator = %d",
            new_speed,
            numerator,
            denominator ));

        status = APISetSpeed( f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            numerator,
            denominator,
            CURRENT_POSITION );

        /* Succeeding processings will be in handler of EV_PLAYER_SET_SPEED_xxxx */

    } while (0);
    return status;

}

STATUS PLAYERVOD_GetSpeed(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    LONG *p_vod_player_speed )
{
    STATUS status = NOT_OK;
    SHORT numerator = 0;
    USHORT denominator = 0;

    do
    {
        if ( p_vod_player_speed == NULL )
        {
            break;
        }

        if ( GetCurrentState() <= PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS ||
             GetCurrentState() >= PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_SUCCESS )
        {
            /* For these states, player session handle is INVALID */
            break;
        }

        /* Trick mode play */
        status = APIGetSpeed(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            &numerator,
            &denominator );

        PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed(
            numerator,
            denominator,
            p_vod_player_speed );

        EPGE_DBG(("[VOD] GetSpeed(): %d/%d, speed = %d",
            numerator,
            denominator,
            *p_vod_player_speed ));

    } while (0);

    return status;

}

STATUS PLAYERVOD_SetPosition(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    UBYTE vod_player_pos_whence,
    ULONG vod_player_pos_offset )
{
    STATUS status = NOT_OK;

    do
    {
        /* Set position is not allowed For states where player session handle is INVALID or 
        where the play stop is requested */       
        if ( GetCurrentState() < PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS || 
            GetCurrentState() >= PLAYER_VOD_STATE_STOP_PLAY_REQUESTED )
        {   
             break;
        }

        status = APISetPosition(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            vod_player_pos_offset,
            vod_player_pos_whence );

        EPGE_DBG(("[VOD] SetPosition(): position = %d, whence = %d",
            vod_player_pos_offset, vod_player_pos_whence ));

        /* Succeeding processings will be in handler of EV_PLAYER_SET_POSITION_xxxx */

    } while (0);

    return status;

}

STATUS PLAYERVOD_GetPosition(
    MEDIAPLAYER_SESSION_HANDLE player_instance,
    ULONG *p_vod_player_position )
{
    STATUS status = NOT_OK;

    do
    {
        if ( p_vod_player_position == NULL )
        {
            break;
        }

        if ( GetCurrentState() <= PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS ||
             GetCurrentState() >= PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_SUCCESS )
        {
            /* For these states, player session handle is INVALID */
            break;
        }

        /* Trick mode play */
        status = APIGetPosition(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            p_vod_player_position );

        EPGE_DBG(("[VOD] GetPosition(): %d", *p_vod_player_position ));

    } while (0);

    return status;

}

BOOLEAN PLAYERVOD_NotifyEventsToPlugin( MEDIAPLAYER_NOTIFY_PAYLOAD *p_payload )
{
    /* This function will be called from StreamState/TransportStream and other sub-modules in AppEngine */
    BOOLEAN is_consumed_by_MP = TRUE;
    BOOLEAN is_cable_vod = FALSE;

    EPGE_DBG(("[VOD] NOFITICATION from AppEngine"));

    do
    {
        if ( p_payload == NULL )
        {
            break;
        }

        /* On event E_XPVR_NOTIFY_LIVE_STARTED, FSM state transition */
        /* FSM Transition: PLAYER_VOD_STATE_START_PLAY_SUCCESS -> PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS */
        if ( p_payload->event_type == MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE &&
            p_payload->event_payload.state_change_data.play_state == MEDIAPLAYER_STATE_PLAY_STARTED )
        {

            EPGE_DBG(("[VOD] State changed: PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS"));
            SetCurrentState( PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS );
        }

        EPGE_DBG(("[VOD]  - Event Type = %d, play_state = %d",
           p_payload->event_type,
           p_payload->event_payload.state_change_data.play_state ));

        IsCableVodPlayer( &is_cable_vod );

        /* Notify MediaPlayer */
        p_payload->session_handle = f_player_vod_session.vod_player_handles.vod_player_mp_handle;
        p_payload->context_id = f_player_vod_session.vod_player_start_params.context_id;
        p_payload->content_type = ( is_cable_vod == TRUE )?
            ( MEDIAPLAYER_CONTENT_TYPE_CABLEVOD ):( MEDIAPLAYER_CONTENT_TYPE_IPVOD );

        is_consumed_by_MP = MEDIAPLAYER_Notify( p_payload );

    } while (0);

    return is_consumed_by_MP;
}

static void StoreNewStartConfigParams( MEDIAPLAYER_START_PARAM *p_new_play_request )
{
    if ( p_new_play_request )
    {
        /* Store start params in case of ASYNC case */
        memcpy( &f_player_vod_session.vod_player_start_params,
            p_new_play_request,
            sizeof( MEDIAPLAYER_START_PARAM ) );

        EPGE_DBG(("[VOD] PLAYERVOD_Play(): content_id = %s",
           p_new_play_request->content_id ));
        EPGE_DBG(("[VOD] PLAYERVOD_Play(): vod_server_url = %s",
           p_new_play_request->start_param.vod_play_param.vod_serv_url_ex.vod_server_url ));

        memset( vod_server_url_from_mp, 0, PLAYER_VOD_SERVER_URL_MAX_LEN );

        /* Store vod_server_url strings since it will be freed by IPC after this function returns */
        strncpy( (char*)vod_server_url_from_mp,
            (char*)p_new_play_request->start_param.vod_play_param.vod_serv_url_ex.vod_server_url,
            PLAYER_VOD_SERVER_URL_MAX_LEN );

        f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_serv_url_ex.vod_server_url =
            vod_server_url_from_mp;
        f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_serv_url_ex.vod_server_url_length =
            strlen( (char*)vod_server_url_from_mp );
    }
}

/* Is current player instance created as IP or CABLE player */
static STATUS IsCableVodPlayer( BOOLEAN *p_is_cable_vod_player )
{
    STATUS status = OK;

    do
    {
        if ( p_is_cable_vod_player == NULL )
        {
            EPGE_DBG(("[VOD] NULL POINTER"));
            status = NOT_OK;
            break;
        }

        if ( p_is_cable_vod_player != NULL )
        {
            EPGE_DBG(("[VOD] CABLE = %02X, IP = %02X, input = %02X",
               APPMGR_CABLE_DELIVERY_TAG,
               APPMGR_IP_DELIVERY_TAG,
               f_player_vod_session.vod_player_start_params.start_param.vod_play_param.delivery_info.tag ));

            /* Get player type from delivery descriptor tag */
            switch ( f_player_vod_session.vod_player_start_params.start_param.vod_play_param.delivery_info.tag )
            {
            case APPMGR_CABLE_DELIVERY_TAG:
                *p_is_cable_vod_player = TRUE;
                break;
            case APPMGR_IP_DELIVERY_TAG:
                *p_is_cable_vod_player = FALSE;
                break;
            default: /* Unknown transport system type */
                status = NOT_OK;
                break;
            }
        }

    } while (0);

    return status;
}

/* Start service group discovery from CORE */
static STATUS InitiateSGD( BOOLEAN is_force_tune_for_SGD, ULONG *p_vod_service_group_id )
{
    STATUS status = NOT_OK;
    GROUP_ID_REF group_id_ref;

    do
    {
        if ( p_vod_service_group_id == NULL )
        {
            /* sanity check failed */
            break;
        }

        EPGE_DBG(("[VOD] InitiateSGD(): is_force_tune_for_SGD = %d", is_force_tune_for_SGD));
        /* Retrieve BARKER TS ID along with group id ref from CORE's cache */
        status = APIGetVodNodeGroupIdReference(
            &group_id_ref,
            VOD_BARKER_TS,
            is_force_tune_for_SGD );

        /* If this API returns OK then is_force_tune_for_SGD must be FALSE */
        if ( status == OK )
        {
            EPGE_DBG(("[VOD] InitiateSGD(): VOD_BARKER_TS_ID = %X", group_id_ref.group_id ));
            /* Proceed only if barker_ts_id is valid(cannot guarantee it's correct) */
            /* Get service group id */
            status = ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(
               group_id_ref,
               p_vod_service_group_id );
        }
        else if ( status == STATUS_GROUP_ID_NOT_ACQUIRED )
        {
            /* CORE's cache is storing invalid barker_ts_id */
            /* Initiate forced SGD acquisition then */
            EPGE_DBG(("[VOD] InitiateSGD(): CORE cache N/A."));

            status = APIGetVodNodeGroupIdReference(
                &group_id_ref,
                VOD_BARKER_TS,
                TRUE ); /* Get Barker TS by SGD xconn */
        }
        else
        {
            /* Other errors(such as SGD XCONN creation failed), simply inform caller */
            EPGE_DBG(("[VOD] APIGetVodNodeGroupIdReference() returned %d", status ));
        }

        /* Other possible return values: STATUS_ASYNCHRONOUS or other errors */

    } while (0);

    if ( status != OK &&
         status != STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS &&
         status != STATUS_ASYNCHRONOUS )
    {
        /* Possible failures:
         * 1. APIGetVodNodeGroupIdReference:
         *    - NOT_OK: Creation of SGD Xconn failed.
         * 2. ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID:
         *    - ERROR: Memory Alloc failed, No matching VOD linkage desc found
         *    - 0xDBxx: Errors from DVBSI when accessing NIT.
         */
        EPGE_DBG(("[VOD] InitiateSGD() notified MP with error"));

        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REASON_UNKNOWN,
            0 );
    }

    /* Once is_force_tune_for_SGD = TRUE, STATUS_ASYNCHRONOUS may be returned */
    /* In this case, the returning value is processed in other functions */
    return status;
}

/* Sets the common Session params */
static STATUS SetSessionParams( void )
{
    STATUS status = NOT_OK;
    PLAYER_PARAMETER vod_player_param;

    do
    {

        /* 1. APPMGR_PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID */
        /* OK to take stack contents as params since below API is synchronous */
        if (  strlen( (char*)f_player_vod_session.vod_player_start_params.content_id ) )
        {
            vod_player_param.phys_cont_id.physical_content_id =
                f_player_vod_session.vod_player_start_params.content_id;
            vod_player_param.phys_cont_id.physical_content_id_len =
                strlen( (char*)f_player_vod_session.vod_player_start_params.content_id );

            EPGE_DBG(("[VOD] Set Param 1: PHYSICAL_CONTENT_ID"));
            EPGE_DBG(("[VOD]  - Physical content ID = %s",
                vod_player_param.phys_cont_id.physical_content_id ));
            EPGE_DBG(("[VOD]  - Physical content ID length = %d",
            vod_player_param.phys_cont_id.physical_content_id_len ));

            status = APISetPlayerSessionParameter(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle,
                PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID,
                &vod_player_param );

            if ( status != OK )
            {
                break;
            }
        }

        /* 3. APPMGR_PLAYER_PARAM_TYPE_ASSET_FLAGS */
        vod_player_param.asset_flags =
            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.asset_flags;

        EPGE_DBG(("[VOD] Set Param 2: ASSET_FLAG"));
        EPGE_DBG(("[VOD]  - Asset Flag = 0x%08X",
           vod_player_param.asset_flags ));

        status = APISetPlayerSessionParameter(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle,
                PLAYER_PARAM_TYPE_ASSET_FLAGS,
                &vod_player_param );

        if ( status != OK )
        {
            break;
        }

        /* 4. APPMGR_PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID */
        /*    For Cable VOD sessions, serv_grp_id has been stored into vod_play_param by playervod */
        /*    For IP VOD sessions, this param is given by App. */
        vod_player_param.vod_service_group_id =
            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id;

        EPGE_DBG(("[VOD] Set Param 3: SERVICE_GROUP_ID"));
        EPGE_DBG(("[VOD]  - Service group ID = 0x%08X",
            vod_player_param.vod_service_group_id ));

        status = APISetPlayerSessionParameter(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle,
                PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID,
                &vod_player_param );

        if ( status != OK )
        {
            break;
        }

        /* 5. Vendor specific params */
        status = SetVendorSpecificParams();

        if ( status != OK )
        {
            break;
        }
    } while (0);

    return status;
}

/* Set vendor-specific session parameters for current session */
static STATUS SetVendorSpecificParams( void )
{
    STATUS status = NOT_OK;

    do
    {
        switch( f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_vendor_params.vendor_type )
        {
        case VOD_VENDOR_TYPE_SEACHANGE:
            status = SetSeachangeCableVodParams();
            break;
        default:
            /* Implement other vendor's impl later */
            status = FEATURE_NOT_IMPLEMENTED;
            break;
        }

    } while (0);

    return status;
}

/* Set session parameters for SEACHANGE VOD servers */
static STATUS SetSeachangeCableVodParams( void )
{
    STATUS status = NOT_OK;
    PLAYER_PARAMETER vod_player_param;
    BOOLEAN is_cable_vod_player = FALSE;

    do
    {
        status = IsCableVodPlayer( &is_cable_vod_player );

        if ( status != OK )
        {
            /* not VOD player */
            break;
        }

        /* Params to set:
        * 1. APPMGR_PLAYER_PARAM_TYPE_DELIVERY_INFO
        * 2. APPMGR_PLAYER_PARAM_TYPE_CONTENT_DURATION
        * 3. APPMGR_PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX
        * 4. APPMGR_PLAYER_PARAM_TYPE_VENDOR_SPECIFIC
        *
        */

        /* Only set delivery descriptor for CABLE vod */
        if ( is_cable_vod_player == TRUE )
        {

            /* 1. PLAYER_PARAM_TYPE_DELIVERY_INFO */
            memcpy( &vod_player_param.delivery_info,
                &f_player_vod_session.vod_player_start_params.start_param.vod_play_param.delivery_info,
                sizeof( PLAYER_PARAMETER_DELIVERY_INFO ) );

            EPGE_DBG(("[VOD] Set Param 4: DELIVERY_INFO - ONLY FOR CABLE VOD"));

            status = APISetPlayerSessionParameter(
                    f_player_vod_session.vod_player_handles.vod_player_handle,
                    f_player_vod_session.vod_player_handles.vod_player_session_handle,
                    PLAYER_PARAM_TYPE_DELIVERY_INFO,
                    &vod_player_param );

            if ( status != OK )
            {
                break;
            }
        }

        /* 2. APPMGR_PLAYER_PARAM_TYPE_CONTENT_DURATION */
        vod_player_param.content_duration.duration =
            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.content_duration;

        EPGE_DBG(("[VOD] Set Param 5: CONTENT_DURATION"));
        EPGE_DBG(("[VOD]  - Content duration = %d",
           vod_player_param.content_duration.duration ));

        status = APISetPlayerSessionParameter(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle,
                PLAYER_PARAM_TYPE_CONTENT_DURATION,
                &vod_player_param );

        if ( status != OK )
        {
            break;
        }

        /* 3. APPMGR_PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX */
        vod_player_param.vod_serv_url_ex =
            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_serv_url_ex;

        EPGE_DBG(("[VOD] Set Param 6: VOD_SERV_URL_EX"));
        EPGE_DBG(("[VOD]   - URL = %s",
            vod_player_param.vod_serv_url_ex.vod_server_url ));
        EPGE_DBG(("[VOD]   - URL length = %d",
            vod_player_param.vod_serv_url_ex.vod_server_url_length ));

        status = APISetPlayerSessionParameter(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle,
                PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX,
                &vod_player_param );

        if ( status != OK )
        {
            break;
        }

        /* 4. APPMGR_PLAYER_PARAM_TYPE_VENDOR_SPECIFIC */
        /*    What to set: gateway_mac_addr, unique_token_id */
        /*     Both param should be inside vod_vendor_params */

        memcpy( &vod_player_param.vod_vendor_params,
            &f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_vendor_params,
            sizeof( PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC ) );

        EPGE_DBG(("[VOD] Set Param 7: VENDOR_PARAMS\n[VOD]  - stb_serial_no = %08X, gateway_mac_addr = %s",
           vod_player_param.vod_vendor_params.vod_vsp.seachange.stb_serial_no,
           vod_player_param.vod_vendor_params.vod_vsp.seachange.gateway_mac_address));

        if ( strlen( (char*)f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_vendor_params.vod_vsp.seachange.gateway_mac_address ) == 0 )
        {
            vod_player_param.vod_vendor_params.vod_vsp.seachange.gateway_mac_address = NULL;
        }

        status = APISetPlayerSessionParameter(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle,
                PLAYER_PARAM_TYPE_VENDOR_SPECIFIC,
                &vod_player_param );

        if ( status != OK )
        {
            break;
        }

    } while (0);

    /* Failures from APIs will be processed by PlayerVOD_SetSessionParameters() */

    return status;

}

/* Start to create sessions and set session parameters */
static STATUS ActualPlayback( BOOLEAN is_reuse_current_player_instance )
{
     /*
     * What to do in this function:
     *  1. Create Player Instance
     *  2. Create Player Session
     *  3. Set Session Parameter
     *  4. Start actual playback of player session
     *
     *
     */
    STATUS status = NOT_OK;

    do
    {
        /* If we don't reuse current player instance, just create a new one. */
        if ( is_reuse_current_player_instance == FALSE )
        {
            /* Create Player Instance */
            status = CreateVODPlayerInstace();

            if ( status != OK ) // FIRST PLAYER INSTANCE HAS HANDLE equals TO ZERO!!! || f_player_vod_session.vod_player_handles.vod_player_handle == 0 )
            {
                EPGE_DBG(("[VOD] Create Player Instance failed: %d", status));
                break;
            }
        }


        /* Create Player Session */
        status = APICreatePlayerSessionEx(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            &f_player_vod_session.vod_player_handles.vod_player_session_handle );


        if ( ( status != OK ) ||
             ( f_player_vod_session.vod_player_handles.vod_player_session_handle == 0 ) )
        {
            EPGE_DBG(("[VOD] Assign session failed: %d", status ));
            break;
        }


        /* FSM: PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS->PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS */
        SetCurrentState( PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS );


        /* Set Session Parameters */
        status = SetSessionParams();

        if ( status != OK )
        {
            EPGE_DBG(("[VOD] SetSessionParams() failed: %d", status ));
            break;
        }

        /* Startup actual playback: Async call */
        status = APIStartPlayerSession(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle );

        /* FSM: PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS->PLAYER_VOD_STATE_START_PLAYER_SESSION_REQUESTED */
        SetCurrentState( PLAYER_VOD_STATE_START_PLAYER_SESSION_REQUESTED );

        /* Wait for message EV_PLAYER_SESSION_CREATE_SUCCESS */
    } while(0);

    if ( status != OK )
    {
        /* Possible failures:
         *
         * 1. APICreatePlayer():
         *     - ILLEGAL_PARAMETERS: Handle already exists in CORE
         *     - FEATURE_NOT_SUPPORTED: Total player instance count exceeds limit(1)
         * 2. APICreateSessionEx():
         *     - NOT_OK: No empty session slots in CORE
         */
        EPGE_DBG(("[VOD] APIStartPlayerSession() returned %d", status ));

        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REASON_UNKNOWN,
            0 );

        /* Needs 'rollbacks' for established sessions/player instances/etc */
        ActualStopPlay();
    }

    EPGE_DBG(("[VOD] ActualPlayBack(): %d", status ));
    return status;

}

/* Steps to take to stop a playback, including destroy the session then destory the player instance
   if no new playback requests are initiated. */
static STATUS ActualStopPlay( void )
{
    XSTATUS xstatus;
    STATUS status = NOT_OK;
    PLAYER_VOD_STATE current_vod_plugin_state = GetCurrentState();

    do
    {
        /*
        * What to do:
        * 1. Clear NWF delivery from CORE
        * 2. Stop playback
        *
        */

        EPGE_DBG(("[VOD] ActualStopPlay(): Current status = %d", current_vod_plugin_state ));

        switch( current_vod_plugin_state )
        {
        case PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS:
        {
            /* Only to destroy the player instance */
            status = DestroyVODPlayerInstance();
        }
        break;

        case PLAYER_VOD_STATE_START_PLAYER_SESSION_SUCCESS:
        case PLAYER_VOD_STATE_START_PLAY_REQUESTED:
        {
            /* Registered NIT in CORE. Now need to clear it */
            /* Clear the VOD event reference in CORE */
            DeRegisterVODEventRef();
        }
        /* FALL THROUGH */
        case PLAYER_VOD_STATE_START_PLAYER_SESSION_REQUESTED:
        case PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_SUCCESS:
        {
            /* Need to destroy current session */
            /* Destroy player session first. Succeeding processes will come from
                PL_PLAYER_SESSION_DESTROY_xxxx */
            /* FSM: TO: PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED */
            SetCurrentState( PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED );

            status = APIDestroyPlayerSession(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle );

        }
        break;

        case PLAYER_VOD_STATE_START_PLAY_SUCCESS:
        case PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS:
        {
            /* Stop Decoder */
            xstatus = ENGAPIStreamStateStopDecoder();

            /* FSM: TO: PLAYER_VOD_STATE_STOP_PLAY_REQUESTED */
            SetCurrentState( PLAYER_VOD_STATE_STOP_PLAY_REQUESTED );

            /* Stop playback first. */
            status = APIStopPlay(
                f_player_vod_session.vod_player_handles.vod_player_handle,
                f_player_vod_session.vod_player_handles.vod_player_session_handle );

            /* De-register NIT sections here even if APIStopPlay() failed */
            DeRegisterVODEventRef();

        /* Succeeding steps will come from handler of PL_PLAYER_STOP_xxxx, including
               De-registeration of NIT sections. */
        }
        break;

        /* In progress to stop current playback session */
        case PLAYER_VOD_STATE_STOP_PLAY_REQUESTED:
        case PLAYER_VOD_STATE_STOP_PLAY_SUCCESS:
        case PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED:
        case PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_SUCCESS:
        case PLAYER_VOD_STATE_DESTROY_PLAYER_SUCCESS:
        /* Player instance is not created yet */
        case PLAYER_VOD_STATE_INIT:
        case PLAYER_VOD_STATE_START_REQUESTED:
        case PLAYER_VOD_STATE_SGD_SUCCESS:
        default:
            status = OK; /* Don't block play->play transition in MP. */
            /* Nothing to do for these states */
            break;
        }
    } while (0);

    /* No need to inform MP about any API failures since we're destroying the session now. */

    return status;
}

/* Create a VOD player instance from CORE */
static STATUS CreateVODPlayerInstace( void )
{
    STATUS status = NOT_OK;

    /* Create Player Instance */
    status = APICreatePlayer(
        f_player_vod_session.vod_player_type,
        &f_player_vod_session.vod_player_handles.vod_player_handle );

    if ( status == OK )
    {
        EPGE_DBG(("[VOD] Player instance created: player instance handle = %d",
            f_player_vod_session.vod_player_handles.vod_player_handle ));

        /* FSM: TO: PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS */
        SetCurrentState( PLAYER_VOD_STATE_CREATE_PLAYER_SUCCESS );

        /* Register player instance handle to PlayerBase module */
        PLAYERBASE_RegisterPlayerInstanceHandleForPluginType(
            PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER,
            f_player_vod_session.vod_player_handles.vod_player_handle );
    }

    return status;
}

/* Destroy VOD player instance from CORE */
static STATUS DestroyVODPlayerInstance( void )
{
    STATUS status = NOT_OK;

    EPGE_DBG(("[VOD] Destroying Player instance: player instance handle = %d",
        f_player_vod_session.vod_player_handles.vod_player_handle));

    /*  De-register client from PlayerBase first.
        This order of de-registration shall be maintained.
        First de-register PlayerInstance and then EventHandlerSet. */
    PLAYERBASE_RegisterPlayerInstanceHandleForPluginType(
        PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER,
        INVALID_PLAYER_CLIENT_HANDLE );

    PLAYERBASE_RegisterEventHandlerSet(
        PLAYER_BASE_PLUGIN_TYPE_VOD_PLAYER,
        NULL );

    /* Call APIDestroyPlayer */
    APIDestroyPlayer( f_player_vod_session.vod_player_handles.vod_player_handle );

    /* Notify Mediaplayer that Play is stopped*/
    PLAYERBASE_InformStatusChangesToMP(
        f_player_vod_session.vod_player_handles.vod_player_mp_handle,
        MEDIAPLAYER_STATE_PLAY_STOPPED );

    f_player_vod_session.vod_player_handles.vod_player_handle = PLAYER_VOD_INVALID_HANDLE;

    /* FSM: TO: PLAYER_VOD_STATE_DESTROY_PLAYER_SUCCESS */
    EPGE_DBG(("[VOD] Player instance destroyed"));
    SetCurrentState( PLAYER_VOD_STATE_DESTROY_PLAYER_SUCCESS );

    return status;
}

/* Create NWFile delivery parameters for CORE. This delivery_desc will be registered to CORE later as
   identifier of VOD playbacks. */
static STATUS CreateNWFPlaybackDeliveryParams(
        PLAYER_PARAMETER_DELIVERY_INFO *p_delivery_info,
        IP_DELIVERY_DESC_EX *p_delivery_params)
{
    STATUS  status = OK;
    UBYTE *temp = NULL;
    IP_DELIVERY *ip_delivery = NULL;
    CABLE_DELIVERY *cable_delivery_dest = NULL, *cable_delivery_src = NULL;


    switch (p_delivery_info->tag)
    {
        case APPMGR_CABLE_DELIVERY_TAG:
            cable_delivery_src = &(p_delivery_info->network.cable);
            cable_delivery_dest = &(p_delivery_params->delivery_prop.cable_plbk_property.network.cable);
            p_delivery_params->del_type = CABLE_PLAYBACK;
            p_delivery_params->delivery_prop.cable_plbk_property.tag = CABLE_DELIVERY_SYSTEM;
            cable_delivery_dest->frequency = APPBASE_ConvertBinaryToBCD(cable_delivery_src->frequency);
            cable_delivery_dest->symbol_rate = APPBASE_ConvertBinaryToBCD(cable_delivery_src->symbol_rate);
            cable_delivery_dest->modulation = cable_delivery_src->modulation;
            cable_delivery_dest->FEC_inner = cable_delivery_src->FEC_inner;
            cable_delivery_dest->FEC_outer = cable_delivery_src->FEC_outer;

            break;

        case APPMGR_IP_DELIVERY_TAG :
            ip_delivery = &(p_delivery_info->network.ip);
            p_delivery_params->del_type = IP_UDP_PLAYBACK;
            if (ip_delivery->address.ip_address.type == IPV4_ADDRESS_TYPE)
            {
                temp = (UBYTE *)&(ip_delivery->address.ip_address.address.IPv4_Address);
                (void)sprintf( (char*)p_delivery_params->delivery_prop.udp_plbk_property.url,
                    "udp_bind_address=\"%d.%d.%d.%d\"  udp_bind_port=\"%d\"",temp[3],temp[2],temp[1],temp[0],
                    ip_delivery->port);
            }
            else if (ip_delivery->address.ip_address.type == IPV6_ADDRESS_TYPE)
            {
                (void)sprintf( (char*)p_delivery_params->delivery_prop.udp_plbk_property.url,
                    "udp_bind_address=\"%s\"  udp_bind_port=\"%d\"",
                    ip_delivery->address.ip_address.address.IPv6_Address,
                    ip_delivery->port);
            }

            break;

        default:
            /* Code should never hit this condition */
            status = ERROR;
            break;
    }

    return status;
}

/* Register VOD event referece to CORE's SVM module */
static STATUS RegisterVODEventRef( GENERIC_EVENT_REF *p_vod_event_ref )
{
    STATUS status = NOT_OK;
    PLAYER_PARAMETER vod_player_param;
    IP_DELIVERY_DESC_EX delivery_parameters = {0};
    SERVICE_REF service_ref = {0};
    DVB_EVENT_REF *event_ref = NULL;

    do
    {
        /* Get delivery info */
        status = APIGetPlayerSessionParameter(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            PLAYER_PARAM_TYPE_DELIVERY_INFO,
            &vod_player_param );

        if ( status != OK )
        {
            break;
        }

        EPGE_DBG(("[VOD] Get DELIVERY_INFO success"));
        EPGE_DBG(("[VOD]  - delivery_desc.tag = %02X",
            vod_player_param.delivery_info.tag ));

        /* Make a IP descriptor out from delivery info */
        status = CreateNWFPlaybackDeliveryParams(
            &vod_player_param.delivery_info,
            &delivery_parameters );

        /* Also get VOD event ref */
        status |= APIGetPlayerSessionParameter(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            PLAYER_PARAM_TYPE_VOD_EVENT_REF,
            &vod_player_param );

        EPGE_DBG(( "[VOD] Get VOD event ref status = %d", status ));

        if ( status != OK )
        {
            break;
        }

        event_ref = &(vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref);
        service_ref.service_id = event_ref->service_id;
        service_ref.transport_stream_id = event_ref->transport_stream_id;
        service_ref.original_network_id = event_ref->original_network_id;

        EPGE_DBG(( "[VOD]  - SERV_REF = <%X, %X, %X>",
            service_ref.original_network_id,
            service_ref.transport_stream_id,
            service_ref.service_id ));

        /* Register this event along with delivery info to SVM in CORE */
        status = APISetNWFPlbDeliveryParameters(
            &service_ref,
            &delivery_parameters );

        if (status != OK)
        {
            break;
        }

        /* This p_vod_event_ref is for ENGAPIStreamStateLiveTuneEx() */
        p_vod_event_ref->tag = EVENT_REF_TAG_DVB;
        p_vod_event_ref->event_ref.dvb_ref.event_id = event_ref->event_id;
        p_vod_event_ref->event_ref.dvb_ref.original_network_id = event_ref->original_network_id;
        p_vod_event_ref->event_ref.dvb_ref.transport_stream_id = event_ref->transport_stream_id;
        p_vod_event_ref->event_ref.dvb_ref.service_id = event_ref->service_id;

        EPGE_DBG(("[VOD]  - EVENT_ID = %d", event_ref->event_id ));

    } while (0);

    return status;
}

/* De-register current VOD event reference from CORE */
static STATUS DeRegisterVODEventRef( void )
{
    STATUS status = NOT_OK;
    PLAYER_PARAMETER vod_player_param;
    SERVICE_REF vod_player_serv_ref;

    do
    {
        /* Clear NWF delivery from CORE */
        status = APIGetPlayerSessionParameter(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            PLAYER_PARAM_TYPE_VOD_EVENT_REF,
            &vod_player_param );

        if ( status != OK )
        {
            break;
        }

        vod_player_serv_ref.original_network_id = vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref.original_network_id;
        vod_player_serv_ref.transport_stream_id = vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref.transport_stream_id;
        vod_player_serv_ref.service_id = vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref.service_id;

    status = APIClearNWFPlbDeliveryParameters( &vod_player_serv_ref );

    } while (0);

    return status;

}

/* Event handler for EV_VOD_NODE_GROUP_ID_ACQ_STATUS */
static STATUS HandlePlayerVODGroupID( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_VOD_GROUP_ID_ACQ_STATUS *payload = ( PL_VOD_GROUP_ID_ACQ_STATUS * )p_payload;
    ULONG player_vod_barker_ts_id = 0;
    ULONG vod_service_group_id = 0;

    EPGE_DBG(("[VOD] RECV MSG: EV_VOD_NODE_GROUP_ID_ACQ_STATUS"));
    do
    {
        if ( payload == NULL )
        {
            break;
        }

        if ( payload->acq_status == OK )
        {
            /* Acquisition OK */
            /* Only barker_ts_id is retrieved via SGD from CORE */
            player_vod_barker_ts_id = payload->group_id;
        EPGE_DBG(("[VOD] VOD BARKER_TS_ID = %08X", player_vod_barker_ts_id));

            /* Now service group id ref is also available, read it again */
            /* Retrieve BARKER TS ID along with group id ref from CORE's cache */
            status = InitiateSGD(
                FALSE,
                &vod_service_group_id );

            /* FSM: PLAYER_VOD_STATE_START_REQUESTED->PLAYER_VOD_STATE_SGD_SUCCESS */
            SetCurrentState( PLAYER_VOD_STATE_SGD_SUCCESS );

        EPGE_DBG(("[VOD] SERV_GRP_ID = %08X", vod_service_group_id));

            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id = vod_service_group_id;

            if ( status == OK )
            {
                /* Do the rest things.. */
                /* Playback request in STOP mode only. No player instance to reuse now */
                status = ActualPlayback( FALSE );
            }
            else
            {
                /* Failures already informed inside InitiateSGD() */
            }
        }
        else
        {
            /* Notify Media Player about acquisition failure. */
            PLAYERBASE_InformErrorsToMP(
                f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                MEDIAPLAYER_ERR_REASON_UNKNOWN,
                0 );
        }
    } while (0);

    return status;
}

/* Event handler for EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS */
static STATUS HandlePlayerVODEventInfo( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_VOD_GROUP_ID_REF_ACQ_STATUS *payload = ( PL_VOD_GROUP_ID_REF_ACQ_STATUS * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS"));

    if ( payload != NULL && payload->acq_status == OK )
    {
        EPGE_DBG(("[VOD] VOD BARKER_TS_ID = %08X", payload->group_id_ref.group_id));

        status = ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(
            payload->group_id_ref,
            &f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id );
        
        EPGE_DBG(("[VOD] SERV_GRP_ID = %08X",
            f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_service_group_id ));
        
        if ( status == OK )
        {
            status = ActualPlayback( FALSE );
        }
    }

    return status;

}

/* Event handler for EV_PLAYER_CREATE_SESSION_SUCCESS */
static STATUS HandlePlayerSessionCreateSuccess( void *p_payload )
{
    STATUS  status = NOT_OK;
    PL_PLAYER_SESSION_CREATE_SUCCESS *payload = ( PL_PLAYER_SESSION_CREATE_SUCCESS * )p_payload;
    GENERIC_EVENT_REF vod_event_ref;
    SHORT numerator = 0;
    USHORT denominator = 0;

    EPGE_DBG(("[VOD] RECV MSG: SESSION_CREATE_SUCCESS"));

    do
    {
        /* Only cares about VOD cases */
        if ( payload != NULL &&
             ( f_player_vod_session.vod_player_type == VOD_IP_PLAYER ||
               f_player_vod_session.vod_player_type == VOD_CABLE_PLAYER ) )
        {
            /* FSM: PLAYER_VOD_STATE_CREATE_PLAYER_SESSION_REQUESTED->PLAYER_VOD_STATE_START_PLAYER_SESSION_SUCCESS */
            SetCurrentState( PLAYER_VOD_STATE_START_PLAYER_SESSION_SUCCESS );

            EPGE_DBG(("[VOD] Registering VOD event ref"));
            /* Get delivery info */
            status = RegisterVODEventRef( &vod_event_ref );

            if ( status == OK )
            {
                /* Convert speed to fractional format */
                PLAYERBASE_ConvertIntegerSpeedToFractionalSpeed(
                    &numerator,
                    &denominator,
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.play_control_param.speed );

                EPGE_DBG(("[VOD] Starting playback: speed = %d, %d",
                    numerator,
                    denominator ));

                EPGE_DBG(("[VOD] Calling APIStartPlay: "));
                EPGE_DBG(("[VOD]  - player_handle = %d, session_handle = %d",
                    f_player_vod_session.vod_player_handles.vod_player_handle,
                    f_player_vod_session.vod_player_handles.vod_player_session_handle ));
                EPGE_DBG(("[VOD]  - vod_server_url = %s",
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_serv_url_ex.vod_server_url ));
                EPGE_DBG(("[VOD]  - position = %d, speed = %d, %d",
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.play_control_param.position,
                    numerator,
                    denominator ));


                /* Start playback: Send RTSP PLAY command to server */
                status = APIStartPlay(
                    f_player_vod_session.vod_player_handles.vod_player_handle,
                    f_player_vod_session.vod_player_handles.vod_player_session_handle,
                    vod_event_ref,
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_serv_url_ex.vod_server_url,
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.vod_serv_url_ex.vod_server_url_length,
                    f_player_vod_session.vod_player_start_params.start_param.vod_play_param.play_control_param.position,
                    END_POSITION,
                    numerator,
                    denominator, NULL);

                if (status == OK)
                {
                    EPGE_DBG(("[VOD] APIStartPlay() returned OK"));
                    /* FSM: PLAYER_VOD_STATE_START_PLAYER_SESSION_SUCCESS->PLAYER_VOD_STATE_START_PLAY_REQUESTED */
                    SetCurrentState( PLAYER_VOD_STATE_START_PLAY_REQUESTED );
                }

                /* Succeeding steps are in handler of EV_PLAYER_PLAY_xxxx */
            }
            else
            {
                /* No space in f_ip_service_list_table */
                /* Notify MediaPlayer */
                break;
            }

        }
        else
        {
            /*Unlikely*/
            break;
        }

    } while (0);

    if ( status != OK )
    {
        /* POSSIBLE ERRORS:
         * 1. APIStartPlay():
         *    - IP_CARRIER_NOT_PRESENT
         *    - IP_CONNECTIVITY_LOST
         *    - IP_PLAYER_MEMORY_ERROR
         *    - FEATURE_NOT_SUPPORTED
         */
        EPGE_DBG(("[VOD] Errors handing SESSION_CREATE_SUCCESS: %d", status ));

        /* Notify MP */
        switch( status )
        {
        case IP_CARRIER_NOT_PRESENT:
        case IP_CONNECTIVITY_LOST:
            PLAYERBASE_InformErrorsToMP(
                f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                MEDIAPLAYER_ERR_REASON_NETWORK_ERROR,
                0 );
            break;
        case OK:
            break;
        default:
            PLAYERBASE_InformErrorsToMP(
                f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                MEDIAPLAYER_ERR_REASON_UNKNOWN,
                0 );
            break;
        }

        /* 'Rollback' operations in failure cases */
        ActualStopPlay();

        /* Succeeding steps comes by message handler of E_PLAYER_SESSION_DESTROY_XXXX */
    }

    EPGE_DBG(("[VOD] Handling SESSION_CREATE_SUCCESS status = %d", status ));

    return status;
}

/* Event handlers for EV_PLAYER_PLAY_SUCCESS */
static STATUS HandlePlayerStreamPlaySuccess( void *p_payload )
{
    /* Call ENGAPIStreamStateLiveTuneEx() */
    STATUS status = NOT_OK;
    XSTATUS xstatus = OK;
    PLAYER_PARAMETER vod_player_param;
    EPGE_TUNE_PARAM vod_tune_param;

    /* FSM: PLAYER_VOD_STATE_START_PLAY_REQUESTED->PLAYER_VOD_STATE_START_PLAY_SUCCESS */
    SetCurrentState( PLAYER_VOD_STATE_START_PLAY_SUCCESS );

    EPGE_DBG(("[VOD] RECV MSG: PLAY SUCCESS"));


    /* Get DVB event ref for this VOD session */
    status = APIGetPlayerSessionParameter(
        f_player_vod_session.vod_player_handles.vod_player_handle,
        f_player_vod_session.vod_player_handles.vod_player_session_handle,
        PLAYER_PARAM_TYPE_VOD_EVENT_REF,
        &vod_player_param );

    if ( status == OK )
    {
        /* Make out a locator */
        vod_tune_param.locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        vod_tune_param.locator.loc.srv_ref.service_id = vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref.service_id;
        vod_tune_param.locator.loc.srv_ref.transport_stream_id = vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref.transport_stream_id;
        vod_tune_param.locator.loc.srv_ref.original_network_id = vod_player_param.vod_event_ref.event_ref.event_ref.dvb_ref.original_network_id;

        EPGE_DBG(("[VOD] Calling ENGAPIStreamStatusLiveTune()"));
        EPGE_DBG(("[VOD]  - locator = <LOC_TYPE=%d, SERV_ID=%d, TS_ID=%d, NET_ID=%d>",
           vod_tune_param.locator.loc_type,
           vod_tune_param.locator.loc.srv_ref.service_id,
           vod_tune_param.locator.loc.srv_ref.transport_stream_id,
           vod_tune_param.locator.loc.srv_ref.original_network_id));

        vod_tune_param.force_tune = TRUE;
        vod_tune_param.is_conversion_required = FALSE;
        vod_tune_param.context_id = f_player_vod_session.vod_player_start_params.context_id;
        vod_tune_param.session_handle = f_player_vod_session.vod_player_handles.vod_player_mp_handle;


        /* Live tune start */
        xstatus = ENGAPIStreamStateLiveTuneEx( &vod_tune_param );

        if ( xstatus != XSTATUS_OK )
        {
            /* Key steps failed: proper handlings necessary */

            /*
             * 1. ENGAPIStreamStateLiveTune():
             *    -XSTATUS_NOT_AVAILABLE
             *
             */

            EPGE_DBG(("[VOD]  ENGAPIStreamStateLiveTune() returned %d", xstatus ));
            switch( xstatus )
            {
            case XSTATUS_NOT_AVAILABLE:
                PLAYERBASE_InformErrorsToMP(
                    f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                    MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE,
                    0 );
                break;
            case XSTATUS_OK:
                break;
            default:
                PLAYERBASE_InformErrorsToMP(
                    f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                    MEDIAPLAYER_ERR_REASON_UNKNOWN,
                    0 );
                break;
            }

            /* Start playback failed. 'Rollback' needed */
            ActualStopPlay();
        }

        /* Notify MediaPlayer status changes on message E_XPVR_START_LIVE */
    }

    EPGE_DBG(("[VOD] Handling PLAY_SUCCESS status = %d", status ));
    return status;
}

static STATUS HandlePlayerStreamStopSuccess( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_STOP_SUCCESS *payload = ( PL_PLAYER_STOP_SUCCESS * )p_payload ;

    /*
    * APIStopPlay() will send message to application and will finally reach here
    *
    * What to do here:
    * 1. Destroy player session
    */

    EPGE_DBG(("[VOD] RECV MSG: STOP SUCCESS"));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* FSM: TO: PLAYER_VOD_STATE_STOP_PLAY_SUCCESS */
        SetCurrentState( PLAYER_VOD_STATE_STOP_PLAY_SUCCESS );

        EPGE_DBG(("[VOD] APIDestroyPlayerSession(): player = %08X, session = %08X",
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle ));

        /* Destroy Player session */
        status = APIDestroyPlayerSession(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle );

        EPGE_DBG(("[VOD] APIDestroyPlayerSession() = %d", status ));

        if ( status == OK )
        {
            /* FSM: TO: PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED */
            SetCurrentState( PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED );
        }

        /* Succeeding steps are in handler of EV_PLAYER_SESSION_DESTROY_SUCCESS */

    } while (0);

    return status;
}

static STATUS HandlePlayerSessionDestroySuccess( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_DESTROY_SUCCESS *payload = ( PL_PLAYER_SESSION_DESTROY_SUCCESS * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: SESSION DESTROY SUCCESS"));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* FSM: TO: PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_SUCCESS */
        SetCurrentState( PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_SUCCESS );

        /* Clear handles */
        f_player_vod_session.vod_player_handles.vod_player_session_handle = PLAYER_VOD_INVALID_HANDLE;

        EPGE_DBG(("[VOD]  - is_starting_pb_on_existing_player = %d",
            f_player_vod_session.is_starting_pb_on_existing_player ));

        /* Check if MediaPlayer is requesting for another playback during playback is in progress */
        if ( f_player_vod_session.is_starting_pb_on_existing_player == FALSE )
        {
            /* Session destroyed, now it's time to destroy the player instance in CORE */
            status = DestroyVODPlayerInstance();
        }
        else
        {
            /* Requested to start another session during playback is going on. */
            /* FSM: TO: PLAYER_VOD_STATE_SGD_SUCCESS */
            SetCurrentState( PLAYER_VOD_STATE_SGD_SUCCESS );

            /* REUSE current player instance */
            status = ActualPlayback( TRUE );
            f_player_vod_session.is_starting_pb_on_existing_player = FALSE;
        }

        /* E_XPVR_NOTIFY_STOP_LIVE will be handled in Player_VOD_NotifyEvents() */

    } while (0);

    return status;
}

static STATUS HandlePlayerSetSpeedSuccess( void * p_payload )
{
    STATUS status = NOT_OK;
    LONG new_speed = 0;
    PL_PLAYER_SET_SPEED_SUCCESS *payload = ( PL_PLAYER_SET_SPEED_SUCCESS * )p_payload;
    SHORT numerator;
    USHORT denominator;

    EPGE_DBG(("[VOD] RECV MSG: SET SPEED SUCCESS"));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* Update speed num and speed den */
        status = APIGetSpeed(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            &numerator,
            &denominator );

        PLAYERBASE_ConvertFractionalSpeedToIntegerSpeed(
            numerator,
            denominator,
            &new_speed );

        EPGE_DBG(("[VOD]  - new speed = %d/%d, %d",
            numerator,
            denominator,
            new_speed ));

        if ( new_speed == 0 )
        {
            /* STATE CHANGE: PAUSE */
            PLAYERBASE_InformStatusChangesToMP(
                f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                MEDIAPLAYER_STATE_PAUSE );
        }
        else
        {
            /* SPEED CHANGE ONLY */
            PLAYERBASE_InformSpeedChangesToMP(
                f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                new_speed );
        }

    } while (0);

    return status;
}

static STATUS HandlePlayerSetPositionSuccess( void *p_payload )
{
    STATUS status = NOT_OK;
    ULONG new_position = 0;
    PL_PLAYER_SET_POSITION_SUCCESS *payload = ( PL_PLAYER_SET_POSITION_SUCCESS * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: SET POSITION SUCCESS"));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* Notify MediaPlayer */
        status = APIGetPosition(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle,
            &new_position );

        EPGE_DBG(("[VOD]  - new_position = %d", new_position ));

        /* Seachange VOD headend supports Relative position(counting from BOF) */
        PLAYERBASE_InformPositionChangesToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_POSITION_BOF,
            (LONG)new_position );

    } while (0);

    return status;

}


static STATUS HandlePlayerSessionCreateFailure( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_CREATE_FAILURE *payload = ( PL_PLAYER_SESSION_CREATE_FAILURE * )p_payload;
    EPGE_DBG(("[VOD] RECV MSG: CREATE_SESSION_FAILED: %d, %d", payload->error_code, payload->srm_error_code));
    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* No need to destroy player session */
        /* Destroy player */
        status = DestroyVODPlayerInstance();

        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REMOTE_ERROR,
            payload->error_code );

    } while (0);

    return status;
}

static STATUS HandlePlayerStreamPlayFailure( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_PLAY_FAILURE *payload = ( PL_PLAYER_PLAY_FAILURE * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: PLAY_FAILED: %d", payload->error_code));
    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* Playback failed. Stop playback and destroy player session/instance */
        status = ActualStopPlay();

        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REMOTE_ERROR,
            payload->error_code );

        /* Succeeding steps comes by message handler of E_PLAYER_SESSION_DESTROY_XXXX */
    } while (0);

    return status;
}

static STATUS HandlePlayerStreamStopFailure( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_STOP_FAILURE *payload = ( PL_PLAYER_STOP_FAILURE * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: STOP FAILURE, %d", payload->error_code));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* APIStopPlay() failed, still need to destroy session and player */
        /* Destroy Player session */
        status = APIDestroyPlayerSession(
            f_player_vod_session.vod_player_handles.vod_player_handle,
            f_player_vod_session.vod_player_handles.vod_player_session_handle );

        /* FSM: TO PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED */
        SetCurrentState( PLAYER_VOD_STATE_DESTROY_PLAYER_SESSION_REQUESTED );

        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REMOTE_ERROR,
            payload->error_code );

        /* Succeeding steps are in handler of EV_PLAYER_SESSION_DESTROY_SUCCESS */
    } while (0);

    return status;
}

static STATUS HandlePlayerSessionDestroyFailure( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_DESTROY_FAILURE *payload = ( PL_PLAYER_SESSION_DESTROY_FAILURE * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: SESSION DESTROY FAILURE, %X",payload->error_code));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

/*
        // It's time to destroy the player instance in CORE
        status = DestroyVODPlayerInstance();

        // Clear handles
        f_player_vod_session.vod_player_handles.vod_player_session_handle = PLAYER_VOD_INVALID_HANDLE;

        // E_XPVR_NOTIFY_STOP_LIVE will be handled in Player_VOD_NotifyEvents()

        // Notify MediaPlayer
        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REMOTE_ERROR,
            payload->error_code );
*/
        status = OK;

    } while (0);

    return status;
}

static STATUS HandlePlayerSetSpeedFailure( void *p_payload )
{
   STATUS status = NOT_OK;
   PL_PLAYER_SET_SPEED_FAILURE *payload = ( PL_PLAYER_SET_SPEED_FAILURE * )p_payload;

   EPGE_DBG(("[VOD] RECV MSG: SET SPEED FAILED, %d", payload->error_code));

   do
   {
       if ( payload == NULL )
       {
           break;
       }

       /* Notify MediaPlayer */
       PLAYERBASE_InformErrorsToMP(
           f_player_vod_session.vod_player_handles.vod_player_mp_handle,
           MEDIAPLAYER_ERR_REMOTE_ERROR,
           payload->error_code );

       status = OK;

   } while (0);

   return status;
}

static STATUS HandlePlayerSetPositionFailure( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_SET_POSITION_FAILURE *payload = ( PL_PLAYER_SET_POSITION_FAILURE * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: SET POSITION FAILED: %d", payload->error_code));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /* Notify MediaPlayer */
        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REMOTE_ERROR,
            payload->error_code );

    status = OK;

    } while (0);

    return status;
}

static STATUS HandlePlayerStreamStatusChange( void *p_payload )
{
    STATUS status = NOT_OK;
    PL_PLAYER_STREAM_STATUS_CHANGE *payload = ( PL_PLAYER_STREAM_STATUS_CHANGE * )p_payload;

    EPGE_DBG(("[VOD] RECV MSG: STREAM_STATUS_CHANGED: %d", payload->stream_status ));

    do
    {
        if ( payload == NULL )
        {
            break;
        }

        /*
         * From v_cable.c and v_ip(_cdi/hdi).c, only below stream_status could reach here:
         *
         * 1. STREAM_REACHED_END
         * 2. STREAM_REACHED_START
         * 3. STREAM_REACHED_LIVE_POINT
         * 4. STREAM_ERROR
         *
         * For STREAM_REACHED_END and STREAM_REACHED_START, we have already mapped them into

         *  MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE events, and for STREAM_ERROR, we mapped
         *  it to MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE. STREAM_REACHED_LIVE_POINT is simply
         *  ignored since it's for TSTV only.
         *
         */

        status = PLAYERBASE_InformStreamStateToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            payload->stream_status );

        if ( payload->stream_status == STREAM_ERROR )
        {
            /* Errors occured during playback. Need to stop current session's playback */
            ActualStopPlay();
        }
    } while (0);

    return status;
}

/* Only available for IP VOD: Migrated from player.c(AppEngine) */
static STATUS HandlePlayerBufferStatus( void *p_payload )
{
    STATUS status = OK;
    PLAYER_VOD_STATE current_player_state;
    PL_PLAYER_BUFFER_STATUS    *payload = ( PL_PLAYER_BUFFER_STATUS * )p_payload;

    do
    {
        if ( payload == NULL )
        {
            status = NOT_OK;
            break;

        }

        current_player_state = GetCurrentState();

        if ( BUFFER_UNDERFLOW == payload->buffer_status )
        {
            if ( current_player_state == PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS )
            {
                SetCurrentState( PLAYER_VOD_STATE_BUFFERING );
                PLAYERBASE_InformStatusChangesToMP(
                    f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                    PLAYER_VOD_STATE_BUFFERING );
                EPGE_DBG(("[VOD] BUFFERING"));
            }
        }
        else if (BUFFER_UNDERFLOW_RECOVERED == payload->buffer_status)
        {
            if ( current_player_state == PLAYER_VOD_STATE_BUFFERING )
            {
                SetCurrentState( PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS );
                PLAYERBASE_InformStatusChangesToMP(
                    f_player_vod_session.vod_player_handles.vod_player_mp_handle,
                    PLAYER_VOD_STATE_PLAYBACK_IN_PROGRESS );
                EPGE_DBG(("[VOD] BUFFERING OVER"));
            }
        }
        else
        {
            status = NOT_OK;
        }
    } while (0);

    return status;
}

static STATUS HandleHeartBeatStatus( void *p_payload )
{
    PL_PLAYER_HEARTBEAT_STATUS *payload = ( PL_PLAYER_HEARTBEAT_STATUS * )p_payload;

    /* From vodplayr.c and Java code:
    * 1. Abstract error_code from payload
    * 2. Store it into some global var.
    * 3. Get error group code(CR 88 may need error_code to be precise error reasons)
    * 4. Listener may do a lot of things accordingly(may include stop of playback session
    *      in case counts of ping timeout exceeds limitation ).
    *     refer to VODPlaybackController.notifyServerStatus();
    * 5. Notify MP about the failure -----> ONLY THIS STEP IS NECESSARY.
    */

    EPGE_DBG(("[VOD] HEART_BEAT_STATUS: %d, status = %d", payload->server_type, payload->status_code));
    if ( payload->status_code != OK )
    {
        PLAYERBASE_InformErrorsToMP(
            f_player_vod_session.vod_player_handles.vod_player_mp_handle,
            MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT,
            0 );

    }

    return OK;
}

static STATUS SetCurrentState( PLAYER_VOD_STATE new_state )
{
    STATUS status = OK;
    f_player_vod_session.vod_player_playback_state.vod_player_status = new_state;
    return status;
}

static PLAYER_VOD_STATE GetCurrentState()
{
    return ( f_player_vod_session.vod_player_playback_state.vod_player_status );
}

#endif /* FEATURE_CABLE_VOD || FEATURE_IP_VOD */

