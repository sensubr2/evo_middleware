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
*  Task/Module Name    :  VOD support                                         *
*  File Name           :  Appvod.c                                            *
*  Author              :  Arunkumar.C                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface for VOD player                            *
*                      :                                                      *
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
#include "appmgr.h"
#include "apiplay.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "api_vod.h"
#include "apierror.h"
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

/* AppEngine includes */
#include "appmgrimplvod.h"
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "onsim.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "appvod.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_APPVOD_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*
 * This static variable is used to store the NIT version in which last SGD happen.
 * This is being used to refer the table version in the project in which SGD happen
 * as a part of housekeeping activity
 */
static UBYTE f_sgd_nit_version = 0;

/*****************************************************************************
*
* Function Name :   ENGAPIVodCreatePlayer
* Description   :   Creates the VOD player
*
* Parameters    :   _in_out_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodCreatePlayer(VOD_PLAYER_DATA *data)
{
    STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodCreatePlayer"));
    status = APICreatePlayer (data->player_type, &(data->player_handle));
    EPGE_DBG(("ENGAPIVodCreatePlayer() exit Status = %d data->player_handle=0x%x ", status,data->player_handle));
    EPGE_EXIT_DBG(("ENGAPIVodCreatePlayer"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodDestroyPlayer
* Description   :   Destroys the VOD player
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodDestroyPlayer(VOD_PLAYER_DATA *data)
{
	STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodDestroyPlayer"));
    status = APIDestroyPlayer (data->player_handle);
    EPGE_DBG(("ENGAPIVodDestroyPlayer()  Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodDestroyPlayer"));

    return status;
}


/*****************************************************************************
*
* Function Name :   ENGAPIVodCreatePlayerSession
* Description   :   Creates VOD session
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodCreatePlayerSession(VOD_PLAYER_DATA *data,SESSION_DATA *ses_data)
{
	STATUS status = ERROR;
    SESSION_CREATE_INFO session_create_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIVodCreatePlayerSession"));
    session_create_info.ip_session_create_info.fecm = ses_data->fecm;
    session_create_info.ip_session_create_info.fecm_len = ses_data->fecm_len;
    session_create_info.ip_session_create_info.assetID = ses_data->assetID;
    session_create_info.ip_session_create_info.assetID_len = ses_data->assetID_len;

    status = APICreatePlayerSession(data->player_handle, &session_create_info,
                              &(data->session_handle));
    EPGE_DBG(("ENGAPIVodCreatePlayerSession() Status = %d data->session_handle=0x%x", status,data->session_handle));
    EPGE_EXIT_DBG(("ENGAPIVodCreatePlayerSession"));
	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPICreatePlayerSessionEx
* Description      :   Get session handle
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPICreatePlayerSessionEx(_in_ ULONG player_handle, _out_ ULONG *session_handle)
{
	STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPICreatePlayerSessionEx"));
    status =  APICreatePlayerSessionEx(player_handle, session_handle);

    EPGE_DBG((" AFTER CORE CALL APIGetPlayerSessionHandle Status = %d session_handle=%x", status,*session_handle));
    EPGE_EXIT_DBG(("ENGAPICreatePlayerSessionEx"));

	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPISetPlayerSessionParameter
* Description      :   set session parameters
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPISetPlayerSessionParameter(ULONG player_handle,
												 ULONG session_handle,
												 PLAYER_PARAMETER_TYPE parameter_type,
												 PLAYER_PARAMETER *parameter)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISetPlayerSessionParameter"));
    status =  APISetPlayerSessionParameter(player_handle, session_handle,parameter_type,parameter);
    EPGE_DBG((" AFTER Api CALL APISetPlayerSessionParameter Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPISetPlayerSessionParameter"));
    return status;
}

/*Below function is  exactly same as ENGAPIVod2CreatePlayerSession(). Function goes added because of change in session create info structure.*/
/*ENGAPIVod2CreatePlayerSession can be removed once below function is teted for ALL VOD2 boxes*/
/*****************************************************************************
*
* Function Name :   ENGAPIStartPlayerSession
* Description   :   start player session
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIStartPlayerSession(ULONG player_handle,ULONG session_handle)
{
	STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIStartPlayerSession"));
    status = APIStartPlayerSession(player_handle, session_handle);
    EPGE_DBG((" AFTER CORE CALL Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIStartPlayerSession"));

	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIAppVodSetNWFPlbDeliveryParameters
* Description : Set the network file playback delivery parameters required for the VOD
*                     session creation
* Parameters : _in_ SERVICE_REF *service_ref, IP_DELIVERY_DESC_EX *delivery_desc_ex
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIAppVodSetNWFPlbDeliveryParameters(SERVICE_REF *service_ref,
                                IP_DELIVERY_DESC_EX *delivery_desc_ex)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIAppVodSetNWFPlbDeliveryParameters service_id = %d",service_ref->service_id));
    EPGE_DBG(("ENGAPIAppVodSetNWFPlbDeliveryParameters original_network_id = %d",service_ref->original_network_id));
    EPGE_DBG(("ENGAPIAppVodSetNWFPlbDeliveryParameters transport_stream_id = %d",service_ref->transport_stream_id));

    status = APISetNWFPlbDeliveryParameters(service_ref, delivery_desc_ex);
    EPGE_DBG(("ENGAPIAppVodSetNWFPlbDeliveryParameters status = %d",status));

    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIAppVodClearNWFPlbDeliveryParameters
* Description   : Called to clears the network file playback delivery parameters, when EPG
*                     triggers the vod session destroy.
* Parameters    :   _in_ SERVICE_REF *service_ref
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIAppVodClearNWFPlbDeliveryParameters(SERVICE_REF *service_ref)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIAppVodClearNWFPlbDeliveryParameters service_id = %d",service_ref->service_id));
    EPGE_DBG(("ENGAPIAppVodClearNWFPlbDeliveryParameters original_network_id = %d",service_ref->original_network_id));
    EPGE_DBG(("ENGAPIAppVodClearNWFPlbDeliveryParameters transport_stream_id = %d",service_ref->transport_stream_id));

    status = APIClearNWFPlbDeliveryParameters(service_ref);
    EPGE_DBG(("ENGAPIAppVodClearNWFPlbDeliveryParameters status = %d",status));

    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVod2CreatePlayerSession
* Description   :   Creates VOD session
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVod2CreatePlayerSession(VOD_PLAYER_DATA *data,VOD2SESSION_DATA *ses_data)
{
	STATUS status = ERROR;
    SESSION_CREATE_INFO session_create_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIVod2CreatePlayerSession"));
    /* The Cable VOD session creation parameters are different from the
       IP Player Session create params */
