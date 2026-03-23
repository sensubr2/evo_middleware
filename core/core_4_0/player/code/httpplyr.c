/*****************************************************************************
*  Copyright (c) 1996-2009  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HTTP Streaming over IP for CDI
*  Task/Module Name    :  PLAYER
*  File Name           :  httpplyr.c
*  Author              :  Abdul Shukur
*  Originated          :  May 11, 2009
*
*  Description         :  HTTP Streaming Player Implementation
*
*
******************************************************************************/

#ifdef ENABLE_HTTP_PLAYER

/* Standard Includes */
#include <stdio.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdishim_demux.h"
#include "shimip.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apiplay.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apicontext.h"

/* Intermodule includes */
#include "nwplbsi.h"
#include "coretask.h"
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "play.h"
#include "coredbg.h"
#include "tv_core.h"
#include "database.h"
#include "xt_t048.h"

#include "xconn.h"
#include "svmevent.h"
#include "svmip.h"
#include "dvb.h"

#ifdef ENABLE_MPEG_DASH
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "avcu_api.h"


#define AUDIO_STREAM_ID  (1U)
#define VIDEO_STREAM_ID  (0U)


#ifdef ENABLE_DRM_SUPPORT
#include "avcu_cdm_api.h"
#endif /*ENABLE_DRM_SUPPORT*/

#endif /*ENABLE_MPEG_DASH*/

#include "httpplyr.h"
#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif

/* < Error Reason for Content Decryption. > */
#define PLAY_FAILURE_DECRYPTION_ERROR_REASON_UNSUPPORTED_KEYSYSTEM    (0)
#define PLAY_FAILURE_DECRYPTION_ERROR_REASON_GENERIC                  (1)
#define PLAY_FAILURE_DECRYPTION_ERROR_REASON_COPY_PROTECTION          (2)

/* < Error Reason for Internal API Failure. > */
#define PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CREATE_SESSION                   (100)
#define PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CREATE_CONTEXT                   (101)
#define PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CDM_CREATE_INSTANCE              (200)
#define PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CDM_SET_AVCU_SESSION             (201)
#define PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CDM_CREATE_DECRYPTER_INSTANCE    (202)
#define PLAY_FAILURE_REASON_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED                          (300)

#define PLAY_FAILURE_ERROR_REASON_UNKNOWN                             (0xFFFFFFFF)
#define AVCU_CDM_TO_MDRM_REQUEST_CANCELLED                            "error:100"


extern void CONTEXT_GetDefaultContext(CONTEXT **pContext);
extern const CLIENT_HANDLER_LIST Client_HTTP_Player;

static STATUS HttpPlayerCreate( PLAYER_CLASS *player_object, ULONG player_handle );

static STATUS HttpPlayerAcquireSessionObject( PLAYER_CLASS *player_object,
                                              ULONG *session_handle,
                                              PLAYER_SESSION_CLASS **session_object );

static STATUS HttpPlayerReleaseSessionObject( PLAYER_CLASS *player_object,
                                              PLAYER_SESSION_CLASS *session_object );

static STATUS HttpPlayerGetSessionObject( PLAYER_CLASS *player_object,
                                          ULONG session_handle,
                                          PLAYER_SESSION_CLASS **session_object );

static STATUS HttpPlayerSetSessionParams( PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          PLAYER_PARAMETER_TYPE parameter_type,
                                          PLAYER_PARAMETER *parameter_info );

static STATUS HttpPlayerSessionCreateAndStart (PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);

static STATUS HttpPlayerStartPlay( PLAYER_CLASS *player_object,
                                   PLAYER_SESSION_CLASS *session_object,
                                   GENERIC_EVENT_REF ev_ref,
                                   ULONG start_pos,
                                   ULONG stop_pos,
                                   MEMORY_TAG play_url,
                                   USHORT play_url_length,
                                   SHORT speed_num,
                                   USHORT speed_den,
                                   PLAY_PARAMS play_params);

static STATUS HttpPlayerGenericMessageHandler( PLAYER_CLASS *player_object,
                                               PLAYER_SESSION_CLASS *session_object,
                                               void *generic_payload);

static STATUS HttpPlayerGetParameter( PLAYER_CLASS  *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      PLAYER_PRIV_PARAMETER_TYPE param_type,
                                      void *payload);
#ifdef ENABLE_MPEG_DASH
#ifdef ENABLE_DRM_SUPPORT
static void HttpPlayer_AVCU_CDMInstanceCallback(AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle,
                                     SYSTEM_EXCEPTION_Type system_exception,
                                     SYSTEMOBJECT_HANDLE  drm_object);
#endif /*ENABLE_DRM_SUPPORT*/
#endif /*ENABLE_MPEG_DASH*/

static STATUS HttpPlayerStopPlay( PLAYER_CLASS *player_object,
                                  PLAYER_SESSION_CLASS *session_object );

static STATUS HttpPlayerSessionDestroy( PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object );

static STATUS HttpPlayerDestroy( PLAYER_CLASS *player_object );

static STATUS HttpPlayerGetPosition(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    ULONG *position_in_msecs);

static STATUS HttpPlayerSetPosition(struct player_class *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    ULONG offset, UBYTE whence,
                                    SHORT speed_numerator,
                                    USHORT speed_denominator);

static STATUS HttpPlayerSetSpeed(struct player_class *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 SHORT speed_numerator,
                                 USHORT speed_denominator,
                                 ULONG position);

static STATUS HttpPlayerGetSpeed(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 SHORT  *speed_numerator,
                                 USHORT *speed_denominator);

 static STATUS HttpPlayerGetPlayStatusInfo(PLAYER_CLASS *player_object,
                                  PLAYER_SESSION_CLASS *session_object,
                                  PLAY_STATUS_INFO *play_status_metadata);

#if defined(ENABLE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
 void HttpPlayer_CDM_EventCallback(
                                                AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                const void *userData,
                                                AVCU_CDM_API_EventType eventType,
                                                const uint8_t *licenseResponseData,
                                                uint32_t responseDataLen);
#endif

#ifdef ENABLE_MPEG_DASH
void HttpPlayer_AVCU_SessionEventCallback(
                                                uint32_t avcuSessionHandle,
                                                const void *userData,
                                                AVCU_API_SESSION_EVENT_TYPE eventType,
                                                const uint8_t *eventData,
                                                uint32_t eventDataLen);

#ifdef ENABLE_THUMBNAIL_SCRUBBING
static void FreeTnlIframeSegmentInfo(TNL_IFRAME_INFO *iframeInfo);
static STATUS FillTnlIframeSegmentInfoAndNonTsIframeData(AVCU_API_IFRAME_INFO *avcuIframeInfo, TNL_IFRAME_INFO *iframeInfo, PLAYER_IFRAME_INFO *playerIframeInfo);
#endif

static void FreeNonTsPlayerMemory(void *mem_ptr);
static void *RequestNonTsPlayerMemory(size_t size);
static void FreePlayerEventStream(PLAYER_EVENTSTREAM *eventstream);

static STATUS FillPlayerEventStream(AVCU_API_EVENTSTREAM_INFO *avcuAdEventStreamInfo, PLAYER_EVENTSTREAM *eventStream);

/* Synchronously select A/V/S stream ids from core for AVCU */
static STATUS SelectNewPeriodStreamIds(ULONG xconnection, AVCU_API_STREAM_INFO *p_stream_info, AVCU_API_SELECTED_STREAM *pselected_streams);

/* Convert avcu encoding type to ESD type */
static UBYTE  AvcuEncToESDType(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type);

extern HDI_STATUS CORE_FindPreferredESPids(XCONNECTION xconnection, SHIM_USER_CONTENT_COMPONENTS* p_all_component_info
                                ,SHIM_USER_CONTENT_SELECTED_PIDS* p_selected_pids);

#endif /*ENABLE_MPEG_DASH*/

extern STATUS RemoveSessionDetailsFromList(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object);
STATUS NotifyPlayerVodConnConnected(ULONG xconn, XCONN_CONNECT_RESULT reason);

typedef struct httpplyr_session_info_
{
    MEMORY_TAG content_size;
}HTTPPLYR_SESSION_INFO;

/* global varaible to store the Player paramters. These are set from APISetPlayerSessionParameter.
    Currently we are having only content_size, in future we can more such parameters.
    Currently content_size is not being used, as per the actual architecture,
    MS should consume this parameter through SHIM
*/
static HTTPPLYR_SESSION_INFO g_http_plyr_session_info_ex;

HTTP_PLAYER_CLASS g_http_player =
{
    {
        (USHORT)ILLEGAL_HANDLE, /* Player handle */
        HTTP_PLAYER,  /* Player Type */
        0,              /* Number of HTTP Player sessions in use */
        MAX_HTTP_PLAYER_SESSIONS, /* Maximum number of HTTP player sessions supported */
        NULL,
        HttpPlayerCreate,
        PlayerGetType,
        HttpPlayerAcquireSessionObject,
        HttpPlayerReleaseSessionObject,
        HttpPlayerGetSessionObject,
        NULL,
        HttpPlayerSessionCreateAndStart ,
        HttpPlayerSetSessionParams,
        HttpPlayerStartPlay,
        NULL,
        NULL,
        HttpPlayerGenericMessageHandler,
        HttpPlayerGetParameter,
        HttpPlayerSetPosition,
        HttpPlayerSetSpeed,
        HttpPlayerGetPosition,
        HttpPlayerGetSpeed,
        PlayerGetError,
        PlayerGetStreamStatus,
        HttpPlayerStopPlay,
        HttpPlayerSessionDestroy,
        HttpPlayerDestroy,
        PlayerRegisterCallback, // using the player_class default implementation
        PlayerUnRegisterCallback,
        HttpPlayerGetPlayStatusInfo
    },

    {0}, /* Session Information */
};



extern BOOLEAN f_ip_streaming_on;

/* Definition of the notification functions to be called when we need to inform HTTP Client */
/* about the different states of the xconnection - defined in vodsupt.h header */
static XSTATUS HTTP_PLYR_CONN_Notify_Connected(ULONG xconn,XCONN_CONNECT_RESULT reason);
static XSTATUS HTTP_PLYR_CONN_Notify_Stopped(ULONG xconn, XCONN_STOP_RESULT reason);
static XSTATUS HTTP_PLYR_CONN_Notify_Running(ULONG xconn,XCONN_RUN_RESULT reason);
static XSTATUS HTTP_PLYR_CONN_Notify_Disconnected(ULONG xconn,XCONN_DISCONNECT_RESULT reason);

static XSTATUS HTTP_PLYR_CONN_Notify_EOF(ULONG xconn,XEOF_POSITION begin_or_end);
static XSTATUS HTTP_PLYR_CONN_Notify_speed(ULONG xconn,XLONG speed,XULONG requst_tag);
static XSTATUS HTTP_PLYR_CONN_Notify_position(ULONG xconn,XDURATION pos_milli,XULONG requst_tag);
static XSTATUS HTTP_PLYR_CONN_Notify_duration(XULONG xconn,XDURATION duration,XULONG ev_status);
static XSTATUS HTTP_PLYR_CONN_Notify_VideoProfileChange(XULONG xconn,XULONG horizontal_res, XULONG vertical_res, XULONG bitrate, BOOLEAN is_interlaced);
static XSTATUS HTTP_PLYR_CONN_Notify_GenericEventHandler(XULONG xconn, void *event_payload_info);


const CLIENT_HANDLER_LIST Client_HTTP_Player =
{
    HTTP_PLYR_CONN_Notify_Connected,
    HTTP_PLYR_CONN_Notify_Running,
    HTTP_PLYR_CONN_Notify_Stopped,
    HTTP_PLYR_CONN_Notify_Disconnected,
    HTTP_PLYR_CONN_Notify_EOF,
    HTTP_PLYR_CONN_Notify_speed,
    HTTP_PLYR_CONN_Notify_position,
    HTTP_PLYR_CONN_Notify_duration,
    HTTP_PLYR_CONN_Notify_VideoProfileChange,
    NULL,                                       /* xconn_notify_service_change */
    HTTP_PLYR_CONN_Notify_GenericEventHandler   /* xconn_notify_generic_event_handler */
};



/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_Connected
 *
 *  Description   : Call the notification function called whenever there is XConnection state
 *                  chagnes to the conneted state - ie when PMT arrives
 *
 *  Parameters    : XCONNECTION : xconnection for which PMT arrived
 *                  XCONN_CONNECT_RESULT : Result of the connection
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/

static STATUS HTTP_PLYR_CONN_Notify_Connected(ULONG xconn, XCONN_CONNECT_RESULT reason)
{
    NotifyPlayerVodConnConnected(xconn, reason);
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_Running
 *  Description   : Call the notification function called whenever there is XConnection state
 *                  chagnes to the running state - ie if we are waiting for CA to authorize then this function is
 *                  is called once CA authorizes the AV Pids
 *
 *  Parameters    : XCONNECTION : xconnection for which PMT arrived
 *                  XCONN_RUN_RESULT : Result of the connection
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/

static STATUS HTTP_PLYR_CONN_Notify_Running(ULONG xconn,XCONN_RUN_RESULT reason)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

    if(OK == status)
    {
        if(XCONN_RUN_RESULT_OKAY == reason)
        {
#ifdef  ENABLE_NONTS_STREAMING
        NwPlbGetFileDuration(xconn);
#endif
            status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_START_PLAY_STATUS, OK);
        }
        else
        {
            status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object,
                                                     SVM_EV_START_PLAY_STATUS, VOD_XCONN_RUN_FAILED);
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_Running", "HTTP Player Session Not found"));
    }
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_Running", "Called Result = %d",reason));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_Stopped
 *  Description   : Call the notification function called whenever there is XConnection is
 *                  stopped.
 *  Parameters    : XCONNECTION : xconnection for which PMT arrived
 *                  XCONN_STOP_RESULT : Result of the connection
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/

static STATUS HTTP_PLYR_CONN_Notify_Stopped(ULONG xconn, XCONN_STOP_RESULT reason)
{
    xconn = xconn;  /*to remove Lint warning 715*/
    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_Stopped", "Called Result = %d",reason));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_Disconnected
 *  Description   : Call the notification function called whenever there is XConnection is
 *                  Disconnected.
 *  Parameters    : XCONNECTION : xconnection for which PMT arrived
 *                  XCONN_DISCONNECT_RESULT : Result of the connection
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/

static STATUS HTTP_PLYR_CONN_Notify_Disconnected(ULONG xconn,XCONN_DISCONNECT_RESULT reason)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;

    f_ip_streaming_on = FALSE;

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

    if(OK == status)
    {
        if(XCONN_DISCONNECT_RESULT_OKAY == reason)
        {
            status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_STOP_PLAY_STATUS, OK);
        }
        else
        {
            status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_STOP_PLAY_STATUS, NOT_OK);
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_Disconnected", "HTTP Player Session Not found"));
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_Disconnected", "Called Result = %d",reason));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_EOF
 *  Description   : Call the notification function called whenever either EOF
                    or BOF is reached.
 *  Parameters    : XCONNECTION : xconnection for which PMT arrived
 *                  XCONN_DISCONNECT_RESULT : Result of the connection
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/

static STATUS HTTP_PLYR_CONN_Notify_EOF(ULONG xconn,XEOF_POSITION begin_or_end)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;
    STATUS stream_edge_status;

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_EOF", "begin_or_end = %d",begin_or_end));

    stream_edge_status  = (STATUS)(begin_or_end == XEOF_POSITION_BEGIN)?STREAM_REACHED_START:STREAM_REACHED_END;

    if ((status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object)) == OK)
    {
        status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object,
                                                 SVM_EV_STREAM_EDGE_STATUS,
                                                 stream_edge_status);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_speed
 *  Description   : Call the notification function whenever
 *                  there is change in speed.
 *  Parameters    : xconn : xconnection for which speed has changed
 *                  speed : Speed that is Set
 *                  ev_status : SUCCESS or FAILURE
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
static XSTATUS HTTP_PLYR_CONN_Notify_speed(ULONG xconn,XLONG speed,XULONG ev_status)
{

    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;
    if((status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object)) == OK)
    {
       /* CQ960162: CLONE of 870986: [IN] STB takes few seconds to display
        * subtitle after resuming the Mediashare playback*/
        if(OK == ev_status)
        {/* Event is updated successfully. Hence, update subtitle control also */
            /* Update the Stream Status */
            if(speed == DRIVER_RESUME_SPEED)
            { /* PLAY */
                session_object->stream_status = STREAM_PLAY;
                session_object->speed_numerator = (SHORT)(speed/DRIVER_RESUME_SPEED);
                session_object->speed_denonminator = 1;
            }
            else if(speed > DRIVER_RESUME_SPEED)
            { /* FORWARD */
                session_object->stream_status = STREAM_FF;
                session_object->speed_numerator = (SHORT)(speed/DRIVER_RESUME_SPEED);
                session_object->speed_denonminator = 1;
            }
            else if(speed < NW_PB_PAUSE_SPEED)
            { /* REWIND */
                session_object->stream_status = STREAM_REWIND;
                session_object->speed_numerator = (SHORT)(speed/DRIVER_RESUME_SPEED);
                session_object->speed_denonminator = 1;
            }
            /*ULive01913941*/
            else if((speed < DRIVER_RESUME_SPEED)&&(speed > NW_PB_PAUSE_SPEED))
            { /* speed is 1/8,1/4,1/2 */
                session_object->stream_status = STREAM_FF;
                if(speed == (DRIVER_RESUME_SPEED/10))
                {
                    session_object->speed_numerator = 1;
                    session_object->speed_denonminator = 10;
                }
                else if(speed == (DRIVER_RESUME_SPEED/4))
                {
                    session_object->speed_numerator = 1;
                    session_object->speed_denonminator = 4;
                }
                else if(speed == (DRIVER_RESUME_SPEED/2))
                {
                    session_object->speed_numerator = 1;
                    session_object->speed_denonminator = 2;
                }
            }
            else
            { /* PAUSE */
                session_object->stream_status = STREAM_PAUSED;
                session_object->speed_numerator = (SHORT)(speed/DRIVER_RESUME_SPEED);
                session_object->speed_denonminator = 1;
            }
        }/* Failed to update requested speed */



        status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_SET_SPEED_STATUS, (STATUS)ev_status);

        NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                           "HTTP_PLYR_CONN_Notify_speed",
                           "speed = %d ev_status = %d",
                           speed,ev_status));
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "HTTP_PLYR_CONN_Notify_speed",
                       "Player session does not exist"));
    }

    return status;
}
/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_position
 *  Description   : Call the notification function whenever
 *                  there is request to Set Position.
 *  Parameters    : xconn : xconnection
 *                  position : Position that is set
 *                  ev_status : SUCCESS or FAILURE
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
static XSTATUS HTTP_PLYR_CONN_Notify_position(ULONG xconn,XDURATION position,XULONG event_info_tag)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    ULONG event = 0;
    SHIM_IP_NW_PB_POSITION_EVENT_INFO *event_info = NULL;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
    SYSTEM_STATUS tnl_status = NOT_OK;
    UBYTE i = 0;
#endif

    /* client knows about data payload.. hence the cast..*/
    event_info = (SHIM_IP_NW_PB_POSITION_EVENT_INFO *)event_info_tag;

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

    if(OK == status)
    {
        http_session_object = (HTTP_PLAYER_SESSION *)session_object;

        session_object->position_in_msec = (ULONG)position;

        if(event_info != NULL)
        {
            if (event_info->event_type == SHIM_SET_POSITION)
            {
                event = SVM_EV_SET_POSITION_STATUS;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
            /* Retrieve the current player session. */
            for(i = 0; i < MAX_HTTP_PLAYER_SESSIONS; i++)
            {
                if(TRUE == g_http_player.http_player_session[i].session_object.in_use)
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HTTP_PLYR_CONN_Notify_position", "g_http_player.http_player_session[i].content_format.format = %d",  g_http_player.http_player_session[i].content_format.format));
                    if(g_http_player.http_player_session[i].content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HTTP_PLYR_CONN_Notify_position", "g_http_player.http_player_session[i].avcu_session_info.sessionHandle = %d", g_http_player.http_player_session[i].avcu_session_info.sessionHandle));
                        //Thumbnail scrubbing is required for full screen view VOD/Restart session.
                        if (g_http_player.http_player_session[i].avcu_session_info.isThumbnailScrubbingActive)
                        {
                            if(g_http_player.http_player_session[i].avcu_session_info.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
                            {
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HTTP_PLYR_CONN_Notify_position", "Notifying position change to TNL"));

                                tnl_status = TNL_API_NotifyPositionChange(g_http_player.http_player_session[i].avcu_session_info.sessionHandle, session_object->position_in_msec);
                                if(TNL_API_STATUS_OK != tnl_status)
                                {
                                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"HTTP_PLYR_CONN_Notify_position", "TNL_API_NotifyPositionChange() failed status = 0x%x", status));
                                }

                                /* Only one http session is supported in the stack now; So, breaking the for loop after finding the first DASH playback session.
                                If multiple DASH sessions are supported in future, handle it. */
                                break;
                            }
                        }
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HTTP_PLYR_CONN_Notify_position", "HTTP PLAY, but content_format.format is not DASH"));
                    }
                }
            }
#endif
            }
            else
            {
                event = SVM_EV_GET_POSITION_STATUS;
            }
            status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, event, (STATUS)event_info->event_status);
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_position", "HTTP Player Session Not found"));
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_position", "pos = %d",position));

    return status;
}
static XSTATUS HTTP_PLYR_CONN_Notify_duration(XULONG xconn,XDURATION duration,XULONG ev_status)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;
    HTTP_PLAYER_SESSION *http_session_object = NULL;

    ev_status=ev_status; /* To supress PC_LINT*/

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

    if(OK == status)
    {
        http_session_object = (HTTP_PLAYER_SESSION *)session_object;

        http_session_object->content_duration.duration = (ULONG)duration; /* Is it ok to update duration here in svm context ? its done for position as well */

    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_duration",
                      "duration = %d status = %d xconn = %d ",duration,status,xconn));

    return status;
}

static XSTATUS HTTP_PLYR_CONN_Notify_VideoProfileChange(XULONG xconn,XULONG horizontal_res, XULONG vertical_res, XULONG bitrate, BOOLEAN is_interlaced)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    ULONG event = 0;

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

    if(OK == status)
    {
        http_session_object = (HTTP_PLAYER_SESSION *)session_object;

        event = SVM_EV_NW_PB_VIDEO_PROFILE_CHANGED;
        /* Is it ok to update video profile here in svm context ? its done for position as well */
        http_session_object->current_video_profile.horizontal_resolution = (uint32_t) horizontal_res;
        http_session_object->current_video_profile.vertical_resolution = (uint32_t) vertical_res;
        http_session_object->current_video_profile.bitrate_Bps = (uint64_t) bitrate;
        http_session_object->current_video_profile.interlaced = is_interlaced;;
        status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, event, OK);
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_VideoProfileChange", "HTTP Player Session Not found"));
    }

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_VideoProfileChange",
                      "xconn = %lu, horizontal_res = %lu, vertical_res = %lu, bitrate = %lu, scan_type is interlaced = %u ", xconn, horizontal_res, vertical_res, bitrate, is_interlaced));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HTTP_PLYR_CONN_Notify_GenericEventHandler
 *  Description   : Call the notification function whenever there is request to
 *                  any new event (i.e. playback_bandwidth_change etc.).
 *  Parameters    : xconn : xconnection
 *                  event_payload_info : event payload information
 *  Changes       : None
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
static XSTATUS HTTP_PLYR_CONN_Notify_GenericEventHandler(XULONG xconn, void *event_payload_info)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    ULONG event = 0;
    SVM_PL_PLAYER_PAYLOAD_INFO *ev_payload = (SVM_PL_PLAYER_PAYLOAD_INFO *)event_payload_info;

    if(ev_payload != NULL)
    {
        status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

        if(OK == status)
        {
            http_session_object = (HTTP_PLAYER_SESSION *)session_object;

            event = ev_payload->event_type;
            switch(event)
            {
                case SVM_EV_NW_PB_OBSERVED_BANDWIDTH_CHANGED:
                    http_session_object->current_plbk_obs_bandwidth.observed_bitrate_Bps = (uint32_t)ev_payload->svm_event_payload.plbk_bandwidth_chng_info.observed_bitrate;
                    status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, event, OK);
                    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_GenericEventHandler",
                                      "xconn = %lu, plbk_bandwidth = %u ", xconn, ev_payload->svm_event_payload.plbk_bandwidth_chng_info.observed_bitrate));
                    break;

                default:
                    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_GenericEventHandler", "Invalid Event."));
                    break;
            }
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "HTTP_PLYR_CONN_Notify_GenericEventHandler", "HTTP Player Session Not found"));
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           " HTTP_PLYR_CONN_Notify_GenericEventHandler", "Event Payload is NULL!!!"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerCreate
 *  Description   : This function creates a HTTP Streaming Player.
 *
 *  Parameters    : Input : ULONG handle - player handle
 *
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS HttpPlayerCreate(PLAYER_CLASS *player_object, ULONG player_handle)
{
    UBYTE i = 0, index = 0;
    STATUS status = NOT_OK;

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerCreate()", " START "));

    if( OK == PlayerGetInterfaceStatus())
    {
        /* Validate the player object passed */
        if( player_object == (PLAYER_CLASS *)&g_http_player )
        {
            g_http_player.player.player_handle = player_handle;
            g_http_player.player.cbFunc = NULL;

            for(i = 0; i < MAX_HTTP_PLAYER_SESSIONS; i++)
            {
                g_http_player.http_player_session[i].session_object.in_use = FALSE;
            }

            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerCreate()", " Player created Successfully!!!"));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerCreate() "," ERROR !! Invalid Player Object"));
        }
    }
    else
    {
       status = IP_CONNECTIVITY_LOST;
       PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerCreate()"," ERROR !! IP_CONNECTIVITY_LOST"));
    }

    PLAYER_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HttpPlayerCreate()", " STATUS = %d ", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerAcquireSessionObject
 *  Description   : Acquires a session object and returns the session handle.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                  Output : ULONG *handle
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS HttpPlayerAcquireSessionObject(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    ULONG i = 0;

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerAcquireSessionObject()", " START "));

    if(player_object == (PLAYER_CLASS *)&g_http_player)
    {
        for(; i < MAX_HTTP_PLAYER_SESSIONS; i++)
        {
            if(FALSE == g_http_player.http_player_session[i].session_object.in_use)
            {
                *session_handle = i + 1;

                *session_object = (PLAYER_SESSION_CLASS *)&g_http_player.http_player_session[i];

                (*session_object)->session_handle = *session_handle;
                player_object->player_sessions_in_use += 1;
                (*session_object)->in_use = TRUE;
                (*session_object)->position_in_msec = 0;

                /*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
                ((HTTP_PLAYER_SESSION *) (*session_object))->bitrate.bitrate_Bps         = HTTP_PLAYER_DEFAULT_AVG_BITRATE; /* Default Value */
#ifndef ENABLE_NONTS_STREAMING
                ((HTTP_PLAYER_SESSION *) (*session_object))->content_format.format       = CONTENT_FORMAT_TYPE_MPEG2_TS;    /* Default Value */
#endif
#ifdef ENABLE_MPEG_DASH
                ((HTTP_PLAYER_SESSION *) (*session_object))->avcu_session_info.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
                ((HTTP_PLAYER_SESSION *) (*session_object))->avcu_session_info.url           = SYSTEMLOCATOR_ILLEGAL_HANDLE;
#endif /*ENABLE_MPEG_DASH*/
                ((HTTP_PLAYER_SESSION *) (*session_object))->http_timeout.timeout        = HTTP_PLAYER_DEFAULT_HTTP_NO_RESPONSE_TIMEOUT; /* Default Value */
                ((HTTP_PLAYER_SESSION *) (*session_object))->destroy_in_progress         = FALSE;
                ((HTTP_PLAYER_SESSION *) (*session_object))->last_viewed_position.position_tag = NULL;
                ((HTTP_PLAYER_SESSION *) (*session_object))->last_viewed_position.length = 0;
                ((HTTP_PLAYER_SESSION *) (*session_object))->content_duration.duration = 0;
                ((HTTP_PLAYER_SESSION *) (*session_object))->session_object.speed_numerator = 1;
                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerAcquireSessionObject() "," ERROR !! Invalid Player Object"));
    }

    PLAYER_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HttpPlayerAcquireSessionObject()", " STATUS = %d ", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerReleaseSessionObject
 *  Description   : Releases the session object for further use.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - If player session not found.
 *
 ******************************************************************************/
static STATUS HttpPlayerReleaseSessionObject(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerReleaseSessionObject()", " START "));

    if(player_object == (PLAYER_CLASS *)&g_http_player)
    {
        if(TRUE == session_object->in_use)
        {
            session_object->in_use = FALSE;
            session_object->session_handle = 0;
            player_object->player_sessions_in_use -= 1;
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerReleaseSessionObject","Success"));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerReleaseSessionObject()"," ERROR !! Session Object not in use "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerReleaseSessionObject()"," ERROR !! Invalid Player Object"));
    }

    PLAYER_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "HttpPlayerReleaseSessionObject()", " STATUS = %d ", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerGetSessionObject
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
static STATUS HttpPlayerGetSessionObject(PLAYER_CLASS *player_object,
                                            ULONG session_handle,
                                            PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    ULONG i = 0;

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerGetSessionObject()", " START "));

    if(player_object == (PLAYER_CLASS *)&g_http_player)
    {
        for(; i < MAX_HTTP_PLAYER_SESSIONS; i++)
        {
            if(session_handle == g_http_player.http_player_session[i].session_object.session_handle)
            {
                *session_object = (PLAYER_SESSION_CLASS *)&g_http_player.http_player_session[i];
                status = OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerGetSessionObject", " Success"));
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerGetSessionObject() " ," ERROR !! Invalid Player Object"));
    }

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerGetSessionObject()", " STATUS = %d ", status));

    return status;

}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerSetSessionParams
 *  Description   : Set the session params for HTTP Streaming Player.
 *
 *  Parameters    : Input  :PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *                          PLAYER_PARAMETER_TYPE parameter_type
 *                          PLAYER_PARAMETER *parameter
 *
 *  Changes       :
 *  Returns       :  OK - Success.
 *                      NOT_OK - Failure.
 *                      ILLEGAL_PARAMETER
 ******************************************************************************/

static STATUS HttpPlayerSetSessionParams(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object,
                                     PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter_info)
{
    STATUS status = NOT_OK;
    UBYTE *param_ptr = NULL;
#if defined(ENABLE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    SYSTEM_STATUS   sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;
    AVCU_CDM_API_SERVICE_CERT_INFO serviceCertificateInfo = {0}; 
#endif
    uint32_t header_count = 0;
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "START"));

        switch(parameter_type)
        {

        case PLAYER_PARAM_TYPE_AVG_STREAM_BITRATE_BPS:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()"," PLAYER_PARAM_TYPE_AVG_STREAM_BITRATE_BPS=%d",parameter_info->content_bitrate.bitrate_Bps));
                if(parameter_info->content_bitrate.bitrate_Bps > 0)
                {
                    ((HTTP_PLAYER_SESSION *)session_object)->bitrate.bitrate_Bps = parameter_info->content_bitrate.bitrate_Bps;
                    status = OK;
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAM_TYPE_AVG_STREAM_BITRATE_BPS  Set to default value"));
                    status = ILLEGAL_PARAMETER;
                }

                break;

        case PLAYER_PARAM_TYPE_CONTENT_DURATION:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()"," PLAYER_PARAM_TYPE_CONTENT_DURATION=%d",parameter_info->content_duration.duration));
                if(parameter_info->content_duration.duration > 0)
                {
                    ((HTTP_PLAYER_SESSION *)session_object)->content_duration.duration = parameter_info->content_duration.duration;
                    status = OK;
                }
                else
                {
                    status = ILLEGAL_PARAMETER;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAM_TYPE_CONTENT_DURATION  Invaid value"));
                }
                break;

            case PLAYER_PARAM_TYPE_CONTENT_SIZE:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()"," PLAYER_PARAM_TYPE_CONTENT_SIZE=%s",parameter_info->content_size.size));
                if(parameter_info->content_size.size_length > 0)
                {
                    if(parameter_info->content_size.size != NULL)
                    {
                        if(OK == CMIMemoryRequest(&g_http_plyr_session_info_ex.content_size, NO_DISCARD, parameter_info->content_size.size_length))
                        {
                            if(CMIMemoryLock(g_http_plyr_session_info_ex.content_size, (void *)&param_ptr) == OK)
                            {
                                memset(param_ptr,'\0',parameter_info->content_size.size_length);
                                memcpy(param_ptr, (UBYTE*)parameter_info->content_size.size, parameter_info->content_size.size_length);
                                CMIMemoryUnlock(g_http_plyr_session_info_ex.content_size);
                                ((HTTP_PLAYER_SESSION *)session_object)->content_size.size_length = parameter_info->content_size.size_length;
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","Content Size Length = %d ", ((HTTP_PLAYER_SESSION *)session_object)->content_size.size_length));
                                status = OK;
                            }
                            else
                            {
                                 status = NOT_OK;
                                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","Content Size MEMORY LOCK  failure"));
                            }
                        }
                        else
                        {
                            status = NOT_OK;
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","Content Size MEMORY Request failure"));
                        }

                    }
                    else
                    {
                        status = ILLEGAL_PARAMETER;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAM_TYPE_CONTENT_SIZE  Invaid parameter"));
                    }
                }
                else
                {
                    status = ILLEGAL_PARAMETER;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAM_TYPE_CONTENT_SIZE  Invaid value"));
                }

                break;

        case PLAYER_PARAM_TYPE_CONTENT_FORMAT:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()"," PLAYER_PARAM_TYPE_CONTENT_FORMAT=%d",parameter_info->content_format.format));
                if(parameter_info->content_format.format != CONTENT_FORMAT_TYPE_UNKNOWN)
                {
                    ((HTTP_PLAYER_SESSION *)session_object)->content_format.format = parameter_info->content_format.format;
                    status = OK;
                }
                else
                {
                    status = ILLEGAL_PARAMETER;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAM_TYPE_CONTENT_FORMAT  Invaid Content Format"));
                }
                break;

        case PLAYER_PARAM_TYPE_HTTP_NO_RESPONSE_TIMEOUT:
                /*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()",
                " PLAYER_PARAM_TYPE_HTTP_NO_RESPONSE_TIMEOUT=%ld",parameter_info->http_timeout.timeout));

                if(parameter_info->http_timeout.timeout > 0)
                {
                    ((HTTP_PLAYER_SESSION *)session_object)->http_timeout.timeout = parameter_info->http_timeout.timeout;
                    status = OK;
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAM_TYPE_HTTP_NO_RESPONSE_TIMEOUT  Set to default value"));
                    status = ILLEGAL_PARAMETER;
                }

                break;

        case PLAYER_PARAMETER_START_FROM_BYTE_POSITION :
                /*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
                if(parameter_info->last_viewed_position.length > 0)
                {
                    if(parameter_info->last_viewed_position.position != NULL)
                    {
                        if(OK == CMIMemoryRequest(&(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag),
                                 NO_DISCARD, parameter_info->last_viewed_position.length+SPACE_FOR_TERMINATING_NULL_CHAR))
                        {
                            if(CMIMemoryLock(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag,
                                             (void *)&param_ptr) == OK)
                            {
                                memset(param_ptr,'\0',parameter_info->last_viewed_position.length+SPACE_FOR_TERMINATING_NULL_CHAR);

                                memcpy(param_ptr, (UBYTE*)parameter_info->last_viewed_position.position,
                                        parameter_info->last_viewed_position.length);

                                if(CMIMemoryUnlock(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag) != OK)
                                {
                                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                               "HttpPlayerSetSessionParams","CMIMemoryUnLock Failed !!"));
                                }

                                ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.length =
                                    parameter_info->last_viewed_position.length;

                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            " HttpPlayerSetSessionParams()",
                                            "Position String Length = %d ",
                                           ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.length));

                                status = OK;
                            }
                            else
                            {
                                 if(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag != NULL)
                                 {
                                     CMIMemoryRelease(&(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag));
                                     ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag = NULL;
                                     ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.length = 0;
                                 }

                                 status = NOT_OK;
                                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                            " HttpPlayerSetSessionParams()",
                                            "last viewed positon MEMORY LOCK  failure"));
                            }
                        }
                        else
                        {
                            status = NOT_OK;
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                        " HttpPlayerSetSessionParams()",
                                        "last viewed positon MEMORY Request failure"));
                        }

                    }
                    else
                    {
                        status = ILLEGAL_PARAMETER;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    " HttpPlayerSetSessionParams()",
                                    "PLAYER_PARAMETER_START_FROM_BYTE_POSITION   Invaid parameter"));
                    }
                }
                else
                {
                    status = ILLEGAL_PARAMETER;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                " HttpPlayerSetSessionParams()",
                                "PLAYER_PARAMETER_START_FROM_BYTE_POSITION   Invaid value"));
                }

                break;
#if defined(ENABLE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
        case PLAYER_PARAMETER_TYPE_SERVICE_CERTIFICATE_RESPONSE:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "PLAYER_PARAMETER_TYPE_SERVICE_CERTIFICATE_RESPONSE httpStatus [%d]",parameter_info->dash_wv_service_cert_response.httpStatus));
            serviceCertificateInfo.serviceCertificateData.pData = parameter_info->dash_wv_service_cert_response.response_data;
            serviceCertificateInfo.serviceCertificateData.size= parameter_info->dash_wv_service_cert_response.response_length;
            sysloc_status = AVCU_CDM_API_UpdateServiceCert(
                                      ((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_session_handle,
                                      ((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_decrypter_handle,
                                      &serviceCertificateInfo,
                                      (uint32_t)parameter_info->dash_wv_service_cert_response.httpStatus);
            if(AVCU_CDM_API_STATUS_OK == sysloc_status)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","AVCU_CDM_API_UpdateServiceCert success"));
                status = OK;
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","AVCU_CDM_API_UpdateServiceCert failed"));
            }
        break;
        case PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE KeyDownloadResponseData length= %d", parameter_info->clearkey_key_response.response_length));
            sysloc_status = AVCU_CDM_API_MediaKeyUpdate(
                                                        ((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_decrypter_handle,
                                                         (void*)&session_object->xconn,
                                                          HttpPlayer_CDM_EventCallback,
                                                          parameter_info->clearkey_key_response.response_data,
                                                          parameter_info->clearkey_key_response.response_length);
            if(AVCU_CDM_API_STATUS_OK == sysloc_status)
            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()()","PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE - AVCU_CDM_API_MediaKeyUpdate success"));
               /* License updated for Clearkey */
               ((HTTP_PLAYER_SESSION *)(session_object))->drm_license_update_pending = FALSE;
            }
            else
            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()()","PLAYER_PARAMETER_TYPE_KEY_DOWNLOAD_RESPONSE - AVCU_CDM_API_MediaKeyUpdate failed"));
            }
            break;

        case PLAYER_PARAMETER_TYPE_PROVISION_REPONSE:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "PLAYER_PARAMETER_TYPE_PROVISION_REPONSE provisionResponseData length= %d", parameter_info->dash_wv_prov_response.response_length));
            sysloc_status = AVCU_CDM_API_ProvisionResponseUpdate(
                                                        ((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_decrypter_handle,
                                                         (void*)&session_object->xconn,
                                                          HttpPlayer_CDM_EventCallback,
                                                          parameter_info->dash_wv_prov_response.response_data,
                                                          parameter_info->dash_wv_prov_response.response_length);
            if(AVCU_CDM_API_STATUS_OK == sysloc_status)
            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()()","AVCU_CDM_API_ProvisionResponseUpdate success"));
            }
            else
            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()()","AVCU_CDM_API_ProvisionResponseUpdate failed"));
            }
            break;

        case PLAYER_PARAMETER_TYPE_LICENSE_REPONSE:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "PLAYER_PARAMETER_TYPE_LICENSE_REPONSE license data length= %d",parameter_info->dash_wv_license_response.response_length));
            sysloc_status = AVCU_CDM_API_MediaKeyUpdate(
                                                        ((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_decrypter_handle,
                                                         (void*)&session_object->xconn,
                                                          HttpPlayer_CDM_EventCallback,
                                                          parameter_info->dash_wv_license_response.response_data,
                                                          parameter_info->dash_wv_license_response.response_length);
            if(AVCU_CDM_API_STATUS_OK == sysloc_status)
            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","AVCU_CDM_API_MediaKeyUpdate success"));
               status = OK;
               /* License updated for Widevine */
               ((HTTP_PLAYER_SESSION *)(session_object))->drm_license_update_pending = FALSE;
            }
            else
            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","AVCU_CDM_API_MediaKeyUpdate failed"));
            }
        break;
#endif

        case PLAYER_PARAMETER_TYPE_TP_PLAY_RESPONSE:
             PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "PLAYER_PARAMETER_TYPE_TP_PLAY_RESPONSE num_of_header_info %d",parameter_info->play_header_response_params.num_of_header_info));

             ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info = (HTTP_PLAYER_PLAY_HEADER_INFO*) APIMalloc((parameter_info->play_header_response_params.num_of_header_info) * sizeof(HTTP_PLAYER_PLAY_HEADER_INFO));
             if(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info != NULL)
             {
                 ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.num_of_header_info = parameter_info->play_header_response_params.num_of_header_info;
                 for(header_count = 0; header_count < parameter_info->play_header_response_params.num_of_header_info; header_count++)
                 {
                    ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header = (char*) APIMalloc((parameter_info->play_header_response_params.http_header_info[header_count].http_header_len + 1) * sizeof(char));
                    if(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header != NULL)
                    {
                         ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].http_header_len = parameter_info->play_header_response_params.http_header_info[header_count].http_header_len;
                         memset(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header,0,(parameter_info->play_header_response_params.http_header_info[header_count].http_header_len + 1));
                         strncpy(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header,(parameter_info->play_header_response_params.http_header_info[header_count].http_header),parameter_info->play_header_response_params.http_header_info[header_count].http_header_len);
                         status = OK;
                     }
                     else
                     {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAMETER_TYPE_TP_PLAY_RESPONSE header malloc  failed"));
                        status = ILLEGAL_PARAMETER;
                     }
                 }
                 if(status == ILLEGAL_PARAMETER)
                 {
                    for(header_count = 0; header_count < parameter_info->play_header_response_params.num_of_header_info; header_count++)
                    {
                        if(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header != NULL)
                        {
                            APIFree(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header);
                            ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[header_count].header = NULL;
                        }
                    }
                    APIFree(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info);
                    ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info = NULL;
                    ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.num_of_header_info = 0;
                 }
             }
             else
             {
                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams()","PLAYER_PARAMETER_TYPE_TP_PLAY_RESPONSE header_info malloc  failed"));
                 status = ILLEGAL_PARAMETER;
             }
             break;

        default:
                status = ILLEGAL_FEATURE;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "Invalid Parameter type"));
                break;
        }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSetSessionParams() ", "STATUS = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerSessionCreateAndStart
 *  Description   : Session cstarting handler for HTTP Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS HttpPlayerSessionCreateAndStart (PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    PL_PLAYER_SESSION_CREATE_SUCCESS pl_success;

    /* In HTTP Player no session setup is required so this function doesn't do anything other than posting SUCCESS to APP */
    /* Update Stream Status and Session Error */
    session_object->stream_status = STREAM_NOT_STARTED;
    session_object->player_error = OK;
    PL_GENERIC_EVENT_PAYLOAD pl_payload;

    /* Post success to application */
    memset(&pl_success, 0, sizeof(pl_success));
    pl_success.player_handle = player_object->player_handle;
    pl_success.session_handle = session_object->session_handle;
    pl_payload.httpplyr_session_create_success = pl_success;
    PLAYER_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE, " HttpPlayerSessionCreateAndStart "," SESSION CREATION SUCCESS "));
    if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
    {
        g_http_player.player.cbFunc((ULONG)EV_PLAYER_SESSION_CREATE_SUCCESS, &pl_payload);
    }
    else
    {
        OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_CREATE_SUCCESS);
    }
    return OK;
}

#ifdef ENABLE_MPEG_DASH
#ifdef ENABLE_THUMBNAIL_SCRUBBING
/*******************************************************************************
 *
 *  Function Name : FreeTnlIframeSegmentInfo
 *  Description   : This function is to free TNL_IFRAME_INFO.
 *
 *  Parameters    : Input  : TNL_IFRAME_INFO *iframeInfo
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void FreeTnlIframeSegmentInfo(TNL_IFRAME_INFO *iframeInfo)
{
    uint32_t i = 0;

    if(NULL != iframeInfo)
    {
        if(NULL != iframeInfo->iframeSegmentList)
        {
            TNL_API_FreeMemory(iframeInfo->iframeSegmentList);
            iframeInfo->iframeSegmentList = NULL;
        }

        if(NULL != iframeInfo->iframeSegmentInitList)
        {
            for(i = 0; i < iframeInfo->iframeSegmentInitCount; i++)
            {
                if(NULL != iframeInfo->iframeSegmentInitList[i].uri)
                {
                    TNL_API_FreeMemory(iframeInfo->iframeSegmentInitList[i].uri);
                    iframeInfo->iframeSegmentInitList[i].uri = NULL;
                }
            }

            TNL_API_FreeMemory(iframeInfo->iframeSegmentInitList);
            iframeInfo->iframeSegmentInitList = NULL;
        }

    }

}

/*******************************************************************************
 *
 *  Function Name : FillTnlIframeSegmentInfoAndNonTsIframeData
 *  Description   : This function copies iframe segment range information from AVCU to
                    TNL_IFRAME_INFO and PLAYER_IFRAME_INFO structures.
 *
 *  Parameters    : Input  : AVCU_API_IFRAME_INFO *avcuIframeInfo
 *                           TNL_IFRAME_INFO *iframeInfo
 *                           PLAYER_IFRAME_INFO *playerIframeInfo
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS FillTnlIframeSegmentInfoAndNonTsIframeData(AVCU_API_IFRAME_INFO *avcuIframeInfo, TNL_IFRAME_INFO *iframeInfo, PLAYER_IFRAME_INFO *playerIframeInfo)
{
    uint32_t i = 0;
    STATUS status = OK;

    if( (NULL != avcuIframeInfo) && (avcuIframeInfo->iframeSegmentListCount > 0) && (avcuIframeInfo->iframeSegmentList != NULL) &&(avcuIframeInfo->iframeSegmentInitCount > 0) && (avcuIframeInfo->iframeSegmentInitList != NULL) && (NULL != iframeInfo) && (NULL != playerIframeInfo) )
    {
        iframeInfo->iframeSegmentList = (TNL_SEGMENT_INFO *)TNL_API_RequestMemory(avcuIframeInfo->iframeSegmentListCount * sizeof(TNL_SEGMENT_INFO) );
        if(NULL != iframeInfo->iframeSegmentList)
        {
            playerIframeInfo->availableIframeCount = iframeInfo->iframeSegmentListCount = (uint32_t) avcuIframeInfo->iframeSegmentListCount;

            memset(iframeInfo->iframeSegmentList, 0, (avcuIframeInfo->iframeSegmentListCount * sizeof(TNL_SEGMENT_INFO)));

            for(i = 0; i < avcuIframeInfo->iframeSegmentListCount; i++)
            {
                /* Copy .targetOffset, .segmentId, and .timeUntilSegment */
                iframeInfo->iframeSegmentList[i].targetOffset = (uint64_t) avcuIframeInfo->iframeSegmentList[i].targetOffset;
                iframeInfo->iframeSegmentList[i].segmentId = (uint64_t) avcuIframeInfo->iframeSegmentList[i].segmentId;
                iframeInfo->iframeSegmentList[i].timeUntilSegment = (uint64_t) avcuIframeInfo->iframeSegmentList[i].timeUntilSegment;
            } /* End of for loop */

            /* Copy iframe segment init list. */
            iframeInfo->iframeSegmentInitList = (TNL_SEGMENT_INIT_INFO *)TNL_API_RequestMemory(avcuIframeInfo->iframeSegmentInitCount * sizeof(TNL_SEGMENT_INIT_INFO) );

            /* Allocate NonTs iframe segment init list.*/
            playerIframeInfo->iframeInitList = (PLAYER_IFRAME_INITLIST *)RequestNonTsPlayerMemory(avcuIframeInfo->iframeSegmentInitCount * sizeof(PLAYER_IFRAME_INITLIST));
            if((NULL != iframeInfo->iframeSegmentInitList) && (NULL != playerIframeInfo->iframeInitList))
            {
                playerIframeInfo->iframeInitListCount = iframeInfo->iframeSegmentInitCount = (uint32_t) avcuIframeInfo->iframeSegmentInitCount;

                memset(iframeInfo->iframeSegmentInitList, 0, (iframeInfo->iframeSegmentInitCount * sizeof(TNL_SEGMENT_INIT_INFO)));
                memset(playerIframeInfo->iframeInitList, 0, (playerIframeInfo->iframeInitListCount * sizeof(PLAYER_IFRAME_INITLIST)));

                for(i = 0; i < iframeInfo->iframeSegmentInitCount; i++)
                {
                    iframeInfo->iframeSegmentInitList[i].segmentListStartIndex = (uint32_t) avcuIframeInfo->iframeSegmentInitList[i].segmentListStartIndex;
                    iframeInfo->iframeSegmentInitList[i].segmentListCount = (uint32_t) avcuIframeInfo->iframeSegmentInitList[i].segmentListCount;
                    iframeInfo->iframeSegmentInitList[i].duration = (uint64_t) avcuIframeInfo->iframeSegmentInitList[i].duration;

                    /* Copy player iframe segment init list. */
                    if(i != 0)
                    {
                        playerIframeInfo->iframeInitList[i].periodStartPos = playerIframeInfo->iframeInitList[i-1].periodEndPos;
                    }
                    playerIframeInfo->iframeInitList[i].periodEndPos = playerIframeInfo->iframeInitList[i].periodStartPos + avcuIframeInfo->iframeSegmentInitList[i].duration;
                    playerIframeInfo->iframeInitList[i].segmentCount = avcuIframeInfo->iframeSegmentInitList[i].segmentListCount;

                    if(NULL != avcuIframeInfo->iframeSegmentInitList[i].uri)
                    {
                        iframeInfo->iframeSegmentInitList[i].uri = (unsigned char *) TNL_API_RequestMemory(sizeof(unsigned char) * (avcuIframeInfo->iframeSegmentInitList[i].uriLength + 1) );
                        if(NULL != iframeInfo->iframeSegmentInitList[i].uri)
                        {
                            memcpy(iframeInfo->iframeSegmentInitList[i].uri, avcuIframeInfo->iframeSegmentInitList[i].uri, avcuIframeInfo->iframeSegmentInitList[i].uriLength);
                            iframeInfo->iframeSegmentInitList[i].uriLength = (uint32_t) avcuIframeInfo->iframeSegmentInitList[i].uriLength;
                            iframeInfo->iframeSegmentInitList[i].uri[iframeInfo->iframeSegmentInitList[i].uriLength] = '\0';

                            iframeInfo->iframeSegmentInitList[i].segmentId = (uint64_t) avcuIframeInfo->iframeSegmentInitList[i].segmentId;

                            /* Calculate the duration of all periods with iframe */
                            playerIframeInfo->totalIframeDuration += avcuIframeInfo->iframeSegmentInitList[i].duration;
                        }
                        else
                        {
                            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillTnlIframeSegmentInfoAndNonTsIframeData():", "Could not allocate memory for tnl init uri, i = %u", i ));
                            status = NOT_OK;
                            break;
                        }
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FillTnlIframeSegmentInfoAndNonTsIframeData():", "avcuIframeInfo->iframeSegmentInitList[i].uri is NULL. i = %u", i ));
                    }
                } /* End of for loop */
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillTnlIframeSegmentInfoAndNonTsIframeData():", "Could not allocate memory for iframeInfo->iframeSegmentInitList or playerIframeInfo->iframeInitList!"));
                status = NOT_OK;
            }

            /* If any memory error happend while copying the iframe segment range info, free the iframeinfo. */
            if(status != OK)
            {
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillTnlIframeSegmentInfoAndNonTsIframeData():", "freeing tnl iframeInfo and player iframeInfoInitList due to error while copying. i = %u", i ));
                FreeTnlIframeSegmentInfo(iframeInfo);
                FreeNonTsPlayerMemory(playerIframeInfo->iframeInitList);
                playerIframeInfo->iframeInitList = NULL;
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillTnlIframeSegmentInfoAndNonTsIframeData():", "Could not allocate memory for tnl iframeInfo->iframeSegmentList"));
            status = NOT_OK;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FillTnlIframeSegmentInfoAndNonTsIframeData()","ERROR!!! Input to the function - avcuIframeInfo is NULL OR iframeInfo is NULL OR playerIframeInfo is NULL OR avcuIframeInfo->iframeSegmentListCount <= 0 or avcuIframeInfo->iframeSegmentList is NULL. avcuIframeInfo->iframeSegmentListCount = %ui, avcuIframeInfo->iframeSegmentInitCount = %u", avcuIframeInfo->iframeSegmentListCount, avcuIframeInfo->iframeSegmentInitCount));
        status = NOT_OK;
    }

    return status;

}
#endif

/*******************************************************************************
 *
 *  Function Name : FreePlayerEventStream
 *  Description   : This function is to free PLAYER_EVENTSTREAM info.
 *
 *  Parameters    : Input  : PLAYER_EVENTSTREAM *eventStream
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void FreePlayerEventStream(PLAYER_EVENTSTREAM *eventstream)
{
    uint32_t i = 0, j = 0;

    if(NULL != eventstream)
    {
        if(NULL != eventstream->dateRangeInfo && eventstream->dateRangeCount > 0)
        {
            for(i = 0; i < eventstream->dateRangeCount; i++)
            {
                if(NULL != eventstream->dateRangeInfo[i].classId)
                {
                    FreeNonTsPlayerMemory(eventstream->dateRangeInfo[i].classId);
                    eventstream->dateRangeInfo[i].classId = NULL;
                }

                if(NULL != eventstream->dateRangeInfo[i].id)
                {
                    FreeNonTsPlayerMemory(eventstream->dateRangeInfo[i].id);
                    eventstream->dateRangeInfo[i].id = NULL;
                }

                if(NULL != eventstream->dateRangeInfo[i].classIdValue)
                {
                    FreeNonTsPlayerMemory(eventstream->dateRangeInfo[i].classIdValue);
                    eventstream->dateRangeInfo[i].classIdValue = NULL;
                }

                if(NULL != eventstream->dateRangeInfo[i].dateRangeParams)
                {
                    for(j = 0; j < (eventstream->dateRangeInfo[i].dateRangeParamsCount); j++)
                    {
                        if(NULL != eventstream->dateRangeInfo[i].dateRangeParams[j].attrId)
                        {
                            FreeNonTsPlayerMemory(eventstream->dateRangeInfo[i].dateRangeParams[j].attrId);
                            eventstream->dateRangeInfo[i].dateRangeParams[j].attrId = NULL;
                        }

                        if(NULL != eventstream->dateRangeInfo[i].dateRangeParams[j].attrValue)
                        {
                            FreeNonTsPlayerMemory(eventstream->dateRangeInfo[i].dateRangeParams[j].attrValue);
                            eventstream->dateRangeInfo[i].dateRangeParams[j].attrValue = NULL;
                        }
                    }

                    FreeNonTsPlayerMemory(eventstream->dateRangeInfo[i].dateRangeParams);
                    eventstream->dateRangeInfo[i].dateRangeParams = NULL;
                }
            }

            FreeNonTsPlayerMemory(eventstream->dateRangeInfo);
            eventstream->dateRangeInfo = NULL;
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : FreeNonTsPlayerMemory 
 *  Description   : This function is to free the memory allocated in HTTP NONTS plug-in.
 *
 *  Parameters    : Input  : void *mem_ptr
 *
 *  Changes       :
 *  Returns       : Memory Pointer - Success.
 *                  NULL - Failure.
 *
 ******************************************************************************/

static void FreeNonTsPlayerMemory(void *mem_ptr)
{
    PL_GENERIC_EVENT_PAYLOAD pl_payload;

    pl_payload.httpplyr_mem_info.player_handle = g_http_player.player.player_handle;
    pl_payload.httpplyr_mem_info.mem_ptr = mem_ptr;

    /* NULL check for cbFunc is done in caller. So no need of NULL check again. */
    g_http_player.player.cbFunc((ULONG)EV_PLAYER_FREE_MEM, &pl_payload);
}

/*******************************************************************************
 *
 *  Function Name : RequestNonTsPlayerMemory 
 *  Description   : This function is to request size bytes of memory from HTTP NONTS plug-in.
 *
 *  Parameters    : Input  : size_t size
 *
 *  Changes       :
 *  Returns       : Memory Pointer - Success.
 *                  NULL - Failure.
 *
 ******************************************************************************/

static void *RequestNonTsPlayerMemory(size_t size)
{
    PL_GENERIC_EVENT_PAYLOAD pl_payload;

    pl_payload.httpplyr_mem_info.player_handle = g_http_player.player.player_handle;
    pl_payload.httpplyr_mem_info.mem_ptr = NULL;
    pl_payload.httpplyr_mem_info.size = size;

    /* NULL check for cbFunc is done in caller. So no need of NULL check again. */
    g_http_player.player.cbFunc((ULONG)EV_PLAYER_ALLOC_MEM, &pl_payload);

    return pl_payload.httpplyr_mem_info.mem_ptr;
}
/*******************************************************************************
 *
 *  Function Name : FillPlayerEventStream 
 *  Description   : This function copies event stream information from AVCU to
                    PLAYER_EVENTSTREAM structure.
 *
 *  Parameters    : Input  : AVCU_API_EVENTSTREAM_INFO *avcuAdEventStreamInfo
 *                           PLAYER_EVENTSTREAM *eventStream
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS FillPlayerEventStream(AVCU_API_EVENTSTREAM_INFO *avcuAdEventStreamInfo, PLAYER_EVENTSTREAM *eventStream)
{
    uint32_t i = 0;
    uint32_t j = 0;
    STATUS status = OK;

    if( (NULL != avcuAdEventStreamInfo) && (NULL != eventStream) && (avcuAdEventStreamInfo->dateRangeCount > 0))
    {
        memset(eventStream, 0, sizeof(PLAYER_EVENTSTREAM));

        eventStream->dateRangeInfo = (PLAYER_DATE_RANGE_INFO *) RequestNonTsPlayerMemory(avcuAdEventStreamInfo->dateRangeCount * sizeof(PLAYER_DATE_RANGE_INFO) );
        if(NULL != eventStream->dateRangeInfo)
        {
            memset(eventStream->dateRangeInfo, 0, avcuAdEventStreamInfo->dateRangeCount * sizeof(PLAYER_DATE_RANGE_INFO) );

            eventStream->dateRangeCount = (uint32_t) avcuAdEventStreamInfo->dateRangeCount;
            eventStream->segmentStartTime = (uint64_t) avcuAdEventStreamInfo->segmentStartTime;

            for(i = 0; i < avcuAdEventStreamInfo->dateRangeCount; i++)
            {
                /* Copy classId */
                if( (avcuAdEventStreamInfo->dateRangeInfo[i].classIdLength > 0) && (NULL != avcuAdEventStreamInfo->dateRangeInfo[i].classId) )
                {
                    eventStream->dateRangeInfo[i].classId = (unsigned char *)RequestNonTsPlayerMemory(sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].classIdLength + 1 );
                    if(NULL != eventStream->dateRangeInfo[i].classId)
                    {
                        memset(eventStream->dateRangeInfo[i].classId, 0, (sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].classIdLength + 1));
                        memcpy(eventStream->dateRangeInfo[i].classId, avcuAdEventStreamInfo->dateRangeInfo[i].classId, (sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].classIdLength) );
                        eventStream->dateRangeInfo[i].classIdLength = (uint32_t) avcuAdEventStreamInfo->dateRangeInfo[i].classIdLength;
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillPlayerEventStream():", "Could not allocate memory for eventStream->dateRangeInfo[i].classId. i = %u", i));
                        status = NOT_OK;
                        break;
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FillPlayerEventStream():", "avcuAdEventStreamInfo->dateRangeInfo[i].classIdLength <= 0 OR avcuAdEventStreamInfo->dateRangeInfo[i].classId is NULL. i = %u", i));
                }

                /* Copy id */
                if( (avcuAdEventStreamInfo->dateRangeInfo[i].idLength > 0) && (NULL != avcuAdEventStreamInfo->dateRangeInfo[i].id) )
                {
                    eventStream->dateRangeInfo[i].id = (unsigned char *)RequestNonTsPlayerMemory(sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].idLength + 1);
                    if(NULL != eventStream->dateRangeInfo[i].id)
                    {
                        memset(eventStream->dateRangeInfo[i].id, 0, (sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].idLength + 1) );
                        memcpy(eventStream->dateRangeInfo[i].id, avcuAdEventStreamInfo->dateRangeInfo[i].id, (sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].idLength) );
                        eventStream->dateRangeInfo[i].idLength = (uint32_t) avcuAdEventStreamInfo->dateRangeInfo[i].idLength;
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillPlayerEventStream():", "Could not allocate memory for eventStream->dateRangeInfo[i].id. i = %u", i));
                        status = NOT_OK;
                        break;
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FillPlayerEventStream():", "avcuAdEventStreamInfo->dateRangeInfo[i].idLength <= 0 OR avcuAdEventStreamInfo->dateRangeInfo[i].id is NULL. i = %u", i));
                }

                /* Copy classIdValue */
                if( (avcuAdEventStreamInfo->dateRangeInfo[i].classIdValueLength > 0) && (NULL != avcuAdEventStreamInfo->dateRangeInfo[i].classIdValue) )
                {
                    eventStream->dateRangeInfo[i].classIdValue = (unsigned char *)RequestNonTsPlayerMemory(sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].classIdValueLength + 1);
                    if(NULL != eventStream->dateRangeInfo[i].classIdValue)
                    {
                        memset(eventStream->dateRangeInfo[i].classIdValue, 0, (sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].classIdValueLength + 1) );
                        memcpy(eventStream->dateRangeInfo[i].classIdValue, avcuAdEventStreamInfo->dateRangeInfo[i].classIdValue, (sizeof(unsigned char) * avcuAdEventStreamInfo->dateRangeInfo[i].classIdValueLength) );
                        eventStream->dateRangeInfo[i].classIdValueLength = (uint32_t) avcuAdEventStreamInfo->dateRangeInfo[i].classIdValueLength;
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillPlayerEventStream():", "Could not allocate memory for eventStream->dateRangeInfo[i].classIdValue. i = %u", i));
                        status = NOT_OK;
                        break;
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FillPlayerEventStream():", "avcuAdEventStreamInfo->dateRangeInfo[i].idLength <= 0 OR avcuAdEventStreamInfo->dateRangeInfo[i].id is NULL. i = %u", i));
                }

                eventStream->dateRangeInfo[i].startOffset = (uint64_t) avcuAdEventStreamInfo->dateRangeInfo[i].startOffset;
                eventStream->dateRangeInfo[i].endOffset = (uint64_t) avcuAdEventStreamInfo->dateRangeInfo[i].endOffset;
                eventStream->dateRangeInfo[i].dateRangeParamsCount = (uint32_t) avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParamsCount;

                eventStream->dateRangeInfo[i].dateRangeParams = (PLAYER_DATE_RANGE_INSTANCE_PARAMS_INFO *)RequestNonTsPlayerMemory(eventStream->dateRangeInfo[i].dateRangeParamsCount * sizeof(PLAYER_DATE_RANGE_INSTANCE_PARAMS_INFO));
                if(NULL != eventStream->dateRangeInfo[i].dateRangeParams)
                {
                    memset(eventStream->dateRangeInfo[i].dateRangeParams, 0, (eventStream->dateRangeInfo[i].dateRangeParamsCount * sizeof(PLAYER_DATE_RANGE_INSTANCE_PARAMS_INFO)) );
                    /* Copy dateRangeParams */
                    for(j = 0; j < (eventStream->dateRangeInfo[i].dateRangeParamsCount); j++)
                    {
                        if( (avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength > 0) && (NULL != avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId) )
                        {
                            eventStream->dateRangeInfo[i].dateRangeParams[j].attrId = (unsigned char *)RequestNonTsPlayerMemory(avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength + 1 );
                            if(NULL != eventStream->dateRangeInfo[i].dateRangeParams[j].attrId)
                            {
                                memset(eventStream->dateRangeInfo[i].dateRangeParams[j].attrId, 0, avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength + 1);
                                memcpy(eventStream->dateRangeInfo[i].dateRangeParams[j].attrId, avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId, avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength);
                                eventStream->dateRangeInfo[i].dateRangeParams[j].attrIdLength = (uint32_t) avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength;
                            }
                            else
                            {
                                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillPlayerEventStream():", "Could not allocate memory for eventStream->dateRangeInfo[i].dateRangeParams[j].attrId. i = %u, j = %u", i, j));
                                status = NOT_OK;
                                break;
                            }
                        }
                        else
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FillPlayerEventStream():", "avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrIdLength <= 0 OR avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrId is NULL. i = %u, j = %u", i, j));
                        }

                        if( (avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength > 0) && (NULL != avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue) )
                        {
                            eventStream->dateRangeInfo[i].dateRangeParams[j].attrValue = (unsigned char *)RequestNonTsPlayerMemory(avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength + 1);
                            if(NULL != eventStream->dateRangeInfo[i].dateRangeParams[j].attrValue)
                            {
                                memset(eventStream->dateRangeInfo[i].dateRangeParams[j].attrValue, 0, avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength + 1);
                                memcpy(eventStream->dateRangeInfo[i].dateRangeParams[j].attrValue, avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue, avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength);
                                eventStream->dateRangeInfo[i].dateRangeParams[j].attrValueLength = (uint32_t) avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength;
                            }
                            else
                            {
                                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillPlayerEventStream():", "Could not allocate memory for eventStream->dateRangeInfo[i].dateRangeParams[j].attrValue. i = %u, j = %u", i, j));
                                status = NOT_OK;
                                break;
                            }
                        }
                        else
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "FillPlayerEventStream():", "avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValueLength <= 0 OR avcuAdEventStreamInfo->dateRangeInfo[i].dateRangeParams[j].attrValue is NULL. i = %u, j = %u", i, j));
                        }
                    } /* End of inner for loop */

                    /* If any error occured while processing the dateRangeParams, break the loop and return from the function. */
                    if(status == NOT_OK)
                    {
                        break;
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "FillPlayerEventStream():", "Could not allocate memory for dateRangeParams, i = %u", i));
                    status = NOT_OK;
                    break;
                }
            } /* End of outer for loop */

        } /* End of if(NULL != eventStream->dateRangeInfo) */
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " FillPlayerEventStream()","ERROR!!! unable to allocate memory for eventStream->dateRangeInfo"));
            status = NOT_OK;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FillPlayerEventStream()","ERROR!!! Input to the function - avcuAdEventStreamInfo is NULL OR eventStream is NULL OR avcuAdEventStreamInfo->dateRangeCount <= 0. avcuAdEventStreamInfo->dateRangeCount = %u", avcuAdEventStreamInfo->dateRangeCount));

        status = NOT_OK;
    }

    return status;
}

void HttpPlayer_AVCU_SessionEventCallback(uint32_t avcuSessionHandle,
                                                const void *userData,
                                                AVCU_API_SESSION_EVENT_TYPE eventType,
                                                const uint8_t *eventData,
                                                uint32_t eventDataLen)
{
    STATUS status = OK;
    XCONNECTION *xconn = NULL;
    PL_PLAYER_EVENTSTREAM pl_eventstream = {0};
    PL_PLAYER_ASSET_DETAILS pl_asset_details = {0};
    PL_GENERIC_EVENT_PAYLOAD pl_payload;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    PL_PLAYER_PLAY_FAILURE pl_failure = {0};
    AVCU_API_CORE_SELECTED_STREAM *p_selected_stream = NULL;
    PL_PLAYER_BUFFER_PROGRESS_METADATA pl_player_buffer_progress_metadata = {0};
#ifdef ENABLE_THUMBNAIL_SCRUBBING
    TNL_ASSET_INFO tnlAssetInfo = {0};
#endif


    if(eventType == AVCU_API_SESSION_EVENT_TYPE_SELECT_STREAM_INFO)
    {
        p_selected_stream = (AVCU_API_CORE_SELECTED_STREAM*)userData;
        xconn = (XCONNECTION*)(p_selected_stream->user_data);
    }
    else
    {
        xconn = (XCONNECTION*)userData;
    }

    status = PLAYER_FindSessionByXConnection(*xconn, &player_object, &session_object);

    if(status == OK)
    {
        http_session_object = (HTTP_PLAYER_SESSION *)session_object;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback() ", "eventType = %d, eventDataLen = %d player_object %d", eventType, eventDataLen, player_object));

        http_session_object->avcu_session_info.sessionHandle = avcuSessionHandle;

          switch(eventType) {
            case AVCU_API_SESSION_EVENT_TYPE_SELECT_STREAM_INFO:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()",
                                                "Received event:AVCU_API_SESSION_EVENT_TYPE_SELECT_STREAM_INFO"));
                if((g_http_player.player.player_handle == player_object->player_handle) )
                {
                    pl_eventstream.player_handle = player_object->player_handle;
                    /* Copy event stream data from AVCU structure to PLAYER structure */
                    status = SelectNewPeriodStreamIds(*xconn,(AVCU_API_STREAM_INFO *)eventData, p_selected_stream);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()",
                            "AVCU_API_SESSION_EVENT_TYPE_EVENTSTREAM_INFO: ERROR! player handle not matching OR cbFunc is NULL."));
                }

                break;

            case AVCU_API_SESSION_EVENT_TYPE_EVENTSTREAM_INFO:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()","Received event:AVCU_API_SESSION_EVENT_TYPE_EVENTSTREAM_INFO"));

                if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
                {
                    pl_eventstream.player_handle = player_object->player_handle;

                    /* Copy event stream data from AVCU structure to PLAYER structure */
                    status = FillPlayerEventStream((AVCU_API_EVENTSTREAM_INFO *)eventData, &(pl_eventstream.eventStream));
                    if(status == OK)
                    {
                        pl_payload.httpplyr_eventstream = pl_eventstream;

                        g_http_player.player.cbFunc((ULONG)EV_PLAYER_EVENTSTREAM_INFO, &pl_payload);
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()", "ERROR! Could not fill Player event stream data."));
                        FreePlayerEventStream(&(pl_eventstream.eventStream));
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()", "AVCU_API_SESSION_EVENT_TYPE_EVENTSTREAM_INFO: ERROR! player handle not matching OR cbFunc is NULL."));
                }
                break;

            case AVCU_API_SESSION_EVENT_TYPE_ABR_ASSET_INFO:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()","Received event:AVCU_API_SESSION_EVENT_TYPE_ABR_ASSET_INFO "));

                if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
                {
                    pl_asset_details.player_handle = player_object->player_handle;
                    /* AVCU_API_ABR_ASSET_TYPE in avcu_api.h and PLAYER_ASSET_TYPE in apiplay.h should have same values. */
                    pl_asset_details.assetDetails.assetType = ((AVCU_API_ASSET_INFO *)eventData)->abr.assetType;
                    pl_asset_details.assetDetails.assetDurationMs = ((AVCU_API_ASSET_INFO *)eventData)->abr.assetDurationMs;
                    pl_asset_details.assetDetails.trickModeAvailable = ((AVCU_API_ASSET_INFO *)eventData)->abr.trickModeAvailable;
#ifdef ENABLE_THUMBNAIL_SCRUBBING
                    //Thumbnail scrubbing is required for full screen view VOD/Restart session.
                    if (http_session_object->avcu_session_info.isThumbnailScrubbingActive)
                    {
                        tnlAssetInfo.avcuSessionHandle = avcuSessionHandle;

                        status = FillTnlIframeSegmentInfoAndNonTsIframeData(&(((AVCU_API_ASSET_INFO *)eventData)->abr.iframeInfo) , &(tnlAssetInfo.iframeInfo), &(pl_asset_details.assetDetails.plyrIframeInfo));
                        if(status == OK)
                        {
                            TNL_API_ABRAssetInfo(&tnlAssetInfo);
                        }
                        else
                        {
                            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()", "AVCU_API_SESSION_EVENT_TYPE_ABR_ASSET_INFO:ERROR! Error while filling tnl SegmentRangeInfo"));
                        }
                    }
#endif //ENABLE_THUMBNAIL_SCRUBBING
                    status = FillPlayerEventStream(&(((AVCU_API_ASSET_INFO *)eventData)->abr.eventStreamInfo) , &(pl_asset_details.assetDetails.eventStream));
                    pl_payload.httpplyr_asset_details = pl_asset_details;
                    g_http_player.player.cbFunc((ULONG)EV_PLAYER_ABR_ASSET_INFO, &pl_payload);
                    if(status != OK)
                    {
                        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()", "ERROR! Could not fill Player event stream data."));
                        FreePlayerEventStream( &(pl_asset_details.assetDetails.eventStream) );
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()", "ERROR! player handle not matching OR cbFunc is NULL."));
                }
                break;

            case AVCU_API_SESSION_EVENT_TYPE_PLAYBACK_PROGRESS_INFO:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()","Received event:AVCU_API_SESSION_EVENT_TYPE_PLAYBACK_PROGRESS_INFO "));

                if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
                {
                    pl_player_buffer_progress_metadata.player_handle = player_object->player_handle;
                    if(((AVCU_API_PLAYBACK_PROGRESS_METADATA *)eventData)->playback_progress_type == AVCU_API_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD)
                    {
                        pl_player_buffer_progress_metadata.playback_progress_metadata.playback_progress_type = PLAYER_PLAYBACK_PROGRESS_TYPE_SEGMENT_DOWNLOAD;
                        pl_player_buffer_progress_metadata.playback_progress_metadata.metadata_payload.segment_download_metadata.segment_type = ((AVCU_API_PLAYBACK_PROGRESS_METADATA *)eventData)->metadata_payload.segment_download_metadata.segment_type;
                        pl_player_buffer_progress_metadata.playback_progress_metadata.metadata_payload.segment_download_metadata.segment_download_in_percent = ((AVCU_API_PLAYBACK_PROGRESS_METADATA *)eventData)->metadata_payload.segment_download_metadata.segment_download_in_percent;
                    }
                    else if(((AVCU_API_PLAYBACK_PROGRESS_METADATA *)eventData)->playback_progress_type == AVCU_API_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY)
                    {
                        pl_player_buffer_progress_metadata.playback_progress_metadata.playback_progress_type = PLAYER_PLAYBACK_PROGRESS_TYPE_MS_SAMPLE_DELIVERY;
                    }
                    pl_payload.httpplyr_buffer_progress_metadata = pl_player_buffer_progress_metadata;
                    g_http_player.player.cbFunc((ULONG)EV_PLAYER_BUFFER_PROGRESS_METADATA, &pl_payload);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()", "ERROR! player handle not matching OR cbFunc is NULL."));
                }
                break;

            default:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_AVCU_SessionEventCallback()","ERROR!!! Unsupported Event."));
                break;
        }
    }
}

static STATUS SelectNewPeriodStreamIds(XCONNECTION xconnection,AVCU_API_STREAM_INFO *p_stream_info,AVCU_API_SELECTED_STREAM *p_selected_streams)
{
     STATUS                          status = OK;
     SHIM_USER_CONTENT_COMPONENTS    comp_info = {0};
     SHIM_USER_CONTENT_SELECTED_PIDS selected_pids = {0xFFFF};
     int                             index= 0;

     comp_info.num_components = 0;

     for(index=0;
             (index < p_stream_info->esNumber) && (comp_info.num_components < SHIM_MAX_USER_CONTENT_COMPONENTS_IN_FILE);
             index++)
     {

         if(p_stream_info->esArray[index].streamType != AVCU_API_STREAM_TYPE_VIDEO &&
            p_stream_info->esArray[index].streamType != AVCU_API_STREAM_TYPE_AUDIO &&
            p_stream_info->esArray[index].streamType != AVCU_API_STREAM_TYPE_SUBTITLE)
         {
             continue;
         }
         comp_info.components[comp_info.num_components].stream_id =p_stream_info->esArray[index].streamId ;
         switch(p_stream_info->esArray[index].streamType)
         {
             case AVCU_API_STREAM_TYPE_VIDEO:
                 comp_info.components[comp_info.num_components].component_type = SHIM_COMPONENT_VIDEO;
             break;
             case AVCU_API_STREAM_TYPE_AUDIO:
                 comp_info.components[comp_info.num_components].component_type = SHIM_COMPONENT_AUDIO;
                 memcpy(comp_info.components[comp_info.num_components].language,
                                     p_stream_info->esArray[index].language, SHIM_ISO_639_2B_LANG_SIZE);
             break;
             case AVCU_API_STREAM_TYPE_SUBTITLE:
                 comp_info.components[comp_info.num_components].component_type = SHIM_COMPONENT_SUBTITLES;
                 memcpy(comp_info.components[comp_info.num_components].language,
                                     p_stream_info->esArray[index].language, SHIM_ISO_639_2B_LANG_SIZE);
             break;
             default:
                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectNewPeriodStreamIds",
                                                                     "Unexpected AVCU stream type"));
             break;
         }
         /* set encoding */
         comp_info.components[comp_info.num_components].encoding = AvcuEncToESDType(p_stream_info->esArray[index].encodingType);
         comp_info.num_components++;
     }

     status = CORE_FindPreferredESPids(xconnection,&comp_info,&selected_pids);
     if(status == OK)
     {
         PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SelectNewPeriodStreamIds",
                                 "Out AVCUcount=%d numcomponent=%d v=%d a=%d s=%d",
                                 p_stream_info->esNumber,comp_info.num_components
                                 ,selected_pids.video_pid,selected_pids.audio_pid,selected_pids.subtitle_pid));
         p_selected_streams->videoStreamId = selected_pids.video_pid;
         p_selected_streams->audioStreamId = selected_pids.audio_pid;
         p_selected_streams->subtitleStreamId = selected_pids.subtitle_pid;
     }
     return status;
}

static UBYTE  AvcuEncToESDType(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type)
{
    UBYTE ESDType = ESD_PRIVATE_DATA;

    switch(avcu_enc_type)
    {
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1:
            ESDType = ESD_VIDEO_MPEG1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2:
            ESDType = ESD_VIDEO;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
            ESDType = ESD_VIDEO_MPEG4;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_VC1:
            ESDType = ESD_VIDEO_VC1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP:
            ESDType = ESD_VIDEO_VC1;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
            ESDType = ESD_VIDEO_MPEG4_P2;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_V_HEVC:
            ESDType = ESD_VIDEO_HEVC;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP1:
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP2:
        case AVCU_API_STREAM_ENCODING_TYPE_A_MP3:
            ESDType = ESD_AUDIO;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
            ESDType = ESD_AUDIO_MPEG2_AAC;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_AC3:
            ESDType = ESD_AUDIO_AC3;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_EAC3:
            ESDType = ESD_AUDIO_DOLBY_PLUS;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_S_TTML:
            ESDType = ESD_SUBTITLE_TTML;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_S_SRT:
            ESDType = ESD_PRIVATE_DATA;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1:
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2:
            ESDType = ESD_AUDIO_WMA9;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO:
            ESDType = ESD_AUDIO_WMA_PRO;
            break;
        case AVCU_API_STREAM_ENCODING_TYPE_A_PCM:
            ESDType = ESD_PRIVATE_DATA;
            break;
        default:
            ESDType = ESD_PRIVATE_DATA;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AvcuEncToESDType", "Invalid AVCU ENC TYPE:%d",avcu_enc_type));
    }
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"AvcuEncToESDType", "AVCU ENC TYPE:%d ESD_type:%d",avcu_enc_type,ESDType));
    return ESDType;
}

#endif /*ENABLE_MPEG_DASH*/

#if defined(ENABLE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)

 void HttpPlayer_CDM_EventCallback(
                                                AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                                                const void *userData,
                                                AVCU_CDM_API_EventType eventType,
                                                const uint8_t *licenseResponseData,
                                                uint32_t responseDataLen)
{
    STATUS status = OK;
    ULONG *xconn =(ULONG *)userData;
    PL_PLAYER_LICENSE_REQUEST_SUCCESS pl_license_success={0};
    PL_PLAYER_PROVISION_REQUEST_SUCCESS pl_provision_success={0};
    PL_PLAYER_SERVICE_CERTIFICATE_REQUEST_SUCCESS pl_service_cert_success={0};
    PL_GENERIC_EVENT_PAYLOAD pl_payload;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    PL_PLAYER_PLAY_FAILURE pl_failure = {0};
    PL_PLAYER_DOWNLOAD_KEY pl_download_key = {0};
    char* token = NULL;

    status = PLAYER_FindSessionByXConnection(*xconn, &player_object, &session_object);
    http_session_object = (HTTP_PLAYER_SESSION *)session_object;
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback() ", "eventType %d responseDataLen %d player_object %d", eventType,responseDataLen,player_object));
    http_session_object->avcu_cdm_decrypter_handle = cdmDecrypterHandle;
    switch(eventType) {
        case AVCU_CDM_API_EventType_KeyMessage:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","AVCU_CDM_API_EventType_KeyMessage "));
            pl_license_success.player_handle = player_object->player_handle;
            pl_license_success.status = PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS;
            memcpy(pl_license_success.licenseResponseData,licenseResponseData,responseDataLen);
            pl_license_success.responseDataLen =responseDataLen;
            pl_payload.httpplyr_license_request = pl_license_success;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HttpPlayer_CDM_EventCallback ()"," pl_licenese_success.licenseResponseData [%s]",pl_license_success.licenseResponseData));
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
                g_http_player.player.cbFunc((ULONG)EV_PLAYER_LICENSE_REQUESTED, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_license_success, sizeof(pl_license_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_LICENSE_REQUESTED);
            }
            break;
        case AVCU_CDM_API_EventType_ProvisionMessage:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","AVCU_CDM_API_EventType_ProvisionMessage "));
            pl_provision_success.status = PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS;
            pl_provision_success.player_handle = player_object->player_handle;
            strncpy(pl_provision_success.provisionResponseData,licenseResponseData,responseDataLen);
            pl_provision_success.responseDataLen =responseDataLen;
            pl_payload.httpplyr_provision_request= pl_provision_success;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HttpPlayer_CDM_EventCallback()", ": pl provisionResponseData %s ",pl_provision_success.provisionResponseData));
            
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_PROVISIONING_REQUESTED, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_provision_success, sizeof(pl_provision_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PROVISIONING_REQUESTED);
            }
            break;
        case AVCU_CDM_API_EventType_KeyReady:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_KeyReady "));
            break;

       case AVCU_CDM_API_EventType_ServiceCertificateRequest:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","AVCU_CDM_API_EventType_ServiceCertificateRequest "));
            pl_service_cert_success.player_handle = player_object->player_handle;
            pl_service_cert_success.status = PLAYER_GENERATRE_KEY_SESSION_CALLBACK_STATUS_SUCCESS;
            pl_payload.httpplyr_service_cert = pl_service_cert_success;
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
                g_http_player.player.cbFunc((ULONG)EV_PLAYER_SERVICE_CERTIFICATE_REQUEST, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_service_cert_success, sizeof(pl_service_cert_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SERVICE_CERTIFICATE_REQUEST);
            }
           break;

       case AVCU_CDM_API_EventType_ServiceCertificateError:
           PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_ServiceCertificateError "));
           memset(&pl_failure, 0, sizeof(pl_failure));

           if(licenseResponseData != NULL)
           {       
                /* The error string is of format - "error:http_code" Extract the error code and propagate the same to Application */
                token = strchr(licenseResponseData, ':');
                if(token != NULL)
                {
                   pl_failure.error_reason = atoi(token+1);
                }
            }
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_DRM_SERVICE_CERT_ERROR;
            pl_payload.httpplyr_play_failure = pl_failure;
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
            }
           break;

        case AVCU_CDM_API_EventType_KeyError:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_KeyError "));
            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_DECRYPTION_FAILURE;
            if(licenseResponseData != NULL)
            {
                /* The error string is of format - "error:cdm_error_code" Extract the error code and propagate the same to Application */
                token = strchr(licenseResponseData, ':');
                if(token != NULL)
                {
                    pl_failure.error_reason = atoi(token+1);
                }
            }
            pl_payload.httpplyr_play_failure = pl_failure;
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
            }
            break;

        case AVCU_CDM_API_EventType_ProvisioningFetchError:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_ProvisioningFetchError "));
            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_DRM_PROVISIONING_FAILED;

            if(licenseResponseData != NULL)
            {
                /* The error string is of format - "error:http_code" Extract the error code and propagate the same to Application */
                token = strchr(licenseResponseData, ':');
                if(token != NULL)
                {
                    pl_failure.error_reason = atoi(token+1);
                }
            }
            pl_payload.httpplyr_play_failure = pl_failure;
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
            }
            break;

        case AVCU_CDM_API_EventType_ProvisioningUpdateError:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_ProvisioningUpdateError "));
            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_DRM_PROVISIONING_UPDATE_FAILED;
            /* The error string is of format - "error:cdm_error_code" Extract the error code and propagate the same to Application */
            token = strchr(licenseResponseData, ':');
            if(token != NULL)
            {
                pl_failure.error_reason = atoi(token+1);
            }
            pl_payload.httpplyr_play_failure = pl_failure;
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
            }
            break;

        case AVCU_CDM_API_EventType_LicenseFetchError:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_LicenseFetchError "));
            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_DRM_LICENSE_FAILED;

            if(licenseResponseData != NULL)
            {
                /* The error string is of format - "error:http_code" Extract the error code and propagate the same to Application */
                token = strchr(licenseResponseData, ':');
                if(token != NULL)
                {
                    pl_failure.error_reason = atoi(token+1);
                }
            }
            pl_payload.httpplyr_play_failure = pl_failure;
            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
            }
            else
            {
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
            }
            break;
        case AVCU_CDM_API_EventType_DownloadKey:
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage AVCU_CDM_API_EventType_DownloadKey keyUri from AVCU [%s]", licenseResponseData));
            memset(&pl_download_key, 0, sizeof(pl_failure));
            pl_download_key.player_handle = player_object->player_handle;
            pl_download_key.session_handle = session_object->session_handle;
            memcpy(pl_download_key.keyUri, licenseResponseData, responseDataLen);
            pl_download_key.keyUriLength = responseDataLen;

            if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL))
            {
               g_http_player.player.cbFunc((ULONG)EV_PLAYER_DOWNLOAD_KEY, &pl_download_key);
            }
            else
            {
                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
            }
            break;
        default:
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayer_CDM_EventCallback()","KeyMessage Unsupported Event "));
            break;
    }
}
#endif
/*******************************************************************************
 *
 *  Function Name : HttpPlayerStartPlay
 *  Description   : StartPlay handler for HTTP Player.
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
static STATUS HttpPlayerStartPlay( PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      GENERIC_EVENT_REF ev_ref,
                                      ULONG start_pos,
                                      ULONG stop_pos,
                                      MEMORY_TAG play_url,
                                      USHORT play_url_length,
                                      SHORT speed_num,
                                      USHORT speed_den,
                                      PLAY_PARAMS play_params)
{
    STATUS status = OK;
    MW_IP_PROGRAM_REF ip_prog_ref;
    XLOCATOR src_cfg, dest_cfg;
	CONTEXT *pContext = NULL;
    NOTIFICATION_HANDLER_LIST http_player_notify_handler={CLIENT_HTTP_PLAYER,{0}};

#ifdef ENABLE_MHC_SUPPORT
    NOTIFICATION_CLIENT_LIST   clientHandlerLlist = {0};
#endif

#ifdef ENABLE_MPEG_DASH
  const uint8_t *XTVS_MOUNT_PATH = "A:";
  uint8_t asset_path[MAX_ASSET_DIR_PATH_SIZE + 1];
  SYSTEM_STATUS   sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;
  unsigned int numStreams = 2U;
  AVCU_API_ES_STREAM_INFO streamInfo[2U] = {{VIDEO_STREAM_ID, 1},
                                           {AUDIO_STREAM_ID, 0}};
  AVCU_API_HTTP_REQUEST_HEADERS_PARAMS request_header_params;
  uint32_t header_count = 0;
#endif /*ENABLE_MPEG_DASH*/

    SERVICE_REF http_player_serv_ref;
    IP_DELIVERY_DESC_EX ip_service_delivery;
    UBYTE *content_url = NULL;
    HTTP_PLAYER_SESSION * this_session_obj = NULL;
    UBYTE *position = NULL; /*CQ961001*/
    UBYTE err = OS_TIMEOUT;

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerStartPlay()", " START "));
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()"," play_url_length=%d \n ",play_url_length));


    memset (&src_cfg, 0, sizeof(XLOCATOR));
    memset (&dest_cfg, 0, sizeof(XLOCATOR));
    memset (&ip_prog_ref, 0, sizeof(MW_IP_PROGRAM_REF));
    memset (&ev_ref, 0, sizeof(GENERIC_EVENT_REF));
    memset (&http_player_notify_handler, 0, sizeof(NOTIFICATION_HANDLER_LIST));

    memset ((void *)&http_player_serv_ref, 0, sizeof(SERVICE_REF));
    memset((void *)&ip_service_delivery,0,sizeof(IP_DELIVERY_DESC_EX));

    /* Initialise service reference to default VOD(SPTS) service reference */
    /* In Http Streaming, Http Server does not associate any service reference with a HTTP asset,
       and the content is a SPTS, which doesn't require any filtering parameters.
       So, this default event reference values are used by middleware to take the
       first service in the PAT for a VOD stream.
    */

    ev_ref.event_ref.dvb_ref.service_id = HTTP_PLAYER_DEFAULT_SERVICE_ID;
    ev_ref.event_ref.dvb_ref.transport_stream_id = HTTP_PLAYER_DEFAULT_TRANSPORT_STREAM_ID;
    ev_ref.event_ref.dvb_ref.original_network_id = HTTP_PLAYER_DEFAULT_NETWORK_ID;

    /* Add service reference to SVM's Table */
    (((PLAYER_SESSION_CLASS *)session_object)->ev_ref).event_ref.dvb_ref.service_id = ev_ref.event_ref.dvb_ref.service_id;
    (((PLAYER_SESSION_CLASS *)session_object)->ev_ref).event_ref.dvb_ref.transport_stream_id = ev_ref.event_ref.dvb_ref.transport_stream_id;
    (((PLAYER_SESSION_CLASS *)session_object)->ev_ref).event_ref.dvb_ref.original_network_id = ev_ref.event_ref.dvb_ref.original_network_id;


    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()", " Stream SER_ID = %d TS_ID = %d NET_ID = %d",
        ev_ref.event_ref.dvb_ref.service_id,
        ev_ref.event_ref.dvb_ref.transport_stream_id,
        ev_ref.event_ref.dvb_ref.original_network_id));

    if((play_url != NULL) && (play_url_length != 0))
    {
        session_object->content_url = play_url;
        session_object->content_url_length = play_url_length;
    }
    else
    {
        session_object->content_url = NULL;
        session_object->content_url_length = 0;
        status = INVALID_PARAMETER;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()"," INVALID_PARAMETER \n "));

    }

    if(OK == status)
    {
        PL_CLIENT_CALLBACK_FUNC client_cbfptr =NULL;
        PL_GENERIC_EVENT_PAYLOAD pl_payload;
        if(g_http_player.player.player_handle == player_object->player_handle)
             client_cbfptr = g_http_player.player.cbFunc;

        ip_prog_ref.tag = XLOCATOR_TYPE_IP_PROGRAM_URI;
        XMW_LOCATOR_MakeIpProgram( ip_prog_ref, &src_cfg );
		CONTEXT_GetDefaultContext(&pContext);
		XMW_LOCATOR_MakeContext(pContext->context_id, &dest_cfg);

        http_player_notify_handler.tag = CLIENT_HTTP_PLAYER;
        http_player_notify_handler.xconn_notify_handler = Client_HTTP_Player;

        session_object->speed_numerator = speed_num ; /*CQ960162*/
        session_object->speed_denonminator = speed_den;
        session_object->position_in_msec = start_pos;

        http_player_serv_ref.original_network_id = HTTP_PLAYER_DEFAULT_NETWORK_ID;
        http_player_serv_ref.service_id = HTTP_PLAYER_DEFAULT_SERVICE_ID;
        http_player_serv_ref.transport_stream_id = HTTP_PLAYER_DEFAULT_TRANSPORT_STREAM_ID;

        if(OK == CMIMemoryLock(session_object->content_url, (void **)(&content_url)))
        {
            memcpy(&ip_service_delivery.delivery_prop.http_ts_playback_prop.url,
                        content_url,
                        session_object->content_url_length);

            CMIMemoryUnlock(session_object->content_url);


            if(((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_MPEG2_TS)
            {
                ip_service_delivery.del_type = HTTP_TS_PLAYBACK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","CONTENT_FORMAT_TYPE_MPEG2_TS"));
            }
            else if(((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_MPEG2_TS_AUDIO_ONLY)
            {
                ip_service_delivery.del_type = HTTP_TS_PLAYBACK;
                ip_service_delivery.delivery_prop.http_ts_playback_prop.audio_only = TRUE;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","CONTENT_FORMAT_TYPE_MPEG2_TS_AUDIO_ONLY"));
            }
            /* TODO: Merge below FDs into common FD for NONTS Frame injection FD */
#ifdef ENABLE_MPEG_DASH
            else if(((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH || \
                    ((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH_SECURE 
#ifdef ENABLE_NONTS_STREAMING
                    || ((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_HLS
#endif /*ENABLE_NONTS_STREAMING*/
                    )
            {
                if(CONTENT_FORMAT_TYPE_MPEGDASH_SECURE == ((HTTP_PLAYER_SESSION *)(session_object))->content_format.format)
                {
                    ip_service_delivery.del_type = HTTP_NONTS_PLAYBACK_SECURE;
                    ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.isSecure = TRUE;
                }
                else
                {
                    ip_service_delivery.del_type = HTTP_NONTS_PLAYBACK;
                        ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.isSecure = FALSE;
                }

                ip_service_delivery.delivery_prop.http_ts_playback_prop.ucf_type=CONTENT_FORMAT_TYPE_MPEGDASH;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","CONTENT_FORMAT_TYPE_MPEGDASH is_secure: %d",
                                     ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.isSecure));

                ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.videoSelectionCap.video_h_res = play_params.video_selection_cap.video_h_res;
                ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.videoSelectionCap.video_v_res = play_params.video_selection_cap.video_v_res;
                ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.videoSelectionCap.bitrate_cap = play_params.video_selection_cap.bitrate_cap;

                //Thumbnail scrubbing is not required for auto video preview session (quarter screen play).
                //Auto video preview session will set valid horizontal & vertical resolution
                //and resolution cap is not set (means -1) for regualar live/VOD play session
                //so thumbnail can be elabled by checking these values.
                if (( -1 == play_params.video_selection_cap.video_h_res) && ( -1 == play_params.video_selection_cap.video_v_res ))
                {
                    ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.thumbnailSeekInterval = play_params.thumbnail_seek_interval;
                    ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.isThumbnailScrubbingActive = TRUE;
                }else{
                    ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.isThumbnailScrubbingActive = FALSE;
                }

                sysloc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_URI_RESOURCE, &((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.url);
                if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
                {
                    sysloc_status = SYSTEMLOCATOR_SetStringProperty(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.url, SYSTEMLOCATOR_PROPID_S_URI,
                                               (uint8_t *)ip_service_delivery.delivery_prop.http_ts_playback_prop.url);
                    if (SYSTEMLOCATOR_STATUS_OK == sysloc_status)
                    {
                        /* Initilalize download dir to SYSTEMLOCATOR_ILLEGAL_HANDLE */
                        ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.download_dir = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                        if (play_params.abr_vod_download_dir[0] != '\0')
                        {
                            sysloc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_URI, SYSTEMLOCATOR_TYPE_FILE,
                                                          &((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.download_dir);

                            if (SYSTEMLOCATOR_STATUS_OK == sysloc_status)
                            {
                                snprintf((char*)asset_path, MAX_ASSET_DIR_PATH_SIZE, "%s\\%s", XTVS_MOUNT_PATH, play_params.abr_vod_download_dir);
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","Setting download directory %s", asset_path));
                                sysloc_status = SYSTEMLOCATOR_SetStringProperty(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.download_dir,
                                                                                  SYSTEMLOCATOR_PROPID_S_FILE, &asset_path[0]);
                            }
                        }

                        if (SYSTEMLOCATOR_STATUS_OK == sysloc_status)
                        {
                            sysloc_status = AVCU_API_CreateSession(AVCU_API_SOURCE_TYPE_FRAME_INJECTION, NULL, numStreams, streamInfo, &((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info);
                            if(AVCU_API_STATUS_OK == sysloc_status)
                            {
                                memset(ip_service_delivery.delivery_prop.http_ts_playback_prop.url,0,NW_PB_MAX_URL_LENGTH);
                                sysloc_status = SYSTEMLOCATOR_GetStringProperty(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.url, SYSTEMLOCATOR_PROPID_S_URI,
                                             NW_PB_MAX_URL_LENGTH,(uint8_t *)ip_service_delivery.delivery_prop.http_ts_playback_prop.url);
#if defined(ENABLE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
                                if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
                                {
                                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","session url %s",(uint8_t *)ip_service_delivery.delivery_prop.http_ts_playback_prop.url));

                                    sysloc_status = AVCU_CDM_API_CreateInstance(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.sessionHandle,
                                                             &((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_session_handle,
                                                             (AVCU_CDM_API_InstanceCallback)HttpPlayer_AVCU_CDMInstanceCallback);

                                    if(AVCU_CDM_API_STATUS_OK == sysloc_status)
                                    {
                                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_CDM_API_CreateInstance success"));

                                        sysloc_status =  AVCU_CDM_API_SetAVCUSession(((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_session_handle,
                                                               ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.sessionHandle);

                                        if(AVCU_CDM_API_STATUS_OK == sysloc_status)
                                        {
                                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_CDM_API_SetAVCUSession success"));
                                            sysloc_status =AVCU_CDM_API_RegisterSessionCallback(((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_session_handle,(void*)&session_object->xconn,HttpPlayer_CDM_EventCallback);
                                            if(AVCU_CDM_API_STATUS_OK == sysloc_status)
                                            {
                                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_CDM_API_RegisterSessionCallback success"));
                                                /* License update is pending for this playback */
                                                ((HTTP_PLAYER_SESSION *)(session_object))->drm_license_update_pending = TRUE;
                                                if(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.num_of_header_info > 0)
                                                {
                                                    request_header_params.num_of_header_info = ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.num_of_header_info;
                                                    request_header_params.http_header_info = ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info;
                                                    sysloc_status = AVCU_API_SetHttpRequestHeaderParams(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.sessionHandle,request_header_params);
                                                    if(AVCU_API_STATUS_OK == sysloc_status)
                                                    {
                                                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_API_SetHttpRequestHeaderParams success"));
                                                    }
                                                    /* Free the memory once the data is copied by AVCU */
                                                    for(header_count = 0; header_count < request_header_params.num_of_header_info; header_count++)
                                                    {
                                                        if(request_header_params.http_header_info[header_count].header != NULL)
                                                        {
                                                            APIFree(request_header_params.http_header_info[header_count].header);
                                                            request_header_params.http_header_info[header_count].header = NULL;
                                                        }
                                                    }
                                                    if(request_header_params.http_header_info != NULL)
                                                    {
                                                        APIFree(request_header_params.http_header_info);
                                                        request_header_params.http_header_info = NULL;
                                                    }
                                                    request_header_params.num_of_header_info = 0;
                                                }
                                            }
                                        }
                                        else
                                        {
                                            //Propagate error for cdm setavcusession
                                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_CDM_API_SetAVCUSession Failed with status=0x%x", sysloc_status));
                                            PL_PLAYER_PLAY_FAILURE pl_failure = {0};
                                            memset(&pl_failure, 0, sizeof(pl_failure));
                                            pl_failure.player_handle = player_object->player_handle;
                                            pl_failure.session_handle = session_object->session_handle;

                                            pl_failure.error_code   = IP_PLAYER_INTERNAL_API_FAILURE;
                                            pl_failure.error_reason = PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CDM_SET_AVCU_SESSION;

                                            pl_payload.httpplyr_play_failure = pl_failure;
                                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay"," ERROR !!!"));
                                            if(client_cbfptr)
                                                client_cbfptr((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
                                            else
                                                OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
                                        }
                                    }
                                    else
                                    {
                                        //Propagate error for cdm createinstance
                                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_CDM_API_CreateInstance Failed with status=0x%x", sysloc_status));
                                        PL_PLAYER_PLAY_FAILURE pl_failure = {0};
                                        memset(&pl_failure, 0, sizeof(pl_failure));
                                        pl_failure.player_handle = player_object->player_handle;
                                        pl_failure.session_handle = session_object->session_handle;

                                        pl_failure.error_code   = IP_PLAYER_INTERNAL_API_FAILURE;
                                        pl_failure.error_reason = PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CDM_CREATE_INSTANCE;

                                        pl_payload.httpplyr_play_failure = pl_failure;
                                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay"," ERROR !!!"));
                                        if(client_cbfptr)
                                            client_cbfptr((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
                                        else
                                            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
                                    }
                                }
#endif /*ENABLE_DRM_SUPPORT*/
                                /* Register a new callback with AVCU to get generic notifications.
                                As a start point, we are expecting ad eventstream notification for VOD playback through this. */
                                sysloc_status = AVCU_API_RegisterSessionCallback(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.sessionHandle,
                                                             (void*)&session_object->xconn,
                                                             (AVCU_API_SessionCallback)HttpPlayer_AVCU_SessionEventCallback);
                            }
                            else
                            {
                                //Propagate error for createsession
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","AVCU_API_CreateSession Failed with status=0x%x", sysloc_status));
                                PL_PLAYER_PLAY_FAILURE pl_failure = {0};
                                memset(&pl_failure, 0, sizeof(pl_failure));
                                pl_failure.player_handle = player_object->player_handle;
                                pl_failure.session_handle = session_object->session_handle;
                                pl_failure.error_code   = IP_PLAYER_INTERNAL_API_FAILURE;
                                pl_failure.error_reason = PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CREATE_SESSION;

                                pl_payload.httpplyr_play_failure = pl_failure;
                                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay"," ERROR !!!"));
                                if(client_cbfptr)
                                    client_cbfptr((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
                                else
                                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
                            }
                        }
                    }
                }

                if (((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.download_dir != SYSTEMLOCATOR_ILLEGAL_HANDLE)
                {
                    /* download directory system locator will be deleted by AVCU on session destruction. */
                    ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.download_dir = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                }

                if (((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
                {
                    sysloc_status = SYSTEMLOCATOR_Delete(((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.url);
                    if(SYSTEMLOCATOR_STATUS_OK != sysloc_status)
                    {
                        status= NOT_OK;
                    }
                    else
                    {
                        ((HTTP_PLAYER_SESSION *)(session_object))->avcu_session_info.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                    }
                }
            }
#endif /*ENABLE_MPEG_DASH*/
            else
            {
#ifdef ENABLE_MPEG_DASH
                BOOLEAN isSessionOutputModeSecure;
                AVCU_API_GetCurrentSessionOutputMode(&isSessionOutputModeSecure);

                if (isSessionOutputModeSecure == true)
                {
                    ip_service_delivery.del_type = HTTP_NONTS_PLAYBACK_SECURE;
                }
                else
#endif /* ENABLE_MPEG_DASH */
                {
                    ip_service_delivery.del_type = HTTP_NONTS_PLAYBACK;
                }
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay()","CONTENT_FORMAT_TYPE_UNKNOWN"));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                        INS_FILE_LINE,
                        " HttpPlayerStartPlay()",
                        " MEMORY_LOCK FAILED"));
        }

        /* CQ961001: Convert Bytes per second units into bits per sec units */
        ip_service_delivery.delivery_prop.http_ts_playback_prop.bitrate = \
                                        PLAYER_CONV_BYTES_TO_BITS(((HTTP_PLAYER_SESSION *)session_object)->bitrate.bitrate_Bps);

        ip_service_delivery.delivery_prop.http_ts_playback_prop.content_duration = \
                                        ((HTTP_PLAYER_SESSION *)session_object)->content_duration.duration;

        ip_service_delivery.delivery_prop.http_ts_playback_prop.http_timeout = \
                                        ((HTTP_PLAYER_SESSION *)session_object)->http_timeout.timeout;

        ip_service_delivery.delivery_prop.http_ts_playback_prop.last_viewed_time_position = start_pos ;


        /*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
        /* For  PLAYER_PRIV_PARAM_TYPE_LAST_VIEWED_BYTE_POSITION, initialising with default value */
        strcpy((char *)ip_service_delivery.delivery_prop.http_ts_playback_prop.last_viewed_position,
               HTTP_PLAYER_DEFAULT_POSITION_IN_STRING_FORMAT);

        if((((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag != NULL)
            && (((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.length + SPACE_FOR_TERMINATING_NULL_CHAR) <
                NW_PB_MAX_LENGTH_OF_LAST_VIEWED_BYTE_POSITION )
        {
            status = CMIMemoryLock(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag,
                                  (void **)(&position));
            if(status == OK)
            {
                snprintf((char *)ip_service_delivery.delivery_prop.http_ts_playback_prop.last_viewed_position,
                        ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.length + SPACE_FOR_TERMINATING_NULL_CHAR,
                        "%s",position);

                if(CMIMemoryUnlock(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag)!= OK)
                {
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "HttpPlayerStartPlay","CMIMemoryLock Failed !!"));
                }
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "HttpPlayerStartPlay","CMIMemoryLock Failed !!"));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                       "HttpPlayerStartPlay","Problem in getting last_viewed_position !!"));

        }



        this_session_obj = (HTTP_PLAYER_SESSION *)session_object;

        (void)memcpy(&this_session_obj->http_player_serv_ref,&http_player_serv_ref,sizeof(SERVICE_REF));

        /*ULive01728230*/
        NWF_LIST_SEM_PEND(err);

        if (OS_NO_ERR == err)
        {
            status = SetNwfDeliveryParams(&http_player_serv_ref,&ip_service_delivery);
            NWF_LIST_SEM_POST();
        }

        if(OK == status)
        {

#ifdef ENABLE_MHC_SUPPORT
            /* CQ 1145639:Streaming is not happening in Net front browser application*/

            clientHandlerLlist.num_clients = 1;
            /* Set to 1 , as notification to MHSI is not required in case of  HTTP Player*/

            clientHandlerLlist.hndlr_list[0] = http_player_notify_handler;

            status = CORE_CONN_Configure(E_XCONNID_VOD_PLAY1,
                                    &src_cfg,
                                    &dest_cfg,
                                    &session_object->xconn,
                                    XCONNECTION_INVALID,
                                    XRESOURCE_TYPE_UNSPECIFIED,
                                    &clientHandlerLlist);
#else

            status = CORE_CONN_Configure(E_XCONNID_VOD_PLAY1,
                                    &src_cfg,
                                    &dest_cfg,
                                    &session_object->xconn,
                                    XCONNECTION_INVALID,
                                    XRESOURCE_TYPE_UNSPECIFIED,
                                    &http_player_notify_handler);

#endif

            if(status != XSTATUS_ASYNCHRONOUS)
            {

                PL_PLAYER_PLAY_FAILURE pl_failure = {0};

                memset(&pl_failure, 0, sizeof(pl_failure));

                pl_failure.player_handle = player_object->player_handle;
                pl_failure.session_handle = session_object->session_handle;
                pl_failure.error_code = IP_PLAYER_ERROR;

                pl_payload.httpplyr_play_failure = pl_failure;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay"," ERROR !!!"));
                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
                else
                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);


            }
            else
            {
                /* CQ985661:Introducing event EV_PLAYER_PLAY_INITIATED in player module. */
                /* This event will help in showing buffering OSD from the time
                               user presses the PLAY key till the real playback starts*/

                PL_PLAYER_PLAY_INITIATED pl_initiated = {0};

                memset(&pl_initiated, 0, sizeof(pl_initiated));
                pl_initiated.player_handle = player_object->player_handle;
                pl_initiated.session_handle = session_object->session_handle;

                pl_payload.httpplyr_play_initiated = pl_initiated;
                session_object->stream_status = STREAM_NOT_STARTED ;
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerStartPlay"," Posting Event Play-Initiated !!!"));
                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_PLAY_INITIATED, &pl_payload);
                else
                    OSQEasyPost(&pl_initiated, sizeof(pl_initiated), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_INITIATED);

            }


        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                        INS_FILE_LINE,
                        " HttpPlayerStartPlay()",
                        " SetNwfDeliveryParams FAILED "));
        }

    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HttpPlayerStartPlay", "Status = %d", status));

    return status;
}

#ifdef ENABLE_MPEG_DASH
#ifdef ENABLE_DRM_SUPPORT
/*******************************************************************************
 *
 *  Function Name : HttpPlayer_AVCU_CDMInstanceCallback
 *  Description   : Callback function to handle any DRM related exceptions.
 *
 *  Parameters    : Input  : AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle
 *                           SYSTEM_EXCEPTION_Type system_exception
 *                           SYSTEMOBJECT_HANDLE  drm_object
 *
 *  Changes       :
 *  Returns       : Nil
 *
 ******************************************************************************/
static void HttpPlayer_AVCU_CDMInstanceCallback(AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle,
                                     SYSTEM_EXCEPTION_Type system_exception,
                                     SYSTEMOBJECT_HANDLE  drm_object)
{
      /* DUMMY FUNCTION TO HANDLE DRM EXCEPTIONS IN FUTURE */
}
#endif /*ENABLE_DRM_SUPPORT*/
#endif /*ENABLE_MPEG_DASH*/

/*******************************************************************************
 *
 *  Function Name : HttpPlayerStopPlay
 *  Description   : StopPlay handler for HTTP Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS HttpPlayerStopPlay( PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object )
{
    SVM_PL_PLAYER_STOP svm_pl = {0};

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerStopPlay()", " START "));

#if defined(ENABLE_DRM_SUPPORT) && defined(ENABLE_MPEG_DASH)
    /* http_nonts_play will cancel license request right after this call returns.
     * CDM as well has to be informed of the same, so that it will not wait for license.
     */
    if(((HTTP_PLAYER_SESSION *)(session_object))->drm_license_update_pending == TRUE)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HttpPlayerStopPlay", "Setting LICENSE REQ. CANCELLED to AVCU-CDM"));
        AVCU_CDM_API_MediaKeyUpdate(((HTTP_PLAYER_SESSION *)(session_object))->avcu_cdm_decrypter_handle,
                                                     (void*)&session_object->xconn,
                                                      HttpPlayer_CDM_EventCallback,
                                                      AVCU_CDM_TO_MDRM_REQUEST_CANCELLED,
                                                      strlen(AVCU_CDM_TO_MDRM_REQUEST_CANCELLED));
        /* Reset once updated */
        ((HTTP_PLAYER_SESSION *)(session_object))->drm_license_update_pending = FALSE;
    }
#endif

    svm_pl.xconnection = session_object->xconn;
    svm_pl.player_object = player_object;
    svm_pl.session_object = session_object;
    svm_pl.xconn_stop = TRUE;

    OSQEasyPost(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_STOP);

    return OK;

}

/*******************************************************************************
 *
 *  Function Name : HttpPlayerSessionDestroy
 *  Description   : SessionDestroy handler for HTTP Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS HttpPlayerSessionDestroy( PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object )
{
    STATUS status = OK;
    PL_PLAYER_SESSION_DESTROY_SUCCESS pl_success;
    HTTP_PLAYER_SESSION *http_session_object = NULL;

    PL_GENERIC_EVENT_PAYLOAD pl_payload;
    int index = 0;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSessionDestroy()"," START "));

    http_session_object = (HTTP_PLAYER_SESSION *)session_object;

#ifdef ENABLE_MPEG_DASH
    if(((http_session_object->content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH) || \
        (http_session_object->content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH_SECURE)
#ifdef ENABLE_NONTS_STREAMING
        || (((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_HLS)
#endif /*ENABLE_NONTS_STREAMING*/
        &&(http_session_object->avcu_session_info.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)))
    {
#ifdef ENABLE_DRM_SUPPORT
        if(http_session_object->avcu_cdm_session_handle != AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL)
        {
            AVCU_CDM_API_DestroyInstance(http_session_object->avcu_cdm_session_handle);
            http_session_object->avcu_cdm_session_handle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
        }
#endif /*ENABLE_DRM_SUPPORT*/

        AVCU_API_DestroySession(http_session_object->avcu_session_info.sessionHandle);
        http_session_object->avcu_session_info.sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    }

    /* Free the memory if the session parameters are not already cleared */
    for(index = 0; index < ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.num_of_header_info ; index++)
    {
        if(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[index].header != NULL)
        {
            APIFree(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[index].header);
            ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info[index].header = NULL;
        }
    }
    if(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info!= NULL)
    {
        APIFree(((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info);
        ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.http_header_info = NULL;
        ((HTTP_PLAYER_SESSION *)(session_object))->http_play_header_params.num_of_header_info = 0;
    }
#endif /*ENABLE_MPEG_DASH*/

    /*  since HttpPlayerSessionDestroy is a dummy call we are checking here whether playerstop is successful or not
        once stop is successful we are making xconn = XCONNECTION_INVALID, whish we are checking here
        and then proceeding with destroy.*/

     /*ULive01746588*/
    http_session_object->content_format.format = CONTENT_FORMAT_TYPE_UNKNOWN;

    if(session_object->xconn == XCONNECTION_INVALID)
    {
        http_session_object->destroy_in_progress = FALSE;

        if(session_object->content_url != NULL)
        {
            CMIMemoryRelease(&(session_object->content_url));
            session_object->content_url = NULL;
            session_object->content_url_length = 0;
        }
        if(g_http_plyr_session_info_ex.content_size != NULL)
        {
            CMIMemoryRelease(&(g_http_plyr_session_info_ex.content_size));
            g_http_plyr_session_info_ex.content_size = NULL;
            ((HTTP_PLAYER_SESSION *)session_object)->content_size.size_length = 0;
        }

        /*CQ961001: Feature: Play From Last Viewed Byte Position support for Network Player*/
        if(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag != NULL)
        {
            CMIMemoryRelease(&(((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag));
            ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.position_tag = NULL;
            ((HTTP_PLAYER_SESSION *)session_object)->last_viewed_position.length = 0;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerSessionDestroy()"," memory released "));
        }

        pl_success.player_handle = player_object->player_handle;
        pl_success.session_handle = session_object->session_handle;
        pl_payload.httpplyr_session_destroy_success = pl_success;
        if((g_http_player.player.player_handle == player_object->player_handle) && (g_http_player.player.cbFunc != NULL) )
        {
            g_http_player.player.cbFunc((ULONG)EV_PLAYER_SESSION_DESTROY_SUCCESS, &pl_payload);
        }
        else
        {
            OSQEasyPost(&pl_success,
                    sizeof(pl_success),
                    APP_EV_QUEUE,
                    OSGetTaskID(),
                    APP_TASK,
                    EV_PLAYER_SESSION_DESTROY_SUCCESS);
        }
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " HttpPlayerGenericMessageHandler",
                    " EV_PLAYER_SESSION_DESTROY_SUCCESS posted to app"));

        RemoveSessionDetailsFromList(player_object, session_object);

    }
    else
    {
      /* since HttpPlayerSessionDestroy is a dummy call we are checking here whether playerstop is successful or not
        If stop is not successful we are making destroy_in_progress = TRUE, so that after stop is successful
        we will proceed with destroy.*/

        http_session_object->destroy_in_progress = TRUE;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : HttpPlayerDestroy
 *  Description   : PlayerDestroy handler for HTTP Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  ILLEGAL_PARAMETER.
 *
 ******************************************************************************/
static STATUS HttpPlayerDestroy( PLAYER_CLASS *player_object )
{
    STATUS status = ILLEGAL_PARAMETER;
    UBYTE iterator = 0;
    SERVICE_REF http_player_serv_ref;
    UBYTE err = OS_TIMEOUT;

    http_player_serv_ref.original_network_id = HTTP_PLAYER_DEFAULT_NETWORK_ID;
    http_player_serv_ref.service_id = HTTP_PLAYER_DEFAULT_SERVICE_ID;
    http_player_serv_ref.transport_stream_id = HTTP_PLAYER_DEFAULT_TRANSPORT_STREAM_ID;

    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerDestroy()", " START "));

    if((player_object != NULL) &&
       (player_object->player_handle != (ULONG)ILLEGAL_HANDLE))
    {
        for(; iterator < MAX_HTTP_PLAYER_SESSIONS; iterator++)
        {
            if(TRUE == g_http_player.http_player_session[iterator].session_object.in_use)
            {
                g_http_player.player.PlayerReleaseSessionObject(&g_http_player.player,
                                &g_http_player.http_player_session[iterator].session_object);
            }

        }
        if(g_http_player.player.player_handle == player_object->player_handle)
            g_http_player.player.cbFunc = NULL;
        player_object->player_handle = (ULONG)ILLEGAL_HANDLE;

        status = OK;
    }

     /*ULive01728230*/
    NWF_LIST_SEM_PEND(err);

    if (OS_NO_ERR == err)
    {
        ClearNwfDeliveryParams(&http_player_serv_ref);

        NWF_LIST_SEM_POST();
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HttpPlayerGenericMessageHandler
 *  Description   : A generic message handler for HTTP Player.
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

static STATUS HttpPlayerGenericMessageHandler( PLAYER_CLASS *player_object,
                                               PLAYER_SESSION_CLASS *session_object,
                                               void *generic_payload)
{
    PLAYER_GENERIC_MSG_PAYLOAD *msg = NULL;
    STATUS status = NOT_OK;
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    PL_CLIENT_CALLBACK_FUNC client_cbfptr =NULL;
    PL_GENERIC_EVENT_PAYLOAD pl_payload;

    PLAYER_MSG((CORE_SEVERITY_ENTRY,
                INS_FILE_LINE,
                "HttpPlayerGenericMessageHandler()",
                " START "));
    if(NULL != generic_payload)
    {
        msg = (PLAYER_GENERIC_MSG_PAYLOAD *)generic_payload;

        status = msg->status;

        PLAYER_MSG((CORE_SEVERITY_ENTRY,
                    INS_FILE_LINE,
                    "HttpPlayerGenericMessageHandler()",
                    " evnt = 0X%x ",msg->event));
        if(g_http_player.player.player_handle == player_object->player_handle)
               client_cbfptr = g_http_player.player.cbFunc;
        switch(msg->event)
        {
            case SVM_EV_START_PLAY_STATUS:
                if (OK == status)
                {
                    PL_PLAYER_PLAY_SUCCESS pl_success = {0};

                    session_object->stream_status = STREAM_PLAY;
                    session_object->player_error = OK;

                    PlayerSubtitleControl(player_object, session_object, PLAYER_SUBTITLE_RESUME);

                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " posting EV_PLAYER_PLAY_SUCCESS to app"));
                    pl_payload.httpplyr_play_success = pl_success;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_PLAY_SUCCESS, &pl_payload);
                    else
                        OSQEasyPost(&pl_success,
                                sizeof(pl_success),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_PLAY_SUCCESS);
                }
                else if (VOD_XCONN_CONFIG_FAILED == status)
                {
                    PL_PLAYER_PLAY_FAILURE pl_failure = {0};

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler()",
                                "ERROR !! - SVM_EV_START_PLAY_STATUS"));

                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_PROGRAM_UNAVAILABLE;

                    session_object->stream_status = STREAM_ERROR;
                    session_object->player_error = IP_PLAYER_PROGRAM_UNAVAILABLE;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " posting EV_PLAYER_PLAY_FAILURE to app"));
                    pl_payload.httpplyr_play_failure = pl_failure;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
                    else
                        OSQEasyPost(&pl_failure,
                                sizeof(pl_failure),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_PLAY_FAILURE);

                }
                else
                {
                    SVM_PL_PLAYER_STOP svm_pl = {0};

                    svm_pl.xconnection = session_object->xconn;
                    svm_pl.player_object = player_object;
                    svm_pl.session_object = session_object;

                    session_object->player_error = IP_PLAYER_SVM_INTERN_ERROR;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " ERROR! - SVM_EV_START_PLAY_STATUS"));

                    OSQEasyPost( &svm_pl,
                                 sizeof(SVM_PL_PLAYER_STOP),
                                 SVM_EV_QUEUE,
                                 OSGetTaskID(),
                                 SVM_TASK,
                                 SVM_EV_PLAYER_STOP);



                }
            break;

            case SVM_EV_STOP_PLAY_STATUS:

                if(OK == status)
                {
                    PL_PLAYER_STOP_SUCCESS pl_success = {0};

                    session_object->stream_status = STREAM_STOPPED;
                    session_object->player_error = OK;
                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " posting EV_PLAYER_STOP_SUCCESS to app"));
                    pl_payload.httpplyr_stop_success= pl_success;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_STOP_SUCCESS, &pl_payload);
                    else
                        OSQEasyPost(&pl_success,
                                sizeof(pl_success),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_STOP_SUCCESS);
                }
                else
                {
                    PL_PLAYER_STOP_FAILURE pl_failure = {0};

                    session_object->stream_status = STREAM_ERROR;

                    ConvertSHIMErrCodetoPlayerErrCode(status , &(session_object->player_error));
                    PlayerReportLastErrorToDiag(session_object->player_error);

                    pl_failure.error_code = session_object->player_error;
                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_payload.httpplyr_stop_failure= pl_failure;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerGenericMessageHandler", " EV_PLAYER_STOP_FAILURE posted to app"));
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_STOP_FAILURE, &pl_payload);
                    else
                        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);

                }

                /* CQ960162: CLONE of 870986: [IN] STB takes few seconds to display
                 * subtitle after resuming the Mediashare playback*/
                /* This condition/event will be hit when exitted from Playback */
                PlayerSubtitleControl(player_object, session_object, PLAYER_SUBTITLE_SUSPEND);

                session_object->xconn = XCONNECTION_INVALID;
                http_session_object = (HTTP_PLAYER_SESSION *)session_object;
                if(http_session_object->destroy_in_progress == TRUE)
                {
                    HttpPlayerSessionDestroy(player_object,session_object);
                }

            break;
            case SVM_EV_STREAM_EDGE_STATUS:
            /* EOF,BOF& Stream Error will be notified using this event */
            {
                if(status != (USHORT)session_object->stream_status)
                {
                    PL_PLAYER_STREAM_STATUS_CHANGE stream_status_change_payload = {0};

                    stream_status_change_payload.player_handle = player_object->player_handle;
                    stream_status_change_payload.session_handle = session_object->session_handle;
                    stream_status_change_payload.stream_status = status;

                    /* Update the session object with the stream status */
                    session_object->stream_status = status;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " Posting EOS/BOS to APP, StreamStatus = %d",
                                status));
                    pl_payload.httpplyr_stream_status_change = stream_status_change_payload;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_STREAM_STATUS_CHANGE, &pl_payload);
                    else
                        OSQEasyPost(&stream_status_change_payload,
                                        sizeof(stream_status_change_payload),
                                        APP_EV_QUEUE,
                                        OSGetTaskID(),
                                        APP_TASK,
                                        EV_PLAYER_STREAM_STATUS_CHANGE);
                }
            }
            break;
            case SVM_EV_NW_PB_PLAY_FAILURE:
            /*  Play has failed due to some Network problem
                Notify the same to application, so that app can call stop and destroy */
            {
                PL_PLAYER_PLAY_FAILURE pl_failure = {0};
                // if stream status is already stopped then no need to post failure
                if(session_object->stream_status != STREAM_STOPPED)
                {
                    session_object->stream_status = STREAM_ERROR;

                    ConvertSHIMErrCodetoPlayerErrCode(status , &(session_object->player_error));
                    PlayerReportLastErrorToDiag(session_object->player_error);

                    pl_failure.error_code = session_object->player_error;
                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;

                    switch(status)
                    {
                        case SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_ERROR:
                            pl_failure.error_reason = PLAY_FAILURE_DECRYPTION_ERROR_REASON_GENERIC;
                        break;

                        case SHIM_MS_STATUS_AVCU_CONTENT_DECRYPTION_COPY_PROTECTION_ERROR:
                            pl_failure.error_reason = PLAY_FAILURE_DECRYPTION_ERROR_REASON_COPY_PROTECTION;
                        break;

                        case SHIM_MS_STATUS_AVCU_UNSUPPORTED_MEDIA_KEYSYSTEM:
                            pl_failure.error_reason = PLAY_FAILURE_DECRYPTION_ERROR_REASON_UNSUPPORTED_KEYSYSTEM;
                        break;

                        case SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_CONTEXT:
                            pl_failure.error_reason = PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CREATE_CONTEXT;
                        break;

                        case SHIM_MS_STATUS_AVCU_API_FAILURE_FOR_CREATE_DECRYPTER_INSTANCE:
                            pl_failure.error_reason = PLAY_FAILURE_REASON_INTERNAL_API_ERROR_FOR_AVCU_CDM_CREATE_DECRYPTER_INSTANCE;
                        break;

                        case SHIM_MS_STATUS_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED:
                            pl_failure.error_reason = PLAY_FAILURE_REASON_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED;
                        break;

                        default:
                            pl_failure.error_reason = PLAY_FAILURE_ERROR_REASON_UNKNOWN;
                        break;
                    }

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " posting EV_PLAYER_PLAY_FAILURE to app"));
                    pl_payload.httpplyr_play_failure = pl_failure;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_PLAY_FAILURE, &pl_payload);
                    else
                        OSQEasyPost(&pl_failure,
                                 sizeof(pl_failure),
                                 APP_EV_QUEUE,
                                 OSGetTaskID(),
                                 APP_TASK,
                                 EV_PLAYER_PLAY_FAILURE);

                }
            }
            break;
            case SVM_EV_NW_PB_COMPONENT_STATUS_CHANGED:
            {
                    PL_PLAYER_COMPONENT_STATUS pl_component_status = {0};

                    pl_component_status.player_handle  = player_object->player_handle;
                    pl_component_status.session_handle = session_object->session_handle;
                    pl_component_status.component_type = (PLAYER_COMPONENT_TYPE)status;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " posting EV_PLAYER_COMPONENT_STATUS_CHANGED = %d to app",pl_component_status.component_type));
                    pl_payload.httpplyr_component_status = pl_component_status;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_COMPONENT_STATUS_CHANGED,&pl_payload);
                    else
                        OSQEasyPost(&pl_component_status,
                                 sizeof(pl_component_status),
                                 APP_EV_QUEUE,
                                 OSGetTaskID(),
                                 APP_TASK,
                                 EV_PLAYER_COMPONENT_STATUS_CHANGED);
             }
             break;
            case SVM_EV_NW_PB_BUFFER_STATUS:
            /* CQ797568:To Display Buffering OSD during buffer underflow in HTTP player.*/
            /* This event will come from SHIM when STB's demux/decoder runs out of buffered
               data and again when it recovers from low buffer.This event will be translated
               and posted to APPLICATION to show beffering screen */
            {
                    PL_PLAYER_BUFFER_STATUS pl_buffer_status = {0};

                    pl_buffer_status.buffer_status  = (PLAYER_BUFFER_STATUS)status;
                    pl_buffer_status.player_handle  = player_object->player_handle;
                    pl_buffer_status.session_handle = session_object->session_handle;

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                " HttpPlayerGenericMessageHandler",
                                " posting EV_PLAYER_BUFFER_STATUS = %d to app",status));
                    pl_payload.httpplyr_buffer_status = pl_buffer_status;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_BUFFER_STATUS,&pl_payload);
                    else
                        OSQEasyPost(&pl_buffer_status,
                                 sizeof(pl_buffer_status),
                                 APP_EV_QUEUE,
                                 OSGetTaskID(),
                                 APP_TASK,
                                 EV_PLAYER_BUFFER_STATUS);
            }
            break;

            case SVM_EV_SET_SPEED_STATUS:
            {
                if(OK == status)
                {
                    PL_PLAYER_SET_SPEED_SUCCESS pl_success;

                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    pl_payload.httpplyr_set_speed_success = pl_success;
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_SET_SPEED_SUCCESS, &pl_payload);
                    else
                        OSQEasyPost(&pl_success,
                                sizeof(pl_success),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_SET_SPEED_SUCCESS);

                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpPlayerGenericMessageHandler",
                                "EV_PLAYER_SET_SPEED_SUCCESS posted to APP"));

                }
                else
                {
                    PL_PLAYER_SET_SPEED_FAILURE pl_failure;
                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_ERROR;
                    pl_payload.httpplyr_set_speed_failure= pl_failure;
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpPlayerGenericMessageHandler",
                                "EV_PLAYER_SET_SPEED_FAILURE posted to APP"));
                    if(client_cbfptr)
                        client_cbfptr((ULONG)EV_PLAYER_SET_SPEED_FAILURE, &pl_payload);
                    else
                        OSQEasyPost(&pl_failure,
                                sizeof(pl_failure),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_SET_SPEED_FAILURE);


                }
            }
            break;

            case SVM_EV_SET_POSITION_STATUS:
            {
                if(OK == status)
                {
                    PL_PLAYER_SET_POSITION_SUCCESS pl_success = {0,};

                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    pl_payload.httpplyr_set_pos_success = pl_success;
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpPlayerGenericMessageHandler",
                                "EV_PLAYER_SET_POSITION_SUCCESS posted to APP"));
                    if(client_cbfptr)
                       client_cbfptr((ULONG)EV_PLAYER_SET_POSITION_SUCCESS, &pl_payload);
                    else
                        OSQEasyPost(&pl_success,
                                sizeof(pl_success),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_SET_POSITION_SUCCESS);


                }
                else
                {
                    PL_PLAYER_SET_POSITION_FAILURE pl_failure = {0,};

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_ERROR;
                    pl_payload.httpplyr_set_pos_failure = pl_failure;
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpPlayerGenericMessageHandler",
                                "EV_PLAYER_SET_POSITION_FAILURE posted to APP"));
                    if(client_cbfptr)
                       client_cbfptr((ULONG)EV_PLAYER_SET_POSITION_FAILURE, &pl_payload);
                    else
                        OSQEasyPost(&pl_failure,
                                sizeof(pl_failure),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_SET_POSITION_FAILURE);


                }
            }
            break;

            case SVM_EV_GET_POSITION_STATUS:
            {
                if(OK == status)
                {
                    PL_PLAYER_GET_POSITION_SUCCESS pl_success = {0,};

                    pl_success.player_handle    = player_object->player_handle;
                    pl_success.session_handle   = session_object->session_handle;
                    pl_success.position_in_msec = session_object->position_in_msec;
                    pl_payload.httpplyr_get_pos_success = pl_success;
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpPlayerGenericMessageHandler",
                                "EV_PLAYER_GET_POSITION_SUCCESS posted to APP"));
                    if(client_cbfptr)
                       client_cbfptr((ULONG)EV_PLAYER_GET_POSITION_SUCCESS, &pl_payload);
                    else
                        OSQEasyPost(&pl_success,
                                sizeof(pl_success),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_GET_POSITION_SUCCESS);


                }
                else
                {
                    PL_PLAYER_GET_POSITION_FAILURE pl_failure = {0,};

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_ERROR;
                    pl_payload.httpplyr_get_pos_failure = pl_failure;
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "HttpPlayerGenericMessageHandler",
                                "EV_PLAYER_GET_POSITION_FAILURE posted to APP"));
                    if(client_cbfptr)
                       client_cbfptr((ULONG)EV_PLAYER_GET_POSITION_FAILURE, &pl_payload);
                    else
                        OSQEasyPost(&pl_failure,
                                sizeof(pl_failure),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_GET_POSITION_FAILURE);


                }
            }
            break;

            case SVM_EV_NW_PB_NETWORK_ERROR:
            {
                PL_PLAYER_NETWORK_STATUS pl_network_status = {0};
                pl_network_status.status = status;
                pl_network_status.player_handle = player_object->player_handle;
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " HttpPlayerGenericMessageHandler",
                            " posting SVM_EV_NW_PB_NETWORK_ERROR = %d to app",status));
                pl_payload.httpplyr_network_status = pl_network_status;
                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_NETWORK_ERROR_STATUS,&pl_payload);
                else
                    OSQEasyPost(&pl_network_status,
                             sizeof(pl_network_status),
                             APP_EV_QUEUE,
                             OSGetTaskID(),
                             APP_TASK,
                             EV_PLAYER_NETWORK_ERROR_STATUS);
            }
            break;

            case SVM_EV_NW_PB_DISK_ERROR:
            {
                PL_PLAYER_DISK_STATUS pl_disk_status = {0};
                pl_disk_status.status = status;
                pl_disk_status.player_handle = player_object->player_handle;
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " HttpPlayerGenericMessageHandler",
                            " posting SVM_EV_NW_PB_NETWORK_ERROR = %d to app",status));
                pl_payload.httpplyr_disk_status = pl_disk_status;
                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_DISK_ERROR_STATUS,&pl_payload);
                else
                    OSQEasyPost(&pl_disk_status,
                             sizeof(pl_disk_status),
                             APP_EV_QUEUE,
                             OSGetTaskID(),
                             APP_TASK,
                             EV_PLAYER_DISK_ERROR_STATUS);
            }
            break;

            case SVM_EV_NW_PB_VIDEO_PROFILE_CHANGED:
            {
                PL_PLAYER_VIDEO_PROFILE_CHANGE pl_new_video_profile = {0};

                pl_new_video_profile.player_handle = player_object->player_handle;
                pl_new_video_profile.session_handle   = session_object->session_handle;
                pl_new_video_profile.video_profile.horizontal_resolution = ((HTTP_PLAYER_SESSION *) (session_object))->current_video_profile.horizontal_resolution;
                pl_new_video_profile.video_profile.vertical_resolution = ((HTTP_PLAYER_SESSION *) (session_object))->current_video_profile.vertical_resolution;
                pl_new_video_profile.video_profile.bitrate_Bps = ((HTTP_PLAYER_SESSION *) (session_object))->current_video_profile.bitrate_Bps;
                pl_new_video_profile.video_profile.interlaced = ((HTTP_PLAYER_SESSION *) (session_object))->current_video_profile.interlaced;

                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " HttpPlayerGenericMessageHandler",
                            " posting SVM_EV_NW_PB_VIDEO_PROFILE_CHANGED to app. New VideoProfile: w = %u, h = %u, BR = %lu, scan_mode is_interlaced = %u", pl_new_video_profile.video_profile.horizontal_resolution, pl_new_video_profile.video_profile.vertical_resolution, pl_new_video_profile.video_profile.bitrate_Bps, pl_new_video_profile.video_profile.interlaced));
                pl_payload.httpplyr_new_video_profile = pl_new_video_profile;

                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_VIDEO_PROFILE_CHANGED,&pl_payload);
                else
                    OSQEasyPost(&pl_new_video_profile,
                             sizeof(pl_new_video_profile),
                             APP_EV_QUEUE,
                             OSGetTaskID(),
                             APP_TASK,
                             EV_PLAYER_VIDEO_PROFILE_CHANGED);

            }
            break;

            case SVM_EV_NW_PB_OBSERVED_BANDWIDTH_CHANGED:
            {
                PL_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGE pl_plbk_bandwidth_changed = {0};

                pl_plbk_bandwidth_changed.player_handle = player_object->player_handle;
                pl_plbk_bandwidth_changed.session_handle   = session_object->session_handle;
                pl_plbk_bandwidth_changed.playback_bandwidth.observed_bitrate_Bps = ((HTTP_PLAYER_SESSION *) (session_object))->current_plbk_obs_bandwidth.observed_bitrate_Bps;

                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " HttpPlayerGenericMessageHandler",
                            " posting SVM_EV_NW_PB_OBSERVED_BANDWIDTH_CHANGED to app. observed PLBK BANDWIDTH = %u",pl_plbk_bandwidth_changed.playback_bandwidth.observed_bitrate_Bps));
                pl_payload.httpplyr_playback_bandwidth_change = pl_plbk_bandwidth_changed;

                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED,&pl_payload);
                else
                    OSQEasyPost(&pl_plbk_bandwidth_changed,
                             sizeof(pl_plbk_bandwidth_changed),
                             APP_EV_QUEUE,
                             OSGetTaskID(),
                             APP_TASK,
                             EV_PLAYER_PLAYBACK_OBSERVED_BANDWIDTH_CHANGED);

            }
            break;

            case SVM_EV_NW_PB_INDEX_RETRIEVAL_ERROR:
            {
                PL_PLAYER_INDEX_RETERIVAL_STATUS pl_index_reterival_status = {0};
                pl_index_reterival_status.status = status;
                pl_index_reterival_status.player_handle = player_object->player_handle;
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " HttpPlayerGenericMessageHandler",
                            " posting SVM_EV_NW_PB_INDEX_RETRIEVAL_ERROR = %d to app",status));
                pl_payload.httpplyr_index_reterival_status = pl_index_reterival_status;
                if(client_cbfptr)
                    client_cbfptr((ULONG)EV_PLAYER_INDEX_RETRIEVAL_ERROR_STATUS,&pl_payload);
                else
                    OSQEasyPost(&pl_index_reterival_status,
                             sizeof(pl_index_reterival_status),
                             APP_EV_QUEUE,
                             OSGetTaskID(),
                             APP_TASK,
                             EV_PLAYER_INDEX_RETRIEVAL_ERROR_STATUS);
            }
            break;

            default:
                break;
        } /*end switch */
    }

    if(msg->event_payload != NULL)
    {
        CMIMemoryRelease(&msg->event_payload);
    }

    return OK;

}


/*******************************************************************************
*  Function Name : HttpPlayerGetPosition
*  Description   : Returns the current play position
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PLAYER_SESSION_CLASS *session_object,
*                  Output: ULONG *position_in_msecs
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static STATUS HttpPlayerGetPosition(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    ULONG *position_in_msecs)
{

    SVM_PL_NW_PB_GET_POSITION   payload;
    ULONG                       ret_ev;
    STATUS                      status = ILLEGAL_PARAMETER;
    SVM_PL_SYNC_RETURN          nwk_plyr_ret_payload;
    HTTP_PLAYER_SESSION         *http_session_object = NULL;


    http_session_object = (HTTP_PLAYER_SESSION *)session_object;
    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerGetPosition()", " START "));
    if ((session_object != NULL) && (position_in_msecs != NULL))
    {
        *position_in_msecs = 0;
        payload.xconnection = session_object->xconn ;
        payload.position_in_milliseconds = position_in_msecs;

        http_session_object->get_or_set_position = GET_POSITION;

        /* Send event to SVM task asking it to Get the position */
        if ((status = OSQEasyPostSync(&payload,
                                 sizeof(payload),
                                 SVM_EV_QUEUE,
                                 OSGetTaskID(),
                                 SVM_TASK,
                                 SVM_EV_NW_PB_GET_POSITION,
                                 &ret_ev,
                                 (void *)&nwk_plyr_ret_payload,
                                 sizeof(SVM_PL_SYNC_RETURN))) != OS_NO_ERR)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "HttpPlayerGetPosition",
                        " ERROR - Status of sync post - %d",
                        status));

            status = NOT_OK;
        }
        else
        {
            status = nwk_plyr_ret_payload.status;
        }
    }
    else
    {
         PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "HttpPlayerGetPosition",
                    "ILLEGAL Parameter  %s is NULL",
                    session_object==NULL?"Session object":"position_in_msecs"));
    }


    PLAYER_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "HttpPlayerGetPosition",
                "- Status = %d,  *position = %d",
                status,
                *position_in_msecs));

    return status;

}



/*******************************************************************************
*  Function Name : HttpPlayerSetPosition
*  Description   : Sets the playback position
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PLAYER_SESSION_CLASS *session_object,
*                         ULONG offset,
*                         ULONG position_in_msecs
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static STATUS HttpPlayerSetPosition(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    ULONG position_in_msecs,
                                    UBYTE whence,
                                    SHORT speed_numerator,
                                    USHORT speed_denominator)
{


    SVM_PL_NW_PB_SET_POSITION   payload;
    STATUS                      status = ILLEGAL_PARAMETER;
    HTTP_PLAYER_SESSION         *http_session_object = NULL;

    http_session_object = (HTTP_PLAYER_SESSION *)session_object;
    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerSetPosition()", " START "));
    if ((session_object != NULL))
    {
        payload.xconnection                 = session_object->xconn ;
        payload.position_in_milliseconds    = position_in_msecs;
        payload.offset                      = whence;


        http_session_object->get_or_set_position = SET_POSITION;

        /* Send event to SVM task asking it to Set the position */
        if ((status = OSQEasyPost(&payload,
                                   sizeof(payload),
                                   SVM_EV_QUEUE,
                                   OSGetTaskID(),
                                   SVM_TASK,
                                   SVM_EV_NW_PB_SET_POSITION)) != OS_NO_ERR)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "HttpPlayerSetPosition",
                        " ERROR - Status of post - %d",
                        status));
            /* OS ERROR should not be exposed to client */
            status = NOT_OK;
        }
        else
        {
            status = OK;
        }

    }
    else
    {
         PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "HttpPlayerSetPosition",
                    "ILLEGAL Parameter  session_object is NULL"));
    }

    PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "HttpPlayerSetPosition",
                    "- Status = %d,  position_in_msecs = %d",
                    status,
                    position_in_msecs));


    return status;
}


/*******************************************************************************
*  Function Name : HttpPlayerGetParameter
*  Description   : Sets the playback position
*
*  Parameters    : [IN] PLAYER_CLASS *player_object,
*                       PLAYER_SESSION_CLASS *session_object,
*                       PLAYER_PRIV_PARAMETER_TYPE param_type,
*                  [OUT] void *payload
*
*  Changes       :
*  Returns       : NOT_OK
*  Comment       : Currently this feature is not supported
******************************************************************************/
static STATUS HttpPlayerGetParameter( PLAYER_CLASS  *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      PLAYER_PRIV_PARAMETER_TYPE param_type,
                                      void *payload )
{
    ULONG i = 0;
    STATUS status = NOT_OK;
    ULONG *duration = (ULONG *)payload;

    if((player_object != NULL) && (session_object != NULL)
        && (NULL != payload))
    {
        switch(param_type)
        {
            case PLAYER_PRIV_PARAM_TYPE_CONTENT_DURATION:
                for(; i < MAX_HTTP_PLAYER_SESSIONS; i++)
                {
                    if(session_object == &g_http_player.http_player_session[i].session_object)
                    {
                        *duration = g_http_player.http_player_session[i].content_duration.duration;
                        PLAYER_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "HttpPlayerGetParameter",
                                   "duration = %d",*duration));

                        status = OK;
                        break;
                    }
                }
                break;
            default:
                break;
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;

        PLAYER_MSG((CORE_SEVERITY_NONE,
                   INS_FILE_LINE,
                   "HttpPlayerGetParameter",
                   "ILLEGAL Parameter "));
    }

    return status;
}


/*******************************************************************************
*  Function Name : HttpPlayerSetSpeed
*  Description   : Sets the playback speed
*                  The event EV_PLAYER_SET_SPEED_SUCCESS is returned on success.
*                  The event EV_PLAYER_SET_SPEED_FAILURE is returned on failure.
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PLAYER_SESSION_CLASS *session_object,
*                         SHORT speed_numerator
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/

static STATUS HttpPlayerSetSpeed(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 SHORT speed_numerator,
                                 USHORT speed_denominator,
                                 ULONG position)
{


    SVM_PL_NW_PB_SET_SPEED  payload;
    STATUS                  status = ILLEGAL_PARAMETER;
    PLAYER_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "HttpPlayerSetSpeed()", " START "));
    if ((session_object != NULL)&&(speed_denominator != 0))
    {
        payload.xconnection = session_object->xconn ;
       /* CQ960162: Convert Speed value into units 0000,1000.. from 0,1,..
        * Reason: Higher PLAYER component understands speed interms of 0,1..
        * While SVM/SHIM/MS understands speed interms of 0000,1000,...*/
        payload.requested_speed_num = ((speed_numerator * DRIVER_RESUME_SPEED)/(SHORT)speed_denominator);
        /* this parameter is not required for http player*/
        payload.request_tag = 0UL;
        /* Send event to SVM task asking it to Set the speed */

        if ((status = OSQEasyPost(&payload,
                                   sizeof(payload),
                                   SVM_EV_QUEUE,
                                   OSGetTaskID(),
                                   SVM_TASK,
                                   SVM_EV_NW_PB_SET_SPEED)) != OS_NO_ERR)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "HttpPlayerSetSpeed",
                        " ERROR - Status of post - %d",
                        status));

            /* OS ERROR should not be exposed to client */
            status = NOT_OK;
        }
        else
        {
            status = OK ;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "HttpPlayerSetSpeed",
                    "- Status = %d",status));
    }
    else
    {
         PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "HttpPlayerSetSpeed",
                    "ILLEGAL Parameter  session_object is NULL"));
    }


    return status;
}

/*ULive01913941*/
/*******************************************************************************
*  Function Name : HttpPlayerGetSpeed
*  Description   : Sets the playback speed
*                  The event EV_PLAYER_GET_SPEED_SUCCESS is returned on success.
*                  The event EV_PLAYER_GET_SPEED_FAILURE is returned on failure.
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PLAYER_SESSION_CLASS *session_object,
*                         SHORT *speed_num
*                         USHORT *speed_den
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static STATUS HttpPlayerGetSpeed(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, SHORT *speed_num, USHORT *speed_den)
{
    STATUS status = ILLEGAL_PARAMETER;

    if ((session_object != NULL) && (speed_num != NULL) && (speed_den != NULL))
    {
        *speed_num = session_object->speed_numerator;
        *speed_den = session_object->speed_denonminator;
        status = OK;
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"HttpPlayerGetSpeed", "ERROR !! NULL parameters"));
    }
    return status;
}

/**************************************************************************************************
 *
 *  Function Name : Player_Notify_HDCP_Status
 *  Description   : This routine is called from the client thread in MW process to update and notify
 *                  the http player about HDCP changes in version or status.
 *
 *  @param[in]     current_state             The current HDCP state. See HDCP states table for valid values.
 *  @param[in]     current_major_version     The major version number of the current HDCP version.
 *  @param[in]     current_minor_version     The minor version number of the current HDCP version.
 *
 *  Returns       : void
 *
 *************************************************************************************************/
void Player_Notify_HDCP_Status(HTTP_PLAYER_HDCP_STATE current_state, uint32_t current_major_version, uint32_t current_minor_version)
{
    UBYTE i = 0;
#ifdef ENABLE_MPEG_DASH
    AVCU_API_HDCP_STATUS avcu_hdcp_status = AVCU_API_HDCP_STATUS_ENGAGED;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "START"));

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "current_state = %d, current_major_version = %d, current_minor_version = %d",  current_state, current_major_version, current_minor_version));

    /* Retrieve the current player session. */
    for(i=0; i < MAX_HTTP_PLAYER_SESSIONS; i++)
    {
        if(TRUE == g_http_player.http_player_session[i].session_object.in_use)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "g_http_player.http_player_session[i].content_format.format = %d",  g_http_player.http_player_session[i].content_format.format));

            if(g_http_player.http_player_session[i].content_format.format == CONTENT_FORMAT_TYPE_HLS)
            {
                if(current_state != PLAYER_HDCP_STATE_ENGAGED)
                {
                    avcu_hdcp_status = AVCU_API_HDCP_STATUS_NOT_ENGAGED;
                }

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "g_http_player.http_player_session[i].avcu_session_info.sessionHandle = %d", g_http_player.http_player_session[i].avcu_session_info.sessionHandle));

                if(g_http_player.http_player_session[i].avcu_session_info.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "Notifying HDCP status to AVCU, avcu_hdcp_status = %d", avcu_hdcp_status));
                    AVCU_API_SetHLSCopyProtectionStatus(g_http_player.http_player_session[i].avcu_session_info.sessionHandle, avcu_hdcp_status);

                    /* Only one http session is supported in the stack now; So, breaking the for loop after notifying it to the first HLS session.
                    If multiple HLS sessions are supported in future, below break statement should be removed. */
                    break;
                }
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "HTTP PLAY, but content_format.format is not HLS"));
            }
        }
    }
#endif

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_Notify_HDCP_Status", "Returning from function."));
}

/*******************************************************************************
*  Function Name : HttpPlayerGetPlayStatusInfo
*  Description   : Retrieves the Play status information
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PLAYER_SESSION_CLASS *session_object,
*
*                   Output: PLAY_STATUS_INFO *play_status_metadata
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static STATUS HttpPlayerGetPlayStatusInfo(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 PLAY_STATUS_INFO *play_status_metadata)
{
    STATUS status = OK;
#ifdef ENABLE_MPEG_DASH
    HTTP_PLAYER_SESSION *http_session_object = NULL;
    SYSTEM_STATUS   sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;
    AVCU_API_PLAY_STATUS_INFO play_status_info = {0};

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " HttpPlayerGetPlayStatusInfo()"," START "));

    http_session_object = (HTTP_PLAYER_SESSION *)session_object;

    if(((http_session_object->content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH) || \
        (http_session_object->content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH_SECURE)
#ifdef ENABLE_NONTS_STREAMING
        || (((HTTP_PLAYER_SESSION *)(session_object))->content_format.format == CONTENT_FORMAT_TYPE_HLS)
#endif /*ENABLE_NONTS_STREAMING*/
        &&(http_session_object->avcu_session_info.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)))
    {
        sysloc_status = AVCU_API_GetPlayStatusInfo(http_session_object->avcu_session_info.sessionHandle,&play_status_info);
        if(AVCU_API_STATUS_OK == sysloc_status)
        {
#ifdef SAFEC_LIB_SUPPORT
            memzero_s(play_status_metadata, sizeof(AVCU_API_PLAY_STATUS_INFO));
            memcpy_s(play_status_metadata,sizeof(AVCU_API_PLAY_STATUS_INFO),&play_status_info,sizeof(AVCU_API_PLAY_STATUS_INFO));
#else
            memset(play_status_metadata, 0, sizeof(AVCU_API_PLAY_STATUS_INFO));
            memcpy(play_status_metadata,&play_status_info,sizeof(AVCU_API_PLAY_STATUS_INFO));
#endif
        }
        else
        {
            status = NOT_OK;
        }
    }

    PLAYER_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HttpPlayerGetPlayStatusInfo","- Status = %d",status));
#endif
    return status;
}

#if defined(ENABLE_THUMBNAIL_SCRUBBING) && defined(ENABLE_MPEG_DASH)
/**************************************************************************************************
 *
 *  Function Name : Player_DecodeAndCleanUp_Thumbnail
 *  Description   : This routine is called from service provider to decode and/or cleanup thumbnails
 *                  for thumbnail scrubbing.
 *
 *  @param[in]     dcandcl_req        decode and cleanup request
 *  @param[out]    decode_resp        requested frames' index,pos and url.
 *
 *  Returns       : ret_status
 *
 *************************************************************************************************/
STATUS Player_DecodeAndCleanUp_Thumbnail(TNL_DCANDCL_REQ *dcandcl_req,TNL_DECODE_RESP *decode_resp)
{
    STATUS ret_status = NOT_OK;
    SYSTEM_STATUS status = OK;
    UBYTE i = 0;

    if((dcandcl_req == NULL) || ((dcandcl_req->segment_count > 0) && (decode_resp == NULL)))
    {
        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "Invalid arguments"));
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "start_segment = %u, segment_count = %u, frame_limit = %u",  dcandcl_req->start_segment, dcandcl_req->segment_count, dcandcl_req->frame_limit));

        /* Retrieve the current player session. */
        for(i = 0; i < MAX_HTTP_PLAYER_SESSIONS; i++)
        {
            if(TRUE == g_http_player.http_player_session[i].session_object.in_use)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "g_http_player.http_player_session[i].content_format.format = %d",  g_http_player.http_player_session[i].content_format.format));

                if (( g_http_player.http_player_session[i].content_format.format == CONTENT_FORMAT_TYPE_MPEGDASH) &&
                    ( g_http_player.http_player_session[i].avcu_session_info.isThumbnailScrubbingActive ))
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "g_http_player.http_player_session[i].avcu_session_info.sessionHandle = %d", g_http_player.http_player_session[i].avcu_session_info.sessionHandle));

                    if(g_http_player.http_player_session[i].avcu_session_info.sessionHandle != AVCU_API_SESSION_HANDLE_ILLEGAL)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "Caling thumbnail handler for decoding"));

                        status = TNL_API_DecodeAndCleanUp(g_http_player.http_player_session[i].avcu_session_info.sessionHandle, dcandcl_req, decode_resp);
                        if(TNL_API_STATUS_OK == status)
                        {
                            ret_status = OK;
                        }
                        else
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "Error! TNL_API_Decode() returned failure with status = 0x%x", status));
                        }

                        /* Only one http session is supported in the stack now; So, breaking the for loop after finding the first DASH playback session.
                        If multiple DASH sessions are supported in future, handle it. */
                        break;
                    }
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "HTTP PLAY, but content_format.format is not DASH or thumbnail not active"));
                }
            }
        }
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"Player_DecodeAndCleanUp_Thumbnail", "Returning from function, ret_status = 0x%x.", ret_status));

    return ret_status;
}
#endif /* ENABLE_THUMBNAIL_SCRUBBING */

#endif /* ENABLE_HTTP_PLAYER */

