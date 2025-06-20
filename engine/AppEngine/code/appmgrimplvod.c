/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*           Test line pls. ignore this                                        *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name             :  AppEngine                                      *
*  Task/Module Name         :  VOD support                                    *
*  File Name                :  Appmgrimplvod.c                                *
*  Author                   :  Arunkumar.C                                    *
*  Originated               :                                                 *
*                                                                             *
*  Description              :  Wrapper to isolate AppMgr structures           *
*                               and macros  from AppEngine                    *
*                           :                                                 *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:     $$Date:     $                                 *
*                                                                             *
******************************************************************************/

#include "type.h"

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include <string.h>
#include "apitype.h"
#include "apigui.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "xtvtypes.h"

#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "appmgr.h"
#include "appvod.h"
#include "appmgrimplvod.h"
#include "apiplay.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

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

/* AppEngine */
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "onsim.h"
#include "system.h"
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

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
		 #define EPGE_DBG(params)  EPGE_APPMGRIMPLVOD_DBG(params)
#else
	#define EPGE_DBG(params)

#endif

static STATUS PlayerStatusToAppmgrStatus(STATUS ipplayer_status);
static ULONG AppmgrPosToPlayerPos(ULONG appmgr_position);

/*Static functions*/
/*****************************************************************************
*
* Function Name :   PlayerStatusToAppmgrStatus
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
static STATUS PlayerStatusToAppmgrStatus(STATUS player_status) /*Converts player status to AppMgr status */
{
    STATUS appmgr_status;

    EPGE_DBG(("PlayerStatusToAppmgrStatus player_status= 0x%x",player_status));

    switch(player_status)
    {
        case OK:
            appmgr_status = OK;
            break;

        case SESSION_OPEN_ERROR:
            appmgr_status = APPMGR_VOD_SESSION_OPEN_ERROR;
            break;

        case IP_NOT_SUPPORTED:
            appmgr_status = APPMGR_VOD_IP_NOT_SUPPORTED;
            break;

        case IP_CONNECTIVITY_LOST:
            appmgr_status = APPMGR_VOD_IP_CONNECTIVITY_LOST;
            break;

        case DEMAND_SI_ERROR:
            appmgr_status = APPMGR_VOD_DEMAND_SI_ERROR;
            break;

        case INVALID_FILENAME:
            appmgr_status = APPMGR_VOD_INVALID_FILENAME;
            break;

        case ON_DEMAND_SERVER_NOT_SET:
            appmgr_status = APPMGR_VOD_ON_DEMAND_SERVER_NOT_SET;
            break;

        case RETURN_BUFFER_NOT_VALID:
            appmgr_status = APPMGR_VOD_RETURN_BUFFER_NOT_VALID;
            break;

        case MEMORY_REQUEST_ERROR:
            appmgr_status = APPMGR_VOD_MEMORY_REQUEST_ERROR;
            break;

        case ON_DEMAND_SERVERS_NOT_AVAILABLE:
            appmgr_status = APPMGR_VOD_ON_DEMAND_SERVERS_NOT_AVAILABLE;
            break;

        case TFTP_REQUEST_ERROR:
            appmgr_status = APPMGR_VOD_TFTP_REQUEST_ERROR;
            break;

        case TFTP_BAD_REQUEST:
            appmgr_status = APPMGR_VOD_TFTP_BAD_REQUEST;
            break;

        case IP_CARRIER_NOT_PRESENT:
            appmgr_status = APPMGR_VOD_IP_CARRIER_NOT_PRESENT;
            break;

        default:
            appmgr_status = ERROR;
            EPGE_ERROR_DBG(("PlayerStatusToAppmgrStatus ERROR"));
            break;
    }
	EPGE_DBG((" PlayerStatusToAppmgrStatus()appmgr_status = %d",appmgr_status));
    return appmgr_status;
}

/*****************************************************************************
*
* Function Name :   AppmgrPosToPlayerPos
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :   the player position
*
*****************************************************************************/
static ULONG AppmgrPosToPlayerPos(ULONG appmgr_position)
{
    ULONG  player_position;

    switch(appmgr_position)
    {
        case APPMGR_VOD_CUR_POSITION:
            player_position = CURRENT_POSITION;
            break;

        case APPMGR_VOD_END_POSITION:
            player_position = END_POSITION;
            break;

        case APPMGR_VOD_BEGINNING_POSITION:
            player_position = BEGINNING_POSITION;
            break;

        default:
            player_position = appmgr_position;
            break;
    }
	EPGE_DBG((" AppmgrPosToPlayerPos() appmgr_position = 0x%x player_position = 0x%x in HEX",appmgr_position,player_position));
    return player_position;
}


