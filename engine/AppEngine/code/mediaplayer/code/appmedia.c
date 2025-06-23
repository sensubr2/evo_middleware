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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  AppMedia.c                                          *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for Media player                          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "device.h"

#ifdef FEATURE_IP_HTTP_TS_PLAYBACK
#include <string.h> /* for strcmp */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif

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

/* Girgit */
#include "gimtypes.h"

/* AppEngine includes */
#include "client_cfg.h"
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
#include "mediaplayer.h"
#include "playerbase.h"
#include "player.h"
#include "clientdef.h"
#include "client_cfg.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
/* XTV includes */
#include "xtv1_037.h"
#include "xtvtypes.h"

#include "apisienq.h"
#include "apisvm.h"
#include "appmgr.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "api_vod.h"
#include "apierror.h"

#include "memcfg.h"
#include "appvod.h"
#include "appmgrimplvod.h"

#include "appmedia.h"
#include "applog.h"

/* Macro Definitions */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_APPMEDIA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Creates the Media player*/
STATUS ENGAPIMediaCreatePlayer(_out_ MEDIA_PLAYER_DATA *data)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaCreatePlayer()"));

    status = APICreatePlayer (data->player_type, &(data->player_handle));
    EPGE_DBG(("ENGAPIMediaCreatePlayer() Status = %d, "
                    "data->player_handle [%d]", status, data->player_handle));

    return status;
}

/*  Destroys the Media player */
STATUS ENGAPIMediaDestroyPlayer(_in_ MEDIA_PLAYER_DATA *data)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaDestroyPlayer()"));

    status = APIDestroyPlayer (data->player_handle);
    EPGE_DBG(("ENGAPIMediaDestroyPlayer()  Status = %d ", status));

    return status;
}

/* Creates Player Session  */
STATUS ENGAPIMediaCreatePlayerSessionEx(_in_ ULONG player_handle, _out_ ULONG *session_handle)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaCreatePlayerSessionEx()"));

    status =  APICreatePlayerSessionEx(player_handle, session_handle);

    EPGE_DBG((" ENGAPIMediaCreatePlayerSessionEx(): APICreatePlayerSessionEx"
        " returned Status = %d session_handle=%x", status,*session_handle));

    return status;
}

/*start player session*/
STATUS ENGAPIMediaStartPlayerSession(_in_ ULONG player_handle, _in_ ULONG session_handle)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaStartPlayerSession()"));

    status = APIStartPlayerSession(player_handle, session_handle);

    EPGE_DBG(("ENGAPIMediaStartPlayerSession(): APIStartPlayerSession()"
                                        " returned status = %d ", status));

    return status;
}

/* Destroys the Media session*/
STATUS ENGAPIMediaDestroyPlayerSession(_in_ MEDIA_PLAYER_DATA *data)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaDestroyPlayerSession()"));

    VIDEOGUARD_CaOverrideClearModePermission(FALSE);

    status = APIDestroyPlayerSession (data->player_handle, data->session_handle);

    EPGE_DBG((" ENGAPIMediaDestroyPlayerSession() Status = %d ", status));

    return status;
}

/* Configure Player session parameters. */
STATUS ENGAPIMediaSetPlayerSessionParameter(_in_ ULONG player_handle, _in_ ULONG session_handle,
                                            _in_ PLAYER_PARAMETER_TYPE parameter_type,
                                            _in_ PLAYER_PARAMETER *parameter)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaSetPlayerSessionParameter"));

    status =  APISetPlayerSessionParameter(player_handle, session_handle,parameter_type,parameter);

    EPGE_EXIT_DBG(("ENGAPIMediaSetPlayerSessionParameter"));
    return status;
}

/* Starts playing from the Media server*/
STATUS ENGAPIMediaStartPlay(MEDIA_PLAYER_DATA *data,UBYTE *content_location,USHORT content_location_len,
                         EVENT_REF *args_event_ref,ULONG start_position, ULONG stop_position)
{
    STATUS status               = ERROR;
    GENERIC_EVENT_REF event_ref = {0};

    ULONG   fd_state = PLAYER_CLEAR_MODE_DISABLE;

    EPGE_ENTRY_DBG(("ENGAPIMediaStartPlay()"));
    event_ref.tag = EVENT_REF_TAG_DVB;
    event_ref.event_ref.dvb_ref.event_id = args_event_ref->event_id;
    event_ref.event_ref.dvb_ref.service_id = args_event_ref->service_id;
    event_ref.event_ref.dvb_ref.transport_stream_id = args_event_ref->transport_stream_id;
    event_ref.event_ref.dvb_ref.original_network_id = args_event_ref->original_network_id;

    EPGE_DBG(("ENGAPIMediaStartPlay(): content_location = [%s]",content_location));

    status = CLIENT_GetPlayerFDConfiguration(PLAYER_CLEARMODE_SUPPORT, &fd_state);

    EPGE_DBG(("HandlePlayerSessionCreateSuccess: CLIENT_GetPlayerFDConfiguration - status[%d] fd_state[%d]",
        status, fd_state));

    if(PLAYER_CLEAR_MODE_ENABLE == fd_state)
    {
        VIDEOGUARD_CaOverrideClearModePermission(TRUE);
    }

    status = APIStartPlay(data->player_handle, data->session_handle, event_ref,content_location,
                        content_location_len, start_position, stop_position,
                        data->speed_num, data->speed_den, NULL);

    EPGE_DBG((" ENGAPIMediaStartPlay() Status = %d ", status));

    return status;
}