#ifdef FEATURE_CABLE_VOD
        session_create_info.cable_vod.fecm = ses_data->fecm;
        session_create_info.cable_vod.fecm_len = ses_data->fecm_len;
        session_create_info.cable_vod.assetID = ses_data->assetID;
        session_create_info.cable_vod.assetID_len = ses_data->assetID_len;
        session_create_info.cable_vod.flags = ses_data->flags;
    	session_create_info.cable_vod.vendor_type = CLIENT_GetCableVODvendorType();
        if(CLIENT_GetCableVODvendorType()==CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO)
        {
            EPGE_DBG(("CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO"));
    	    session_create_info.cable_vod.vod_vsp.params.offering_id = ses_data->offering_id;
            session_create_info.cable_vod.vod_vsp.params.offering_id_len = ses_data->offering_id_len;
    	    session_create_info.cable_vod.vod_vsp.params.service_name = ses_data->service_name;
            session_create_info.cable_vod.vod_vsp.params.service_name_length = ses_data->service_name_len;
        }
        else if(CLIENT_GetCableVODvendorType()== CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS)
        {
            EPGE_DBG(("CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS"));
            session_create_info.cable_vod.vod_vsp.cisco_session_params.offering_id 		= ses_data->offering_id;
            session_create_info.cable_vod.vod_vsp.cisco_session_params.offering_id_len	= ses_data->offering_id_len;
    	    session_create_info.cable_vod.vod_vsp.cisco_session_params.srm_url			= NULL;
            session_create_info.cable_vod.vod_vsp.cisco_session_params.srm_url_length	= 0;
        }
        session_create_info.cable_vod.group_id = ses_data->group_id;
#else

        EPGE_DBG(("FEATURE_CABLE_VOD is not supported "));
        session_create_info.ip_session_create_info.fecm = ses_data->fecm;
        session_create_info.ip_session_create_info.fecm_len = ses_data->fecm_len;
        session_create_info.ip_session_create_info.assetID = ses_data->assetID;
        session_create_info.ip_session_create_info.assetID_len = ses_data->assetID_len;
#endif /* FEATURE_CABLE_VOD */

    status = APICreatePlayerSession(data->player_handle, &session_create_info,
                                    &(data->session_handle));
    EPGE_DBG(("ENGAPIVod2CreatePlayerSession() Status = %d ", status));

    EPGE_EXIT_DBG(("ENGAPIVod2CreatePlayerSession"));
	return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodDestroyPlayerSession
* Description   :   Destroys the VOD session
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodDestroyPlayerSession(VOD_PLAYER_DATA *data)
{
	STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodDestroyPlayerSession"));
    status = APIDestroyPlayerSession (data->player_handle, data->session_handle);
    EPGE_DBG(("ENGAPIVodDestroyPlayerSession() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodDestroyPlayerSession"));

    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodStartPlay
* Description   :   Starts playing from the VOD server
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ EVENT_REF *args_event_ref
*                   _in_ UBYTE *contentLocation,_in_ ULONG start_position,
*                   _in_ ULONG stop_position
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodStartPlay(VOD_PLAYER_DATA *data,UBYTE *contentLocation,USHORT contentLocation_len,
                          EVENT_REF *args_event_ref, ULONG start_position, ULONG stop_position)
{
    STATUS status 				= ERROR;
    GENERIC_EVENT_REF event_ref = {0};

    EPGE_ENTRY_DBG(("ENGAPIVodStartPlay"));
    event_ref.tag = EVENT_REF_TAG_DVB;
    event_ref.event_ref.dvb_ref.event_id = args_event_ref->event_id;
    event_ref.event_ref.dvb_ref.service_id = args_event_ref->service_id;
    event_ref.event_ref.dvb_ref.transport_stream_id = args_event_ref->transport_stream_id;
    event_ref.event_ref.dvb_ref.original_network_id = args_event_ref->original_network_id;

    status = APIStartPlay(data->player_handle, data->session_handle, event_ref, contentLocation,
                    contentLocation_len, start_position, stop_position,
                    data->speed_num, data->speed_den, NULL);
    EPGE_DBG(("ENGAPIVodStartPlay() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodStartPlay"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodStopPlay
* Description   :   Stops playback
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodStopPlay(VOD_PLAYER_DATA *data)
{
	STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodStopPlay"));
    status = APIStopPlay (data->player_handle, data->session_handle);

    EPGE_DBG(("ENGAPIVodStopPlay() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodStopPlay"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodSetPosition
* Description   :   Sets the position in the stream to play from
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ UBYTE whence
*                   _in_ ULONG offset
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodSetPosition(VOD_PLAYER_DATA *data,UBYTE  whence,ULONG offset)
{
	STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodSetPosition"));
    status =  APISetPosition (data->player_handle, data->session_handle, offset, whence);
    EPGE_DBG(("ENGAPIVodSetPosition() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodSetPosition"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodSetSpeed
* Description   :   Sets the speed at which the stream should be played
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ ULONG pos
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodSetSpeed(VOD_PLAYER_DATA *data,ULONG pos)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodSetSpeed"));
    status = APISetSpeed (data->player_handle, data->session_handle, data->speed_num, data->speed_den, pos);
    EPGE_DBG(("ENGAPIVodSetSpeed() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodSetSpeed"));

    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetPosition
* Description   :   Gets the current stream position
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ ULONG *pos_in_ms
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetPosition(VOD_PLAYER_DATA *data,ULONG *pos_in_ms)
{
	STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodGetPosition"));
    status = APIGetPosition (data->player_handle, data->session_handle, pos_in_ms);
    EPGE_DBG(("ENGAPIVodGetPosition() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodGetPosition"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetSpeed
* Description   :   Gets the stream speed
*
* Parameters    :   _in_out_ VOD_PLAYER_DATA *data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetSpeed(VOD_PLAYER_DATA  *data)
{
	STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodGetSpeed"));
    status = APIGetSpeed(data->player_handle, data->session_handle,
                   &(data->speed_num), &(data->speed_den));

    EPGE_DBG(("ENGAPIVodGetSpeed() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodGetSpeed"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetPlayerError
* Description   :   Gets the current player error code
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_out_ USHORT *player_error
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetPlayerError(VOD_PLAYER_DATA *data, USHORT *player_error)
{
	STATUS	status	= ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodGetPlayerError"));
    status = APIGetPlayerError (data->player_handle, data->session_handle, player_error);
    EPGE_DBG(("ENGAPIVodGetPlayerError() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodGetPlayerError"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetPlayerStreamStatus
* Description   :   Gets the status of stream
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,
*                   _out_ PLAYER_STREAM_STATUS *stream_status
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetPlayerStreamStatus(VOD_PLAYER_DATA *data,PLAYER_STREAM_STATUS *stream_status)
{
	STATUS 			  status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodGetPlayerStreamStatus"));
    status = APIGetPlayerStreamStatus (data->player_handle, data->session_handle, stream_status);
    EPGE_DBG(("ENGAPIVodGetPlayerStreamStatus() Status = %d stream_status=0x%x", status,*stream_status));
    EPGE_EXIT_DBG(("ENGAPIVodGetPlayerStreamStatus"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetSessionParameters
* Description   :   Gets the session parameters
*
* Parameters    :   _in_ VOD_PLAYER_DATA *data,_in_ PLAYER_PARAMETER_TYPE param_type,
*                   _out_ void *session_info
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetSessionParameters(VOD_PLAYER_DATA *data, PLAYER_PARAMETER_TYPE    param_type, APPMGR_PLAYER_PARAMETER *session_info)
{
	STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodGetSessionParameters"));
    EPGE_DBG((" param_type = %d, player_handle = %x, session_handle = %x ", param_type, data->player_handle, data->session_handle));
    status =  APIGetPlayerSessionParameter(data->player_handle,data->session_handle, param_type, (void*)session_info);
    EPGE_DBG(("ENGAPIVodGetSessionParameters() Status = %d ", status));
    EPGE_EXIT_DBG(("ENGAPIVodGetSessionParameters"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetErrorGroupCode
* Description   :   function is used to get the error group code from the
						reported error.
*
* Parameters    :   IN -  error_code
*               :   OUT - group_code
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetErrorGroupCode(_in_ USHORT error_code,_out_ USHORT* group_code)
{
    STATUS       status   = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodGetErrorGroupCode"));
    if(group_code != NULL)
    {
        EPGE_DBG(("ENGAPIVodGetErrorGroupCode error_code= 0x%x",error_code));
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
            case IP_PLAYER_SRM_SESSION_TERMINATED_HEART_BEAT_MISSED:
            case IP_PLAYER_SRM_SESSION_TERMINATED_ASSET_DELETED:
            case IP_PLAYER_SRM_SESSION_TERMINATED_RESOURCE_UNAVAILABLE:
            case IP_PLAYER_SRM_CLIENT_SESSION_TERMINATED:
            case IP_PLAYER_SRM_DATA_READ_ERROR:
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
            default:
                    EPGE_ERROR_DBG(("group_code UNKNOWN"));
                    *group_code = (USHORT)UNKNOWN_ERROR_TYPE;
        }
        status = OK;
        EPGE_DBG(("ENGAPIVodGetErrorGroupCode(): return group code = %u, ", *group_code));
    }
    EPGE_DBG(("ENGAPIVodGetErrorGroupCode(): Return Status = %u ",status));
    EPGE_EXIT_DBG(("ENGAPIVodGetErrorGroupCode"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodRegSupplementarySec
* Description   :   Register the supplimentary section
*
* Parameters    :
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodRegSupplementarySec(UBYTE *section)
{
	STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIVodRegSupplementarySec"));

    EPGE_DBG(("ENGAPIVodRegSupplementarySec() section = 0x%X ", *section));
    status =  APIRegisterSupplementarySection(section);
    EPGE_DBG(("ENGAPIVodRegSupplementarySec() Status = %d ", status));

    EPGE_EXIT_DBG(("ENGAPIVodRegSupplementarySec"));
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetCatalogue
* Description   :   Gets the catalogue
*
* Parameters    :   _in_out_ CATALOGUE_DATA  *args
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetCatalogue(CATALOGUE_DATA  *args)
{
    STATUS status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    EPGE_ENTRY_DBG(("ENGAPIVodGetCatalogue"));
    if (args != NULL)
    {
        VOD_EVENT_REF location = {{0}};
        VOD_PROGRAM *vod_program = NULL;

        /* Make location structure ready */
        location.ev_ref.tag = EVENT_REF_TAG_DVB;
        location.ev_ref.event_ref.dvb_ref.event_id = args->event_id;
        location.ev_ref.event_ref.dvb_ref.service_id = args->service_id;
        location.ev_ref.event_ref.dvb_ref.transport_stream_id = args->transport_stream_id;
        location.ev_ref.event_ref.dvb_ref.original_network_id = args->original_network_id;
        location.start_date_time = args->start_date_time;


        /* Malloc memory for output array */
        vod_program = (VOD_PROGRAM *) APIMalloc((*(args->max_events)) * sizeof(VOD_PROGRAM));

        /* If successfully allocated */
        if (vod_program != NULL)
        {
            /* Get catalogue from Core */
            status = APIIPGetCatalogue (location, args->max_events,
                                        args->direction, args->sort_type,
                                        args->ippv_flag, args->filter_genre,
                                        args->filter_by_sub_genre, args->bouquet_id,
                                        args->title_match_string, args->title_match_len,
                                        vod_program);
            EPGE_DBG(("APIIPGetCatalogue() returned Status = %d ", status));

            /* If catalogue successfully got */
            if (status == OK)
            {
                /* Then copy event information from Core structure to AppEngine structure */
                USHORT i;

                for (i = 0; i < *(args->max_events); i++)
                {
                    APIStrCpy((UBYTE*)(args->vod_program[i]).event_name, (UBYTE*)vod_program[i].event_name);
                    (args->vod_program[i]).event_genre = vod_program[i].event_genre;
                    (args->vod_program[i]).event_content = vod_program[i].event_content;
                    (args->vod_program[i]).event_rating = vod_program[i].event_rating;
                    (args->vod_program[i]).event_duration = vod_program[i].event_duration;
                    (args->vod_program[i]).event_id = vod_program[i].vod_ref.ev_ref.event_ref.dvb_ref.event_id;
                    (args->vod_program[i]).service_id = vod_program[i].vod_ref.ev_ref.event_ref.dvb_ref.service_id;
                    (args->vod_program[i]).transport_stream_id = vod_program[i].vod_ref.ev_ref.event_ref.dvb_ref.transport_stream_id;
                    (args->vod_program[i]).original_network_id = vod_program[i].vod_ref.ev_ref.event_ref.dvb_ref.original_network_id;
                    (args->vod_program[i]).start_date_time = vod_program[i].vod_ref.start_date_time;
                }
            }

            /* Free memory */
            APIFree(vod_program);
        }
        else
        {
            /* If memory allocation failed */
            status = MEMORY_REQUEST_ERROR;
        }
    }
    EPGE_DBG(("ENGAPIVodGetCatalogue() returned Status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIVodGetCatalogue"));
#else
    EPGE_DBG(("ENGAPIVodGetCatalogue() returned Status = %d <FEATURE_IP_OIG_CLIENT> Disable", status));
#endif /* FEATURE_IP_OIG_CLIENT */
    return status;
}



/*****************************************************************************
*
* Function Name :   ENGAPIVodGetSynopsis
* Description   :   Gets the event synopsis
*
* Parameters    :   _in_ EVENT_REF *e_ref,_out_ UBYTE *synopsis,
*                   _out_ USHORT *synopsis_len
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetSynopsis(EVENT_REF *e_ref,UBYTE *synopsis,USHORT *synopsis_len)
{
   	STATUS 			  status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    GENERIC_EVENT_REF ev_ref = {0};

    EPGE_ENTRY_DBG(("ENGAPIVodGetSynopsis"));
    ev_ref.tag = EVENT_REF_TAG_DVB;
    ev_ref.event_ref.dvb_ref.event_id = e_ref->event_id;
    ev_ref.event_ref.dvb_ref.service_id = e_ref->service_id;
    ev_ref.event_ref.dvb_ref.transport_stream_id =e_ref->transport_stream_id;
    ev_ref.event_ref.dvb_ref.original_network_id = e_ref->original_network_id;

    /* Get synopsis */
    status = APIIPGetSynopsis (ev_ref, synopsis, synopsis_len);
    EPGE_DBG(("ENGAPIVodGetSynopsis()  Status=%d,synopsis_len=0x%x ",status,*synopsis_len));
    EPGE_EXIT_DBG(("ENGAPIVodGetSynopsis"));
#else
    EPGE_DBG(("ENGAPIVodGetSynopsis() Status = %d <FEATURE_IP_OIG_CLIENT> Disable", status));
#endif /* FEATURE_IP_OIG_CLIENT */
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetFECM
* Description   :   Gets the FECM
*
* Parameters    :   _in_ EVENT_REF *args_event_ref,_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetFECM(EVENT_REF *args_event_ref, SESSION_DATA *ses_data)
{
    STATUS 			  status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    GENERIC_EVENT_REF event_ref = {0};

    EPGE_ENTRY_DBG(("ENGAPIVodGetFECM"));
    event_ref.tag = EVENT_REF_TAG_DVB;
    event_ref.event_ref.dvb_ref.event_id = args_event_ref->event_id;
    event_ref.event_ref.dvb_ref.service_id = args_event_ref->service_id;
    event_ref.event_ref.dvb_ref.transport_stream_id = args_event_ref->transport_stream_id;
    event_ref.event_ref.dvb_ref.original_network_id = args_event_ref->original_network_id;

    /* Get fecm */
    status = APIIPGetFECM (event_ref, ses_data->fecm, &(ses_data->fecm_len));
    EPGE_DBG(("ENGAPIVodGetFECM() Status=%d, ses_data->fecm_len=0x%x ",status,ses_data->fecm_len));
    EPGE_EXIT_DBG(("ENGAPIVodGetFECM"));
#else
    EPGE_DBG(("ENGAPIVodGetFECM() Status = %d <FEATURE_IP_OIG_CLIENT> Disable", status));
#endif /* FEATURE_IP_OIG_CLIENT */
   return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetAssetID
* Description   :   Gets the Asset ID
*
* Parameters    :   _in_ EVENT_REF *args_event_ref,_out_ SESSION_DATA *ses_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetAssetID(EVENT_REF *e_ref,SESSION_DATA *ses_data)
{
   	STATUS 			  status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    GENERIC_EVENT_REF ev_ref = {0};

    EPGE_ENTRY_DBG(("ENGAPIVodGetAssetID"));
    ev_ref.tag = EVENT_REF_TAG_DVB;
    ev_ref.event_ref.dvb_ref.event_id = e_ref->event_id;
    ev_ref.event_ref.dvb_ref.service_id = e_ref->service_id;
    ev_ref.event_ref.dvb_ref.transport_stream_id = e_ref->transport_stream_id;
    ev_ref.event_ref.dvb_ref.original_network_id = e_ref->original_network_id;

    /* Get assetID */
    status = APIIPGetAssetID (ev_ref, ses_data->assetID, &(ses_data->assetID_len));
    EPGE_DBG(("ENGAPIVodGetAssetID() status=%d,ses_data->assetID_len=0x%x",status,ses_data->assetID_len));
    EPGE_EXIT_DBG(("ENGAPIVodGetAssetID"));
#else
    EPGE_DBG(("ENGAPIVodGetAssetID() Status = %d <FEATURE_IP_OIG_CLIENT> Disable", status));
#endif /* FEATURE_IP_OIG_CLIENT */
    return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIVodGetExtendedEventInfo
* Description   :   Gets extended event information
*
* Parameters    :   _in_ EVENT_REF *e_ref,_out_ APPENG_VOD_PROGRAM *vprog
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetExtendedEventInfo(EVENT_REF *e_ref, APPENG_VOD_PROGRAM *vprog)
{
    STATUS status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    GENERIC_EVENT_REF ev_ref = {0};
    VOD_PROGRAM extended_event_info = {{0}};

    EPGE_ENTRY_DBG(("ENGAPIVodGetExtendedEventInfo"));
    ev_ref.tag = EVENT_REF_TAG_DVB;
    ev_ref.event_ref.dvb_ref.event_id = e_ref->event_id;
    ev_ref.event_ref.dvb_ref.service_id = e_ref->service_id;
    ev_ref.event_ref.dvb_ref.transport_stream_id = e_ref->transport_stream_id;
    ev_ref.event_ref.dvb_ref.original_network_id = e_ref->original_network_id;

    /* Get assetID */
    status = APIIPGetExtendedEventInformation (ev_ref, &extended_event_info);
    EPGE_DBG(("APIIPGetExtendedEventInformation() returned Status = %d ", status));

    if (status == OK)
    {
        APIStrCpy((UBYTE*)(vprog->event_name), (UBYTE*)extended_event_info.event_name);
        vprog->event_genre = extended_event_info.event_genre;
        vprog->event_content = extended_event_info.event_content;
        vprog->event_rating = extended_event_info.event_rating;
        vprog->event_duration = extended_event_info.event_duration;
        vprog->event_id = extended_event_info.vod_ref.ev_ref.event_ref.dvb_ref.event_id;
        vprog->service_id = extended_event_info.vod_ref.ev_ref.event_ref.dvb_ref.service_id;
        vprog->transport_stream_id = extended_event_info.vod_ref.ev_ref.event_ref.dvb_ref.transport_stream_id;
        vprog->original_network_id = extended_event_info.vod_ref.ev_ref.event_ref.dvb_ref.original_network_id;
        vprog->start_date_time = extended_event_info.vod_ref.start_date_time;
    }
    EPGE_DBG(("ENGAPIVodGetExtendedEventInfo() : status=[%d] ", status ));
    EPGE_EXIT_DBG(("ENGAPIVodGetExtendedEventInfo"));
#else
    EPGE_DBG(("ENGAPIVodGetExtendedEventInfo() : status=[%d] <FEATURE_IP_OIG_CLIENT> Disable", status ));
#endif /* FEATURE_IP_OIG_CLIENT */
   return status;
}

/*******************************************************************************
 *
 *  Function Name : ENGAPIVodGetProgramGroupList
 *  Description   : Gets the groups available in the OIG.
 *  Parameters    : _in_out_ PROGRAM_GROUP_LIST_DATA *group_data
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/

STATUS ENGAPIVodGetProgramGroupList(PROGRAM_GROUP_LIST_DATA *group_data)
{
    STATUS status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    EPGE_ENTRY_DBG(("ENGAPIVodGetProgramGroupList"));
    if(group_data != NULL)
    {
        IP_GROUP_LIST_REQUEST 	group_list_request 	= {0};
        IP_GROUP_LIST_RESPONSE *group_list_response = NULL;
        UBYTE   				max_entries 		= 0;
		UBYTE 					count 				= 0;

        /* Populating the content that needs to be passed to Core */
        group_list_request.bouquet_id             = group_data->program_group_request.bouquet_id;
        group_list_request.content_filter         = group_data->program_group_request.content_filter;
        group_list_request.direction              = group_data->program_group_request.direction;
        group_list_request.filter_by_sub_genre    = group_data->program_group_request.filter_by_sub_genre;
        group_list_request.filter_genre           = group_data->program_group_request.filter_genre;
        group_list_request.group_id               = group_data->program_group_request.group_id;
        group_list_request.group_type             = group_data->program_group_request.group_type;
        group_list_request.include_current        = group_data->program_group_request.include_current;
        group_list_request.sort_string            = group_data->program_group_request.sort_string;
        group_list_request.sort_string_length     = group_data->program_group_request.sort_string_length;

        max_entries = (group_data->max_entries) ; /* Storing the max number of prg groups entries requested from iApp */

        group_list_response = (IP_GROUP_LIST_RESPONSE *) APIMalloc(max_entries * sizeof(IP_GROUP_LIST_RESPONSE));

        if(group_list_response != NULL)
        {
            status = APIIPGetGroup (&group_list_request, &max_entries, &group_list_response);
            EPGE_DBG(("APIIPGetGroup() returned Status = %d ", status));
            if(status == OK)
            {
                for(count =0;count<max_entries;count++)
                {
                    (group_data->program_group_response[count]).group_id          = group_list_response[count].group_id;
                    (group_data->program_group_response[count]).group_name_length = group_list_response[count].group_name_length;
                    APIStrCpy((group_data->program_group_response[count]).group_name,group_list_response[count].group_name);
                }
            }
            group_data->max_entries = max_entries;
            APIFree(group_list_response);
        }
        else
        {
            status = MEMORY_REQUEST_ERROR;
        }
    }
    EPGE_DBG(("ENGAPIVodGetProgramGroupList() : status=[%d]", status ));
    EPGE_EXIT_DBG(("ENGAPIVodGetProgramGroupList"));
  #else
    EPGE_DBG(("ENGAPIVodGetProgramGroupList() : status=[%d]  <FEATURE_IP_OIG_CLIENT> Disable", status ));
  #endif /* FEATURE_IP_OIG_CLIENT */
   return status;
}


/*****************************************************************************
*
* Function Name :   ENGAPIVodGetProgramEventList
* Description   :   Gets the program event list
*
* Parameters    :   _in_out_ PROGRAM_EVENT_LIST_DATA *event_data
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodGetProgramEventList(PROGRAM_EVENT_LIST_DATA *event_data)
{
    STATUS status = ERROR;

#ifdef FEATURE_IP_OIG_CLIENT
    EPGE_ENTRY_DBG(("ENGAPIVodGetProgramEventList"));
    if(event_data != NULL)
    {
        IP_GROUP_EVENT_LIST_REQUEST  program_group_event_request = {{0}};
        IP_GROUP_EVENT_LIST_RESPONSE *program_group_event_response = NULL;
        UBYTE    max_entries =0,Loop_Count =0;

        /* Populating the Program Group Event list request */
        program_group_event_request.direction           = event_data->request.direction;
        program_group_event_request.episode_no          = event_data->request.episode_number;
        program_group_event_request.event_ref.event_id  = event_data->request.event_id;
        program_group_event_request.event_ref.original_network_id  = event_data->request.original_network_id;
        program_group_event_request.event_ref.transport_stream_id  = event_data->request.transport_stream_id;
        program_group_event_request.event_ref.service_id  = event_data->request.service_id;

        APIStrCpy(program_group_event_request.event_title, event_data->request.event_title);


        program_group_event_request.group_id    = event_data->request.group_id;
        program_group_event_request.group_type  = event_data->request.group_type;
        program_group_event_request.include_current = event_data->request.include_current;
        /*MRN-13112006-CQ115505-Added the content_filter data copy*/
        program_group_event_request.content_filter  = event_data->request.content_filter;

        max_entries = event_data->max_entries;

        program_group_event_response = (IP_GROUP_EVENT_LIST_RESPONSE *) APIMalloc(max_entries * sizeof(IP_GROUP_EVENT_LIST_RESPONSE));
        if(program_group_event_response != NULL)
        {
            status = APIIPGetGroupEventList (&program_group_event_request,&max_entries,&program_group_event_response );
            EPGE_DBG(("APIIPGetGroupEventList() returned Status = %d ", status));
            event_data->max_entries = ( (max_entries <= event_data->max_entries) ? max_entries : event_data->max_entries );

            if(status == OK)
            {
                for(Loop_Count =0; Loop_Count<event_data->max_entries; Loop_Count++)
                {
                    (event_data->response[Loop_Count]).duration = program_group_event_response[Loop_Count].event_duration;
                    (event_data->response[Loop_Count]).episode_number = program_group_event_response[Loop_Count].episode_no;
                    (event_data->response[Loop_Count]).event_content = program_group_event_response[Loop_Count].event_content;
                    (event_data->response[Loop_Count]).event_genre = program_group_event_response[Loop_Count].event_genre;
                    (event_data->response[Loop_Count]).event_id    = program_group_event_response[Loop_Count].event_ref.event_id;
                    (event_data->response[Loop_Count]).event_rating = program_group_event_response[Loop_Count].parental_rating;
                    APIStrCpy((event_data->response[Loop_Count]).event_title,program_group_event_response[Loop_Count].event_title);
                    (event_data->response[Loop_Count]).original_network_id = program_group_event_response[Loop_Count].event_ref.original_network_id;
                    (event_data->response[Loop_Count]).service_id = program_group_event_response[Loop_Count].event_ref.service_id;
                    (event_data->response[Loop_Count]).start_date_time = program_group_event_response[Loop_Count].start_date_time;
                    (event_data->response[Loop_Count]).title_len = program_group_event_response[Loop_Count].title_length;
                    (event_data->response[Loop_Count]).transport_stream_id = program_group_event_response[Loop_Count].event_ref.transport_stream_id;
                }

            }
            APIFree (program_group_event_response);
        }
        else
        {
            status = MEMORY_REQUEST_ERROR;
        }
    }
    EPGE_DBG(("ENGAPIVodGetProgramEventList() : status=[%d]", status ));
    EPGE_EXIT_DBG(("ENGAPIVodGetProgramEventList"));
 #else
    EPGE_DBG(("ENGAPIVodGetProgramEventList() : status=[%d]<FEATURE_IP_OIG_CLIENT> Disable", status ));
 #endif /* FEATURE_IP_OIG_CLIENT */
  return status;
}

/*****************************************************************************
*
* Function Name :   ENGAPIGetVODGroupID
* Description   :   function is used to get the vod service group id discovery.
*
* Parameters    :   IN - int groupid_acq_source :: DHCP/VOD_BARKER
*               :   IN - BOOLEAN force_acq :: TRUE/FALSE
*               :   OUT -  ULONG :: group ID
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIGetVODGroupID(int groupid_acq_source, BOOLEAN force_acq, ULONG* group_id)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetVODGroupID"));
    status = APIGetVodNodeGroupIdEx(group_id,groupid_acq_source,force_acq);
    EPGE_DBG(("APIGetVodNodeGroupIdEx()status = %d barker_ts_id :: 0x%x",
        status,(*group_id)));
    EPGE_EXIT_DBG(("ENGAPIGetVODGroupID"));

    return status;
}

STATUS ENGAPIGetVODGroupIDInfo( _in_ GROUP_ID_ACQ_SOURCE source, _in_ BOOLEAN forced_acquire , _out_ GROUP_ID_REF *group_id_ref)
{
STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIGetVODGroupIDInfo"));
    EPGE_DBG(("ENGAPIGetVODGroupIDInfo input parms acq_source = %d  forced_acquire = %d", source, forced_acquire));

    if (group_id_ref != NULL)
    {
        if (forced_acquire)
        {
           /*
           * if SGD is being triggered then remember the current NIT version.This
           * version is used to perform the SGD during housekeeing incase NIT changed.
           */
            EPGE_DBG(("ENGAPIGetVODGroupIDInfo() Query and store the NIT version for this SGD "));
            ENGAPIVodSetLastSGDNITVersion();
        }
        status = APIGetVodNodeGroupIdReference(group_id_ref, source, forced_acquire);
        EPGE_DBG(("APIGetVodNodeGroupIdReference status = %d",status));
        if (forced_acquire && status != OK &&
            status != STATUS_ASYNCHRONOUS &&
            status != STATUS_GROUP_ID_ACQUISITION_IN_PROGRESS)
        {
            /*reset the NIT version if there is problem in triggering the GroupID Aquisition*/
            ENGAPIVodResetLastSGDNITVersion();
        }
    }
    EPGE_DBG(("APIGetVodNodeGroupIdReference() Status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIGetVODGroupIDInfo"));
    return status;
}
/*****************************************************************************
* Function Name :   ENGAPIVodSetSNMPInfo
* Description   :   function is used to set the vod SNMP info with CORE.
*
* Parameters    :   IN - diag_info_type :: Type of Info
*               :   IN - DIAGNOSTIC_PARAMETER info
* Changes       :
* Returns       :   status
*
*****************************************************************************/
STATUS ENGAPIVodSetSNMPInfo(_in_ DIAGNOSTIC_TYPE diag_info_type,_in_ DIAGNOSTIC_PARAMETER* ipdiagnostics_info)
{
    STATUS		 status   = ERROR	;

    EPGE_ENTRY_DBG(("ENGAPIVodSetSNMPInfo"));
    EPGE_DBG(("ENGAPIVodSetSNMPInfo()diag_info_type=0x%x",diag_info_type));
    status = APISetDiagnosticParameter(diag_info_type,ipdiagnostics_info);
    EPGE_DBG(("ENGAPIVodSetSNMPInfo(): Return Status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIVodSetSNMPInfo"));

    return status;
}

STATUS ENGAPIVodSetLastSGDNITVersion(void)
{
    STATUS status = ERROR;
    UBYTE version_number = 0;

    status = DVBSIM_GetCurrentTableVersion(NIT, &version_number);
    EPGE_DBG(("ENGAPIVodSetLastSGDNITVersion NIT version_number=%d status=%d", version_number, status));
    if (status == OK)
    {
        f_sgd_nit_version = version_number;
    }
    return status;
}

void ENGAPIVodGetLastSGDNITVersion(_out_ UBYTE *version_number)
{
    *version_number = f_sgd_nit_version;
    EPGE_DBG(("ENGAPIVodGetLastSGDNITVersion f_sgd_nit_version=%d", f_sgd_nit_version));
}

void ENGAPIVodResetLastSGDNITVersion(void)
{
    EPGE_DBG(("ENGAPIVodResetLastSGDNITVersion last NIT version is f_sgd_nit_version=%d",
        f_sgd_nit_version));
    f_sgd_nit_version = 0;
}

#endif /*#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))*/