/*Extern functions*/
/*****************************************************************************
*
* Function Name :   iADKCreatePlayer
* Description   :   Creates the VOD player
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKCreatePlayer(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data = {0};
    APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA  *create_player_data = (APPMGR_CB_IPPLAYER_CREATE_PLAYER_DATA *)data;

    EPGE_DBG((" iADKCreatePlayer() create_player_data = 0x%X player_type = %d", create_player_data, create_player_data->player_type));

    if(create_player_data != NULL)
    {
        switch(create_player_data->player_type)
        {
            case APPMGR_IP_PLAYER:
                player_data.player_type = IP_PLAYER;
                break;
            case APPMGR_CABLE_PLAYER:
                player_data.player_type = VOD_CABLE_PLAYER;
                break;
            default:
                EPGE_ERROR_DBG(("iADKCreatePlayer Invalid Player Type"));
                break;
        }
        EPGE_DBG((" iADKCreatePlayer() player_data.playertype = %d ", player_data.player_type));
        status = ENGAPIVodCreatePlayer(&player_data);

        EPGE_DBG(("  ENGAPIVodCreatePlayer() Status = %d",status));
        *(create_player_data->player_handle) = player_data.player_handle;
        EPGE_DBG(("  iADKCreatePlayer() Status = %d player_handle = 0x%x", status,*(create_player_data->player_handle)));
    }
    else
    {
        EPGE_ERROR_DBG(("create_player_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);;
}

/*****************************************************************************
*
* Function Name :   iADKDestroyPlayer
* Description   :   Destroys the VOD player
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKDestroyPlayer(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA  *destroy_player_data = (APPMGR_CB_IPPLAYER_DESTROY_PLAYER_DATA *)data;

	EPGE_DBG(("iADKDestroyPlayer destroy_player_data= %d",destroy_player_data));

	if(destroy_player_data != NULL)
	{
		player_data.player_handle = destroy_player_data->player_handle;

		EPGE_DBG(("iADKDestroyPlayer player_data.player_handle =%d",player_data.player_handle));
        status = ENGAPIVodDestroyPlayer(&player_data);

		EPGE_DBG(("ENGAPIVodDestroyPlayer status=%d",status));
	}
    else
    {
        EPGE_ERROR_DBG(("destroy_player_data is NULL"));
    }

	return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKCreatePlayerSession
* Description   :   Creates VOD session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKCreatePlayerSession(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    SESSION_DATA session_data;
    APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION_DATA  *create_player_session_data = (APPMGR_CB_IPPLAYER_CREATE_PLAYER_SESSION_DATA *)data;

    if(create_player_session_data != NULL)
    {
        player_data.player_handle = create_player_session_data->player_handle;
        session_data.fecm = create_player_session_data->fecm;
        session_data.fecm_len = create_player_session_data->fecm_len;
        session_data.assetID = create_player_session_data->assetID;
        session_data.assetID_len = create_player_session_data->assetID_len;

        EPGE_DBG(("iADKCreatePlayerSession player_data.player_handle=0x%x session_data.fecm_len=%d session_data.assetID=%s session_data.assetID_len=%d",player_data.player_handle,session_data.fecm_len,session_data.assetID,session_data.assetID_len));

        status = ENGAPIVodCreatePlayerSession(&player_data, &session_data);
        EPGE_DBG(("ENGAPIVodCreatePlayerSession status=%d",status));
        *(create_player_session_data->session_handle) = player_data.session_handle;
    }
    else
    {
        EPGE_ERROR_DBG(("create_player_session_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*Below function is  exactly same as iADKVOD2CreatePlayerSession(). Function goes added because of change in session create info structure.*/
/*iADKVOD2CreatePlayerSession can be removed once below function is teted for ALL VOD2 boxes*/
/*****************************************************************************
*
* Function Name :   iADKStartPlayerSession
* Description   :   start player session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKStartPlayerSession(ULONG opId, void *data)
{
	STATUS status = ERROR;
	APPMRE_SESSION_START_PLAYER_SESSION *session_data = (APPMRE_SESSION_START_PLAYER_SESSION *)data;

    if(session_data != NULL)
    {
        status = ENGAPIStartPlayerSession(session_data->player_handle,session_data->session_handle);
        EPGE_DBG(("iADKStartPlayerSession ENGAPIStartPlayerSession status = %d ",status));
    }
    else
    {
        EPGE_ERROR_DBG(("session_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKVOD2CreatePlayerSession
* Description   :   Creates VOD2 session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKVOD2CreatePlayerSession(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    VOD2SESSION_DATA session_data;
    APPMGR_CB_CABLEPLAYER_CREATE_PLAYER_SESSION_DATA  *create_player_session_data = (APPMGR_CB_CABLEPLAYER_CREATE_PLAYER_SESSION_DATA *)data;

    if(create_player_session_data != NULL)
    {
        player_data.player_handle = create_player_session_data->player_handle;
        session_data.fecm = create_player_session_data->fecm;
        session_data.fecm_len = create_player_session_data->fecm_len;
        session_data.assetID = create_player_session_data->assetID;
        session_data.assetID_len = create_player_session_data->assetID_len;

        session_data.offering_id = create_player_session_data->offering_id;
        session_data.offering_id_len= create_player_session_data->offering_id_len;
        session_data.service_name = create_player_session_data->service_name;
        session_data.service_name_len = create_player_session_data->service_name_len;
        session_data.flags = create_player_session_data->flags;
        session_data.group_id       = create_player_session_data->group_id;

        EPGE_DBG(("iADKVOD2CreatePlayerSession player_data.player_handle=0x%x session_data.fecm_len=%d session_data.assetID=%s session_data.assetID_len=%d",player_data.player_handle,session_data.fecm_len,session_data.assetID,session_data.assetID_len));
        EPGE_DBG(("iADKVOD2CreatePlayerSession session_data.offering_id_len=%d session_data.service_name_len=%d session_data.flags=%s  session_data.group_id=%d",session_data.offering_id_len,session_data.service_name_len,session_data.flags, session_data.group_id));

        status = ENGAPIVod2CreatePlayerSession(&player_data, &session_data);

        EPGE_DBG(("ENGAPIVod2CreatePlayerSession status = %d",status));
        *(create_player_session_data->session_handle) = player_data.session_handle;
    }
    else
    {
        EPGE_ERROR_DBG(("create_player_session_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKDestroyPlayerSession
* Description   :   Destroys the VOD session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKDestroyPlayerSession(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA  *destroy_plyr_ses_data = (APPMGR_CB_IPPLAYER_DESTROY_PLAYER_SESSION_DATA *)data;
    if(destroy_plyr_ses_data != NULL)
    {
        player_data.player_handle = destroy_plyr_ses_data->player_handle;
        player_data.session_handle = destroy_plyr_ses_data->session_handle;
        EPGE_DBG(("iADKDestroyPlayerSession player_data.player_handle = 0x%x player_data.session_handle=0x%x",player_data.player_handle,player_data.session_handle));

        status = ENGAPIVodDestroyPlayerSession(&player_data);
        EPGE_DBG(("ENGAPIVodDestroyPlayerSession status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("create_player_session_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKStartPlay
* Description   :   Starts playing from the VOD server
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKStartPlay(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    EVENT_REF ev_ref;
    APPMGR_CB_IPPLAYER_START_PLAY_DATA  *start_play_data = (APPMGR_CB_IPPLAYER_START_PLAY_DATA *)data;
    ULONG  start_position, stop_position;

    if(start_play_data != NULL)
    {
        player_data.player_handle = start_play_data->player_handle;
        player_data.session_handle = start_play_data->session_handle;
        player_data.speed_num = start_play_data->speed_num;
        player_data.speed_den = start_play_data->speed_den;
        ev_ref.service_id = start_play_data->service_id;
        ev_ref.event_id = start_play_data->event_id;
        ev_ref.transport_stream_id = start_play_data->transport_stream_id;
        ev_ref.original_network_id = start_play_data->original_network_id;

        /* Convert positions */
        start_position = AppmgrPosToPlayerPos(start_play_data->start_position);
        stop_position = AppmgrPosToPlayerPos(start_play_data->stop_position);

        EPGE_DBG(("iADKStartPlay player_data.player_handle = 0x%x player_data.session_handle=0x%x start_position=%d stop_position=%d",player_data.player_handle,player_data.session_handle,start_position,stop_position));
        EPGE_DBG(("iADKStartPlay player_data.speed_num = 0x%x player_data.speed_den=0x%x",player_data.speed_num,player_data.speed_den));
        EPGE_DBG(("iADKStartPlay ev_ref.service_id = 0x%x ev_ref.event_id=0x%x ev_ref.transport_stream_id=0x%x ev_ref.original_network_id=0x%x",ev_ref.service_id,ev_ref.event_id,ev_ref.transport_stream_id,ev_ref.original_network_id));
        status = ENGAPIVodStartPlay(&player_data,start_play_data->contentLocation,start_play_data->contentLocation_len, &ev_ref, start_position, stop_position);
        EPGE_DBG(("ENGAPIVodStartPlay status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("start_play_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKStopPlay
* Description   :   Stops playback
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKStopPlay(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_STOP_PLAY_DATA  *stop_play_data = (APPMGR_CB_IPPLAYER_STOP_PLAY_DATA *)data;
    if(stop_play_data != NULL)
    {
        player_data.player_handle = stop_play_data->player_handle;
        player_data.session_handle = stop_play_data->session_handle;

        EPGE_DBG(("iADKStopPlay player_data.player_handle = 0x%x player_data.session_handle=0x%x",player_data.player_handle,player_data.session_handle));

        status = ENGAPIVodStopPlay(&player_data);
        EPGE_DBG(("ENGAPIVodStopPlay status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("stop_play_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKSetPosition
* Description   :   Sets the position in the stream to play from
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKSetPosition(ULONG opId, void *data)
{
    STATUS status = ERROR;
    UBYTE  whence = 0xFF;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_SET_POSITION_DATA  *set_position_data = (APPMGR_CB_IPPLAYER_SET_POSITION_DATA *)data;
    if(set_position_data != NULL)
    {
        EPGE_DBG(("set_position_data->whence = 0x%x",set_position_data->whence));
        switch(set_position_data->whence)
        {
            case APPMGR_VOD_SEEK_SET:
                whence = PLAYER_SEEK_SET;
                break;

            case APPMGR_VOD_SEEK_CUR:
                whence = PLAYER_SEEK_CUR;
                break;

            case APPMGR_VOD_SEEK_END:
                whence = PLAYER_SEEK_END;
                break;

            default:
                EPGE_ERROR_DBG(("set_position_data->whence default case"));
                break;
        }
        player_data.player_handle = set_position_data->player_handle;
        player_data.session_handle = set_position_data->session_handle;

        EPGE_DBG(("iADKSetPosition player_data.player_handle = 0x%x player_data.session_handle=0x%x whence=0x%x set_position_data->offset=%d",player_data.player_handle,player_data.session_handle,whence,set_position_data->offset));
        status = ENGAPIVodSetPosition(&player_data, whence, set_position_data->offset);
        EPGE_DBG(("ENGAPIVodSetPosition status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("set_position_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKSetSpeed
* Description   :   Sets the speed at which the stream should be played
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKSetSpeed(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    ULONG pos;
    APPMGR_CB_IPPLAYER_SET_SPEED_DATA  *set_speed_data = (APPMGR_CB_IPPLAYER_SET_SPEED_DATA *)data;

    if(set_speed_data != NULL)
    {
    	player_data.player_handle = set_speed_data->player_handle;
    	player_data.session_handle = set_speed_data->session_handle;
    	player_data.speed_num = set_speed_data->speed_numerator;
    	player_data.speed_den = set_speed_data->speed_denominator;

    	/* Convert positions */
    	pos = AppmgrPosToPlayerPos(set_speed_data->position);
    	EPGE_DBG(("iADKSetSpeed player_data.player_handle = 0x%x player_data.session_handle=0x%x  player_data.speed_num=0x%x player_data.speed_den=0x%x pos=0x%x",player_data.player_handle,player_data.session_handle, player_data.speed_num,player_data.speed_den,pos));

        status = ENGAPIVodSetSpeed(&player_data, pos);
    	EPGE_DBG(("ENGAPIVodSetSpeed status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("set_speed_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetPosition
* Description   :   Gets the current stream position
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetPosition(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_GET_POSITION_DATA  *get_pos_data = (APPMGR_CB_IPPLAYER_GET_POSITION_DATA *)data;

    if(get_pos_data != NULL)
    {
        player_data.player_handle = get_pos_data->player_handle;
        player_data.session_handle = get_pos_data->session_handle;

        EPGE_DBG(("iADKGetPosition player_data.player_handle = 0x%x player_data.session_handle=0x%x",player_data.player_handle,player_data.session_handle));
        status = ENGAPIVodGetPosition(&player_data, get_pos_data->postion_in_msecs);
        EPGE_DBG(("ENGAPIVodGetPosition status = %d get_pos_data->postion_in_msecs= %d",status,*(get_pos_data->postion_in_msecs)));
    }
    else
    {
        EPGE_ERROR_DBG(("set_speed_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetSpeed
* Description   :   Gets the stream speed
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetSpeed(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_GET_SPEED_DATA  *get_speed_data = (APPMGR_CB_IPPLAYER_GET_SPEED_DATA *)data;

    if(get_speed_data != NULL)
    {
        player_data.player_handle = get_speed_data->player_handle;
        player_data.session_handle = get_speed_data->session_handle;

        EPGE_DBG(("iADKGetSpeed player_data.player_handle = 0x%x player_data.session_handle=0x%x",player_data.player_handle,player_data.session_handle));
        status = ENGAPIVodGetSpeed(&player_data);
        EPGE_DBG(("ENGAPIVodGetSpeed status=%d player_data.speed_num = 0x%x player_data.speed_den = 0x%x",status,player_data.speed_num,player_data.speed_den));

        *(get_speed_data->numerator) = player_data.speed_num;
        *(get_speed_data->denominator) = player_data.speed_den;
    }
    else
    {
        EPGE_ERROR_DBG(("get_speed_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetPlayerStreamStatus
* Description   :   Gets the status of stream
*
* Parameters    :   Player Handle and Session Handle
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetPlayerStreamStatus(ULONG opId, void *data)
{
    STATUS status = ERROR;
    PLAYER_STREAM_STATUS stream_status;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA  *get_plyr_strm_status = (APPMGR_CB_IPPLAYER_GET_PLAYER_STREAM_STATUS_DATA *)data;

    if(get_plyr_strm_status != NULL)
    {
        player_data.player_handle = get_plyr_strm_status->player_handle;
        player_data.session_handle = get_plyr_strm_status->session_handle;

        EPGE_DBG(("iADKGetPlayerStreamStatus player_data.player_handle = 0x%x player_data.session_handle=0x%x",player_data.player_handle,player_data.session_handle));
        status = ENGAPIVodGetPlayerStreamStatus(&player_data, &stream_status);
        EPGE_DBG(("ENGAPIVodGetPlayerStreamStatus status=%d stream_status = 0x%x",status,stream_status));

        if(status == OK)
        {
            switch(stream_status)
            {
                case STREAM_NOT_STARTED:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_NOT_STARTED;
                    break;
                case STREAM_PLAY:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_PLAY;
                    break;
                case STREAM_PAUSED:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_PAUSED;
                    break;
                case STREAM_FF:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_FF;
                    break;
                case STREAM_REWIND:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_REWIND;
                    break;
                case STREAM_STOPPED:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_STOPPED;
                    break;
                case STREAM_REACHED_START:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_REACHED_START;
                    break;
                case STREAM_REACHED_END:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_REACHED_END;
                    break;
                case STREAM_REACHED_LIVE_PLAY_POINT:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_REACHED_LIVE;
                    break;
                case STREAM_ERROR:
                    default:
                    *(get_plyr_strm_status->stream_status) = APPMGR_STREAM_ERROR;
                    break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("get_plyr_strm_status is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetPlayerError
* Description   :   Gets the current player error code
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetPlayerError(ULONG opId, void *data)
{
    STATUS status = ERROR;
    VOD_PLAYER_DATA player_data;
    APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR_DATA  *get_plyr_error = (APPMGR_CB_IPPLAYER_GET_PLAYER_ERROR_DATA *)data;

    if(get_plyr_error != NULL)
    {
        player_data.player_handle = get_plyr_error->player_handle;
        player_data.session_handle = get_plyr_error->session_handle;

        EPGE_DBG(("iADKGetPlayerError player_data.player_handle = 0x%x player_data.session_handle=0x%x",player_data.player_handle,player_data.session_handle));
        status = ENGAPIVodGetPlayerError(&player_data, get_plyr_error->player_error);
        EPGE_DBG(("ENGAPIVodGetPlayerError status=%d get_plyr_error->player_error = 0x%x",status,get_plyr_error->player_error));
    }
    else
    {
        EPGE_ERROR_DBG(("get_plyr_error is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetCatalogue
* Description   :   Gets the catalogue
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetCatalogue(ULONG opId, void *data)
{
    STATUS status = ERROR;
    CATALOGUE_DATA *catalogue_data = (CATALOGUE_DATA *)data;

    if(catalogue_data !=NULL)
    {
        switch((APPMGR_IP_CATALOG_SORT_TYPE)catalogue_data->sort_type)
        {
            case APPMGR_SORT_BOUQUET_ORDER:
                catalogue_data->sort_type = SORT_BOUQUET_ORDER;
                break;
			default:
				catalogue_data->sort_type = SORT_A_Z;
				break;
        }
        status = ENGAPIVodGetCatalogue(catalogue_data);
        EPGE_DBG(("ENGAPIVodGetCatalogue status = %d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("catalogue_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetSynopsis
* Description   :   Gets the event synopsis
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetSynopsis(ULONG opId, void *data)
{
    STATUS status = ERROR;
    EVENT_REF ev_ref;
    APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA  *get_synp_data = (APPMGR_CB_IPPLAYER_GET_SYNOPSIS_DATA *)data;

    if(get_synp_data != NULL)
    {
        ev_ref.event_id = get_synp_data->event_id;
        ev_ref.service_id = get_synp_data->service_id;
        ev_ref.transport_stream_id= get_synp_data->transport_stream_id;
        ev_ref.original_network_id = get_synp_data->original_network_id;

        EPGE_DBG(("iADKGetSynopsis ev_ref.event_id =0x%x ev_ref.service_id=0x%x ev_ref.transport_stream_id=0x%x ev_ref.original_network_id=0x%x",ev_ref.event_id,ev_ref.service_id,ev_ref.transport_stream_id,ev_ref.original_network_id));
        status = ENGAPIVodGetSynopsis(&ev_ref, get_synp_data->synopsis,get_synp_data->synopsis_len);
        EPGE_DBG(("ENGAPIVodGetSynopsis status =%d get_synp_data->synopsis_len=%d ",status,*(get_synp_data->synopsis_len)));
    }
    else
    {
        EPGE_ERROR_DBG(("get_synp_data is NULL"));
    }
   return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetFECM
* Description   :   Gets the FECM
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetFECM(ULONG opId, void *data)
{
    STATUS status = ERROR;
    EVENT_REF ev_ref;
    SESSION_DATA session_data;
    APPMGR_CB_IPPLAYER_GET_FECM_DATA  *get_FECM_data = (APPMGR_CB_IPPLAYER_GET_FECM_DATA *)data;

    if(get_FECM_data != NULL)
    {
        ev_ref.event_id = get_FECM_data->event_id;
        ev_ref.service_id = get_FECM_data->service_id;
        ev_ref.transport_stream_id= get_FECM_data->transport_stream_id;
        ev_ref.original_network_id = get_FECM_data->original_network_id;
        session_data.fecm = get_FECM_data->fecm;
        session_data.fecm_len = *(get_FECM_data->fecm_len);

        EPGE_DBG(("iADKGetFECM ev_ref.event_id =0x%x ev_ref.service_id=0x%x ev_ref.transport_stream_id=0x%x ev_ref.original_network_id=0x%x",ev_ref.event_id,ev_ref.service_id,ev_ref.transport_stream_id,ev_ref.original_network_id));
        status = ENGAPIVodGetFECM(&ev_ref, &session_data);
        EPGE_DBG(("ENGAPIVodGetFECM status =%d session_data.fecm_len=%d ",status,session_data.fecm_len));
    }
    else
    {
        EPGE_ERROR_DBG(("get_FECM_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetAssetID
* Description   :   Gets the Asset ID
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetAssetID(ULONG opId, void *data)
{
    STATUS status = ERROR;
    EVENT_REF ev_ref;
    SESSION_DATA session_data;
    APPMGR_CB_IPPLAYER_GET_ASSETID_DATA  *get_assetID_data = (APPMGR_CB_IPPLAYER_GET_ASSETID_DATA *)data;

    if(get_assetID_data != NULL)
    {
        ev_ref.event_id = get_assetID_data->event_id;
        ev_ref.service_id = get_assetID_data->service_id;
        ev_ref.transport_stream_id= get_assetID_data->transport_stream_id;
        ev_ref.original_network_id = get_assetID_data->original_network_id;
        session_data.assetID = get_assetID_data->assetID;
        session_data.assetID_len = *(get_assetID_data->assetID_len);

        EPGE_DBG(("iADKGetAssetID ev_ref.event_id =0x%x ev_ref.service_id=0x%x ev_ref.transport_stream_id=0x%x ev_ref.original_network_id=0x%x",ev_ref.event_id,ev_ref.service_id,ev_ref.transport_stream_id,ev_ref.original_network_id));
        status = ENGAPIVodGetAssetID(&ev_ref, &session_data);
        EPGE_DBG(("ENGAPIVodGetAssetID status =%d session_data.assetID_len=%d ",status,session_data.assetID_len));
    }
    else
    {
        EPGE_ERROR_DBG(("get_assetID_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetProgramEventList
* Description   :   Gets the program event list
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetProgramEventList(ULONG opId, void *data)
{
    STATUS status = ERROR;
    PROGRAM_EVENT_LIST_DATA *evnt_list_data = (PROGRAM_EVENT_LIST_DATA *)data;

    status = ENGAPIVodGetProgramEventList(evnt_list_data);
    EPGE_DBG(("ENGAPIVodGetProgramEventList status =%d",status));

    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetExtendedEventInfo
* Description   :   Gets extended event information
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetExtendedEventInfo(ULONG opId, void *data)
{
    STATUS status = ERROR;
    EVENT_REF ev_ref;
    APPENG_VOD_PROGRAM  vod_prg;
    APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA  *get_extnd_ev_info = (APPMGR_CB_IPPLAYER_GET_EXTENDED_EVENT_INFO_DATA *)data;

    if(get_extnd_ev_info != NULL)
    {
        memset (&vod_prg,0x00,sizeof(APPENG_VOD_PROGRAM));
        ev_ref.event_id = get_extnd_ev_info->event_id;
        ev_ref.service_id = get_extnd_ev_info->service_id;
        ev_ref.transport_stream_id= get_extnd_ev_info->transport_stream_id;
        ev_ref.original_network_id = get_extnd_ev_info->original_network_id;

        EPGE_DBG(("iADKGetExtendedEventInfo ev_ref.event_id =0x%x ev_ref.service_id=0x%x ev_ref.transport_stream_id=0x%x ev_ref.original_network_id=0x%x",ev_ref.event_id,ev_ref.service_id,ev_ref.transport_stream_id,ev_ref.original_network_id));
        status = ENGAPIVodGetExtendedEventInfo(&ev_ref, &vod_prg);
        EPGE_DBG(("ENGAPIVodGetExtendedEventInfo status =%d",status));

        memcpy(get_extnd_ev_info->vod_program, &vod_prg, sizeof(APPMGR_VOD_PROGRAM));
    }
    else
    {
        EPGE_ERROR_DBG(("get_extnd_ev_info is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*******************************************************************************
 *
 *  Function Name : iADKGetProgramGroupList
 *  Description   : Gets the groups available in the OIG.
 *  Parameters    :
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
STATUS iADKGetProgramGroupList(ULONG opId, void *data)
{
    STATUS status = ERROR;
    PROGRAM_GROUP_LIST_DATA *grp_list_data = (PROGRAM_GROUP_LIST_DATA*)data;
    if(grp_list_data != NULL)
    {
        status = ENGAPIVodGetProgramGroupList(grp_list_data);
        EPGE_DBG(("iADKGetProgramGroupList status =%d",status));
    }
    else
    {
        EPGE_ERROR_DBG(("grp_list_data is NULL"));
    }
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKGetSessionParameters
* Description   :   Gets the session parameters
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetSessionParameters(ULONG opId, void *data)
{
    STATUS status = ERROR;
    APPMGR_CB_GET_SESSION_PARAMETER_INFO *session_param_info = (APPMGR_CB_GET_SESSION_PARAMETER_INFO*)data;
    VOD_PLAYER_DATA player_data;
    PLAYER_PARAMETER_TYPE param_type;

    if (session_param_info != NULL)
    {
        player_data.player_handle = session_param_info->player_handle;
        player_data.session_handle = session_param_info->session_handle;
        status = OK;
        EPGE_DBG(("iADKGetSessionParameters opId 0x=%x player_data.player_handle=0x%x player_data.session_handle=0x%x",opId,player_data.player_handle,player_data.session_handle));

        switch(opId)
        {
            case APPMGR_CB_CABLEPLAYER_GET_EVENT_REF:
            {
                param_type = PLAYER_PARAM_TYPE_VOD_EVENT_REF;
            }
            break;
            case APPMGR_CB_CABLEPLAYER_GET_TUNING_PARAMS:
            {
                param_type = PLAYER_PARAM_TYPE_TUNING_INFO;
            }
            break;
            case APPMGR_CB_CABLEPLAYER_GET_DELIVERY_PARAMS:
            {
                param_type = PLAYER_PARAM_TYPE_DELIVERY_INFO;
            }
            break;
            case APPMGR_CB_GET_VOD_PLAYER_TYPE:
            {
                param_type = PLAYER_PARAM_TYPE_PLAYER_TYPE;
            }
            break;
            case APPMGR_CB_CABLEPLAYER_GET_VOD_SERVER_URL:
            {
                param_type = PLAYER_PARAM_TYPE_VOD_SERVER_URL;
            }
            break;
            case APPMGR_CB_CABLEPLAYER_GET_ASSET_FLAGS:
            {
                param_type = PLAYER_PARAM_TYPE_ASSET_FLAGS;
            }
            break;
            case APPMGR_CB_CABLEPLAYER_GET_TSTV_WINDOW:
            {
                param_type = PLAYER_PARAM_TYPE_TSTV_WINDOW;
            }
            break;
            default:
            {
                status = ERROR;
                EPGE_ERROR_DBG(("iADKGetSessionParameters Invalid appMgr operation ID"));
            }
            break;
        }
        if(status == OK)
        {
            status = ENGAPIVodGetSessionParameters(&player_data, param_type,
                                                   &(session_param_info->player_param_type));

            if (param_type == PLAYER_PARAM_TYPE_VOD_EVENT_REF)
            {
                session_param_info->player_param_type.param_event_ref.event_ref.event_ref.dvb_ref.original_network_id = CLIENT_GetNITCableVODotherNetworkId();
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("session_param_info is NULL"));
    }
    EPGE_DBG(("iADKGetSessionParameters status =%d",status));
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name	:	iADKCreatePlayerSessionEx
* Description		:	Get session handle
*
* Parameters		:
* Changes       	:
* Returns       		:	status
*
*****************************************************************************/
STATUS iADKCreatePlayerSessionEx(ULONG opId, void * data)
{
	STATUS status = ERROR;
	APPMGR_GET_SESSION_HANDLE  *session_handle_data = (APPMGR_GET_SESSION_HANDLE *)data;

	if(session_handle_data != NULL)
	{
		status = ENGAPICreatePlayerSessionEx(*(&session_handle_data->player_handle),session_handle_data->session_handle);
        EPGE_DBG(("ENGAPICreatePlayerSessionEx status = %d",status));
	}
    else
    {
        EPGE_ERROR_DBG(("session_handle_data is NULL"));
    }
	return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKSetSessionParameters
* Description   :   Set the session parameters
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKSetSessionParameters(ULONG opId, void * data)
{
    STATUS status = ERROR;
    APPMGR_CB_SET_SESSION_PARAMETER_INFO *params = (APPMGR_CB_SET_SESSION_PARAMETER_INFO*)data;

    if (params != NULL)
    {
        status = ENGAPISetPlayerSessionParameter(params->player_handle,params->session_handle,
            params->param_type,(PLAYER_PARAMETER*)(&(params->player_param)));
    }
    else
    {
        EPGE_ERROR_DBG(("params is NULL"));
    }
    EPGE_DBG(("iADKSetSessionParameters status = %d",status));
    return PlayerStatusToAppmgrStatus(status);
}

/*****************************************************************************
*
* Function Name :   iADKSetNWFPlbDeliveryParameters
* Description   :   Set the network file playback delivery parameters required for the VOD
*                       session creation.
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKSetNWFPlbDeliveryParameters(ULONG opId, void * data)
{
    STATUS status = ERROR;
    APPMGR_CB_NWF_PLB_DELIVERY_PARAMETERS *nwf_plb_delivery_parameters =
        (APPMGR_CB_NWF_PLB_DELIVERY_PARAMETERS*)data;

    status = ENGAPIAppVodSetNWFPlbDeliveryParameters(
        &(nwf_plb_delivery_parameters->service_ref),
        &(nwf_plb_delivery_parameters->delivery_desc_ex));
    EPGE_DBG(("iADKSetNWFPlbDeliveryParameters status = %d",status));

    return status;
}

/*****************************************************************************
*
* Function Name :   iADKClearNWFPlbDeliveryParameters
* Description   :   Clears the network file playback delivery parameters after the destroy
*                    session call from EPG is received for VOD Playback.
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKClearNWFPlbDeliveryParameters(ULONG opId, void * data)
{
    STATUS status = ERROR;
    APPMGR_CB_NWF_PLB_DELIVERY_PARAMETERS *nwf_plb_delivery_parameters =
        (APPMGR_CB_NWF_PLB_DELIVERY_PARAMETERS*)data;

    status = ENGAPIAppVodClearNWFPlbDeliveryParameters(&(nwf_plb_delivery_parameters->service_ref));
    EPGE_DBG(("iADKClearNWFPlbDeliveryParameters status = %d",status));

    return status;
}

/*****************************************************************************
*
* Function Name :   iADKRegSupplementarySec
* Description   :   Register the supplimentary section
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKRegSupplementarySec(ULONG opId, void *data)
{
    STATUS status = ERROR;

    status = ENGAPIVodRegSupplementarySec((UBYTE*)data);
    EPGE_DBG(("iADKRegSupplementarySec status =%d",status));

    return status;
}

/*****************************************************************************
*
* Function Name :   iADKIsCableVODSupported
* Description   :   Check whether Cable VOD is supported or not
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKIsCableVODSupported(ULONG opId, void *data)
{
    BOOLEAN  is_enabled = FALSE;

#ifdef FEATURE_CABLE_VOD
    is_enabled = TRUE;
#endif /* FEATURE_CABLE_VOD */
    EPGE_DBG(("iADKIsCableVODSupported is_enabled =%d",is_enabled));
    return ((STATUS) is_enabled);
}


/*****************************************************************************
*
* Function Name :   iADKIGetCableVODOtherNwID
* Description   :   Get Cable VOD Other Network ID used
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKIGetCableVODOtherNwID(ULONG opId, void *data)
{
    STATUS status = ERROR;

    if (data != NULL)
    {
        *(USHORT*)data = CLIENT_GetNITCableVODotherNetworkId();
         EPGE_DBG(("iADKIGetCableVODOtherNwID data =%d",*(USHORT*)data));
        status = OK;
    }

    return status;
}

/*****************************************************************************
*
* Function Name	:iADKIsTSIDSupportedFromSRM
* Description		: Some of the SRM server doent give TS id as a part of event referance.
*				: For Example in case of KBW SRM server [EVENTIS] doest give TSID,
*				: in that case engine need to to use barker TS id while registering supplementry
*				: section with core.This function will inform the engine whether TSID is availabe from SRM or NOT.
*
* Parameters		: opID and data pointer
* Returns       :   status
*****************************************************************************/
STATUS iADKIsTSIDSupportedFromSRM(ULONG opId, void *data)
{
    STATUS status = ERROR;

    if (data != NULL)
    {
        *(BOOLEAN*)data = CLIENT_IsVODServiceTSIDAvailabeFromSRM();
         EPGE_DBG(("iADKIsTSIDSupportedFromSRM supported =%d",*(BOOLEAN*)data));
        status = OK;
    }
    return status;
}

/*****************************************************************************
*
* Function Name : iADKResetLastSGDNITVersion
* Description   : If some project support SGD as a part of Hosuekeeing activity,
*                 then the NIT version is being set while triggering the SGD.last
*                 NIT version need to be reset if SGD fails.
* Parameters    : opID and data pointer
* Returns       :   status
*****************************************************************************/
STATUS iADKResetLastSGDNITVersion(ULONG opId, void *data)
{
    ENGAPIVodResetLastSGDNITVersion();
    return OK;
}

/*****************************************************************************
*
* Function Name :   iADKGetVODGroupID
* Description   :   Method gets the VOD service Group ID.
*
* Parameters    :   APPMGR_CB_GET_VOD_GROUP_ID_INFO structure contains groupid,acq_source
*                   and a boolean forced_acquired.
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetVODGroupID(ULONG opId, void * data)
{
    STATUS status = ERROR;
    APPMGR_CB_GET_VOD_GROUP_ID_INFO* groupid_info = (APPMGR_CB_GET_VOD_GROUP_ID_INFO*)data;
    status = ENGAPIGetVODGroupID(groupid_info->groupid_acq_source, groupid_info->force_acq,groupid_info->barker_ts_id);
    EPGE_DBG(("iADKGetVODGroupID status =%d",status));
    return status;
}

/*****************************************************************************
*
* Function Name :  iADKGetVODGroupIDInfo
* Description      :  Method gets the VOD service Group ID information.
*
* Parameters     :  APPMGR_CB_GET_VOD_GROUP_ID_INFO_EX structure contains groupid,linkage service refeance,acq_source
*                          and a boolean forced_acquired.
* Changes         :
* Returns           :  status
*
*****************************************************************************/
STATUS iADKGetVODGroupIDInfo(ULONG opId, void * data)
{
	STATUS status = ERROR;
	APPMGR_CB_GET_VOD_GROUP_ID_INFO_EX* groupid_info = (APPMGR_CB_GET_VOD_GROUP_ID_INFO_EX*)data;

	status = ENGAPIGetVODGroupIDInfo(groupid_info->info.groupid_acq_source,groupid_info->info.force_acq, &(groupid_info->group_id_ref));

	EPGE_DBG(("iADKGetVODGroupIDInfo status =%d",status));
	return status;
}

/*****************************************************************************
*
* Function Name :  iADKGetSGDFromVODTSID [APPMGR_CB_GET_SGD_FROM_VOD_BARKER_TSID]
* Description      :  Method gets the VOD service Group ID information from VOD barker TS id
*
* Parameters     :  APPMGR_SGD_FROM_VOD_BARKER_TSID structure contains groupid,linkage service refeance.
* Changes         :
* Returns           :  status
*
*****************************************************************************/
STATUS iADKGetSGDFromVODTSID(ULONG opId, void * data)
{
	STATUS status = ERROR;
	APPMGR_SGD_FROM_VOD_BARKER_TSID* groupid_info = (APPMGR_SGD_FROM_VOD_BARKER_TSID*)data;

	status = ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(groupid_info->group_id_ref,groupid_info->groupid);
	EPGE_DBG(("iADKGetSGDFromVODTSID status =%d groupid_info->groupid = %d",status,*(groupid_info->groupid)));
	return status;
}

/*****************************************************************************
*
* Function Name	:   iADKSetVODSNMPInfo
* Description		:   SET SNMP client diagnostics Info with CORE
* Parameters		:
* Changes		:
* Returns			:   status
*****************************************************************************/
STATUS iADKSetVODSNMPInfo(ULONG opId, void *data)
{
    STATUS status = ERROR;
	DIAGNOSTIC_PARAMETER	diag_info	= {{0}};
	APPMGR_CB_SET_SNMP_INFO* snmp_info	= (APPMGR_CB_SET_SNMP_INFO*)data;
	USHORT *catalouge_id	= NULL;
	ULONG  *vod_group_id	= NULL;

	if(snmp_info != NULL)
	{
	    EPGE_DBG(("iADKSetVODSNMPInfo snmp_info->diag_info_type =0x%X",snmp_info->diag_info_type));
		switch(snmp_info->diag_info_type)
		{
			case VOD_STB_CATALOGUE_ID:
				catalouge_id	= (USHORT*)(snmp_info->info) ;
				diag_info.vod_catalogue_id	= *catalouge_id;
				break;
			case VOD_SERVICE_GROUP_ID:
				vod_group_id	= (ULONG*)(snmp_info->info) ;
				diag_info.vod_service_group_id	= *vod_group_id;
				break;
			default :
				/*Do nothing*/
                EPGE_ERROR_DBG(("iADKSetVODSNMPInfo invalid snmp_info->diag_info_type"));
				break;
		}
	    status = ENGAPIVodSetSNMPInfo(snmp_info->diag_info_type,&diag_info);
	    EPGE_DBG(("iADKSetVODSNMPInfo() exit Status = %d ", status));
	}
    else
    {
        EPGE_ERROR_DBG(("snmp_info is NULL"));
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   iADKGetPlayerErrorGroupCode
* Description   :   Get the group code for give error.
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS iADKGetPlayerErrorGroupCode(ULONG opId, void *data)
{
    STATUS status = ERROR;
	APPMGR_CB_IPPLAYER_ERROR_INFO* error_info	= (APPMGR_CB_IPPLAYER_ERROR_INFO*)data;

	if(error_info != NULL)
	{
	    EPGE_DBG(("iADKGetPlayerErrorGroupCode error_info->error_code= 0x%x",error_info->error_code));
		status = ENGAPIVodGetErrorGroupCode(error_info->error_code, &(error_info->group_code));
    	EPGE_DBG(("iADKGetPlayerErrorGroupCode()  Status = %d error_info->group_code=0x%x", status,error_info->group_code));
	}
    else
    {
        EPGE_ERROR_DBG(("error_info is NULL"));
    }
    return status;
}
#endif /* #if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))*/
/*END OF FILE*/