/* Stops playback */
STATUS ENGAPIMediaStopPlay(_in_ MEDIA_PLAYER_DATA *data)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaStopPlay()"));

    status = APIStopPlay (data->player_handle, data->session_handle);

    EPGE_DBG((" ENGAPIMediaStopPlay() Status = %d ", status));

    return status;
}

/* Sets the position in the stream to play from*/
STATUS ENGAPIMediaSetPosition(_in_ MEDIA_PLAYER_DATA *data,_in_ UBYTE  whence,_in_ ULONG offset)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaSetPosition()"));

    status =  APISetPosition (data->player_handle, data->session_handle, offset, whence);

    EPGE_DBG((" ENGAPIMediaSetPosition() Status = %d ", status));

    return status;
}

/* Sets the speed at which the stream should be played */
STATUS ENGAPIMediaSetSpeed(_in_ MEDIA_PLAYER_DATA *data,_in_ ULONG pos)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaSetSpeed()"));

    status = APISetSpeed (data->player_handle, data->session_handle,
        data->speed_num, data->speed_den, pos);

    EPGE_DBG((" ENGAPIMediaSetSpeed() Status = %d ", status));

    return status;
}

/*  Gets the current stream position */
STATUS ENGAPIMediaGetPosition(_in_ MEDIA_PLAYER_DATA *data,_out_ ULONG *pos_in_ms)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaGetPosition()"));

    status = APIGetPosition (data->player_handle, data->session_handle, pos_in_ms);

    EPGE_DBG((" ENGAPIMediaGetPosition() Status = %d ", status));

    return status;
}

/*Gets the current stream duration*/
STATUS ENGAPIMediaGetDuration(_in_ MEDIA_PLAYER_DATA *data,_out_ ULONG *dur_in_ms)
{
    STATUS status = ERROR;
    PLAYER_PARAMETER    player_param        = { 0 };

    EPGE_ENTRY_DBG(("ENGAPIMediaGetDuration()"));

    status = APIGetPlayerSessionParameter(data->player_handle,data->session_handle,PLAYER_PARAM_TYPE_CONTENT_DURATION,&player_param);
    EPGE_DBG(("ENGAPIMediaGetDuration: APIGetPlayerSessionParameter status[%d]", status));

    if (status == OK)
    {
        *dur_in_ms = player_param.content_duration.duration;

        EPGE_DBG(("ENGAPIMediaGetDuration: duration[%lu]", *dur_in_ms));
    }

    EPGE_DBG((" ENGAPIMediaGetDuration() Status = %d ", status));

    return status;
}


/* Gets the stream speed */
STATUS ENGAPIMediaGetSpeed(_in_out_ MEDIA_PLAYER_DATA  *data)
{
    STATUS  status  = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaGetSpeed()"));

    status = APIGetSpeed(data->player_handle, data->session_handle,
                       &(data->speed_num), &(data->speed_den));

    EPGE_DBG((" ENGAPIMediaGetSpeed() Status = %d ", status));

    return status;
}

/* Gets the status of stream */
STATUS ENGAPIMediaGetPlayerStreamStatus(_in_ MEDIA_PLAYER_DATA *data,
    _out_ PLAYER_STREAM_STATUS *stream_status)
{
    STATUS            status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaGetPlayerStreamStatus()"));

    status = APIGetPlayerStreamStatus (data->player_handle, data->session_handle, stream_status);

    EPGE_DBG((" ENGAPIMediaGetPlayerStreamStatus() Status = %d ", status));

    return status;
}

