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
*  Project Name        :  VOD over Ip
*  Task/Module Name    :  PLAYER
*  File Name           :  v_ip.c
*  Author              :  Felix J
*  Originated          :  Aug 31, 2007
*
*  Description         :  VOD Ip Player Implementation
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   felixj $$Date:   Aug 31 2007 13:39:56  $
*
******************************************************************************/
/* CQ899404 */
#if (defined (IP_VOD_PLAYER_USED) && defined (CDI)) || (defined(IP_VOD_MS_PLAYER_USED) && defined(CDI))

/* Standard Includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>	/* ULive01506376 */

/* General Includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
#include "hdiaudio.h"
#include "hdivideo.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"

#include "apisvm.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apiprov.h"
#include "apirtc.h"

/* Intermodule includes */
#include "provmgr.h"
#include "coretask.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "vcal.h"
#include "coresock.h"
#include "svmevent.h"
#include "svmip.h"
#include "dvb.h"
#include "enqutils.h"
#include "rtc.h"	  /* ULive01506376 */

/* Intramodule includes */
#include "v_ip.h"

#define CLEAR_IP_VOD_SESSION_CONFIGURATION      (0)

#define SCRAMBLED_IP_VOD_SESSION_CONFIGURATION  (TICKET_USAGE_FLAG | \
                                                    PAS_USAGE_FLAG)
#define INVALID_CA_PLAY_POSITION                (0xFFFFFFFF)

#define STREAM_SPEED_PAUSE (0)
#define STREAM_SPEED_PLAY  (1)

#ifdef CHECK_VOD_STREAM_DISCONTINUITY
#define DEFAULT_AUDIO_DECODER_DEVICE_ID (0)
#define DEFAULT_VIDEO_DECODER_DEVICE_ID (0)
#endif

#define SEACHANGE_VOD_USER_AGENT "NDS RTSP"

/* CQ1105460 */
#define HUAWEI_IP_VOD_USER_AGENT "NDS-RTSP-CLIENT-DTV"
#ifndef SECS_TO_MS
#define SECS_TO_MS (1000)
#endif

/* ULive01506376, for IP VOD we use port range from 2300-5300 */
static USHORT f_port_index = 0;

static void SendSessionCreateFailureToApplication(ULONG player_handle,
                                                  ULONG session_handle,
                                                  USHORT player_error_code,
                                                  USHORT srm_error_code,
                                                  PL_PLAYER_SESSION_CREATE_FAILURE *pl_failure);

/* External functions */
extern STATUS CreateSession(PLAYER_SESSION_PARAMS *session_info,
                            USHORT *player_error_code,
                            UBYTE *extended_error_info);
extern STATUS DestroySession(ULONG session_configuration);
extern STATUS XCGetDecoderByXconn(XCONNECTION xconnection, DEVICE_NO *decoder_no);

static STATUS VodIpPlayerCreate(PLAYER_CLASS *player_object, ULONG player_handle);
static STATUS VodIpPlayerAcquireSessionObject(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodIpPlayerReleaseSessionObject(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static STATUS VodIpPlayerGetSessionObject(PLAYER_CLASS *player_object, ULONG session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodIpPlayerSessionCreate(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info);


static STATUS VodIpPlayerSessionCreateEx(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object);

static STATUS VodIpPlayerSetSessionParams(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object,
                                     PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter);


static STATUS VodIpPlayerGetParameter(struct player_class *player_object,
                                         PLAYER_SESSION_CLASS *session_object,
                                         PLAYER_PRIV_PARAMETER_TYPE param_type,
                                         void *payload);

static STATUS VodIpPlayerStartPlay(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      GENERIC_EVENT_REF ev_ref,
                                      ULONG start_pos,
                                      ULONG stop_pos,
                                      MEMORY_TAG play_url,
                                      USHORT play_url_length,
                                      SHORT speed_num,
                                      USHORT speed_den);

static STATUS VodIpPlayerReadyToPlay(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection);

static STATUS VodIpPlayerStopPlay(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object);

static STATUS VodIpPlayerSetPosition(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator);

static STATUS VodIpPlayerSetSpeed(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position);

static STATUS VodIpPlayerGetPosition(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 ULONG *position_in_msecs);

static STATUS VodIpPlayerSessionDestroy(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object);

static STATUS VodIpPlayerDestroy(PLAYER_CLASS *player_object);

static STATUS VodIpPlayerGenericMessageHandler(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload);

static STATUS  FreeIPGlobalStructureMemory(void);
/* ULive01506376 */
static USHORT GetIPVODStreamPort(void);

VOD_IP_PLAYER_CLASS g_vod_ip_player =
{
    {
        (USHORT)ILLEGAL_HANDLE, /* Player handle */
        VOD_IP_PLAYER,  /* Player Type */
        0,              /* Number of VOD-IP Player sessions in use */
        MAX_VOD_IP_PLAYER_SESSIONS, /* Maximum number of VOD-IP player sessions supported */
        NULL, /* callback fucntion to propagate media events to unified player agent    */
        VodIpPlayerCreate,
        PlayerGetType,
        VodIpPlayerAcquireSessionObject,
        VodIpPlayerReleaseSessionObject,
        VodIpPlayerGetSessionObject,
        VodIpPlayerSessionCreate,
        VodIpPlayerSessionCreateEx,
        VodIpPlayerSetSessionParams,
        VodIpPlayerStartPlay,
        PlayerNotifyPositionToVerifier,
        VodIpPlayerReadyToPlay,
        VodIpPlayerGenericMessageHandler,
        VodIpPlayerGetParameter,
        VodIpPlayerSetPosition,
        VodIpPlayerSetSpeed,
        VodIpPlayerGetPosition,
        PlayerGetSpeed,
        PlayerGetError,
        PlayerGetStreamStatus,
        VodIpPlayerStopPlay,
        VodIpPlayerSessionDestroy,
        VodIpPlayerDestroy
    },

    {{{0}, {0}}} /* Session Information */
};
/* Generic session creation info structure */
typedef struct _ip_session_info
{
   MEMORY_TAG  fecm_tag;
   MEMORY_TAG  phys_cont_tag;
   MEMORY_TAG  service_name_tag;
   MEMORY_TAG  offering_id_tag;
   PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC ip_player_param;/* VOD Vendor Specific Params */
   BOOLEAN enable_stream_routing;
   /* CQ899404 */
   MEMORY_TAG  vod_server_url_tag;
   MEMORY_TAG  gateway_mac_address_tag; /* contains VOD server's gateway MAC address for SCTV IP VOD*/
   /* CQ1105460 */
   MEMORY_TAG http_cookie_tag;  /* Tag used to store the HTTP cookie i.e JSESSIONID */
   MEMORY_TAG service_heart_beat_url_tag; /* Tag used to store the URL to which the HTTP heart beats are to be sent */
} IP_SESSION_INFO;

/* global varaible to store the Player paramters
These are set from APISetPlayerSessionParameter.*/
static IP_SESSION_INFO g_session_info_ex;


/*******************************************************************************
 *
 *  Function Name : VodIpPlayerCreate
 *  Description   : This function creates a Ip VOD Player.
 *
 *  Parameters    : Input : ULONG handle - player handle
 *
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - Failed to create player
 *                  IP_CARRIER_NOT_PRESENT - Carrier not detected.
 *                  IP_CONNECTIVITY_LOST - IP not acquired / lost
 *
 ******************************************************************************/
static STATUS VodIpPlayerCreate(PLAYER_CLASS *player_object, ULONG player_handle)
{
    STATUS status = NOT_OK;
    UBYTE i = 0;

   /* initialize the IP_SESSION_INFO  variables to '0' */
    memset(&g_session_info_ex , '\0' , sizeof(IP_SESSION_INFO));

  /* g_session_info_ex.fecm_tag = NULL;
   g_session_info_ex.phys_cont_tag = NULL;
   g_session_info_ex.offering_id_tag = NULL;
   g_session_info_ex.service_name_tag = NULL;*/

   PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerCreateCDI()", " fecm_tag = %d ",g_session_info_ex.fecm_tag));

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {
        /* Validate the object passed */
        if(player_object == (PLAYER_CLASS *)&g_vod_ip_player)
        {
            g_vod_ip_player.player.player_handle = player_handle;

            for(; i < MAX_VOD_IP_PLAYER_SESSIONS; i++)
            {
                g_vod_ip_player.vod_ip_session[i].session_object.in_use = FALSE;
            }

            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerCreateCDI()", " Player created Successfully!!!"));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerCreate() "," ERROR !! Invalid Player Object"));
        }
    }
    else
    {
       PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerCreate()"," ERROR !! IP_CONNECTIVITY status = %d ",status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerAcquireSessionObject
 *  Description   : Acquires a session object and returns the session handle.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                  Output : ULONG *handle
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerAcquireSessionObject(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object)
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
                (*session_object)->vod_client_handle = INVALID_VCAL_CLIENT_HANDLE;
                (*session_object)->position_in_msec = 0;

                ((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag.player_object = player_object;
                ((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag.session_object = *session_object;

                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerAcquireSessionObject() "," ERROR !! Invalid Player Object"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerReleaseSessionObject
 *  Description   : Releases the session object for further use.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - If player session not found.
 *
 ******************************************************************************/
static STATUS VodIpPlayerReleaseSessionObject(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    if(player_object == (PLAYER_CLASS *)&g_vod_ip_player)
    {
        if(TRUE == session_object->in_use)
        {
            session_object->in_use = FALSE;
            session_object->session_handle = 0;
            session_object->vod_client_handle = INVALID_VCAL_CLIENT_HANDLE;
            player_object->player_sessions_in_use -= 1;
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReleaseSessionObjectCDI","Success"));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReleaseSessionObject()"," ERROR !! Session Object not in use "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReleaseSessionObject()"," ERROR !! Invalid Player Object"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGetSessionObject
 *  Description   : Map the session handle to the session object.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           ULONG session_handle
 *                  Output : PLAYER_SESSION_CLASS **session_object
 *
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - If session handle is invalid.
 *
 ******************************************************************************/
static STATUS VodIpPlayerGetSessionObject(PLAYER_CLASS *player_object,
                                             ULONG session_handle,
                                             PLAYER_SESSION_CLASS **session_object)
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
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetSessionObject", " Success"));
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetSessionObject() " ," ERROR !! Invalid Player Object"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGenericMessageHandler
 *  Description   : A generic message handler for Ip Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           void *generic_payload
 *                           PLAYER_SESSION_CLASS **session_object
 *
 *  Changes       :
 *  Returns       : OK - Success
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerGenericMessageHandler(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload)
{
    PLAYER_GENERIC_MSG_PAYLOAD *msg = (PLAYER_GENERIC_MSG_PAYLOAD *)generic_payload;
    PLAYER_STREAM_STATUS stream_status = STREAM_NOT_STARTED;
    USHORT player_error_code = 0;
    UBYTE error_code = 0;
    STATUS status = NOT_OK;
    PLAYER_PARAMETER_VOD_SERVER_URL vod_param;
    MEMORY_TAG vod_server_url = NULL;
    LONG speed;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
    DEVICE_NO decoder = DEFAULT_VIDEO_DECODER_DEVICE_ID;
    status=XCGetDecoderByXconn(session_object->xconn, &decoder);
    if (status != OK)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler()","ERROR !! "));

    }
#endif

    /* CQ 892889 */
    memset(&vod_param, 0 ,sizeof(vod_param));

    if(NULL != msg)
    {
        status = msg->status;

        switch(msg->event)
        {
            case VCAL_EV_CLIENT_CREATION_STATUS:
            {
                PL_PLAYER_SESSION_CREATE_SUCCESS pl_success;
                PL_PLAYER_SESSION_CREATE_FAILURE pl_failure;
                PLAYER_SESSION_PARAMS session_params;

                if (status != OK)
                {
                    session_object->stream_status = STREAM_NOT_STARTED;
                    session_object->player_error = msg->player_error_code;

                    SendSessionCreateFailureToApplication(player_object->player_handle,
                                                          session_object->session_handle,
                                                          msg->player_error_code,
                                                          0,
                                                          &pl_failure);

                    player_object->PlayerReleaseSessionObject(player_object, session_object);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler()","ERROR !! Client creation failure"));
                }
                else
                {

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()" , "Client Handle = 0x%X", session_object->vod_client_handle));

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler","Session Configuration %d", session_object->session_configuration));

                    /*Get VOD URL*/
                    if((status = (CMIMemoryRequest(&vod_server_url, NO_DISCARD, VOD_SERVER_URL_LENGTH))) == OK)
                    {
                        CMIMemoryLock(vod_server_url, (void *)&vod_param.vod_server_url);

                        vod_param.vod_server_url_length = VOD_SERVER_URL_LENGTH;

                        /* CQ 892889 */
                        VCALGetParameter(session_object->vod_client_handle,
                                         VCAL_PARAM_TYPE_VOD_CONTENT_URL, &vod_param);

                        session_object->content_url = vod_server_url;
                        session_object->content_url_length = vod_param.vod_server_url_length;

                        CMIMemoryUnlock(vod_server_url);

                        if(((VOD_IP_PLAYER_SESSION *)session_object)->flags & CLEAR_VOD_ASSET)
                        {
                            /* It would be better to have this parameter configurable from application */
                            session_object->session_configuration = CLEAR_IP_VOD_SESSION_CONFIGURATION;

                            player_error_code = 0;
                            error_code = 0;

                            /* For Clear VOD assets, we need not create ticket or receive metadata */
                        }
                        else
                        {
                            /* It would be better to have this parameter configurable from application */
                            session_object->session_configuration = SCRAMBLED_IP_VOD_SESSION_CONFIGURATION;

                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerGenericMessageHandler" ," Asset Id %s\n", ((VOD_IP_PLAYER_SESSION *)session_object)->assetID));
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerGenericMessageHandler" ," Fecm Length = %d\n", ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len));

                            session_params.assetID = ((VOD_IP_PLAYER_SESSION *)session_object)->assetID;
                            session_params.assetID_len = ((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len;
                            session_params.fecm = ((VOD_IP_PLAYER_SESSION *)session_object)->fecm;
                            session_params.fecm_len = ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len;
                            session_params.session_configuration = SCRAMBLED_IP_VOD_SESSION_CONFIGURATION;
                            session_params.playlist_buffer_tag = NULL;
                            session_params.playlist_buff_size = 0;

                            status = CreateSession(&session_params,
                                                   &player_error_code,
                                                   &error_code);
                        }

                    }

                    if(status != OK)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler() ","Session creation failure"));

                        SendSessionCreateFailureToApplication(player_object->player_handle,
                                                              session_object->session_handle,
                                                              player_error_code,
                                                              0,
                                                              &pl_failure);

                        VCALCloseClient(session_object->vod_client_handle,
                                        &player_error_code,
                                        &error_code,
                                        (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                        player_object->PlayerReleaseSessionObject(player_object, session_object);

                    }
                    else
                    {
                        session_object->stream_operation = PLAYER_STREAM_OPERATION_PLAYBACK;
                        /* ________SESSION CREATION SUCCESS_________ */

                        /* Update Stream Status and Session Error */
                        session_object->stream_status = STREAM_NOT_STARTED;
                        session_object->player_error = OK;

                        /* Post success to application */
                        memset(&pl_success, 0, sizeof(pl_success));
                        pl_success.player_handle = player_object->player_handle;
                        pl_success.session_handle = session_object->session_handle;
                        OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_CREATE_SUCCESS);

                        status = OK;

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler()","Session created successfully SessHandle = %d", pl_success.session_handle));
                    }
                }
            }
                break;
            case VCAL_EV_START_PLAY_STATUS:
                if(OK == status)
                {
                    PL_PLAYER_PLAY_SUCCESS pl_success;

                    /* Posting EV_PLAYER_PLAY_SUCCESS in StartPlay() as opposed to doing this
                       in after first DMA in core 3.1 */


                    /* CQ1146766: In case of Restart TV/TSTV playback the playback starts with PAUSE or
                       Rewind mode, so change the stream status accordingly */

                    if(OK == VCALGetScale(session_object->vod_client_handle,
                                          &speed,
                                          &player_error_code,
                                          &error_code))
                    {
                        if( speed == STREAM_SPEED_PLAY )
                        {
                            session_object->stream_status = STREAM_PLAY;
                        }
                        else if( speed < STREAM_SPEED_PAUSE )
                        {
                            session_object->stream_status = STREAM_REWIND;
                        }
                        else if( speed == STREAM_SPEED_PAUSE )
                        {
                            session_object->stream_status = STREAM_PAUSED;
                        }
                        else
                        {
                            session_object->stream_status = STREAM_FF;
                        }
                        session_object->speed_numerator = (SHORT)speed;
                    }
                    session_object->player_error = 0;


                    PlayerSubtitleControl(player_object, session_object, PLAYER_SUBTITLE_RESUME);

                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_SUCCESS);
                }
                else
                {
                    PL_PLAYER_PLAY_FAILURE pl_failure;

                    /* Need to handle EOS scenarios here, bcoz people may try to play
                       again after EOF */
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()","ERROR !! - VCAL_EV_START_PLAY_STATUS"));

                    player_error_code = msg->player_error_code; /* ULive01712034 */

                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;


                    pl_failure.error_code = player_error_code;

                    if (player_error_code == IP_PLAYER_CRITICAL_ERROR)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()","Critical Error"));
                    }

                    session_object->stream_status = STREAM_ERROR;
                    session_object->player_error = player_error_code;

                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
                }
                break;

                /*lint -e616*/ /* We need to use fallthrough here so we supress lint */
            case VCAL_EV_CONTINUE_STATUS:
                /* STREAM_NOT_STARTED used as an initialiser */
                if(stream_status == STREAM_NOT_STARTED)
                {
                    stream_status = STREAM_PLAY;
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    HDIStartAudioXt(decoder);
                    if(session_object->stream_status == STREAM_PAUSED)
                    {
                        HDIStartVideoXt(decoder);
                    }
#endif
                }
            case VCAL_EV_PAUSE_STATUS:
                if(stream_status == STREAM_NOT_STARTED)
                {
                    stream_status = STREAM_PAUSED;
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    if(status == OK)
                    {
                        HDIStopVideoXt(decoder, FZ_FRAME);
                        HDIStopAudioXt(decoder);
                    }
#endif
                }
            case VCAL_EV_FAST_FORWARD_STATUS:
                if(stream_status == STREAM_NOT_STARTED)
                {
                    stream_status = STREAM_FF;
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    if(status == OK)
                    {
                        HDIStopAudioXt(decoder);
                        if(session_object->stream_status == STREAM_PAUSED)
                        {
                            HDIStartVideoXt(decoder);
                        }
                    }
#endif
                }
            case VCAL_EV_FAST_BACKWARD_STATUS:
                if(stream_status == STREAM_NOT_STARTED)
                {
                     stream_status = STREAM_REWIND;
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                     if(status == OK)
                     {
                         HDIStopAudioXt(decoder);
                         if(session_object->stream_status == STREAM_PAUSED)
                         {
                             HDIStartVideoXt(decoder);
                         }
                     }
#endif
                 }
                /* Fall through intentional */

                if (OK == status)
                {
                    PL_PLAYER_SET_SPEED_SUCCESS pl_success;


                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    session_object->player_error = 0;

                    session_object->stream_status = stream_status;

                    if(stream_status == STREAM_PLAY)
                    {
                        PlayerSubtitleControl(player_object, session_object, PLAYER_SUBTITLE_RESUME);
                    }
                    else
                    {
                        PlayerSubtitleControl(player_object,session_object, PLAYER_SUBTITLE_SUSPEND);
                    }

                    status = VCALGetScale(session_object->vod_client_handle,
                                 &speed,
                                 &player_error_code,
                                 &error_code);

                    if(OK == status)
                    {
                        session_object->speed_numerator = (SHORT)speed;

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()", "SetSpeed to %d", session_object->speed_numerator));

                        OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_SUCCESS);
                    }
                }

                if(OK != status)
                {
                    PL_PLAYER_SET_SPEED_FAILURE pl_failure;
                    player_error_code = msg->player_error_code; /* ULive01712034 */
                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;


                    pl_failure.error_code = player_error_code;

                    session_object->player_error = player_error_code;

                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
                }
                break;

                /*lint -e616*/
            case VCAL_EV_GET_POSITION_STATUS:
                /* To do - FELIXJ */
                break;
            case VCAL_EV_SET_PLAY_POSITION_STATUS:
                if(OK == status)
                {
                    PL_PLAYER_SET_POSITION_SUCCESS pl_success;


                    /* For Set position we have the provision to set speed also*/
                    VCALGetScale(session_object->vod_client_handle,
                                 &speed,
                                 &player_error_code,
                                 &error_code);
                    session_object->speed_numerator = (SHORT)speed;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerGenericMessageHandler()","SetPosition speed set to %d", session_object->speed_numerator));

                    /* update stream status also as per speed */
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                   /* ULive01478329 -[CR78-IP return path]Video playback
                                             discontinues after time-skiping in pause mode */
                    if(STREAM_NOT_STARTED == stream_status)
                    {
                        HDIStopAudioXt(decoder);
                        HDIStopVideoXt(decoder, FZ_FRAME);
                        HDIStartAudioXt(decoder);

                        HDIStartVideoXt(decoder);
                    }
#endif

                    if(speed == STREAM_SPEED_PLAY)
                    {
                        session_object->stream_status = STREAM_PLAY;
                    }
                    else
                    {
                        if(speed > STREAM_SPEED_PLAY)
                        {
                            session_object->stream_status = STREAM_FF;
                        }
                        else
                        {
                            if(speed < STREAM_SPEED_PAUSE)
                            {
                                session_object->stream_status = STREAM_REWIND;
                            }
                            else
                            {
                                session_object->stream_status = STREAM_PAUSED;
                            }
                        }
                    }

                    /* Enable / Disable Subtitle as per Sream status */

                    if(session_object->stream_status == STREAM_PLAY)
                    {
                        PlayerSubtitleControl(player_object,session_object, PLAYER_SUBTITLE_RESUME);
                    }
                    else
                    {
                        PlayerSubtitleControl(player_object,session_object, PLAYER_SUBTITLE_SUSPEND);
                    }
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()","VCAL_EV_SET_PLAY_POSITION_STATUS - OK"));

                    memset(&pl_success, 0, sizeof(pl_success));
                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_SUCCESS);
                }
                else
                {
                    PL_PLAYER_SET_POSITION_FAILURE pl_failure;
                    player_error_code = IP_PLAYER_ERROR;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()"," ERROR !! VCAL_EV_SET_PLAY_POSITION_STATUS - %d", status));

                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;

                    VCALGetError(session_object->vod_client_handle, &player_error_code);

                    pl_failure.error_code = player_error_code;

                    session_object->stream_status = STREAM_ERROR;
                    session_object->player_error = player_error_code;

                    /* Send an error event to application */
                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);
                }
                break;
            case VCAL_EV_BEGIN_OF_STREAM:
                if(stream_status == STREAM_NOT_STARTED)
                {
                    stream_status = STREAM_REACHED_START;
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    if(session_object->stream_status == STREAM_REWIND)
                    {
                        HDIStartAudioXt(decoder);
                    }
#endif
                }
            case VCAL_EV_END_OF_STREAM:
                if(stream_status == STREAM_NOT_STARTED)
                {
                    stream_status = STREAM_REACHED_END;
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    if(session_object->stream_status == STREAM_FF)
                    {
                        HDIStartAudioXt(decoder);
                    }
#endif
                }
                session_object->speed_numerator = 0; /* this will update the speed to 0 once the stream reaches begin or end (i.e both for BOS & EOS)*/

                if(stream_status != session_object->stream_status)
                {
                    PL_PLAYER_STREAM_STATUS_CHANGE stream_status_change_payload;

                    stream_status_change_payload.player_handle = player_object->player_handle;
                    stream_status_change_payload.session_handle = session_object->session_handle;
                    stream_status_change_payload.stream_status = (USHORT)stream_status;

                    /* Update the session object with the stream status */
                    session_object->stream_status = stream_status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()", "Posting EOS/BOS to APP StreamStatus = %d", stream_status));

                    OSQEasyPost(&stream_status_change_payload,
                                sizeof(stream_status_change_payload),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_STREAM_STATUS_CHANGE);
                }
                break;
            case VCAL_EV_CLIENT_CLOSE_STATUS:
                if(OK == status)
                {
                    PL_PLAYER_SESSION_DESTROY_SUCCESS pl_success;

                    session_object->vod_client_handle = INVALID_VCAL_CLIENT_HANDLE;

                    session_object->player_error = 0;
                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);

                    /* Mark session as invalid now. */
                    player_object->PlayerReleaseSessionObject(player_object, session_object);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()","Session destroy success posted to APP"));
                }
                else
                {
                    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure;

                    session_object->player_error = IP_PLAYER_ERROR;

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_ERROR;

                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_FAILURE);

                    /* Mark session as invalid now. */
                    player_object->PlayerReleaseSessionObject(player_object, session_object);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()"," Session destroy failure to APP"));
                }
                break;

            case VCAL_EV_STOP_PLAY_STATUS:
                if (OK == status)
                {
                    PL_PLAYER_STOP_SUCCESS pl_success;

                    session_object->stream_status = STREAM_STOPPED;
                    session_object->player_error = 0;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()","Stop successful"));

                    memset(&pl_success, 0, sizeof(pl_success));
                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;

                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_SUCCESS);
                }
                else
                {
                    PL_PLAYER_STOP_FAILURE pl_failure;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler()","Stop failure, status 0x[%x]", status));

                    memset(&pl_failure, 0, sizeof(pl_failure));
                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;

                    VCALGetError(session_object->vod_client_handle, &player_error_code);

                    pl_failure.error_code = player_error_code;

                    if (player_error_code == IP_PLAYER_CRITICAL_ERROR)

                    {
                       PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandler"," BBSDK Critical Error"));
                    }

                    session_object->stream_status = STREAM_ERROR;
                    session_object->player_error = player_error_code;

                    /* Send an error event to application */
                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
                }

                break;

            /* CQ01258545 when SCTV RestartTV seachange VOD Server playback meets the LIVE point*/
            case VCAL_EV_REACHED_LIVE_STATUS:
                if(stream_status == STREAM_NOT_STARTED)
                {

                    stream_status = STREAM_REACHED_LIVE_PLAY_POINT;

#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    if(session_object->stream_status == STREAM_FF)
                    {
                        HDIStartAudioXt(decoder);
                    }
#endif

                    /* Enable subtitle here based on the stream status */
                    PlayerSubtitleControl(player_object, session_object, PLAYER_SUBTITLE_RESUME);

                    if(stream_status != session_object->stream_status)
                    {

                        VCALGetScale(session_object->vod_client_handle, &speed, &player_error_code, &error_code);

                        /* Update the session object with the stream status */
                        /* this will update the speed, once the stream reaches LIVE playback point for SCTV seachange VOD*/
                        session_object->speed_numerator = (SHORT)speed;
                        session_object->stream_status = stream_status;
                        session_object->player_error = player_error_code;

                        PL_PLAYER_STREAM_STATUS_CHANGE stream_status_change_payload;

                        stream_status_change_payload.player_handle = player_object->player_handle;
                        stream_status_change_payload.session_handle = session_object->session_handle;
                        stream_status_change_payload.stream_status  = (USHORT)stream_status;

                        /* Posting Event */
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandlercase()"," - Posting STREAM_REACHED_LIVE_PLAY_POINT to APP StreamStatus = %d", stream_status));

                        OSQEasyPost(&stream_status_change_payload, sizeof(stream_status_change_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STREAM_STATUS_CHANGE);
                    }
                }
                break;

            case VCAL_EV_SERVER_ANNOUNCE:
            {
                PL_PLAYER_STREAM_STATUS_CHANGE pl_failure;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler()"," Announce error "));

                memset(&pl_failure, 0, sizeof(pl_failure));
                pl_failure.player_handle = player_object->player_handle;
                pl_failure.session_handle = session_object->session_handle;

                pl_failure.stream_status = (USHORT)STREAM_ERROR;

                session_object->stream_status = STREAM_ERROR;
                session_object->player_error = msg->player_error_code;

                /* Send an error event to application, application has to query APIGetPlayerError() to get the player error code */
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STREAM_STATUS_CHANGE);
                break;
            }
            case VCAL_EV_VOD_SERVER_PING_STATUS:
                 /* lint -fallthrough*/
            case VCAL_EV_SRM_PING_STATUS:
            {
                PL_PLAYER_HEARTBEAT_STATUS pl_status;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler()"," Server Ping status %d ",msg->player_error_code));

                memset(&pl_status, 0, sizeof(pl_status));
                pl_status.player_handle = player_object->player_handle;
                pl_status.session_handle = session_object->session_handle;

                /* Notify SRM/VOD Server ping status to the application*/
                pl_status.status_code = msg->player_error_code;

                if(msg->event == VCAL_EV_VOD_SERVER_PING_STATUS)
                {
                    pl_status.server_type = VOD_SERVER;
                }
                else if(msg->event == VCAL_EV_SRM_PING_STATUS)
                {
                    pl_status.server_type = SRM;
                }

                OSQEasyPost(&pl_status, sizeof(pl_status), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_HEARTBEAT_STATUS);
            }
            break;

        }

        if(msg->event_payload != NULL)
        {
            CMIMemoryRelease(&msg->event_payload);
        }
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : IpVodPlayerVcalCallback
 *  Description   : VOD Client Abstraction Layer(VCAL) callback for Ip VOD Player.
 *                  called by VCAL whenever a request is complete or on some event
 *                  occurence.
 *
 *  Parameters    : Input  : ULONG client_handle
 *                           ULONG event
 *                           const void *event_payload
 *                           void *tag
 *                           etc...
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
static void IpVodPlayerVcalCallback(ULONG client_handle,
                                       ULONG event,
                                       const void *event_payload,
                                       ULONG event_payload_size,
                                       STATUS vcal_status,
                                       USHORT player_error_code,
                                       USHORT extended_error_code,
                                       void *tag)
{
    PL_PLAYER_GENERIC_MESSAGE os_msg;
    MEMORY_TAG ip_msg_cmm_tag = NULL;;
    PLAYER_GENERIC_MSG_PAYLOAD *ip_msg = NULL;
    UBYTE *payload_ptr = NULL;
    STATUS status = NOT_OK;

    /* CQ 892889 */
    memset(&os_msg, 0, sizeof(os_msg));

    if(tag != NULL)
    {
        os_msg.player_handle = ((VOD_IP_PLAYER_VCAL_TAG *)tag)->player_object->player_handle;
        os_msg.session_handle = ((VOD_IP_PLAYER_VCAL_TAG *)tag)->session_object->session_handle;

        /* Request memory for the generic_payload in PL_PLAYER_GENERIC_MESSAGE */
        status = CMIMemoryRequest(&ip_msg_cmm_tag,
                                  NO_DISCARD,
                                  sizeof(PLAYER_GENERIC_MSG_PAYLOAD));

        if(OK == status)
        {
            /* CQ 892889 */
            status = CMIMemoryLock(ip_msg_cmm_tag, (void *)&ip_msg);

            if(OK == status)
            {
                ip_msg->event = event;
                ip_msg->event_payload_size = 0;
                ip_msg->extended_error_code = extended_error_code;
                ip_msg->status = vcal_status;
                ip_msg->player_error_code = player_error_code;
                ip_msg->event_payload = NULL;
            }
            else
            {
                /* CQ 892889 */
                status = NOT_OK;
                CMIMemoryRelease(&ip_msg_cmm_tag);
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "IpVodPlayerVcalCallback()","ERROR !! Memory Lock failure "));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " IpVodPlayerVcalCallback()","ERROR !! Memory Allocation failure  "));
        }

        if((OK == status) && (event_payload_size > 0) && (NULL != ip_msg))
        {
            status = CMIMemoryRequest(((MEMORY_TAG *)&(ip_msg->event_payload)),
                                      NO_DISCARD,
                                      event_payload_size);

            if(OK == status)
            {
                if((status = CMIMemoryLock(ip_msg->event_payload, (void *)&payload_ptr)) == OK)
                {
                    memcpy(payload_ptr, event_payload, event_payload_size);

                    CMIMemoryUnlock(ip_msg->event_payload);

                    ip_msg->event_payload_size = event_payload_size;

                    CMIMemoryUnlock(ip_msg_cmm_tag);
                }
                else/* CQ 892889 */
                {
                    status = NOT_OK;
                    CMIMemoryRelease(&(ip_msg->event_payload));
                    CMIMemoryUnlock(ip_msg_cmm_tag);
                    CMIMemoryRelease(&ip_msg_cmm_tag);

                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "IpVodPlayerVcalCallback()",
                                "ERROR !! Memory Lock failure for event payload"));
                }
            }
            else/* CQ 892889 */
            {
                status = NOT_OK;
                CMIMemoryUnlock(ip_msg_cmm_tag);
                CMIMemoryRelease(&ip_msg_cmm_tag);
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " IpVodPlayerVcalCallback()","MEMORY ALLOC failure"));
            }
        }

        if(OK == status)
        {
            /* This memory is freed in the player task */
            os_msg.generic_payload = ip_msg_cmm_tag;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " IpVodPlayerVcalCallback()","Posting Generic Msg with Event = 0x%x to PLAYER ",event));

            /* CQ 892889 */
            if(OS_NO_ERR != OSQEasyPost((void *)&os_msg,
                            sizeof(PL_PLAYER_GENERIC_MESSAGE),
                            PLAYER_EV_QUEUE,
                            PLAYER_TASK,
                            PLAYER_TASK,
                            PLAYER_EV_GENERIC_MESSAGE))
            {
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            " IpVodPlayerVcalCallback()","OSQEasyPost failed for PLAYER_EV_GENERIC_MESSAGE"));

                if(event_payload_size >0)
                {
                    status = CMIMemoryLock(ip_msg_cmm_tag, (void *)&ip_msg);
                    if(status == OK)
                    {
                        if(NULL != ((PLAYER_GENERIC_MSG_PAYLOAD *)ip_msg->event_payload))
                        {
                            CMIMemoryRelease(&ip_msg->event_payload);
                        }

                        CMIMemoryUnlock(ip_msg_cmm_tag);
                        CMIMemoryRelease(&ip_msg_cmm_tag);
                    }
                }
                else if(NULL != ip_msg_cmm_tag)
                {
                    CMIMemoryRelease(&ip_msg_cmm_tag);
                }
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " IpVodPlayerVcalCallback()","ERROR !! Not posting message status = %d", status));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " IpVodPlayerVcalCallback()"," ERROR !! TAG = NULL - Invalid parameter"));
    }
}




static STATUS VodIpPlayerSessionCreate(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info)
{
      PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreate() ", "INVALID---No Implementation"));
      return NOT_OK;

}

/* CQ899404 */
/*******************************************************************************
 *
 *  Function Name : SetTandbergCiscoIPVendorSpecificParams
 *  Description   : Copies all the Tandberg Cisco Vendor specific params into
 *                  g_cable_session
 *
 *  Parameters    : Input  :PLAYER_PARAMETER *parameter_info
 *                          Pointer to the parameter info to be copied
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS SetTandbergCiscoIPVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    UBYTE *param_ptr = NULL;
    STATUS status = NOT_OK;
    BOOLEAN flag = FALSE;

    /* This being a Core internal helper function we are not doing any NULL check intentionally */
    do
    {
        if(parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.service_name_length> 0)
        {
            status = CMIMemoryRequest(&g_session_info_ex.service_name_tag, NO_DISCARD, parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.service_name_length);
            if(OK == status)
            {
                status = CMIMemoryLock(g_session_info_ex.service_name_tag,(void *)&param_ptr);
                if( OK == status )
                {
                    memset(param_ptr, '\0',parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.service_name_length);
                    memcpy(param_ptr, (UBYTE*)parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.service_name, parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.service_name_length);

                    CMIMemoryUnlock(g_session_info_ex.service_name_tag);
                    g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.service_name_length= parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.service_name_length;
                }

                else
                {
                    status = NOT_OK;
                    CMIMemoryRelease(&g_session_info_ex.service_name_tag);
                    PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " SetTandbergCiscoIPVendorSpecificParams()","VENDOR SPECIFIC SERVICE Name MEMORY LOCK failure"));
                    break;
                }
            }
            else
            {
                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            " SetTandbergCiscoIPVendorSpecificParams()",
                            "VENDOR SPECIFIC SERVICE Name MEMORY ALLOC failure"));
                break;
            }
        }

        if(parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.offering_id_len> 0)
        {
            status = CMIMemoryRequest(&g_session_info_ex.offering_id_tag, NO_DISCARD, parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.offering_id_len);
            if(OK == status)
            {
                status = CMIMemoryLock(g_session_info_ex.offering_id_tag, (void *)&param_ptr);
                if( OK == status )
                {
                    memset(param_ptr, '\0', parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.offering_id_len);
                    memcpy(param_ptr, (UBYTE*)parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.offering_id, parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.offering_id_len);
                    CMIMemoryUnlock(g_session_info_ex.offering_id_tag);
                    g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.offering_id_len= parameter_info->vod_vendor_params.vod_vsp.ip_tdg_cis.offering_id_len;
                }
                else
                {
                    status = NOT_OK;
                    CMIMemoryRelease(&g_session_info_ex.offering_id_tag);
                    PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " SetTandbergCiscoIPVendorSpecificParams()","VENDOR SPECIFIC OFFERING ID MEMORY ALLOC failure"));
                    break;
                }
            }
            else
            {
                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            " SetTandbergCiscoIPVendorSpecificParams()",
                            "VENDOR SPECIFIC OFFERING ID MEMORY ALLOC failure"));
                break;
            }
        }
    }while(flag);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetSeachangeIPVendorSpecificParams
 *  Description      : Copies all the Seachange Vendor specific params into g_session_info_ex
 *
 *  Parameters     : Input  :PLAYER_PARAMETER *parameter_info
 *                          Pointer to the parameter info to be copied
 *
 *  Changes        :
 *  Returns          : OK - Success.
 *                          NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS SetSeachangeIPVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    STATUS status = OK;
    UBYTE *param_ptr = NULL;
    ULONG param_length = 0;


    do
    {
        /* We copy gateway MAC address if the application sends it, else it will be NULL and in this case we use STB MAC address*/
        if( NULL != parameter_info->vod_vendor_params.vod_vsp.seachange.gateway_mac_address)
        {
            param_length = (UBYTE)strlen((char*)parameter_info->vod_vendor_params.vod_vsp.seachange.gateway_mac_address);
            if( (param_length > 0) && (param_length < MAX_MAC_ADDRESS_STRING_LENGTH) )

            {
                /* Copy Gateway MAC address here */
                status = CMIMemoryRequest(&g_session_info_ex.gateway_mac_address_tag,
                                            NO_DISCARD,
                                            param_length + 1);
                if( OK == status )
                {
                    status = CMIMemoryLock(g_session_info_ex.gateway_mac_address_tag,
                                            (void *)&param_ptr);
                    if( OK == status )
                    {
                        memset((void*)param_ptr, 0, param_length + 1);
                        memcpy((void*)param_ptr,
                               (void*)parameter_info->vod_vendor_params.vod_vsp.seachange.gateway_mac_address,
                               param_length + 1);

                        PLAYER_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "SetSeachangeIPVendorSpecificParams()",
                                    "Gateway MAC Address = %s len = %d",param_ptr, param_length ));

                        CMIMemoryUnlock(g_session_info_ex.gateway_mac_address_tag);
                    }
                    else
                    {
                        status = NOT_OK;
                        CMIMemoryRelease(&g_session_info_ex.gateway_mac_address_tag);
                        g_session_info_ex.gateway_mac_address_tag = NULL;

                        PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                    INS_FILE_LINE,
                                    " SetSeachangeIPVendorSpecificParams()",
                                    "VENDOR SPECIFIC Gateway MAC Address MEMORY LOCK failure"));
                        break;
                    }

                }
                else
                {
                    status = NOT_OK;

                    PLAYER_MSG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                " SetSeachangeIPVendorSpecificParams()",
                                "VENDOR SPECIFIC Gateway MAC Address MEMORY ALLOC failure"));
                    break;
                }
            }
            else
            {
                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            " SetSeachangeIPVendorSpecificParams()",
                            "VENDOR SPECIFIC Gateway MAC Address Length exceeds limit"));
                break;
            }
        }
        else
        {
            /* Gateway MAC address is not available, hence set the tag to NULL so that we can use STB MAC address */
            g_session_info_ex.gateway_mac_address_tag = NULL;
        }

        /* store the STB serial no. */
        g_session_info_ex.ip_player_param.vod_vsp.seachange.stb_serial_no
                          = parameter_info->vod_vendor_params.vod_vsp.seachange.stb_serial_no;

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "SetSeachangeIPVendorSpecificParams()",
                    "STB Serial no = %d",g_session_info_ex.ip_player_param.vod_vsp.seachange.stb_serial_no ));

    }while(0);

    return status;
}

/* CQ1105460 */
/*******************************************************************************
 *
 *  Function Name : SetHuaweiIPVendorSpecificParams
 *  Description   : Copies all the Huawei Vendor specific params into
 *                  g_session_info_ex
 *
 *  Parameters    : Input  :PLAYER_PARAMETER *parameter_info
 *                          Pointer to the parameter info to be copied
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS SetHuaweiIPVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    STATUS status = NOT_OK;
    UBYTE *param_ptr = NULL;
    ULONG param_length = 0;
    BOOLEAN flag = FALSE;

    do
    {
        if(NULL != parameter_info)
        {
            if((parameter_info->vod_vendor_params.vod_vsp.ip_huawei.http_cookie != NULL) &&
               (parameter_info->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url != NULL))
            {
                /* Copy the HTTP cookie here */
                param_length = strlen((char *)parameter_info->vod_vendor_params.vod_vsp.ip_huawei.http_cookie);

                if((param_length > 0) && (param_length < (MAX_HTTP_COOKIE_LENGTH - 1)))
                {
                   status = CMIMemoryRequest(&g_session_info_ex.http_cookie_tag,
                                             NO_DISCARD,
                                             param_length + 1);

                   if(OK == status)
                   {
                       status = CMIMemoryLock(g_session_info_ex.http_cookie_tag, (void *)&param_ptr);

                       if(OK == status)
                       {
                           memset((void *)param_ptr, 0, param_length + 1);

                           memcpy((void *)param_ptr,
                                  (void *)parameter_info->vod_vendor_params.vod_vsp.ip_huawei.http_cookie,
                                  param_length);

                           PLAYER_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       " SetHuaweiIPVendorSpecificParams()",
                                       "HTTP Cookie = %s len = %d",param_ptr, param_length ));

                           CMIMemoryUnlock(g_session_info_ex.http_cookie_tag);

                       }
                       else
                       {
                           status = NOT_OK;

                           CMIMemoryRelease(&g_session_info_ex.http_cookie_tag);

                           g_session_info_ex.http_cookie_tag = NULL;

                           PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                       INS_FILE_LINE,
                                       " SetHuaweiIPVendorSpecificParams()",
                                       "VENDOR SPECIFIC HTTP Cookie MEMORY LOCK failure"));

                           break;
                       }

                   }
                   else
                   {
                       status = NOT_OK;

                       PLAYER_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   " SetHuaweiIPVendorSpecificParams()",
                                   "VENDOR SPECIFIC HTTP Cookie MEMORY ALLOC failure"));

                       break;
                    }
                }

                param_ptr = NULL;
                param_length = strlen((void *)parameter_info->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url);

                /* Copy the HTTP heart-beat URL here */
                if((param_length > 0) && (param_length < (MAX_SERVICE_HEARTBEAT_URL_LEN - 1)))
                {
                     status = CMIMemoryRequest(&g_session_info_ex.service_heart_beat_url_tag,
                                          NO_DISCARD,
                                          param_length + 1);

                     if(OK == status)
                     {
                         status = CMIMemoryLock(g_session_info_ex.service_heart_beat_url_tag, (void *)&param_ptr);

                         if(OK == status)
                         {
                            memset(param_ptr,
                                   0,
                                   param_length + 1);

                            memcpy((void *)param_ptr,
                                   (void *)parameter_info->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_url,
                                   param_length);

                            PLAYER_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        " SetHuaweiIPVendorSpecificParams()",
                                        "Heartbeat URL = %s len = %d",param_ptr, param_length ));

                            CMIMemoryUnlock(g_session_info_ex.service_heart_beat_url_tag);

                         }
                         else
                         {
                            status = NOT_OK;

                            CMIMemoryRelease(&g_session_info_ex.service_heart_beat_url_tag);

                            g_session_info_ex.service_heart_beat_url_tag = NULL;

                            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                        INS_FILE_LINE,
                                        " SetHuaweiIPVendorSpecificParams()",
                                        "VENDOR SPECIFIC service_heart_beat_url_tag MEMORY LOCK failure"));
                            break;

                         }
                     }
                     else
                     {
                         status = NOT_OK;

                         PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                     INS_FILE_LINE,
                                     " SetHuaweiIPVendorSpecificParams()",
                                     "VENDOR SPECIFIC service_heart_beat_url_tag MEMORY ALLOC failure"));
                         break;
                      }

                }
            }
            else
            {
                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_CAUTION,
                            INS_FILE_LINE,
                            " SetHuaweiIPVendorSpecificParams()",
                           "VENDOR SPECIFIC Searvice HeartBeat or HTTP Cookie URL is Null"));
                break;
            }

            /* Set the HeartBeat interval here */
            g_session_info_ex.ip_player_param.vod_vsp.ip_huawei.service_heartbeat_interval
                          = parameter_info->vod_vendor_params.vod_vsp.ip_huawei.service_heartbeat_interval;

        }
    }while(flag);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConfigClientTBGCiscoIP
 *  Description   : Configure the client_config for vendor type
 *                  IP_VOD_VENDOR_TYPE_TANDBERG_CISCO.
 *
 *  Parameters    : Input  : PLAYER_SESSION_CLASS *session_object
 *                         Output : VCAL_CLIENT_CONFIG *client_config
 *                                      USHORT *player_error_code
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientTBGCiscoIP( USHORT *player_error_code,
                                    PLAYER_SESSION_CLASS *session_object,
                                    VCAL_CLIENT_CONFIG *client_config)
{

    STATUS status = NOT_OK;
    PRIV_PROV_SERVER_INFO_LIST server_info_list;
    PRIV_PROV_SERVER_INFO  server_info[1];
    UBYTE *offering_id = NULL;
    UBYTE *service_name = NULL;
    UBYTE length_to_copy = 0;
    BOOLEAN false = FALSE;

    do
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ConfigClientTBGCiscoIP()",
                    "INFO!!! TANDBERG_IP_VOD_CLIENT"));

        client_config->client_type = TANDBERG_IP_VOD_CLIENT;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx()","-TANDBERG_IP_VOD_CLIENT"));
        if(g_session_info_ex.offering_id_tag != NULL)
        {
            if((status = CMIMemoryLock(g_session_info_ex.offering_id_tag, (void *)&offering_id)) != OK)
            {
               PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoIP(), offering_id_tag ",
                        "Lock- FAIL"));
                break;
            }
            /* If both NDS Asset ID and TDG Asset ID are same, then this can be removed */
            if(g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.offering_id_len > MAX_OFFERING_ID_STRING_LENGTH)
            {
                length_to_copy = MAX_OFFERING_ID_STRING_LENGTH;
            }
            else
            {
                length_to_copy = g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.offering_id_len;
            }

            memset(client_config->config.tdg_config_params.offering_id, 0, MAX_OFFERING_ID_STRING_LENGTH);

            memcpy(client_config->config.tdg_config_params.offering_id,   offering_id,  length_to_copy);

            /* unlock the memory which was locked above here */
            if( CMIMemoryUnlock(g_session_info_ex.offering_id_tag) != OK)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            " ConfigClientTBGCiscoIP(), offering_id_tag ",
                            "UnLock- FAIL"));
            }
        }

        if(g_session_info_ex.service_name_tag != NULL)
        {
            if((status = CMIMemoryLock(g_session_info_ex.service_name_tag, (void *)&service_name)) != OK)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                         " ConfigClientTBGCiscoIP(), service_name_tag",
                         "Lock- FAIL"));
                break;
            }

            if(g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.service_name_length > MAX_SERVICE_NAME_STRING_LENGTH)
            {
                length_to_copy = MAX_SERVICE_NAME_STRING_LENGTH;
            }
            else
            {
                length_to_copy = g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.service_name_length;
            }
            memset(client_config->config.tdg_config_params.service_name, 0, MAX_SERVICE_NAME_STRING_LENGTH);
            memcpy(client_config->config.tdg_config_params.service_name,  service_name,   length_to_copy);

            /* unlock the memory which was locked above here */
            if( CMIMemoryUnlock(g_session_info_ex.service_name_tag) != OK)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            " ConfigClientTBGCiscoIP(), service_name_tag ",
                            "UnLock- FAIL"));
            }
        }



        if( ((VOD_IP_PLAYER_SESSION *)session_object)->flags & TRAILER)
        {
            client_config->config.tdg_config_params.content_type=CONTENT_TYPE_TRAILER;
        }
        else
        {
            client_config->config.tdg_config_params.content_type=CONTENT_TYPE_FEATURE;
        }
        memset(client_config->config.tdg_config_params.srm_url, 0, MAX_SRM_URL_STRING_LENGTH);
        memset(client_config->config.tdg_config_params.stb_mac_addr, 0, MAX_MAC_ADDRESS_STRING_LENGTH);
        memset(client_config->config.tdg_config_params.user_agent, 0, MAX_USER_AGENT_STRING_LENGTH);
        memset(client_config->config.tdg_config_params.sgw_url, 0, MAX_SGW_URL_STRING_LENGTH);

        server_info_list.oct_server_info = server_info;
        server_info_list.index = 0;
        server_info_list.size = 1;

        status = GetProvisionInformation(PRIV_SRM_INFO, &server_info_list, FALSE);

        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoIP()",
                        " - ERROR !!! Unable to get SRM IP Address "));
            *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
            break;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx()","get SRM status = %d , IP Address   %s",status,server_info[0].server));
        strcat(client_config->config.tdg_config_params.srm_url,(char*)server_info[0].protocol);
        strcat(client_config->config.tdg_config_params.srm_url,"://");
        strcat(client_config->config.tdg_config_params.srm_url,(char*)server_info[0].server);
        strcat(client_config->config.tdg_config_params.srm_url,":");
        strcat(client_config->config.tdg_config_params.srm_url,(char*)server_info[0].port);



        server_info_list.oct_server_info = server_info;
        server_info_list.index = 0;
        server_info_list.size = 1;

        status = GetProvisionInformation(PRIV_SGW_INFO, &server_info_list, FALSE);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx()","GetProvisionInformation-SGW_INFO status=%d ,IP addr= %s ",status, server_info[0].server));
        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoIP()",
                        " - ERROR !!! Unable to get SGW IP Address "));
            *player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;
            break;
        }

        if(server_info[0].protocol!=0)
        {
            strcat(client_config->config.tdg_config_params.sgw_url,(char*)server_info[0].protocol);
            strcat(client_config->config.tdg_config_params.sgw_url,"://");
        }
        strcat(client_config->config.tdg_config_params.sgw_url,(char*)server_info[0].server);
        strcat(client_config->config.tdg_config_params.sgw_url,":");
        strcat(client_config->config.tdg_config_params.sgw_url,(char*)server_info[0].port);

        memset((UBYTE *)(client_config->config.tdg_config_params.stb_mac_addr),'0',MAX_MAC_ADDRESS_STRING_LENGTH);
        status = GetStbMacAddress((UBYTE *)(client_config->config.tdg_config_params.stb_mac_addr), PLAIN_TEXT_FORMAT);
        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoIP()",
                        " - ERROR !!! Unable to get Mac Address "));
            break;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientTBGCisco()","STB MAC Address is %s",
                                                                client_config->config.tdg_config_params.stb_mac_addr));

        strcpy(client_config->config.tdg_config_params.user_agent, "OpenTV VOD 1");
        client_config->config.tdg_config_params.dest_port_number
            = ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port;
        status = GetEthernetIPAddress(((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoIP()",
                        " - ERROR !!! Unable to get IP Address "));
            break;
        }
        strcpy(client_config->config.tdg_config_params.dest_ip_address, (char*)((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientTBGCiscoIP()","STB IP7 Address is %s",
                                                                client_config->config.tdg_config_params.dest_ip_address));
    }while(false);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ConfigClientSeachange
 *  Description   : Configure the client_config for vendor type
 *                  VOD_VENDOR_TYPE_SEACHANGE.
 *
 *  Parameters    : Input  : USHORT *player_error_code
 *                           PLAYER_SESSION_CLASS *session_object
 *                  Output : VCAL_CLIENT_CONFIG *client_config
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientSeachangeIP(USHORT *player_error_code ,
                                  PLAYER_SESSION_CLASS *session_object,
                                  VCAL_CLIENT_CONFIG *client_config)
{
    UBYTE *vod_server_url = NULL;
    UBYTE *gateway_mac_address = NULL;
    STATUS status = OK;
    ULONG bytes_to_copy = 0;


  do{
        if(NULL != client_config)
        {
            memset(&client_config->config.seachange_config_params, 0, sizeof(SEACHANGE_VOD_CONFIG));

            client_config->client_type = SEACHANGE_VOD_CLIENT;
            client_config->config.seachange_config_params.transport_type = IP_TYPE;

            strcpy((char *)client_config->config.seachange_config_params.user_agent,
                    SEACHANGE_VOD_USER_AGENT);



            bytes_to_copy = 0;

            if((NULL != g_session_info_ex.vod_server_url_tag) &&
                (OK == CMIMemoryLock(g_session_info_ex.vod_server_url_tag, (void **)&vod_server_url)))
            {
                if((bytes_to_copy = strlen((char *)vod_server_url)) < MAX_VOD_SERVER_URL_STRING_LEN)
                {
                    strncpy((char *)client_config->config.seachange_config_params.vod_server_url,
                            (char *)vod_server_url,
                             bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                " ConfigClientSeachangeIP() ",
                               "VOD SERVER URL Length exceeds limit"));

                    status = NOT_OK;
                    CMIMemoryUnlock(g_session_info_ex.vod_server_url_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_session_info_ex.vod_server_url_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            " ConfigClientSeachangeIP() ",
                            "VOD Server URL Memory Lock failure or parameter not set "));

                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

            if(NULL != g_session_info_ex.gateway_mac_address_tag)
            {
                if( OK == CMIMemoryLock(g_session_info_ex.gateway_mac_address_tag, (void **)&gateway_mac_address))
                {
                    if((bytes_to_copy = strlen((char *)gateway_mac_address)) < MAX_MAC_ADDRESS_STRING_LENGTH)
                    {
                        strncpy((char *)client_config->config.seachange_config_params.gateway_mac_address,
                                (char *)gateway_mac_address,
                                 bytes_to_copy);
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_WARNING,
                                    INS_FILE_LINE,
                                    " ConfigClientSeachangeIP() ",
                                   "Gateway MAC address Length exceeds limit"));

                        status = NOT_OK;
                        CMIMemoryUnlock(g_session_info_ex.gateway_mac_address_tag);
                        *player_error_code = IP_PLAYER_MEMORY_ERROR;
                        break;
                    }
                    CMIMemoryUnlock(g_session_info_ex.gateway_mac_address_tag);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                " ConfigClientSeachangeIP() ",
                                "Gateway MAC address Memory Lock failure"));

                    status = NOT_OK;
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
            }
            else
            {
                /* Gateway MAC address is not available, use STB MAC address in IEE 802 format */
                status = GetStbMacAddress(client_config->config.seachange_config_params.gateway_mac_address, IEEE_802_FORMAT);
                if(OK != status)
                {
                    PLAYER_MSG((CORE_SEVERITY_WARNING,
                                INS_FILE_LINE,
                                "ConfigClientSeachangeIP()",
                                " - ERROR !!! Unable to get Mac Address "));
                    break;
                }

            }

            client_config->config.seachange_config_params.stb_serial_no
                   = g_session_info_ex.ip_player_param.vod_vsp.seachange.stb_serial_no;


            client_config->config.seachange_config_params.content_duration
                    = ((VOD_IP_PLAYER_SESSION *)session_object)->content_duration;

            client_config->config.seachange_config_params.group_id
                    = ((VOD_IP_PLAYER_SESSION *)session_object)->group_id;

            memset((UBYTE *)(client_config->config.seachange_config_params.stb_mac_addr),'0',MAX_MAC_ADDRESS_STRING_LENGTH);

            client_config->config.seachange_config_params.dest_port_number
                = ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port;

            status = GetStbMacAddress(client_config->config.seachange_config_params.stb_mac_addr, PLAIN_TEXT_FORMAT);
            if(OK != status)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "ConfigClientSeachangeIP()",
                            " - ERROR !!! Unable to get Mac Address "));
                break;
            }

            status = GetEthernetIPAddress(((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
            if(OK != status)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "ConfigClientSeachange()",
                            " - ERROR !!! Unable to get IP Address "));
                break;
            }
            strncpy((char*)client_config->config.seachange_config_params.dest_ip_address, (char*)((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr,MAX_IP_ADDRESS_STRING_LENGTH);
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientSeachangeIP()","STB IP Address is %s",
                        client_config->config.seachange_config_params.dest_ip_address));

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " ConfigClientSeachangeIP() ",
                        "Invalid Input Parameter"));

            status = NOT_OK;
        }
    }while(0);
    return status;
}

/* CQ1105460 */
/*******************************************************************************
 *
 *  Function Name : ConfigClientHuawei
 *  Description   : Configure the client_config for vendor type
 *                  IP_VOD_VENDOR_TYPE_HUAWEI.
 *
 *  Parameters    : Input   : USHORT *player_error_code
 *                            PLAYER_SESSION_CLASS *session_object
 *                  Output  : VCAL_CLIENT_CONFIG *client_config
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientHuaweiIP(USHORT *player_error_code ,
                                       PLAYER_SESSION_CLASS *session_object,
                                       VCAL_CLIENT_CONFIG *client_config)
{
    UBYTE *vod_server_url = NULL;
    UBYTE *http_cookie = NULL;
    UBYTE *service_heart_beat_url = NULL;
    STATUS status = OK;
    ULONG bytes_to_copy = 0;
    BOOLEAN flag = FALSE;

  do{
        if((NULL != client_config) && (NULL != session_object))
        {
            memset(&client_config->config.huawei_config_params, 0, sizeof(client_config->config.huawei_config_params));

            client_config->client_type = HUAWEI_VOD_CLIENT;
            client_config->config.huawei_config_params.transport_type = IP_TYPE;

            strcpy((char *)client_config->config.huawei_config_params.user_agent,
                    HUAWEI_IP_VOD_USER_AGENT);

            if((NULL != g_session_info_ex.http_cookie_tag) &&
                (OK == CMIMemoryLock(g_session_info_ex.http_cookie_tag , (void **)&http_cookie)))
            {
                if((bytes_to_copy = strlen((char *)http_cookie)) < MAX_HTTP_COOKIE_LENGTH)
                {
                    strncpy((char *)client_config->config.huawei_config_params.http_cookie,
                               (char *)http_cookie, bytes_to_copy);

                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ConfigClientHuaweiIP() ",
                               "HTTP cookie  Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_session_info_ex.http_cookie_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_session_info_ex.http_cookie_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            " ConfigClientHuaweiIP() ",
                            "Http cookie Memory Lock failure or Parameter not set"));
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                status = NOT_OK;
                break;
            }

            bytes_to_copy = 0;

            if((NULL != g_session_info_ex.service_heart_beat_url_tag ) &&
               (OK == CMIMemoryLock(g_session_info_ex.service_heart_beat_url_tag, (void **)&service_heart_beat_url)))
            {
                if((bytes_to_copy = strlen((char *)service_heart_beat_url)) < MAX_SERVICE_HEARTBEAT_URL_LEN)
                {
                    strncpy((char *)client_config->config.huawei_config_params.service_heart_beat_url,
                            (char *)service_heart_beat_url, bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                                " ConfigClientHuaweiIP() ",
                                "Service heart beat URL  Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_session_info_ex.service_heart_beat_url_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_session_info_ex.service_heart_beat_url_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            " ConfigClientHuaweiIP() ",
                            "Service Heart-beat URL Memory Lock failure or parameter not set"));
                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

            bytes_to_copy = 0;

            if((NULL != g_session_info_ex.vod_server_url_tag) &&
                (OK == CMIMemoryLock(g_session_info_ex.vod_server_url_tag, (void **)&vod_server_url)))
            {
                if((bytes_to_copy = strlen((char *)vod_server_url)) < MAX_VOD_SERVER_URL_STRING_LEN)
                {
                    strncpy((char *)client_config->config.huawei_config_params.vod_server_url,
                            (char *)vod_server_url,
                             bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " ConfigClientHuaweiIP() ",
                                "VOD SERVER URL Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_session_info_ex.vod_server_url_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_session_info_ex.vod_server_url_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " ConfigClientHuaweiIP() ",
                            "VOD Server URL Memory Lock failure or parameter not set "));

                status = NOT_OK;

                *player_error_code = IP_PLAYER_MEMORY_ERROR;

                break;
            }

            /* Application sets the heart-beat interval in secs we have to convert to milliseconds */

            client_config->config.huawei_config_params.service_heartbeat_interval
                    = (g_session_info_ex.ip_player_param.vod_vsp.ip_huawei.service_heartbeat_interval * SECS_TO_MS);

             if((((VOD_IP_PLAYER_SESSION *)session_object)->flags) & TSTV_ASSET)
             {
                 /* If the Asset is a TSTV asset then APP would have set the asset flags
                    so check and set the config params */
                 client_config->config.huawei_config_params.content_type = CONTENT_TYPE_TSTV;
             }
             else if((((VOD_IP_PLAYER_SESSION *)session_object)->flags) & TRAILER)
             {
                 client_config->config.huawei_config_params.content_type = CONTENT_TYPE_TRAILER;
             }
             else
             {
                 client_config->config.huawei_config_params.content_type = CONTENT_TYPE_FEATURE;
             }

            status = GetEthernetIPAddress(((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
            if(OK != status)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "ConfigClientHuaweiIP()",
                            " - ERROR !!! Unable to get IP Address "));
                break;
            }

            strncpy((char*)client_config->config.huawei_config_params.ip_addr,
                    (char*)((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr,
                    MAX_IP_ADDRESS_STRING_LENGTH);

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientHuaweiIP()","STB IP Address is %s",
                        client_config->config.huawei_config_params.ip_addr));

            sprintf((char*)client_config->config.huawei_config_params.ip_port_range,
                    "%u", (char*)((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port);

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientHuaweiIP()","STB Port is %s",
                        client_config->config.huawei_config_params.ip_port_range));

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " ConfigClientHuaweiIP() ",
                        "Invalid Input Parameter"));

            status = NOT_OK;
        }
    }while(flag);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerSetSessionParams
 *  Description   : Set the session params in  Ip VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                         PLAYER_SESSION_CLASS *session_object
 *                         PLAYER_PARAMETER_TYPE parameter_type
 *              PLAYER_PARAMETER *parameter
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  ILLEGAL_PARAMETER - invalid parameter type
 *                  ILLEGAL_FEATURE - Feature not supported
 ******************************************************************************/

static STATUS VodIpPlayerSetSessionParams(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object,
                                     PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter_info)
{
    STATUS status = NOT_OK;
    UBYTE *param_ptr = NULL;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams() ", "START"));

    if (parameter_info != NULL)
    {
        switch(parameter_type)
        {
            case PLAYER_PARAM_TYPE_ASSET_FECM:
                if(OK == player_object->PlayerGetSessionObject(player_object, session_object->session_handle, &session_object))
                {
                    status = OK;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","FECM len = %d ",parameter_info->fecm.fecm_len));

                    if(parameter_info->fecm.fecm_len > 0)
                    {
                        status = CMIMemoryRequest(&g_session_info_ex.fecm_tag, NO_DISCARD, parameter_info->fecm.fecm_len);

                        if(OK == status)
                        {
                            if(CMIMemoryLock(g_session_info_ex.fecm_tag, (void *)&param_ptr) == OK)
                            {
                                memset(param_ptr,'\0',parameter_info->fecm.fecm_len);
                                memcpy(param_ptr, (UBYTE*)parameter_info->fecm.fecm, parameter_info->fecm.fecm_len);
                                CMIMemoryUnlock(g_session_info_ex.fecm_tag);
                                ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len =parameter_info->fecm.fecm_len;
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","FECM len = %d ", ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len));
                            }
                            else
                            {
                                 status = NOT_OK;
                                 CMIMemoryRelease(&g_session_info_ex.fecm_tag);/* CQ 892889 */
                                 g_session_info_ex.fecm_tag = NULL;
                                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","FECM MEMORY LOCK  failure"));
                            }

                        }
                        else
                        {
                            status = NOT_OK;
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","FECM MEMORY ALLOC failure"));
                        }
                    }
                    else
                    {
                        status = NOT_OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","Invalid FECM Length"));
                    }
                }
                break;

            case PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID:
                if(OK == player_object->PlayerGetSessionObject(player_object, session_object->session_handle, &session_object))
                {
                    status = OK;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()"," PHYSICAL CONTENT ID Length=%d",parameter_info->phys_cont_id.physical_content_id_len));
                    if(parameter_info->phys_cont_id.physical_content_id_len > 0)
                    {
                        status = CMIMemoryRequest(&g_session_info_ex.phys_cont_tag, NO_DISCARD, parameter_info->phys_cont_id.physical_content_id_len);

                        if(OK == status)
                        {
                            if(CMIMemoryLock(g_session_info_ex.phys_cont_tag, (void *)&param_ptr) == OK)
                            {
                                memset(param_ptr, '\0', parameter_info->phys_cont_id.physical_content_id_len);
                                memcpy(param_ptr, (UBYTE*)parameter_info->phys_cont_id.physical_content_id,  parameter_info->phys_cont_id.physical_content_id_len);

                                CMIMemoryUnlock(g_session_info_ex.phys_cont_tag);

                                ((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len =  parameter_info->phys_cont_id.physical_content_id_len;
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()"," PHYSICAL Length=%d",((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len ));
                            }
                            else
                            {
                                 status = NOT_OK; /* CQ 892889 */
                                 CMIMemoryRelease(&g_session_info_ex.phys_cont_tag);
                                 g_session_info_ex.phys_cont_tag = NULL;
                                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","PHYSICAL CONTENT ID MEMORY  LOCK  failure"));
                            }
                        }
                        else
                        {
                            status = NOT_OK;
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","PHYSICAL CONTENT MEMORY ALLOC failure"));
                        }
                    }
                    else
                    {
                        status = NOT_OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams()","Invalid PHYSICAL CONTENT ID Length"));
                    }
                }

                break;

            case PLAYER_PARAM_TYPE_VENDOR_SPECIFIC:

                {
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "VodIPPlayerSetSessionParam()",
                                "VENDOR SPECIFIC -- Vendor type = %d",
                                parameter_info->vod_vendor_params.vendor_type));
                    /* CQ899404 */
                    switch(parameter_info->vod_vendor_params.vendor_type)
                    {

                        case IP_VOD_VENDOR_TYPE_TANDBERG_CISCO:
                            g_session_info_ex.ip_player_param.vendor_type = IP_VOD_VENDOR_TYPE_TANDBERG_CISCO;
                            status = SetTandbergCiscoIPVendorSpecificParams(parameter_info);
                            break;

                        case VOD_VENDOR_TYPE_SEACHANGE:
                            g_session_info_ex.ip_player_param.vendor_type = VOD_VENDOR_TYPE_SEACHANGE;
                            status = SetSeachangeIPVendorSpecificParams(parameter_info);
                            break;

                            /* CQ1105460 */
                        case IP_VOD_VENDOR_TYPE_HUAWEI:
                            g_session_info_ex.ip_player_param.vendor_type = IP_VOD_VENDOR_TYPE_HUAWEI;
                            status = SetHuaweiIPVendorSpecificParams(parameter_info);
                            break;

                        default :
                            status = NOT_OK;
                            g_session_info_ex.ip_player_param.vendor_type = VOD_VENDOR_TYPE_INVALID;

                            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                        INS_FILE_LINE,
                                        " VodIPPlayerSetSessionParam() ",
                                        " Invalid VENDOR_SPECIFIC  type"));
                            break;

                    }
                }
                break;
           /* CQ899404 */
           case PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX:

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "VodIPPlayerSetSessionParams()",
                             " PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX"));

                if((parameter_info->vod_serv_url_ex.vod_server_url != NULL) &&
                    (parameter_info->vod_serv_url_ex.vod_server_url_length > 0))
                {
                    status = CMIMemoryRequest(&g_session_info_ex.vod_server_url_tag,
                                              NO_DISCARD,
                                              parameter_info->vod_serv_url_ex.vod_server_url_length + 1);
                    if(OK == status)
                    {
                        status = CMIMemoryLock(g_session_info_ex.vod_server_url_tag,
                                               (void *)&param_ptr);
                        if((OK == status))
                        {
                            memset(param_ptr,
                                   0,
                                   parameter_info->vod_serv_url_ex.vod_server_url_length + 1);

                            memcpy((void *)param_ptr,
                                   (void *)parameter_info->vod_serv_url_ex.vod_server_url,
                                   parameter_info->vod_serv_url_ex.vod_server_url_length);

                            CMIMemoryUnlock(g_session_info_ex.vod_server_url_tag);
                        }
                        else
                        {
                            CMIMemoryRelease(&g_session_info_ex.vod_server_url_tag);
                            g_session_info_ex.vod_server_url_tag = NULL;
                            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                        INS_FILE_LINE,
                                        " VodIPPlayerSetSessionParam()",
                                        "VENDOR SPECIFIC PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX MEMORY LOCK failure"));
                        }
                    }
                    else
                    {
                        status = NOT_OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIPPlayerSetSessionParam()","PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX memory alloc failure"));
                    }
                }
                else
                {
                     status = ILLEGAL_PARAMETER;
                }
                break;

            case PLAYER_PARAM_TYPE_ENABLE_STREAM_ROUTING:
                status = OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams() ", "ENABLE_STREAM_ROUTING"));
                g_session_info_ex.enable_stream_routing = parameter_info->enable_stream_routing;
                break;

            case PLAYER_PARAM_TYPE_ASSET_FLAGS :

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSessionParams " ," Flags is = %d", parameter_info->asset_flags));

                if(OK == player_object->PlayerGetSessionObject(player_object, session_object->session_handle, &session_object))
                {
                   ((VOD_IP_PLAYER_SESSION *)session_object)->flags = parameter_info->asset_flags;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams() ", "ASSET_FLAGS = %d",(ULONG)((VOD_IP_PLAYER_SESSION *)session_object)->flags ));
                    status = OK;
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams() ", "ASSET_FLAGS = ERROR!!!!" ));
                }
                break;

             /* CQ899404 */
            case PLAYER_PARAM_TYPE_CONTENT_DURATION:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSessionParams " ," content_duration is = %u", parameter_info->content_duration.duration));

                ((VOD_IP_PLAYER_SESSION *)session_object)->content_duration = parameter_info->content_duration.duration;
                status = OK;
                break;

             /* CQ899404, this is needed in case of SCTV IP VOD */
            case PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIpPlayerSetSessionParams " ," VOD service group id is = %u", parameter_info->vod_service_group_id));

                ((VOD_IP_PLAYER_SESSION *)session_object)->group_id = parameter_info->vod_service_group_id;
                status = OK;
                break;

            case PLAYER_PARAM_TYPE_VOD_EVENT_REF:
            case PLAYER_PARAM_TYPE_DELIVERY_INFO:
            case PLAYER_PARAM_TYPE_ASSET_PROGRAMME_ID:
                status = ILLEGAL_FEATURE;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams() ", "Invalid Parameter Call!!!"));
                break;

            default:
                status = ILLEGAL_PARAMETER;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSessionParams() ", "Invalid Parameter type"));
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : FreeIPGlobalStructureMemory
 *  Description   : Free global memory Ip VOD Player.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
static STATUS  FreeIPGlobalStructureMemory()
{
/* Free memory allocated for the Global Get IP VOD structure */
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FreeIPGlobalStructureMemory()"," Memory deallocated!!!!! "));

    if(g_session_info_ex.fecm_tag != NULL)
    {
        /* CQ 892889 */
        if(OK != CMIMemoryRelease(&g_session_info_ex.fecm_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Failed to release FECM tag  memory !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " FreeIPGlobalStructureMemory()",
                       " Allocated FECM memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FreeIPGlobalStructureMemory()"," Allocated FECM memory NULL "));
    }

    /* CQ 892889 */
    if(g_session_info_ex.phys_cont_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_session_info_ex.phys_cont_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Failed to release Physical content tag  memory !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " FreeIPGlobalStructureMemory()",
                       " Allocated Physical Content ID memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FreeIPGlobalStructureMemory()"," Allocated Physical Content ID memory NULL "));
    }

    if(g_session_info_ex.service_name_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_session_info_ex.service_name_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Failed to service name tag  memory !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Allocated Vendor Specific Service Name memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FreeIPGlobalStructureMemory()"," Allocated Vendor Specific Service Name memory NULL "));
    }

    if(g_session_info_ex.offering_id_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_session_info_ex.offering_id_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Failed to release offering id tag  memory !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " FreeIPGlobalStructureMemory()",
                       " Allocated Vendor Specific Offering ID memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FreeIPGlobalStructureMemory()"," Allocated Vendor Specific Offering ID memory NULL "));
    }

    /* CQ899404, free the allocated memory */
    if(g_session_info_ex.vod_server_url_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_session_info_ex.vod_server_url_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Failed to release VOD server url tag  memory !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " FreeIPGlobalStructureMemory()",
                       " Allocated VOD server url memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeIPGlobalStructureMemory()"," Allocated vod server URL memory NULL "));
    }

    if(g_session_info_ex.gateway_mac_address_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_session_info_ex.gateway_mac_address_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeIPGlobalStructureMemory()",
                        " Failed to release Gateway mac address tag  memory !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                       " FreeIPGlobalStructureMemory()",
                       " Allocated Vendor Specific Gateway mac address memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeIPGlobalStructureMemory()"," Allocated Vendor Specific Gateway mac address memory NULL "));
    }

    /* CQ 892889 */
    /* Initialise the global structure to zero for next session */
    memset(&g_session_info_ex , 0 ,sizeof(IP_SESSION_INFO));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : VodIpPlayerSessionCreateEx
 *  Description   : Session creation handler for Ip VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           SESSION_CREATE_INFO_EX   session_info
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerSessionCreateEx(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    UBYTE  *fecm_ptr = NULL;
    UBYTE *offering_id = NULL;
    UBYTE *service_name = NULL;
    UBYTE *physical_content_id= NULL;
    VCAL_CLIENT_CONFIG client_config;
    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx() ", "START"));

    client_config.vcal_event_cb = IpVodPlayerVcalCallback;

    do
    {
        if(OK == player_object->PlayerGetSessionObject(player_object, session_object->session_handle, &session_object))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx()", " Get Sesssion Object"));
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx()", "g_session_info_ex.fecm_tag = %d",g_session_info_ex.fecm_tag));

            if(g_session_info_ex.fecm_tag != NULL)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx()", "Lock- before"));

                if((status = CMIMemoryLock(g_session_info_ex.fecm_tag, (void *)&fecm_ptr)) != OK)
                {
                    break;
                }
            }

            if(g_session_info_ex.phys_cont_tag != NULL)
            {
                if((status = CMIMemoryLock(g_session_info_ex.phys_cont_tag, (void *)&physical_content_id)) != OK)
                {
                    break;
                }
            }

            ((PLAYER_SESSION_CLASS *)session_object)->session_configuration = CLEAR_IP_VOD_SESSION_CONFIGURATION;
            ((VOD_IP_PLAYER_SESSION *)session_object)->assetID = physical_content_id;
            ((VOD_IP_PLAYER_SESSION *)session_object)->fecm =fecm_ptr;

            /* ULive01506376, the dest_strm_port ranges from 2300 to 5300 */
            ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port = GetIPVODStreamPort(); /* ULive01506376 */

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx() ","vendorType = %d offering_id = %s  offering_id_len = %d service_name = %s service_name_len = %d  flags = %d "
                                , g_session_info_ex.ip_player_param.vendor_type
                                , offering_id
                                , g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.offering_id_len
                                , service_name
                                , g_session_info_ex.ip_player_param.vod_vsp.ip_tdg_cis.service_name_length
                                ,  (ULONG)((VOD_IP_PLAYER_SESSION *)session_object)->flags));

        }


    }while(FALSE);

    /* CQ899404 */
    switch(g_session_info_ex.ip_player_param.vendor_type)
    {
        case IP_VOD_VENDOR_TYPE_TANDBERG_CISCO:
              status = ConfigClientTBGCiscoIP(&player_error_code,
                                            session_object,
                                            &client_config);
              break;

        case VOD_VENDOR_TYPE_SEACHANGE:
             status = ConfigClientSeachangeIP(&player_error_code,
                                            session_object,
                                            &client_config);
              break;

        /* CQ1105460 */
        case IP_VOD_VENDOR_TYPE_HUAWEI:
             status = ConfigClientHuaweiIP(&player_error_code,
                                            session_object,
                                            &client_config);
              break;

        default:
             status = NOT_OK;
             PLAYER_MSG((CORE_SEVERITY_NONE,
                         INS_FILE_LINE,
                         " VodIPPlayerSessionCreateAndStart()",
                         " Invalid Vendor Type  status = %u\n",status));

             break;
    }


    if(OK == status)
    {
        /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                  &client_config,
                                  (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS == status)
        {
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx() ","- SUCCESS !!! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateEx() ","- ERROR !!! Status = %d ", status));
        }
    }
    if(OK != status)
    {
        PL_PLAYER_SESSION_CREATE_FAILURE pl_failure;

        session_object->stream_status = STREAM_NOT_STARTED;
        session_object->player_error = IP_PLAYER_CLIENT_CREATE_FAILURE;

        SendSessionCreateFailureToApplication(player_object->player_handle,
                                              session_object->session_handle,
                                              IP_PLAYER_INTERN_ERROR,
                                              0,
                                              &pl_failure);
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSessionCreateEx() ","- ERROR !! Client creation failure"));

        if(g_session_info_ex.fecm_tag !=NULL)
            CMIMemoryUnlock(g_session_info_ex.fecm_tag);

        if(g_session_info_ex.phys_cont_tag !=NULL)
            CMIMemoryUnlock(g_session_info_ex.phys_cont_tag);

        if(g_session_info_ex.service_name_tag != NULL)
            CMIMemoryUnlock(g_session_info_ex.service_name_tag);

        if(g_session_info_ex.offering_id_tag != NULL)
            CMIMemoryUnlock(g_session_info_ex.offering_id_tag);
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSessionCreateEx() ","- END"));

    return status;
}


/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGetParameter
 *  Description   : GetParameter handler for Ip VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           PLAYER_PARAMETER_TYPE player_param_type
 *                           void *payload
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerGetParameter(struct player_class *player_object,
                                         PLAYER_SESSION_CLASS *session_object,
                                         PLAYER_PRIV_PARAMETER_TYPE player_param_type,
                                         void *payload)
{
    STATUS status = NOT_OK;
    VCAL_PARAMETER_TYPE vcal_param_type;

    UBYTE  *ipaddr = (UBYTE *)payload;
    ULONG *long_output = (ULONG*)payload;
    USHORT *short_output = (USHORT*)payload;
    UBYTE    ip_address[MAX_IPV4_ADDR_LENGTH]; /*Max Address Length Possible*/

    VCAL_PARAM_TSTV_WINDOW_INFO tstv_window_info = {0};
    VCAL_PARAM_CONTENT_URL vcal_content_url;
    PLAYER_PARAMETER_TUNING_INFO *player_tuning_info = (PLAYER_PARAMETER_TUNING_INFO *)payload;
    PLAYER_PARAMETER_EVENT_REF *player_event_ref = (PLAYER_PARAMETER_EVENT_REF *)payload;
    PLAYER_PARAMETER_VOD_SERVER_URL *server_url = (PLAYER_PARAMETER_VOD_SERVER_URL *)payload;
    PLAYER_PARAMETER_DELIVERY_INFO  *ip_delivery_info = (PLAYER_PARAMETER_DELIVERY_INFO*)payload;
    PLAYER_PARAMETER_TSTV_WINDOW *tstv_window = (PLAYER_PARAMETER_TSTV_WINDOW *)payload;
    PLAYER_TYPE *player_type = (PLAYER_TYPE *)payload;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameter() ","player_param_type-%d ",player_param_type));

    if(session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        switch(player_param_type)
        {
            case PLAYER_PRIV_PARAM_TYPE_PLAYER_TYPE:
                *player_type = player_object->player_type;
                status = OK;
                break;

            case PLAYER_PRIV_PARAM_TYPE_DELIVERY_INFO:
                status = OK;
                /*CQ899404*/
                /* GET - IP  CQ1134276 */
                /* IP_DELIVERY_TAG is used for IP VOD on IPFE/MemoryFE */
                ip_delivery_info->tag = IP_DELIVERY_TAG;

                ip_delivery_info->network.ip.port =  ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port;
                ip_delivery_info->network.ip.address_type = 0;
                ip_delivery_info->network.ip.address.ip_address.type = IPV4_ADDRESS_TYPE;
                memset(ip_address,0,sizeof(ip_address));
                GetEthernetIPAddress(ip_address);
                ip_delivery_info->network.ip.address.ip_address.address.IPv4_Address = htonl(inet_aton((char *)ip_address));
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameter() ","  IP Address =%s , 0x%x",ip_address, ip_delivery_info->network.ip.address.ip_address.address.IPv4_Address));
            break;

            case PLAYER_PRIV_PARAM_TYPE_TUNING_INFO:
                status = OK;
                player_tuning_info->modulation = 0;
                player_tuning_info->symbol_rate = 0;
                player_tuning_info->tuning_freq = 0;
                break;

            case PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF:
                status = OK;
                player_event_ref->event_ref.tag = (UBYTE)EVENT_REF_TAG_DVB;
                player_event_ref->event_ref.event_ref.dvb_ref.event_id = 0;
                player_event_ref->event_ref.event_ref.dvb_ref.transport_stream_id = IP_VOD_DEFAULT_TRANSPORT_STREAM_ID;
                player_event_ref->event_ref.event_ref.dvb_ref.service_id = IP_VOD_DEFAULT_SERVICE_ID;
                player_event_ref->event_ref.event_ref.dvb_ref.original_network_id = IP_VOD_DEFAULT_NETWORK_ID;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameter()","  TS_ID = 0x%x",  player_event_ref->event_ref.event_ref.dvb_ref.transport_stream_id));
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameter() "," SER_ID = 0x%x",  player_event_ref->event_ref.event_ref.dvb_ref.service_id ));
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameter() "," NW_ID = 0x%x", player_event_ref->event_ref.event_ref.dvb_ref.original_network_id));

                break;
            case PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL:
                vcal_param_type = VCAL_PARAM_TYPE_VOD_CONTENT_URL;

                vcal_content_url.content_url = server_url->vod_server_url;
                vcal_content_url.content_url_length = server_url->vod_server_url_length;

                status = VCALGetParameter(session_object->vod_client_handle,
                                          vcal_param_type,
                                          &vcal_content_url);

                server_url->vod_server_url_length = vcal_content_url.content_url_length;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameter()"," Stream content_url = %s",vcal_content_url.content_url));
                break;

            case PLAYER_PRIV_PARAM_TYPE_FLAGS:
                {
                    *((ULONG *)payload) = (ULONG)((VOD_IP_PLAYER_SESSION *)session_object)->flags;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodIPPlayerGetParameter " ," Flags is = %d", *((ULONG *)payload)));
                    status = OK;
                }
                break;
            case PLAYER_PRIV_PARAM_TYPE_SRC_IP:
                strcpy((char *)ipaddr,(char *)((VOD_IP_PLAYER_SESSION *)session_object)->src_ip_addr);
                status = OK;
                break;
            case PLAYER_PRIV_PARAM_TYPE_SRC_STRM_PORT:
                *short_output = ((VOD_IP_PLAYER_SESSION *)session_object)->src_strm_port;
                status = OK;
                break;
            case PLAYER_PRIV_PARAM_TYPE_DEST_IP:
                /* Res man.c passes pointer to character and we are typecasting it to pointer to long and filling it */
                strcpy((char *)ipaddr,(char *)((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
                status = OK;
                break;
            case PLAYER_PRIV_PARAM_TYPE_DEST_PORT:
                *short_output = ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port;
                status = OK;
                break;
            case PLAYER_PRIV_PARAM_TYPE_STRM_PROTOCOL:
                *long_output = (ULONG)((VOD_IP_PLAYER_SESSION *)session_object)->streaming_protocol;
                status = OK;
                break;
            /* ULive01293797 */
            case PLAYER_PRIV_PARAM_TYPE_TSTV_WINDOW:
                {
                     PLAYER_MSG((CORE_SEVERITY_NONE,
                                 INS_FILE_LINE,
                                 "VodIpPlayerGetParameter()",
                                 " Called for PLAYER_PRIV_PARAM_TYPE_TSTV_WINDOW"));

                     vcal_param_type = VCAL_PARAM_TYPE_VCAL_TSTV_WINDOW;

                     /* Query the TSTV window from VCAL */
                     status = VCALGetParameter(session_object->vod_client_handle,
                                               vcal_param_type, &tstv_window_info);

                     if(OK == status)
                     {
                        tstv_window->window_start_time = tstv_window_info.window_start_time;
                        tstv_window->window_end_time = tstv_window_info.window_end_time;

                        PLAYER_MSG((CORE_SEVERITY_NONE,
                                    INS_FILE_LINE,
                                    "VodIpPlayerGetParameter()",
                                    " Current TSTV window start_time = %lu, end-time = %lu",
                                    tstv_window_info.window_start_time,
                                    tstv_window_info.window_end_time));

                     }
                     else
                     {
                        status = NOT_OK;

                        PLAYER_MSG((CORE_SEVERITY_WARNING,
                                    INS_FILE_LINE,
                                    "VodIpPlayerGetParameter()",
                                    "Failed to get the TSTV window status = %d",status));
                     }
                }
                break;

            default:
                break;
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : VodIpPlayerStartPlay
 *  Description   : StartPlay handler for Ip VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           GENERIC_EVENT_REF ev_ref
 *                           start_position & end_position
 *                           speed_numerator & speed_denominator
 *                           play_url
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerStartPlay(PLAYER_CLASS *player_object,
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
    USHORT player_error_code;
    UBYTE extended_error_info;
    STATUS status = NOT_OK;
    UBYTE *content_url;
    VCAL_PARAM_CONTENT_URL content_url_pld;

    client_handle = session_object->vod_client_handle;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlay()"," play_url_length=%d \n ",play_url_length));

    if (client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        session_object->stream_status = STREAM_NOT_STARTED;

        ((VOD_IP_PLAYER_SESSION *)session_object)->ssrc = 0; /*GenerateSSRC()*/
        ((VOD_IP_PLAYER_SESSION *)session_object)->streaming_protocol = VOD_STRM_PROTOCOL_UDP;

        /* Initialise service reference to default VOD(SPTS) service reference */
        /* In VOD2, OIG does not associate any service reference with a VOD asset,
           and the content is a SPTS, which doesn't require any filtering parameters.
           So, this default event reference values are used by middleware to take the
           first service in the PAT for a VOD stream.
        */
        ev_ref.event_ref.dvb_ref.service_id = IP_VOD_DEFAULT_SERVICE_ID;
        ev_ref.event_ref.dvb_ref.transport_stream_id = IP_VOD_DEFAULT_TRANSPORT_STREAM_ID;
        ev_ref.event_ref.dvb_ref.original_network_id = IP_VOD_DEFAULT_NETWORK_ID;

        /* Add service reference to SVM's Table */
        (((PLAYER_SESSION_CLASS *)session_object)->ev_ref).event_ref.dvb_ref.service_id = ev_ref.event_ref.dvb_ref.service_id;
        (((PLAYER_SESSION_CLASS *)session_object)->ev_ref).event_ref.dvb_ref.transport_stream_id = ev_ref.event_ref.dvb_ref.transport_stream_id;
        (((PLAYER_SESSION_CLASS *)session_object)->ev_ref).event_ref.dvb_ref.original_network_id = ev_ref.event_ref.dvb_ref.original_network_id;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlay()"," Stream TS_ID = %d", ev_ref.event_ref.dvb_ref.transport_stream_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlay() " , "Stream SER_ID = %d", ev_ref.event_ref.dvb_ref.service_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlay()"," Stream NET_ID = %d", ev_ref.event_ref.dvb_ref.original_network_id));
        session_object->stream_status = STREAM_NOT_STARTED;
        session_object->player_error = OK;

        if(play_url != NULL)
        {
            session_object->content_url = play_url;
            session_object->content_url_length = play_url_length;
        }


        /* This memory to be freed during session destroy */
        if(CMIMemoryLock(session_object->content_url, (void *)&content_url) == OK)
        {
            content_url_pld.content_url = content_url;
            content_url_pld.content_url_length = session_object->content_url_length;
            content_url_pld.priority = 0;

            status = VCALSetParameter(client_handle,
                                      VCAL_PARAM_TYPE_VOD_CONTENT_URL,
                                      (void *)&content_url_pld);

            CMIMemoryUnlock(session_object->content_url);
        }
        if(OK == status)
        {
            /* If we successfully start play */
             /* CQ899404 */
            status = VCALStartPlay(client_handle,
                                   0,
                                   start_pos,
                                   speed_num,
                                   &player_error_code,
                                   &extended_error_info,
                                   (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlay()","- ERROR !! Unable to set VOD URL"));
        }
    }

    if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
    {
        PL_PLAYER_PLAY_FAILURE pl_failure = {0};

        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_ERROR;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlay"," ERROR INVALID_CLIENT_HANDLE!!!"));
        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
    }
    else
    {
        session_object->position_in_msec = start_pos;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerReadyToPlay
 *  Description   : ReadyToPlay handler for Ip VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           XCONNECTION xconnection
 *
 *  Changes       :
 *  Returns       : OK - Success (NOT IMPLEMENTED).
 *
 ******************************************************************************/
static STATUS VodIpPlayerReadyToPlay(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection)
{
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerStopPlay
 *  Description   : StopPlay handler for Ip VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerStopPlay(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    PL_PLAYER_STOP_FAILURE pl_failure;
    USHORT player_error_code = IP_PLAYER_INVALID_SESSION;
    UBYTE extended_error_info;

    if (session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        if(session_object->stream_status != STREAM_STOPPED)
        {
            /* Stop VOD Client */
            status = VCALStopPlay(session_object->vod_client_handle,
                                  &player_error_code,
                                  &extended_error_info,
                                  (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlay()","StopPlay returned %x ", status));
        }

        if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
        {

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlay()"," Stop failure, status 0x[%x]", status));


            VCALGetError(session_object->vod_client_handle, &player_error_code);

            if (player_error_code == IP_PLAYER_CRITICAL_ERROR)

            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlay" , " Critical Error"));
            }
            session_object->player_error = player_error_code;

            if(session_object->stream_status != STREAM_STOPPED)
            {
                session_object->stream_status = STREAM_ERROR;
            }
            else
            {
                session_object->player_error = IP_PLAYER_STREAM_ALREADY_STOPPED;
            }
        }
        else
        {
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlay()"," - IN PROGRESS !!! "));
        }
    }
    if(status != OK)
    {
        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));
        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = player_error_code;

            /* Send an error event to application */
        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerSetPosition
 *  Description   : SetPosition handler for Ip VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *                          ULONG offset
 *                          UBYTE whence
 *                          SHORT speed_numerator
 *                          USHORT speed_denominator
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerSetPosition(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SET_POSITION_FAILURE pl_failure;
    ULONG content_duration = 0;
    USHORT player_error_code = IP_PLAYER_INVALID_SESSION;
    UBYTE extended_error_info;

    if (session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        if(OK == VCALGetParameter(session_object->vod_client_handle,
                                  VCAL_PARAM_TYPE_CONTENT_DURATION,
                                 (void *)&content_duration))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPosition() ","- Actual Content Duration = %d", content_duration));

            if(offset <= content_duration)
            {
                status = OK;
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPosition() ","- ERROR !! - Position Out of Bounds ", offset));
            }
        }
        else
        {
            /* We continue to set position, even if we are unable to retrieve
               content duration - Let the client bounce back with an error */
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPosition()"," - INFO !!! Unable to retrieve content duration .. "));
        }

        if(OK == status)
        {
            player_object->PlayerNotifyPositionToVerifier(player_object,
                                                              session_object,
                                                              session_object->xconn,
                                                              offset,
                                                              1);
            status = VCALSetPlayPosition(session_object->vod_client_handle,
                                         offset,
                                         INVALID_VCAL_SPEED_VALUE,
                                         INVALID_VCAL_SPEED_VALUE,
                                         &player_error_code,
                                         &extended_error_info,
                                        (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
        }

        if((status != OK) &&
           (status != VCAL_STATUS_IN_PROGRESS))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPosition()","- Failed %d",status));

            status = NOT_OK;

            player_error_code = IP_PLAYER_ERROR;

            VCALGetError(session_object->vod_client_handle, &player_error_code);

            session_object->stream_status = STREAM_ERROR;
            session_object->player_error = player_error_code;
        }
    }
    if(NOT_OK == status)
    {   /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = player_error_code;

            /* Send an error event to application */
        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerSetSpeed
 *  Description   : SetSpeed handler for Ip VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *                          SHORT speed_numerator
 *                          USHORT speed_denominator
 *                          ULONG position
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerSetSpeed(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SET_SPEED_FAILURE pl_failure;
    ULONG content_duration;
    PLAYER_STREAM_STATUS stream_status;
    USHORT player_error_code = IP_PLAYER_INVALID_SESSION;
    UBYTE extended_error_info;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeed()"," Requested Speed Num %d", speed_numerator));

    /* Make sure that the stream mode is not STREAM_NOT_STARTED */
    stream_status = session_object->stream_status;

    if ((session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE) && (stream_status != STREAM_NOT_STARTED))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSetSpeed " , ": p_session->xconn %d", session_object->xconn));

        /* If request is to set position, speed together */
        if((position != CURRENT_POSITION) && (position != END_POSITION))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeed()"," - Position requested %d", position));

            status = VCALGetParameter(session_object->vod_client_handle,
                                      VCAL_PARAM_TYPE_CONTENT_DURATION,
                                      (void *)&content_duration);

            if(OK == status)
            {
                if(position > content_duration)
                {
                    status = NOT_OK;
                }
            }
            else
            {
                status = OK;
            }

            if(OK == status)
            {
                /* Tell verifier about the play position */
                player_object->PlayerNotifyPositionToVerifier(player_object,
                                                              session_object,
                                                              session_object->xconn,
                                                              position,
                                                              speed_numerator);

                status = VCALSetPlayPosition(session_object->vod_client_handle,
                                             position,
                                             speed_numerator,
                                             speed_denominator,
                                             &player_error_code,
                                             &extended_error_info,
                                             (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }
        else if ( TRUE == IsSameSpeedInSameState(player_object, session_object, speed_numerator)) /* ULive01284910 */
        {
            PostSetSpeedSuccess(player_object, session_object);
            return OK ;
        }
        else if(STREAM_SPEED_PAUSE == speed_numerator)
        {
            status = VCALPause(session_object->vod_client_handle,
                               &player_error_code,
                               &extended_error_info,
                               (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
        }
        else if(STREAM_SPEED_PLAY == speed_numerator)
        {
            /* Allow RESUME, only if not at EOS & if stream is not already in PLAY mode */
            if((stream_status != STREAM_REACHED_END) &&
               (stream_status != STREAM_PLAY))
            {
                status = VCALContinue(session_object->vod_client_handle,
                                      INVALID_VCAL_PTS_VALUE,
                                      &player_error_code,
                                      &extended_error_info,
                                      (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }
        else if(speed_numerator > STREAM_SPEED_PAUSE)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeed()" , " - Attempting FastForward - Speed = %d", speed_numerator));

            if((STREAM_REWIND == stream_status) ||
               (STREAM_FF == stream_status) ||
               (STREAM_PAUSED == stream_status) ||
               (STREAM_PLAY == stream_status) ||
               (STREAM_REACHED_START == stream_status)
              )
            {
                status = VCALFastForward(session_object->vod_client_handle,
                                         (LONG)speed_numerator,
                                         INVALID_VCAL_PTS_VALUE,
                                         &player_error_code,
                                         &extended_error_info,
                                         (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }
        else if(speed_numerator < STREAM_SPEED_PAUSE)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeed() " , " - Attempting Rewind - Speed = %d", speed_numerator));

            if((STREAM_REWIND == stream_status) ||
               (STREAM_FF == stream_status) ||
               (STREAM_PAUSED == stream_status) ||
               (STREAM_PLAY == stream_status) ||
               (STREAM_REACHED_END == stream_status)
              )
            {
                /* Tell verifier about the play position */
                player_object->PlayerNotifyPositionToVerifier(player_object,
                                                              session_object,
                                                              session_object->xconn,
                                                              INVALID_CA_PLAY_POSITION,
                                                              speed_numerator);
                /* VCALFastBackward takes positive speed values - So (-1 * speed)*/
                status = VCALFastBackward(session_object->vod_client_handle,
                                          (-1 * (LONG)speed_numerator),
                                          INVALID_VCAL_PTS_VALUE,
                                          &player_error_code,
                                          &extended_error_info,
                                          (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }

        if (((status == OK) || (status == VCAL_STATUS_IN_PROGRESS))
             && (STREAM_REWIND == stream_status)
             && (speed_numerator >= STREAM_SPEED_PAUSE))
        {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VodIpPlayerSetSpeed()", " CA SetPlayPosition called with +ve"));

              /* Tell verifier about the play position */
                player_object->PlayerNotifyPositionToVerifier(player_object,
                                                              session_object,
                                                              session_object->xconn,
                                                              INVALID_CA_PLAY_POSITION,
                                                              1);
        }


        if ((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
        {
            status = NOT_OK;
            player_error_code = IP_PLAYER_ERROR;

            VCALGetError(session_object->vod_client_handle, &player_error_code);

            session_object->player_error = player_error_code;
        }
    }
    if(NOT_OK == status)
    {
        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = player_error_code;

        if(stream_status == STREAM_NOT_STARTED)
        {
            pl_failure.error_code = IP_PLAYER_ERROR;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSetSpeed " , " Returning error STREAM_NOT_STARTED\n"));
        }

        session_object->session_handle = status;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGetPosition
 *  Description   : SetSpeed handler for Ip VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *                          ULONG *position_in_msecs
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerGetPosition(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG *position_in_msecs)
{
    /* FIX ME !! - Need to check how this can be implemented.
       The VOD application requests for position very frequently,
       this would be translated into position requests to the server,
       which is very performance intensive. Should have a way to cache the
       most recent position either by the RTSP client or there should be some
       logic in the application to ask for position update only when there is a
       speed change etc.

       GetPosition() is currently synchronous.
    */

    STATUS status = NOT_OK;
    USHORT player_error_code;
    UBYTE extended_error_code;

    if(position_in_msecs != NULL)
    {
        status = VCALGetPlayPosition(session_object->vod_client_handle,
                                     position_in_msecs,
                                     INVALID_VCAL_PTS_VALUE,
                                     FALSE,
                                     &player_error_code,
                                     &extended_error_code,
                                     (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
        if(OK == status)
        {
            session_object->position_in_msec = *position_in_msecs;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetPosition()" , " - NULL parameter passed "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerSessionDestroy
 *  Description   : SessionDestroy handler for Ip VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerSessionDestroy(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure;
    USHORT player_error_code;
    UBYTE extended_error_info;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroy()"," START "));
    if(session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        /* Session creation allocates memory for playlist
              Free it here.
             */
        if(session_object->content_url != NULL)
        {
            CMIMemoryRelease(&(session_object->content_url));
            session_object->content_url = NULL;
            session_object->content_url_length = 0;
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroy()"," Allocated Content URL memory deallocated "));
        }


        /* CQ 892889 Free  the global  memory allocated */
        FreeIPGlobalStructureMemory();

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroy()" , " - Calling VCALCloseClient ..."));

        status = VCALCloseClient(session_object->vod_client_handle,
                                 &player_error_code,
                                 &extended_error_info,
                                 (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

        if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
        {
            session_object->player_error = IP_PLAYER_ERROR;
            status = NOT_OK;
        }
        DestroySession(session_object->session_configuration);
    }
    else
    {
        session_object->player_error = IP_PLAYER_INVALID_SESSION;
    }

    if(NOT_OK == status)
    {
        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_ERROR;
        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_FAILURE);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroy()" , " Session destroy failure to APP"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerDestroy
 *  Description   : PlayerDestroy handler for Ip VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodIpPlayerDestroy(PLAYER_CLASS *player_object)
{
    STATUS status = ILLEGAL_PARAMETER;
    ULONG session_index = 0;

    if((player_object != NULL) &&
       (player_object->player_handle != (ULONG)ILLEGAL_HANDLE))
    {
        for(; session_index < MAX_VOD_IP_PLAYER_SESSIONS; session_index++) /*Safe reset:resetting the session details - as the session is destroyed*/
        {
            if(TRUE == g_vod_ip_player.vod_ip_session[session_index].session_object.in_use)
            {
               g_vod_ip_player.player.PlayerReleaseSessionObject(&g_vod_ip_player.player,
                          &g_vod_ip_player.vod_ip_session[session_index].session_object);
            }
        }
        player_object->player_handle = (ULONG)ILLEGAL_HANDLE;

        status = OK;
    }

    /*CQ 892889 Free  the global  memory allocated */
    FreeIPGlobalStructureMemory();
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

/* ULive01506376 */
/*******************************************************************************
 *
 *  Function Name : GetIPVODStreamPort
 *  Description   : This will calculate the port to be used for streaming in IP VOD. It will be in the
 *                        range of 2300 - 5300
 *  Parameters    : None
 *  Changes       : static global f_port_index
 *  Returns       : USHORT vod_stream_port
 *
 ******************************************************************************/
static USHORT GetIPVODStreamPort(void)
{
    struct tm td = {0};
    USHORT status = NOT_OK;
    ULONG number_of_seconds_elapsed = 0;
    USHORT vod_stream_port = 0;

    /* First time on box bootup f_port_index will be 0 */
    if(f_port_index == 0)
    {
        status = RTCGetAnsiTimeDate(&td);

        if(OK == status)
        {
            number_of_seconds_elapsed  = (td.tm_hour * 60 * 60) + (td.tm_min*60) + (td.tm_sec);
            f_port_index = (USHORT)((number_of_seconds_elapsed)%3000);
        }
    }
    else
    {
        f_port_index = (f_port_index+1) % 3000;
        status = OK;
    }

    if(OK == status)
    {
        vod_stream_port = DEFAULT_STB_STRM_PORT + f_port_index;
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetIPVODStreamPort()" , " status = %u, port allocated = %u",
                status, vod_stream_port));

    return vod_stream_port;

}
#else
static char dummy = 0;
#endif

