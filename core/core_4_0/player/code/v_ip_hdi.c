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
*  Project Name        :  VOD
*  Task/Module Name    :  PLAYER
*  File Name           :  v_ip_hdi.c
*  Author              :  J Harish Prabhu
*  Originated          :  Sep 14, 2005
*
*  Description         :  VOD-IP Player implementation for HDI systems
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   Aug 14 2007 13:39:56  $
*
******************************************************************************/
#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hditype.h"
#include "hdidemux.h"
#include "hdiipstr.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdiscart.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "Apiofs.h"
#include "apicagen.h"
#include "apixdbg.h"
#include "apiprov.h"


/* Intermodule includes */
#include "socket.h"
#include "xt_t048.h"
#include "ca_core.h"
#include "svmevent.h"
#include "coretask.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "dvb.h"
#include "Ofs.h"
#include "vcal.h"
#include "svmip.h"

/* Intramodule includes */
#include "v_ip.h"
#include "pfm.h"

/* To be removed after BB server
   supports encrypted trick modes */
#define CLEAR_TRICK_MODES

#define INVALID_PTS (0xFFFFFFFF)

#ifdef CLEAR_VOD
/* No Ticket or SRM or PAS commn. for CLEAR VOD assets*/
#define DEFAULT_SESSION_CONFIGURATION  0
#else
#define DEFAULT_SESSION_CONFIGURATION  (TICKET_USAGE_FLAG | \
                                        PAS_USAGE_FLAG | \
                                        SRM_USAGE_FLAG | \
                                        ICHANNEL_USAGE_FLAG)
#endif

#define SET_POSITION_PTS_CHANGE_TIMEOUT (400)
#define FASTFORWARD_AFTER_BOS_TIMEOUT   (400)
#define REWIND_AFTER_EOS_TIMEOUT        (400)
#define START_PLAY_TIMEOUT              (40000)
#define STOP_PLAY_TIMEOUT               (500)
#define SET_SPEED_PTS_CHANGE_TIMEOUT    (400)
#define PRE_BUFFER_DATA_SIZE            (32*1024)
#define JUMP_AFTER_EOS_TIMEOUT           (400)
#define JUMP_AFTER_BOS_TIMEOUT           (400)


STATUS WaitForPTSChange(ULONG client_handle, ULONG pts_32, ULONG timeout, BOOLEAN *is_timedout);
STATUS ConvertSpeedToStreamStatus(SHORT speed_num, PLAYER_STREAM_STATUS *stream_status);
STATUS PreBufferAndStartPFM(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object,
                        ULONG client_handle, ULONG data_size, ULONG timeout, BOOLEAN *is_timedout);


static void SendSessionCreateFailureToApplication(ULONG player_handle,
                                                  ULONG session_handle,
                                                  USHORT player_error_code,
                                                  USHORT srm_error_code,
                                                  PL_PLAYER_SESSION_CREATE_FAILURE *pl_failure);

/* External functions */
extern ULONG GetLastVideoPTS(void);
extern STATUS CreateSession(PLAYER_SESSION_PARAMS *session_info,
                            USHORT *player_error_code,
                            UBYTE *extended_error_info);

static STATUS VodIpPlayerCreateHDI(PLAYER_CLASS *player_object, ULONG player_handle);
static STATUS VodIpPlayerAcquireSessionObjectHDI(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodIpPlayerReleaseSessionObjectHDI(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static STATUS VodIpPlayerGetSessionObjectHDI(PLAYER_CLASS *player_object, ULONG session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodIpPlayerSessionCreateHDI(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info);
static STATUS VodIpPlayerStartPlayHDI(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      GENERIC_EVENT_REF ev_ref,
                                      ULONG start_pos,
                                      ULONG stop_pos,
                                      MEMORY_TAG play_url,
                                      USHORT play_url_length,
                                      SHORT speed_num,
                                      USHORT speed_den);

static STATUS VodIpPlayerReadyToPlayHDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection);

static STATUS VodIpPlayerStopPlayHDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object);

static STATUS VodIpPlayerSetPositionHDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator);

static STATUS VodIpPlayerSetSpeedHDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position);

STATUS VodIpPlayerGetPositionHDI(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 ULONG *position_in_msecs);

STATUS VodIpPlayerSessionDestroyHDI(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object);

STATUS VodIpPlayerDestroyHDI(PLAYER_CLASS *player_object);

VOD_IP_PLAYER_CLASS g_vod_ip_player =
{
    {
        (USHORT)ILLEGAL_HANDLE, /* Player handle */
        VOD_IP_PLAYER,  /* Player Type */
        0,              /* Number of VOD-IP Player sessions in use */
        MAX_VOD_IP_PLAYER_SESSIONS, /* Maximum number of VOD-IP player sessions supported */
        NULL, /* callback fucntion to propagate media events to unified player agent   */
        VodIpPlayerCreateHDI,
        PlayerGetType,
        VodIpPlayerAcquireSessionObjectHDI,
        VodIpPlayerReleaseSessionObjectHDI,
        VodIpPlayerGetSessionObjectHDI,
        VodIpPlayerSessionCreateHDI,
        NULL,
        NULL,
        VodIpPlayerStartPlayHDI,
        PlayerNotifyPositionToVerifier,
        VodIpPlayerReadyToPlayHDI,
        NULL,
        NULL,
        VodIpPlayerSetPositionHDI,
        VodIpPlayerSetSpeedHDI,
        VodIpPlayerGetPositionHDI,
        PlayerGetSpeed,
        PlayerGetError,
        PlayerGetStreamStatus,
        VodIpPlayerStopPlayHDI,
        VodIpPlayerSessionDestroyHDI,
        VodIpPlayerDestroyHDI
    },

    {0}, /* Session Information */
};

static BOOLEAN stream_transition = FALSE; /* To sync with Get & SetPosition() */
/*******************************************************************************
 *
 *  Function Name : VodIpPlayerCreate
 *  Description   : This function creates a VOD-IP Player.
 *
 *  Parameters    : Input : ULONG handle - player handle
 *
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerCreateHDI(PLAYER_CLASS *player_object, ULONG player_handle)
{
    STATUS status = NOT_OK;

    if(TRUE == PlayerIsIpInterfaceUp())
    {
        /* Validate the object passed */
        if(player_object == (PLAYER_CLASS *)&g_vod_ip_player)
        {
            g_vod_ip_player.player.player_handle = player_handle;

            /* Switch from normal priority to IP Priority */
            OSTaskChangePrio(IP_PRIORITY, IP_PRIORITY_STREAMING);

            status = OK;
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerCreateHDI", "ERROR !! Invalid Player Object"));
        }
    }
    else
    {
        status = IP_CONNECTIVITY_LOST;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerCreateHDI", "ERROR !! IP_CONNECTIVITY_LOST"));
    }

    return status;
}

static STATUS VodIpPlayerAcquireSessionObjectHDI(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    ULONG i = 0;

    if(player_object == (PLAYER_CLASS *)&g_vod_ip_player)
    {
        for(; i < MAX_VOD_IP_PLAYER_SESSIONS; i++)
        {
            if(FALSE == g_vod_ip_player.vod_ip_session[i].session_object.in_use)
            {
                *session_handle = i + 1;
                *session_object = (PLAYER_SESSION_CLASS *)&g_vod_ip_player.vod_ip_session[i];
                (*session_object)->session_handle = *session_handle;
                player_object->player_sessions_in_use += 1;
                (*session_object)->in_use = TRUE;
                ((VOD_IP_PLAYER_SESSION *)(*session_object))->prev_pts = INVALID_PTS;
                (*session_object)->vod_client_handle = INVALID_VCAL_CLIENT_HANDLE;
                ((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag.player_object = player_object;
                ((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag.session_object = *session_object;
                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerAcquireSessionObjectHDI", "ERROR !! Invalid Player Object"));
    }

    return status;
}

static STATUS VodIpPlayerReleaseSessionObjectHDI(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    if(player_object == (PLAYER_CLASS *)&g_vod_ip_player)
    {
        if(TRUE == session_object->in_use)
        {
            session_object->in_use = FALSE;
            session_object->session_handle = 0;
            player_object->player_sessions_in_use -= 1;
            status = OK;
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerReleaseSessionObjectHDI", "ERROR !! Session Object not in use "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerReleaseSessionObjectHDI", "ERROR !! Invalid Player Object"));
    }
    return status;
}

static STATUS VodIpPlayerGetSessionObjectHDI(PLAYER_CLASS *player_object, ULONG session_handle, PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    ULONG i = 0;

    if(player_object == (PLAYER_CLASS *)&g_vod_ip_player)
    {
        for(; i < MAX_VOD_IP_PLAYER_SESSIONS; i++)
        {
            if(session_handle == g_vod_ip_player.vod_ip_session[i].session_object.session_handle)
            {
                *session_object = (PLAYER_SESSION_CLASS *)&g_vod_ip_player.vod_ip_session[i];
                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerGetSessionObjectHDI", "ERROR !! Invalid Player Object"));
    }

    return status;

}
/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGenericMessageHandlerCDI
 *  Description   :    Handles all sort of generic messages send by other components to the player
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerGenericMessageHandlerCDI(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload)
{
}
/*******************************************************************************
*  Function Name : VodIpPlayerSessionCreate
*  Description   : Handler for EV_PLAYER_SESSION_CREATE
*
*  Parameters    : Input : player_object
*                          session_object
*                          session_info
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static STATUS VodIpPlayerSessionCreateHDI(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info)
{
    STATUS status = NOT_OK;
    USHORT player_error_code;
    UBYTE error_code;
    ULONG client_handle = 0;

    PL_PLAYER_SESSION_CREATE_SUCCESS pl_success;
    PL_PLAYER_SESSION_CREATE_FAILURE pl_failure;
    PLAYER_SESSION_PARAMS session_params = {0};

    /* Create a client instance */
    status = VCALCreateClient(&(session_object->vod_client_handle), NULL, NULL);
    client_handle = session_object->vod_client_handle;

    if ((status != OK) || (client_handle == 0))
    {
        session_object->stream_status = STREAM_NOT_STARTED;
        session_object->player_error = IP_PLAYER_CLIENT_CREATE_FAILURE;

        SendSessionCreateFailureToApplication(player_object->player_handle,
                                              session_object->session_handle,
                                              IP_PLAYER_CLIENT_CREATE_FAILURE,
                                              0,
                                              &pl_failure);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "ERROR !! Client creation failure"));
    }
    else
    {

        /* In future, this parameter would be a part of IP_SESSION_CREATE_INFO in
           apiplay.h & would allow session configuration from the application */
        session_object->session_configuration = DEFAULT_SESSION_CONFIGURATION;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "Client Handle = 0x%X", client_handle));

        ((VOD_IP_PLAYER_SESSION *)session_object)->assetID = session_info.ip_session_create_info.assetID;
        ((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len = session_info.ip_session_create_info.assetID_len;
        ((VOD_IP_PLAYER_SESSION *)session_object)->fecm = session_info.ip_session_create_info.fecm;
        ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len = session_info.ip_session_create_info.fecm_len;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "Session Configuration %d", session_object->session_configuration));

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "Asset Id %s\n", session_info.ip_session_create_info.assetID));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "Fecm Length = %d\n", ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len));

        session_params.assetID = ((VOD_IP_PLAYER_SESSION *)session_object)->assetID;
        session_params.assetID_len = ((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len;
        session_params.fecm = ((VOD_IP_PLAYER_SESSION *)session_object)->fecm;
        session_params.fecm_len = ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len;
        session_params.session_configuration = DEFAULT_SESSION_CONFIGURATION;
        session_params.playlist_buffer_tag = &(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag);
        session_params.playlist_buff_size = 0;

#ifdef OCT_USED
        status = CreateSession(&session_params,
                               &player_error_code,
                               &error_code);
#endif /* OCT_USED */


      	if(status != OK)
        {

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "Session creation failure"));

            SendSessionCreateFailureToApplication(player_object->player_handle,
                                                  session_object->session_handle,
                                                  player_error_code,
                                                  0,
                                                  &pl_failure);

            VCALCloseClient(client_handle, &player_error_code, &error_code,NULL);
        }
        else
        {
            /* ________SESSION CREATION SUCCESS_________ */

            (((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size) = session_params.playlist_buff_size;
            /* Update Stream Status and Session Error */
            session_object->stream_status = STREAM_NOT_STARTED;
            session_object->player_error = OK;

            /* Post success to application */
            memset(&pl_success, 0, sizeof(pl_success));
            pl_success.player_handle = player_object->player_handle;
            pl_success.session_handle = session_object->session_handle;
            OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_CREATE_SUCCESS);

            status = OK;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionCreateHDI", "Session created successfully "));
        }
    }

    return status;
}


/*******************************************************************************
 *  Function Name : VodIpPlayerStartPlay
 *  Description   : Handler for EV_PLAYER_START_PLAY
 *
 *  Parameters    : Input : void *pload - payload
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerStartPlayHDI(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      GENERIC_EVENT_REF ev_ref,
                                      ULONG start_pos,
                                      ULONG stop_pos,
                                      MEMORY_TAG play_url,
                                      USHORT play_url_length,
                                      SHORT speed_num,
                                      USHORT speed_den)
{
    ULONG client_handle = 0;
    PL_PLAYER_PLAY_FAILURE pl_failure;
    SVM_PL_SYNC_RETURN pay;
    ULONG ret_ev;
    SERVICE_REF service_ref;
    USHORT player_error_code;
    UBYTE extended_error_info;
    STATUS status = NOT_OK, play_status = NOT_OK;
    VCAL_PARAM_VOD_PLAYLIST_DETAILS playlist_info = {0};
    VCAL_PARAM_CONTENT_URL vod_content_url = {0};
    UBYTE *playlist_buffer = NULL;

    client_handle = session_object->vod_client_handle;

    ((VOD_IP_PLAYER_SESSION *)session_object)->prev_pts = INVALID_PTS;

    if (client_handle != 0)
    {
        IP_SERVICE_LOOKUP_TABLE_ENTRY asset;

        session_object->stream_status = STREAM_NOT_STARTED;

        ev_ref.event_ref.dvb_ref.service_id = IP_VOD_DEFAULT_SERVICE_ID;
        ev_ref.event_ref.dvb_ref.transport_stream_id = IP_VOD_DEFAULT_TRANSPORT_STREAM_ID;
        ev_ref.event_ref.dvb_ref.original_network_id = IP_VOD_DEFAULT_NETWORK_ID;
        /* Add service reference to SVM's Table */
        (session_object->ev_ref).event_ref.dvb_ref.service_id = service_ref.service_id = ev_ref.event_ref.dvb_ref.service_id;
        (session_object->ev_ref).event_ref.dvb_ref.transport_stream_id = service_ref.transport_stream_id = ev_ref.event_ref.dvb_ref.transport_stream_id;
        (session_object->ev_ref).event_ref.dvb_ref.original_network_id = service_ref.original_network_id = ev_ref.event_ref.dvb_ref.original_network_id;


        asset.delivery.tag = DT_IP_STREAM;
        asset.service_ref.service_id = service_ref.service_id;
        asset.service_ref.transport_stream_id = service_ref.transport_stream_id;
        asset.service_ref.original_network_id = service_ref.original_network_id;
        SetIPServiceLookupTable(1, &asset);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "Stream TS_ID = %d", service_ref.transport_stream_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "Stream SER_ID = %d", service_ref.service_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "Stream NET_ID = %d", service_ref.original_network_id));

        /* Pass the playlist buffer to the VOD client */
        if(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag)
        {
           if((status = CMIMemoryLock((((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag), (void **)&playlist_buffer)) == OK)
           {
	        	playlist_info.plst_buffer = playlist_buffer;
	        	playlist_info.plst_len = ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size;
			    /* BBSDK expects NULL terminated playlist */
			    playlist_info.plst_buffer[playlist_info.plst_len-1] = '\0';
	           /* Set the playlist only once - Doing it twice is avoided */
	           status = VCALSetParameter(client_handle, VCAL_PARAM_TYPE_VOD_PLAYLIST, (void *) &playlist_info);
           }
	           /* Session creation allocates memory for playlist
	              Free it here.
	           */
	       if( status != OK )
	       {
	           CMIMemoryUnlock(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag);
	           CMIMemoryRelease(&(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag));
	           ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag = NULL;
	           ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size = 0;
	       }
        }


#ifdef CLEAR_VOD
        /* To play clear VOD assets, the session configuration parameters should be
           set to 0 in the APICreatePlayerSession & the playlist should be passed.
           Since the API does not have playlist and session configuration in the
           parameter right now, this has been done */
        else
        {
#ifdef TEST_CLEAR_VOD
				vod_content_url.content_url = "rtsp://10.201.248.2:554//movies/mpeg_2_clear.mpg";
				status = VCALSetParameter(client_handle, VCAL_PARAM_TYPE_VOD_CONTENT_URL, (void *)&vod_content_url );
				PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI"," Setting RTSP URL for clear content : return=%d",status));
#endif
        }
#endif

		if(status == OK)
		{
	        /* If we successfully set the playlist */
	        play_status = VCALStartPlay(client_handle, 0, 0, 1, &player_error_code, &extended_error_info, NULL);
		}
        if((OK == play_status) && (OK == status))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "Play SUCESSS !!!!!"));
            status = VCALPendOnBufferThreshold(client_handle, (256 * 1024), TRUE, &player_error_code, &extended_error_info, START_PLAY_TIMEOUT);
        }

        if((OK == play_status) && (OK == status))
        {
            SVM_PL_PFM_START pfm_payload;
            PL_PLAYER_PLAY_SUCCESS pl_success;

            /* Notify PFM to start */
            pfm_payload.player_object = player_object;
            pfm_payload.session_object = session_object;
            memcpy(&pfm_payload.serv_ref, &service_ref, sizeof(SERVICE_REF));

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "256 KB Data received - Posting message to PFM !!!!!"));
            OSQEasyPost(&pfm_payload, sizeof(pfm_payload), PFM_EV_QUEUE, APP_TASK, PFM_TASK, SVM_EV_PFM_START);

            /* Posting EV_PLAYER_PLAY_SUCCESS in StartPlay() as opposed to doing this
               in after first DMA in core 3.1 */
            session_object->stream_status = STREAM_PLAY;
            session_object->player_error = 0;
            session_object->speed_numerator = 1;

            pl_success.player_handle = player_object->player_handle;
            pl_success.session_handle = session_object->session_handle;
            UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

            OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_SUCCESS);
        }
        else
        {
            if((OK == play_status) && (STREAM_REACHED_START != session_object->stream_status))
            {
                VCALStopPlay(client_handle, &player_error_code, &extended_error_info,NULL);
            }
            /* In case of state BEGIN_OF_STREAM & then if app tries to play again, without new session */
            else if(STREAM_REACHED_START == session_object->stream_status)
            {
                SVM_PL_PLAYER_STOP svm_pl;

                svm_pl.player_object = player_object;
                svm_pl.session_object = session_object;
                UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn); /* Stream reached start. */

                /* UnRouteDemux from IP mode - SVM sends an event to PFM to stop */
                OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_STOP, &ret_ev, &pay, sizeof(pay));

                session_object->stream_status = STREAM_STOPPED;
                session_object->player_error = 0;


                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "ERROR !!!!! - So, stopping the stream "));
            }

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "ERROR !!!!! play_stat=%d status=%d", play_status, status));

            player_error_code = IP_PLAYER_ERROR;

            memset(&pl_failure, 0, sizeof(pl_failure));

            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;

            VCALGetError(client_handle, &player_error_code);

            pl_failure.error_code = player_error_code;

            if (player_error_code == IP_PLAYER_CRITICAL_ERROR)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStartPlayHDI", "Critical Error"));
            }

            session_object->stream_status = STREAM_ERROR;
            session_object->player_error = player_error_code;

            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
        }
    }
    else
    {
        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_INVALID_SESSION;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
    }
    return status;
}

static STATUS VodIpPlayerReadyToPlayHDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection)
{
    SVM_PL_PLAYER_DECODER_CONTROL svm_pl_decoder_ctrl;
    SVM_PL_SYNC_RETURN svm_ret_pl;
    ULONG ret_ev;

    if((GetPFMState() & PFM_AWAITING_CW_READY))
    {
         /* Ask SVM to start decoding */
         svm_pl_decoder_ctrl.player_object = player_object;
         svm_pl_decoder_ctrl.session_object = session_object;
         svm_pl_decoder_ctrl.decoding_state = START_AV_DECODING;
         svm_pl_decoder_ctrl.speed_num = START_VIDEO_SPEED;

         OSQEasyPostSync(&svm_pl_decoder_ctrl, sizeof(svm_pl_decoder_ctrl), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &svm_ret_pl, sizeof(svm_ret_pl));
         SetPFMState(GetPFMState() & (~PFM_STOPPED));
         SetPFMState(GetPFMState() & (~PFM_AWAITING_CW_READY));
         PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerReadyToPlayHDI", "Started Decoding\n"));
     }

    return OK;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerStopPlay
 *  Description   : Handler for EV_PLAYER_STOP_PLAY
 *
 *  Parameters    : Input : void *pload - payload
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerStopPlayHDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    ULONG client_handle = 0;
    PL_PLAYER_STOP_SUCCESS pl_success;
    PL_PLAYER_STOP_FAILURE pl_failure;
    SVM_PL_SYNC_RETURN pay;
    ULONG ret_ev;
    USHORT player_error_code;
    UBYTE extended_error_info;
    PLAYER_STREAM_STATUS stream_status;

    client_handle = session_object->vod_client_handle;

    if (client_handle != 0)
    {
        stream_status = session_object->stream_status;

        if(stream_status != STREAM_STOPPED)
        {
            /* Stop VOD Client */
            status = VCALStopPlay(client_handle, &player_error_code, &extended_error_info, NULL);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStopPlayHDI", "StopPlay returned %x ", status));

            if (OK == status)
            {
                SVM_PL_PLAYER_STOP svm_pl;
                svm_pl.xconnection = session_object->xconn;
                svm_pl.player_object = player_object;
                svm_pl.session_object = session_object;

                /* Inform SVM to stop player */
                /* SVM sends an event to PFM to stop */
                OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_STOP, &ret_ev, &pay, sizeof(pay));

                session_object->stream_status = STREAM_STOPPED;
                session_object->player_error = 0;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStopPlayHDI", "Stop successful"));

                memset(&pl_success, 0, sizeof(pl_success));
                pl_success.player_handle = player_object->player_handle;
                pl_success.session_handle = session_object->session_handle;

                /* Wait for 32 KB of data */
                status = VCALPendOnState(client_handle, STOP_STATE, &player_error_code, &extended_error_info, STOP_PLAY_TIMEOUT);

                if(status == OK)
                {
                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);/* stream stopped success. */

                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_SUCCESS);
                }
            }
        }

        if(status != OK)
        {

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStopPlayHDI", "Stop failure, status 0x[%x]", status));

            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;

            VCALGetError(client_handle, &player_error_code);

            /* ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), &player_error_code); */

            pl_failure.error_code = player_error_code;

            if (player_error_code == IP_PLAYER_CRITICAL_ERROR)

            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerStopPlayHDI", "BBSDK Critical Error"));
            }

            session_object->stream_status = STREAM_ERROR;
            session_object->player_error = player_error_code;

            /* Send an error event to application */
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
        }
    }
    else
    {
        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));
        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_INVALID_SESSION;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ActionVodIpPlayerSetPosition
 *  Description   : Handler for EV_PLAYER_SET_POSITION
 *
 *  Parameters    : Input : void *pload - payload
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerSetPositionHDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator)
{
    STATUS status = OK;
    ULONG client_handle = 0;
    PL_PLAYER_SET_POSITION_SUCCESS pl_success;
    PL_PLAYER_SET_POSITION_FAILURE pl_failure;
    SVM_PL_PLAYER_DECODER_CONTROL svm_pl_decoding_control;
    SVM_PL_PLAYER_SET_SPEED svm_pl;
    ULONG ret_ev, content_duration = 0;
    SVM_PL_SYNC_RETURN pay;
    USHORT player_error_code;
    UBYTE extended_error_info;
    ULONG freezed_pts;
    BOOLEAN is_timedout = FALSE;
    SHORT  curr_speed_num;
    stream_transition = TRUE;

    client_handle = session_object->vod_client_handle;

    curr_speed_num = session_object->speed_numerator;

    if (client_handle != 0)
    {
        svm_pl_decoding_control.player_object = (void *)player_object;
        svm_pl_decoding_control.session_object = (void *)session_object;
        svm_pl_decoding_control.jump = TRUE;
        svm_pl_decoding_control.xconnection = XCGetDefaultDecoderXconnection();

        VCALGetContentDuration(client_handle, &content_duration, &player_error_code, &extended_error_info);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetPositionHDI", "Actual Content Duration %d", content_duration));

        /* If seek position is within the movie duration */
        if(offset <= content_duration)
        {
            SetPFMState(GetPFMState() | PFM_STOP_SEND_TO_DEMUX);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetPositionHDI", "Position requested is %d", offset));

            svm_pl_decoding_control.decoding_state = STOP_AV_DECODING;

            OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));

            freezed_pts = GetLastVideoPTS();

            session_object->speed_numerator = curr_speed_num;
            session_object->position_in_msec = offset;

            /* Jumps & continues at the current scale */
            status = VCALSetPlayPosition(client_handle, offset, INVALID_VCAL_SPEED_VALUE, INVALID_VCAL_SPEED_VALUE, &player_error_code, &extended_error_info, NULL);

            if (OK == status)
            {
                STATUS status = OK;
                svm_pl.player_object = (void *)player_object;
                svm_pl.session_object = (void *)session_object;
                svm_pl.jump = TRUE;

                OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &pay, sizeof(pay));

                status = WaitForPTSChange(client_handle, freezed_pts, SET_POSITION_PTS_CHANGE_TIMEOUT, &is_timedout);

                if(status != OK)
                {
                    status = NOT_OK;
                }
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetPositionHDI", "Failed - Wrong position requested %d", offset));
        }


        if (OK == status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetPositionHDI", "Success\n"));

            memset(&pl_success, 0, sizeof(pl_success));
            pl_success.player_handle = player_object->player_handle;
            pl_success.session_handle = session_object->session_handle;

            UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);
            OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_SUCCESS);
        }
        else
        {
            USHORT player_error_code = IP_PLAYER_ERROR;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetPositionHDI", "Failed %d",status));
            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;

            VCALGetError(client_handle, &player_error_code);

            /* ConvertBBToPlayerError(bbsdk_get_error((HBBSDK)client_handle), &player_error_code); */

            pl_failure.error_code = player_error_code;

            session_object->stream_status = STREAM_ERROR;
            session_object->player_error = player_error_code;

            /* Send an error event to application */
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);
        }
        if(status == NOT_OK || is_timedout == TRUE)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetPositionHDI", "RESET_AV_DECODING event posted to SVM \n"));

            svm_pl_decoding_control.decoding_state = RESET_AV_DECODING;

            OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));
        }

        SetPFMState(GetPFMState() & (~PFM_STOP_SEND_TO_DEMUX));
    }
    else
    {   /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_INVALID_SESSION;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);
    }

    stream_transition = FALSE;
    return OK;
}

/*******************************************************************************
 *  Function Name : ActionVodIpPlayerSetSpeed
 *  Description   : Handler for EV_PLAYER_SET_SPEED
 *
 *  Parameters    : Input : void *pload - payload
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerSetSpeedHDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position)
{
    STATUS status = OK;
    ULONG client_handle = 0;
    PL_PLAYER_SET_SPEED_SUCCESS pl_success;
    PL_PLAYER_SET_SPEED_FAILURE pl_failure;
    ULONG pts_32;
    SVM_PL_SYNC_RETURN pay;
    ULONG ret_ev, content_duration;
    SHORT speed = speed_numerator;
    SVM_PL_PLAYER_SET_SPEED svm_pl;
    SVM_PL_PLAYER_DECODER_CONTROL svm_pl_decoding_control;
    PLAYER_STREAM_STATUS stream_status;
    USHORT player_error_code;
    UBYTE extended_error_info;
    BOOLEAN is_timedout = FALSE;
    SHORT  curr_speed_num;

    stream_transition = TRUE;
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Requested Speed Num %d", speed));

    client_handle = session_object->vod_client_handle;

    /* Make sure that the stream mode is not STREAM_NOT_STARTED */
    stream_status = session_object->stream_status;
    curr_speed_num = session_object->speed_numerator;

    if ((client_handle != 0) && (stream_status != STREAM_NOT_STARTED))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "p_session->xconn %d", (session_object->xconn)));

        svm_pl.xconnection = session_object->xconn;
        svm_pl.player_object = player_object;
        svm_pl.session_object = session_object;
        svm_pl.requested_speed_num = speed_numerator;
        svm_pl.requested_speed_den = speed_denominator;
        svm_pl.jump = FALSE;

        svm_pl_decoding_control.xconnection = session_object->xconn;
        svm_pl_decoding_control.player_object = player_object;
        svm_pl_decoding_control.session_object = session_object;
        svm_pl_decoding_control.speed_num = speed_numerator;
        svm_pl_decoding_control.speed_denom = speed_denominator;
        svm_pl_decoding_control.jump = FALSE;

        if(position != CURRENT_POSITION)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Position requested %d", position));

            /* Check for Duration */
            VCALGetContentDuration(client_handle, &content_duration, &player_error_code, &extended_error_info);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "VActual Content Duration %d", content_duration));

            /* If seek position is within the movie duration */
            if(position <= content_duration)
            {

                SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX);
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "SetPFMState(GetPFMState() | PFM_STOP_SEND_TO_DEMUX)\n"));
                svm_pl_decoding_control.decoding_state = STOP_AV_DECODING;
                OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));

                /* Get last pts */
                pts_32 = GetLastVideoPTS();
                session_object->position_in_msec=position;
                session_object->speed_numerator=curr_speed_num;

                status = VCALSetPlayPosition(client_handle, position, speed_numerator, speed_denominator, &player_error_code, &extended_error_info, NULL);

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "bbsdk_seek_ex %d", status));

                if( status == OK )
                {
                    svm_pl_decoding_control.decoding_state = START_AV_DECODING;
                    OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));

					svm_pl.jump = TRUE;
                    OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &pay, sizeof(pay));

                    stream_status = session_object->stream_status;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Prev Stream Status = %d", stream_status));

                    ConvertSpeedToStreamStatus(speed, &stream_status);
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Curr Stream Status = %d", stream_status));

                    if((GetPFMState() & PFM_BEGIN_OF_STREAM) ||
                       (GetPFMState() & PFM_END_OF_STREAM))
                    {
                        BOOLEAN is_timedout;

                        if(PreBufferAndStartPFM(player_object,
                                                session_object,
                                                client_handle,
                                                PRE_BUFFER_DATA_SIZE,
                                                JUMP_AFTER_EOS_TIMEOUT,
                                                &is_timedout)!= OK)
                        {
                            status  = NOT_OK;
                        }
                        else if(is_timedout != TRUE)
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Client has read %d bytes of data",
                                        PRE_BUFFER_DATA_SIZE));
                        }
                    }
                }

            }
            else
            {
                status  = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "With position failed as called after EOS or BOS"));
            }
        }
        else if(speed == 0)
        {
            status = VCALPause(client_handle, &player_error_code, &extended_error_info, NULL);

            if(status == OK)
            {
                if((GetPFMState() & PFM_FAST_FWD) || (GetPFMState() & PFM_REWIND))
                {
                    SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX);
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX)\n"));
                }

                svm_pl_decoding_control.decoding_state = STOP_AV_DECODING;
                OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));

                /* Send Pause event to SVM */
                OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &pay, sizeof(pay));

                stream_status = STREAM_PAUSED;
            }
        }
        else if (speed == 1)
        {
           if(!VCALIsEndOfPlayList(client_handle, &player_error_code, &extended_error_info) && (stream_status != STREAM_PLAY))
           {
                if((GetPFMState() & PFM_PAUSED) && !(GetPFMState() & PFM_FAST_FWD) && !(GetPFMState() & PFM_REWIND))
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Didnt stop sending to demux cos just PAUSE to PLAY"));
                }
                else
                {
                    SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX);
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX)\n"));
                }

                svm_pl_decoding_control.decoding_state = STOP_AV_DECODING;
                OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));

                /* Get last pts */
                pts_32 = GetLastVideoPTS();

                VCALGetPlayPosition(client_handle,
                           &(session_object->position_in_msec),
                           pts_32,
                           TRUE,
                           &player_error_code,
                           &extended_error_info,
                           NULL);
                session_object->speed_numerator = curr_speed_num;
                status = VCALContinue(client_handle, pts_32, &player_error_code, &extended_error_info, NULL);
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "VODContinue %d",status));

                if(status == OK)
                {
                    /* Send resume event to SVM */
                    svm_pl_decoding_control.decoding_state = START_AV_DECODING;
                    OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));
                    OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &pay, sizeof(pay));

                    stream_status = session_object->stream_status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "NORMAL Stream Status = %d", stream_status));

                    stream_status = STREAM_PLAY;
                }
             }
             else
             {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "(speed 1)failed as Called after EOS\n"));
                status = NOT_OK;
             }
        }
        else if(speed > 0)
        {
            if(!(VCALIsEndOfPlayList(client_handle, &player_error_code, &extended_error_info) && (stream_status == STREAM_FF || stream_status == STREAM_PLAY))
                 && (stream_status != STREAM_REACHED_END))
            {
                SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX);
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX)\n"));
                svm_pl_decoding_control.decoding_state = STOP_AV_DECODING;
                OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));

                /* Get last pts */
                pts_32 = GetLastVideoPTS();
                VCALGetPlayPosition(client_handle,
                           &(session_object->position_in_msec),
                           pts_32,
                           TRUE,
                           &player_error_code,
                           &extended_error_info,
                           NULL);
                session_object->speed_numerator = curr_speed_num;

                if(GetPFMState() & PFM_BEGIN_OF_STREAM)
                {
                    status = VCALFastForward(client_handle, (LONG)speed, 0, &player_error_code, &extended_error_info, NULL);
                }
                else
                {
                    status = VCALFastForward(client_handle,(LONG)speed, pts_32, &player_error_code, &extended_error_info, NULL);
                }

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "VCALFastForward returns %d", status));

                if(status == OK)
                {
                    svm_pl_decoding_control.decoding_state = START_AV_DECODING;
                    OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));
                    OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &pay, sizeof(pay));

                    stream_status = session_object->stream_status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "FF Stream Status = %d", stream_status));

                    stream_status = STREAM_FF;

                    if(GetPFMState() & PFM_BEGIN_OF_STREAM)
                    {
                        BOOLEAN is_timedout;

                        if(PreBufferAndStartPFM(player_object, session_object,
                                                client_handle,
                                                PRE_BUFFER_DATA_SIZE,
                                                FASTFORWARD_AFTER_BOS_TIMEOUT,
                                                &is_timedout)!= OK)
                        {
                            status = NOT_OK;
                        }
                        else if(is_timedout != TRUE)
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Client has read %d bytes of data",
                                        PRE_BUFFER_DATA_SIZE));
                        }

                    }
                }
            }
            else
            {
                status = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "FASTFORWARD Called after EOS"));
            }
        }
        else if(speed < 0)
        {
            if(!(VCALIsEndOfPlayList(client_handle, &player_error_code, &extended_error_info) &&
                (stream_status == STREAM_REWIND) )&&
                (stream_status != STREAM_REACHED_START))
            {
                SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX); /* XTV_VOD_PORTING_FROM_XTEND */
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "SetPFMState(GetPFMState()| PFM_STOP_SEND_TO_DEMUX)\n"));
                svm_pl_decoding_control.decoding_state = STOP_AV_DECODING;
                OSQEasyPostSync(&svm_pl_decoding_control,
                                sizeof(svm_pl_decoding_control),
                                SVM_EV_QUEUE,
                                OSGetTaskID(),
                                SVM_TASK,
                                SVM_EV_PLAYER_DECODER_CONTROL,
                                &ret_ev,
                                &pay,
                                sizeof(pay));

                /* Get last pts */
                pts_32 = GetLastVideoPTS();
                VCALGetPlayPosition(client_handle,
                           &(session_object->position_in_msec),
                           pts_32,
                           TRUE,
                           &player_error_code,
                           &extended_error_info,
                           NULL);
                session_object->speed_numerator = curr_speed_num;

                if(GetPFMState() & PFM_END_OF_STREAM)
                {
                    status = VCALFastBackward(client_handle, (-1 * (LONG)speed), 0, &player_error_code, &extended_error_info, NULL);
                }
                else
                {
                    status = VCALFastBackward(client_handle, (-1 * (LONG)speed), pts_32, &player_error_code, &extended_error_info, NULL);

                }

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "VCALFastBackward returned %d", status));

                if(status == OK)
                {
                    svm_pl_decoding_control.decoding_state = START_AV_DECODING;
                    OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));
                    OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &pay, sizeof(pay));

                    stream_status = session_object->stream_status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "RWD Stream Status = %d speed = %d", stream_status, speed));

                    stream_status = STREAM_REWIND;

                    if(GetPFMState() & PFM_END_OF_STREAM)
                    {
                        BOOLEAN is_timedout;

                        if(PreBufferAndStartPFM(player_object,
                                                session_object,
                                                client_handle,
                                                PRE_BUFFER_DATA_SIZE,
                                                REWIND_AFTER_EOS_TIMEOUT,
                                                &is_timedout)!= OK)
                        {
                            status = NOT_OK;
                        }
                        else if(is_timedout != TRUE)
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Client has read %d bytes of data",
                                        PRE_BUFFER_DATA_SIZE));
                        }

                    }
                 }
              }
              else
              {
                  status = NOT_OK;
                  PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "REWIND Called after EOS"));
              }
        }

        if(OK == status)
        {
            STATUS status;
            ULONG timeout = SET_SPEED_PTS_CHANGE_TIMEOUT;

            if(position != CURRENT_POSITION)
            {
                timeout = SET_POSITION_PTS_CHANGE_TIMEOUT;
            }

            status = WaitForPTSChange(client_handle, pts_32, timeout, &is_timedout);

            if(status != OK)
            {
                status = NOT_OK;
            }
        }

        if (OK == status)
        {
            pl_success.player_handle = player_object->player_handle;
            pl_success.session_handle = session_object->session_handle;

            if(!(VCALIsEndOfPlayList(client_handle, &player_error_code, &extended_error_info)))
            {
            session_object->stream_status = stream_status;
               session_object->player_error = 0;
            }
            session_object->speed_numerator = speed;
            UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

            OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_SUCCESS);
        }
        else
        {
            player_error_code = IP_PLAYER_ERROR;
            memset(&pl_failure, 0, sizeof(pl_failure));

            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;

            VCALGetError(client_handle, &player_error_code);

            pl_failure.error_code = player_error_code;

            session_object->player_error = player_error_code;

            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
        }

        if(status == NOT_OK || is_timedout == TRUE)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Executing RESET_AV_DECODING:player error %d\n",player_error_code));
            svm_pl_decoding_control.decoding_state = RESET_AV_DECODING;
            OSQEasyPostSync(&svm_pl_decoding_control, sizeof(svm_pl_decoding_control), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_DECODER_CONTROL, &ret_ev, &pay, sizeof(pay));
        }

        SetPFMState(GetPFMState() & (~PFM_STOP_SEND_TO_DEMUX));
    }
    else
    {
        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_INVALID_SESSION;

        if(stream_status == STREAM_NOT_STARTED)
        {
            pl_failure.error_code = IP_PLAYER_ERROR;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSpeedHDI", "Action: Returning error STREAM_NOT_STARTED\n"));
        }

        session_object->player_error = status;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
    }

    stream_transition = FALSE;
    return OK;
}

STATUS VodIpPlayerGetPositionHDI(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 ULONG *position_in_msecs)
{
    ULONG client_handle = 0;
    ULONG pts_32;
    STATUS status = OK;
    USHORT player_error_code;
    UBYTE extended_error_info;

    client_handle = session_object->vod_client_handle;

    if(!stream_transition && (client_handle))
    {
        *position_in_msecs = ((VOD_IP_PLAYER_SESSION *)session_object)->prev_position;

        pts_32 = GetLastVideoPTS();

        if(pts_32 != ((VOD_IP_PLAYER_SESSION *)session_object)->prev_pts)
        {
            status = VCALGetPlayPosition(client_handle, position_in_msecs, pts_32, TRUE, &player_error_code, &extended_error_info, NULL);
            if(*position_in_msecs == ((VOD_IP_PLAYER_SESSION *)session_object)->prev_position)
            {

			   PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerGetPositionHDI", "but Same position[0x%x] from BB !!!", *position_in_msecs));
            }
            if(OK == status)
            {
                ((VOD_IP_PLAYER_SESSION *)session_object)->prev_position = *position_in_msecs;
                ((VOD_IP_PLAYER_SESSION *)session_object)->prev_pts = pts_32;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerGetPositionHDI", "ERROR !! - Client Handle is NULL"));
        status = ERROR;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerSessionDestroy
 *  Description   : Handler for EV_PLAYER_SET_POSITION
 *
 *  Parameters    : Input : player_object - PLAYER Object
 *                          session_object - SESSION Object
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
STATUS VodIpPlayerSessionDestroyHDI(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    ULONG client_handle = 0;
    ULONG player_handle, session_handle;
    PL_PLAYER_SESSION_DESTROY_SUCCESS pl_success;
    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure;
    USHORT player_error_code;
    UBYTE err, extended_error_info;

    client_handle = session_object->vod_client_handle;

    if(0 != client_handle)
    {
    	player_handle = player_object->player_handle;
    	session_handle = session_object->session_handle;

        /* Session creation allocates memory for playlist
              Free it here.
        */
        if(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag != NULL)
        {
            CMIMemoryRelease(&(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag));
            ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag = NULL;
            ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size = 0;
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionDestroyHDI", "Allocated Playlist Memory Already Free \n"));
        }

        /* Semaphore is used to enforce mutual exclusion of client handle.
         * If we do not use it, the PFM task may still call BB SDK functions
         * after VCALCloseClient is called resulting in a box crash */
        OSSemPend(client_sync_sem, 0, &err);

        VCALCloseClient(client_handle, &player_error_code, &extended_error_info, NULL);

        session_object->vod_client_handle = 0L;

        /* Sometimes, BBSDK functions were called with NULL handle from ReadData(), because the
           handle is made as NULL in the previous line and the semaphore was released. But the session
           was not destroyed, thereby making the PFM to think that session is still alive and use the NULL
           handle, making a STB CRASH..........
        */

        /* Mark session as invalid now. */
        status = player_object->PlayerReleaseSessionObject(player_object, session_object);

        OSSemPost(client_sync_sem);

        /* Call the verifier to end MD reception */
        status = CA_MDReceptionEnd(0);

        if (status == OK)
        {
            /* Object is still valid.. so, no issues */
            session_object->player_error = 0;
            pl_success.player_handle = player_handle;
            pl_success.session_handle = session_handle;
            OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionDestroyHDI", "Session destroy success posted to iAPP\n"));
        }
        else
        {
            session_object->player_error = IP_PLAYER_ERROR;

            pl_failure.player_handle = player_handle;
            pl_failure.session_handle = session_handle;
            pl_failure.error_code = IP_PLAYER_ERROR;
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSessionDestroyHDI", "Session destroy Failure to iAPP"));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerDestroy
 *  Description   : This function destroys a VOD-IP Player.
 *
 *  Parameters    : Input : player_object - PLAYER Instance
 *
 *  Changes       :
 *  Returns       : OK - succesful deletion
 *                  ILLEGAL_PARAMETER - player not found.
 *                  SESSION_OPEN_ERROR - The player has open sessions.
 *
 ******************************************************************************/
STATUS VodIpPlayerDestroyHDI(PLAYER_CLASS *player_object)
{
    STATUS status = ILLEGAL_PARAMETER;

    if((player_object != NULL) &&
       (player_object->player_handle != (ULONG)ILLEGAL_HANDLE))
    {
        player_object->player_handle = (ULONG)ILLEGAL_HANDLE;

        /* Switch back to normal IP priority */
        OSTaskChangePrio(IP_PRIORITY_STREAMING, IP_PRIORITY);

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SendSessionCreateFailureToApplication
 *  Description   : This posts player event to the application creating the payload.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SendSessionCreateFailureToApplication(ULONG player_handle,
                                                  ULONG session_handle,
                                                  USHORT player_error_code,
                                                  USHORT srm_error_code,
                                                  PL_PLAYER_SESSION_CREATE_FAILURE *pl_failure)
{
    memset(pl_failure, 0, sizeof(PL_PLAYER_SESSION_CREATE_FAILURE));
    pl_failure->player_handle = player_handle;
    pl_failure->session_handle = session_handle;
    pl_failure->error_code = player_error_code;
    pl_failure->srm_error_code = srm_error_code;
    OSQEasyPost(pl_failure, sizeof(PL_PLAYER_SESSION_CREATE_FAILURE), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_CREATE_FAILURE);
}

/*******************************************************************************
 *
 *  Function Name : WaitForPTSChange
 *  Description   : Waits until the PTS value changes from the 32 bit PTS
 *                  specified as argument or the timeout elapses, whichever
 *                  occurs first
 *  Parameters    : client_handle - Client Handle
 *                  pts_32 - 32 bit PTS.
 *                  timeout - Timeout value in OS ticks.
 *
 ******************************************************************************/
STATUS WaitForPTSChange(ULONG client_handle, ULONG pts_32, ULONG timeout,BOOLEAN *is_timedout)
{
    ULONG current_video_pts;
    ULONG start_ticks;
    BOOLEAN vod_critical_error = TRUE;
    BOOLEAN timed_out = FALSE;
    BOOLEAN ret = TRUE;
    STATUS status = OK;
    USHORT player_error_code;
    UBYTE extended_error_info;


    start_ticks = OSTimeGet();

    VCALGetError(client_handle, &player_error_code);

    /* Wait until VCAL internal state change */
    for( ;ret = (BOOLEAN)( !(vod_critical_error = (BOOLEAN)(IP_PLAYER_CRITICAL_ERROR == player_error_code)) &&
                       !(VCALIsEndOfPlayList(client_handle, &player_error_code, &extended_error_info) == TRUE) &&
                       !(timed_out = Util_IsTimedOut(start_ticks, timeout))); )

    {
        current_video_pts = GetLastVideoPTS();

        if(!(GetPFMState() & PFM_STOPPED) && (pts_32 != current_video_pts))
        {
            break;
        }

        OSTimeDly(2);
     VCALGetError(client_handle, &player_error_code);
    }

    if(vod_critical_error == TRUE || timed_out == TRUE)
    {
        SetPFMState(GetPFMState() & (~PFM_STOPPED));
        SetPFMState(GetPFMState() & (~PFM_AWAITING_CW_READY));
        SetPFMState(GetPFMState() & (~PFM_STREAM_DISCONTINUITY));
        if(vod_critical_error == TRUE)
        {
            status = NOT_OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WaitForPTSChange", "Exiting WaitForPTSChange because of bsdk_critical error"));
        }
        else
        {
            *is_timedout =  TRUE;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WaitForPTSChange", "Exiting WaitForPTSChange because of timeout"));

        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WaitForPTSChange", "PTS Changed Successfully"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConvertSpeedToStreamStatus
 *  Description   : This fucntion converts the speed numerator to
 *                  equivalent player stream status
 *  Parameters    : speed_num - Speed numerator
 *                  stream_status - Player stream status
 ******************************************************************************/
STATUS ConvertSpeedToStreamStatus(SHORT speed_num,
                                  PLAYER_STREAM_STATUS *stream_status)
{
    STATUS status = OK;

    if (speed_num == 0)
    {
        *stream_status = STREAM_PAUSED;
    }
    else if (speed_num == 1)
    {
        *stream_status = STREAM_PLAY;
    }
    else if(speed_num > 0)
    {
        *stream_status = STREAM_FF;
    }
    else if(speed_num < 0)
    {
        *stream_status = STREAM_REWIND;
    }
    else
    {
        status = NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : PreBufferAndStartPFM
 *  Description   : This fucntion waits for a particular amOunt of
 *                  data from the client and then sends a play event
 *                  to the PFM
 *  Parameters    : player_handle  - Player Handle
 *                  session_handle - Session Handle
 *                  client_handle  - Client Handle
 *                  data_size      - Amount of data to wait for the
 *                                    client to read
 *                   timeout        - Timeout value for the cliet data read wait
 *                  *is_timedout   - Will be set to true if timeout happens
 *                                    or set to FALSE
 ******************************************************************************/
STATUS PreBufferAndStartPFM(PLAYER_CLASS *player_object,
                            PLAYER_SESSION_CLASS *session_object,
                            ULONG client_handle,
                            ULONG data_size,
                            ULONG timeout,
                            BOOLEAN *is_timedout)
{
    BOOLEAN vod_critical_error = FALSE;
    SVM_PL_PFM_EVENT pl_play;
    ULONG start_ticks;
    SVM_PL_SYNC_RETURN pay;
    ULONG ret_ev;
    USHORT player_error_code;
    STATUS status = OK;

    *is_timedout = FALSE;

    start_ticks = OSTimeGet();
    /* Wait for 32 KB of data */

        do
        {
            OSTimeDly(2);
         VCALGetError(client_handle, &player_error_code);
        }while((VCALGetBufferDataSize(client_handle, &player_error_code) < data_size) &&
                (!(vod_critical_error = (BOOLEAN)( player_error_code == IP_PLAYER_CRITICAL_ERROR ))) &&
                (!(*is_timedout = Util_IsTimedOut(start_ticks, timeout ))));

    if(vod_critical_error != TRUE)
    {
    	pl_play.xconnection = XCGetDefaultDecoderXconnection();
        pl_play.player_object = player_object;
        pl_play.session_object = session_object;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PreBufferAndStartPFM", "Client has read %d bytes of data %d\n",data_size));

        OSQEasyPostSync(&pl_play, sizeof(pl_play), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_PLAY, &ret_ev, &pay, sizeof(pay));
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PreBufferAndStartPFM", "VOD_CRITICAL_ERROR \n"));
        status = NOT_OK;
    }

    if(*is_timedout == TRUE)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PreBufferAndStartPFM", "Timed Out waiting for 32KB of Data while doing JUMP after EOS"));
    }

    return status;
}
#endif /* !IP_VOD_PLAYER_USED */