/* Gets the Group code of the given error. */
STATUS ENGAPIMediaGetErrorGroupCode(_in_ USHORT error_code,_out_ USHORT* group_code)
{
    STATUS       status   = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIMediaGetErrorGroupCode"));
    if(group_code != NULL)
    {
        EPGE_DBG(("ENGAPIMediaGetErrorGroupCode error_code= 0x%x",error_code));
        switch(error_code)
        {
            case IP_PLAYER_MEMORY_ERROR:
            case IP_PLAYER_SOCKET_ERROR:
            case IP_PLAYER_INTERN_ERROR:
            case IP_PLAYER_CRITICAL_ERROR:
            case IP_PLAYER_CLIENT_CREATE_FAILURE:
            case IP_PLAYER_MAX_PLAYERS_CREATED:
            case IP_PLAYER_INVALID_SESSION:
            case IP_PLAYER_MAX_SESSIONS_CREATED:
            case IP_PLAYER_INVALID_CLIENT_HANDLE:
            case IP_PLAYER_SVM_INTERN_ERROR:
            case IP_PLAYER_CLOSE_FAILURE:
            case IP_PLAYER_RTP_HEADER_ERROR:
            case IP_PLAYER_TICKET_CREATION_ERROR:
            case IP_PLAYER_AUHORISATION_ERROR:
            case IP_PLAYER_DECRYPTION_FAILURE:
            case IP_PLAYER_INVALID_FECM:
                    *group_code = VOD_GENERAL;
                    break;

            case IP_PLAYER_SRM_ERROR:
            case IP_PLAYER_SRM_NOT_AVAILABLE:
            case IP_PLAYER_SRM_REQUEST_TIMED_OUT:
            case IP_PLAYER_SRM_INVALID_SGP_ERROR:
            case IP_PLAYER_SRM_NO_BANDWIDTH_ERROR:
            case IP_PLAYER_SRM_AUHORISATION_ERROR:
            case IP_PLAYER_SRM_INVALID_ASSET_ERROR:
            case IP_PLAYER_SRM_INFO_UNAVAILABLE:
            case IP_PLAYER_SRM_NAME_RESOLUTION_FAILED:
            case IP_PLAYER_ICHANNEL_CONNECT_ERROR:
            case IP_PLAYER_ICHANNEL_INFO_UNAVAILABLE:
            case IP_PLAYER_ICHANNEL_NAME_RESOLUTION_FAILED:
            case IP_PLAYER_SRM_SESSION_TERMINATED:
            case IP_PLAYER_SRM_SERVER_ERROR:
            case IP_PLAYER_SRM_SERVER_INTERNAL_ERROR:
            case IP_PLAYER_SRM_BANDWIDTH_LIMIT_EXCEEDED:
            case IP_PLAYER_SRM_SESSION_IN_PROGRESS:
            case IP_PLAYER_SRM_DOWNSTREAM_FAILURE:
            case IP_PLAYER_SRM_STREAM_MARKER_MISMATCH:
            case IP_PLAYER_SRM_ENCRYPTION_ENGINE_FAILURE:
            case IP_PLAYER_SRM_STREAM_BANDWIDTH_EXCEEDS:
            case IP_PLAYER_SRM_DOWNSTREAM_DESTINATION_UNREACHABLE:
            case IP_PLAYER_SRM_COMPONENT_ENCRYPTION_FAILURE:
            case IP_PLAYER_SRM_ECMG_SESSION_FAILURE:
            case IP_PLAYER_SRM_TICKET_EXPIRED:
            case IP_PLAYER_SRM_PLAYOUT_RESUMED:
            case IP_PLAYER_SRM_INVALID_REQUEST:
            case IP_PLAYER_SRM_NOT_SUPPORTED:
            case IP_PLAYER_SRM_PRECONDITION_FAILURE:
            case IP_PLAYER_SRM_PAYMENT_REQUIRED:
            case IP_PLAYER_SRM_PARAM_ERROR:
            case IP_PLAYER_SRM_INVALID_SESSION:
            case IP_PLAYER_SRM_ASSET_NOT_FOUND:
            case IP_PLAYER_SRM_PARAM_NOT_UNDERSTOOD:
            case IP_PLAYER_SRM_INVALID_CLIENT_SESSION:
            case IP_PLAYER_SRM_INVALID_METHOD:
            case IP_PLAYER_SRM_UNSUPPORTED_TRANSPORT:
            case IP_PLAYER_SRM_VERSION_NOT_SUPPORTED:
            case IP_PLAYER_SRM_SERVICE_UNAVAILABLE:     
                    *group_code = SRM_COMM;
                    break;

            case IP_PLAYER_SRV_REP_ERROR:
            case IP_PLAYER_SRV_REP_UNKNOWN:
            case IP_PLAYER_SRV_REP_CONNECT_ERROR:
            case IP_PLAYER_SRV_REP_TIMEOUT:
            case IP_PLAYER_SRV_HEADER_ERROR:
            case IP_PLAYER_SRV_FIND_RETRIES_ERROR:
            case IP_PLAYER_SRV_RECONNECT:
            case IP_PLAYER_INVALID_ASSET_ERROR:
            case IP_PLAYER_SRV_NO_BANDWIDTH_ERROR:
            case IP_PLAYER_SRV_INFO_UNAVAILABLE:
            case IP_PLAYER_SRV_NAME_RESOLUTION_FAILED:
            case IP_PLAYER_SETSPEED_ERROR:
            case IP_PLAYER_SET_POSITION_ERROR:
            case IP_PLAYER_STREAM_NOT_YET_STARTED:
            case IP_PLAYER_INVALID_STREAM_OPERATION:
            case IP_PLAYER_INVALID_POSITION:
            case IP_PLAYER_INVALID_SPEED:
            case IP_PLAYER_STREAM_ALREADY_STOPPED:
            case IP_PLAYER_PLAY_OVER_ERROR:
            case IP_PLAYER_DATA_RECV_TIMEOUT:
            case IP_PLAYER_SRV_PARAM_ERROR:
            case IP_PLAYER_SRV_INVALID_SESSION:
            case IP_PLAYER_SRV_INVALID_REQUEST:
            case IP_PLAYER_SRV_INVALID_RANGE:
            case IP_PLAYER_SRV_NOT_SUPPORTED:
            case IP_PLAYER_SRV_PLAYOUT_STALLED:
            case IP_PLAYER_SRV_PRECONDITION_FAILURE:
            case IP_PLAYER_SRV_PARAM_NOT_UNDERSTOOD:
            case IP_PLAYER_SRV_INVALID_CLIENT_SESSION:
            case IP_PLAYER_SRV_INVALID_METHOD:
            case IP_PLAYER_SRV_HEADER_INVALID_RANGE:
            case IP_PLAYER_SRV_VERSION_NOT_SUPPORTED:
            case IP_PLAYER_SRV_SERVICE_UNAVAILABLE:    
                    *group_code = VOD_SERVER_COMM;
                    break;

            case IP_PLAYER_PAS_ERROR:
            case IP_PLAYER_FAILED_TO_GET_METADATA:
            case IP_PLAYER_PAS_INFO_UNAVAILABLE:
            case IP_PLAYER_PAS_NAME_RESOLUTION_FAILED:
                    *group_code = XTVS_COMM;
                    break;

            case IP_PLAYER_SGW_ERROR:
            case IP_PLAYER_SGW_CONNECT_ERROR:
            case IP_PLAYER_SGW_AUTHORISATION_ERROR:
            case IP_PLAYER_SGW_REQUEST_TIMED_OUT:
            case IP_PLAYER_SGW_INFO_UNAVAILABLE:
            case IP_PLAYER_SGW_NAME_RESOLUTION_FAILED:
                    *group_code = SGW_COMM;
                    break;

            case IP_PLAYER_HTTP_ERROR:
            case IP_PLAYER_HTTP_OK:
            case IP_PLAYER_HTTP_ERROR_UNSPECIFIED:
            case IP_PLAYER_HTTP_ERROR_UNKNOWN:
            case IP_PLAYER_HTTP_REQUEST_TIMED_OUT:
            case IP_PLAYER_HTTP_BAD_SYNTAX:
            case IP_PLAYER_PROTOCOL_NOT_SUPPORTED:
            case IP_PLAYER_HTTP_CONNECTION_FAILED:
            case IP_PLAYER_HTTP_CONTENT_NOT_FOUND:
            case IP_PLAYER_HTTP_INVALID_URL:
            case IP_PLAYER_HTTP_OBJECT_REDIRECTED:
            case IP_PLAYER_HTTP_INTERNAL_ERROR:
            case IP_PLAYER_HTTP_SERVER_ERROR:
            case IP_PLAYER_HTTP_NETWORK_DOWN:
            case IP_PLAYER_HTTP_CONNECTION_REFUSED:
            case IP_PLAYER_HTTP_ACCESS_FORBIDDEN:
            case IP_PLAYER_HTTP_NAME_LOOKUP_FAILED:
            case IP_PLAYER_HTTP_CONTENT_GONE:
                    *group_code = HTTP_GENERAL;
                    break;

            default:
                    EPGE_ERROR_DBG(("group_code UNKNOWN"));
                    *group_code = (USHORT)UNKNOWN_ERROR_TYPE;
        }
        status = OK;
        EPGE_DBG(("ENGAPIMediaGetErrorGroupCode(): return group code = %u, ", *group_code));
    }
    EPGE_DBG(("ENGAPIMediaGetErrorGroupCode(): Return Status = %u ",status));
    return status;
}
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK */

