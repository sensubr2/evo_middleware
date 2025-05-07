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
*  Project Name        :  CDI VOD over IP
*  Task/Module Name    :  PLAYER
*  File Name           :  v_ip_cdi.c
*  Author              :  Alex J
*  Originated          :  Aug 31, 2007
*
*  Description         :  CDI VOD IP Player Implementation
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
#if (defined (IP_VOD_PLAYER_USED) && defined (CDI) && (!defined (IPTV_VOD_USED)))
/* Standard Includes */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

/* General Includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apiprov.h"


/* Intermodule includes */
#include "coretask.h"
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "vcal.h"
#include "v_ip.h"
#include "coresock.h"
#include "svmip.h"
#include "dvb.h"
#include "svmevent.h"
#include "enqutils.h"
#include "ca_core.h"

#ifdef CLEAR_VOD
/* No Ticket or SRM or PAS commn. for CLEAR VOD assets*/
#define DEFAULT_SESSION_CONFIGURATION       0
#else
#define DEFAULT_SESSION_CONFIGURATION  (TICKET_USAGE_FLAG | \
                                        PAS_USAGE_FLAG | \
                                        SRM_USAGE_FLAG | \
                                        ICHANNEL_USAGE_FLAG)
#endif

#define READY_TO_PLAY_TIMEOUT                   (70)
#define SSRC_START_VALUE (1)
#define SSRC_END_VALUE (0xFFFF)

static void SendSessionCreateFailureToApplication(ULONG player_handle,
                                                  ULONG session_handle,
                                                  USHORT player_error_code,
                                                  USHORT srm_error_code,
                                                  PL_PLAYER_SESSION_CREATE_FAILURE *pl_failure);

/* External functions */
extern STATUS CreateSession(PLAYER_SESSION_PARAMS *session_info,
                            USHORT *player_error_code,
                            UBYTE *extended_error_info);

static STATUS VodIpPlayerCreateCDI(PLAYER_CLASS *player_object, ULONG player_handle);
static STATUS VodIpPlayerAcquireSessionObjectCDI(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodIpPlayerReleaseSessionObjectCDI(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static STATUS VodIpPlayerGetSessionObjectCDI(PLAYER_CLASS *player_object, ULONG session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodIpPlayerSessionCreateCDI(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info);

static STATUS VodIpPlayerGetParameterCDI(struct player_class *player_object,
                                         PLAYER_SESSION_CLASS *session_object,
                                         PLAYER_PRIV_PARAMETER_TYPE param_type,
                                         void *payload);

static STATUS VodIpPlayerStartPlayCDI(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      GENERIC_EVENT_REF ev_ref,
                                      ULONG start_pos,
                                      ULONG stop_pos,
                                      MEMORY_TAG play_url,
                                      USHORT play_url_length,
                                      SHORT speed_num,
                                      USHORT speed_den);

static STATUS VodIpPlayerReadyToPlayCDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection);

static STATUS VodIpPlayerStopPlayCDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object);

static STATUS VodIpPlayerSetPositionCDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator);

static STATUS VodIpPlayerSetSpeedCDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position);

STATUS VodIpPlayerGetPositionCDI(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 ULONG *position_in_msecs);

STATUS VodIpPlayerSessionDestroyCDI(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object);

STATUS VodIpPlayerDestroyCDI(PLAYER_CLASS *player_object);

static STATUS VodIpPlayerGenericMessageHandlerCDI(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload);

static ULONG GenerateSSRC(void);

static STATUS SendSetSpeedToSVM(PLAYER_CLASS *player_object,
                                PLAYER_SESSION_CLASS *session_object,
                                BOOLEAN jump,
                                SHORT requested_speed_num,
                                USHORT requested_speed_den,
                                ULONG position,
                                SHORT current_speed_num,
                                SHORT prev_speed_num);

#ifdef CORE_FUTURE_USE
static void SendStartPlayFailureToApplication(ULONG player_handle,
                                              ULONG session_handle,
                                              USHORT player_error_code,
                                              PL_PLAYER_PLAY_FAILURE *pl_failure);
#endif /* CORE_FUTURE_USE */

static void SendStopPlayFailureToApplication(ULONG player_handle,
                                             ULONG session_handle,
                                             USHORT player_error_code,
                                             PL_PLAYER_STOP_FAILURE *pl_failure);

static void SendStopPlayToSVM(PLAYER_CLASS *player_object,
                              PLAYER_SESSION_CLASS *session_object,
                              USHORT player_error_code,
                              BOOLEAN xconn_stop,
                              SVM_PL_PLAYER_STOP *svm_pl);

STATUS ConvertSpeedToStreamStatus(SHORT speed_num, PLAYER_STREAM_STATUS *stream_status);

static void WaitForReadyToPlay(PLAYER_SESSION_CLASS *session_object, ULONG timeout);

BOOLEAN VodIpPlayerIsDiscontinuity(VOD_IP_PLAYER_SESSION *vod_ip_player_session_object,
                                   USHORT speed_num_to_set,
                                   USHORT speed_den_to_set);


VOD_IP_PLAYER_CLASS g_vod_ip_player =
{
    {
        (USHORT)ILLEGAL_HANDLE, /* Player handle */
        VOD_IP_PLAYER,  /* Player Type */
        0,              /* Number of CDI VOD-IP Player sessions in use */
        MAX_VOD_IP_PLAYER_SESSIONS, /* Maximum number of CDI VOD-IP player sessions supported */
        NULL, /* callback fucntion to propagate media events to unified player agent   */
        VodIpPlayerCreateCDI,
        PlayerGetType,
        VodIpPlayerAcquireSessionObjectCDI,
        VodIpPlayerReleaseSessionObjectCDI,
        VodIpPlayerGetSessionObjectCDI,
        VodIpPlayerSessionCreateCDI,
        NULL,
        NULL,
        VodIpPlayerStartPlayCDI,
        PlayerNotifyPositionToVerifier,
        VodIpPlayerReadyToPlayCDI,
        VodIpPlayerGenericMessageHandlerCDI,
        VodIpPlayerGetParameterCDI,
        VodIpPlayerSetPositionCDI,
        VodIpPlayerSetSpeedCDI,
        VodIpPlayerGetPositionCDI,
        PlayerGetSpeed,
        PlayerGetError,
        PlayerGetStreamStatus,
        VodIpPlayerStopPlayCDI,
        VodIpPlayerSessionDestroyCDI,
        VodIpPlayerDestroyCDI
    },

    {{{0}, {0}}} /* Session Information */
};

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerCreateCDI
 *  Description   : This function creates a CDI VOD IP Player.
 *
 *  Parameters    : Input : ULONG handle - player handle
 *                          PLAYER_CLASS *player_object
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerCreateCDI(PLAYER_CLASS *player_object, ULONG player_handle)
{
    STATUS status = NOT_OK;
    UBYTE i = 0;

    if(TRUE == PlayerIsIpInterfaceUp())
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
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerCreateCDI", "Player created Successfully!!!"));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerCreateCDI", " ERROR !! Invalid Player Object"));
        }
    }
    else
    {
        status = IP_CONNECTIVITY_LOST;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerCreateCDI", " ERROR !! IP_CONNECTIVITY_LOST"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerAcquireSessionObjectCDI
 *  Description   : This function allots a session object
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object,
 *                          ULONG *session_handle,
 *                  Output: PLAYER_SESSION_CLASS **session_object
 *
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/

static STATUS VodIpPlayerAcquireSessionObjectCDI(PLAYER_CLASS *player_object,
                                                 ULONG *session_handle,
                                                 PLAYER_SESSION_CLASS **session_object)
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

                ((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag.player_object = player_object;
                ((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag.session_object = *session_object;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerAcquireSessionObjectCDI", "Tag PO = 0x%x SO = 0x%x",
                                                                (((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag).player_object,
                                                                (((VOD_IP_PLAYER_SESSION *)(*session_object))->vcal_tag).session_object));

                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerAcquireSessionObjectCDI", " ERROR !! Invalid Player Object"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerReleaseSessionObjectCDI
 *  Description   : This function releases an alloted session object
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object,
 *                         PLAYER_SESSION_CLASS *session_object
 *
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerReleaseSessionObjectCDI(PLAYER_CLASS *player_object,
                                                 PLAYER_SESSION_CLASS *session_object)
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
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReleaseSessionObjectCDI"," Success"));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReleaseSessionObjectCDI"," ERROR! Session Object not in use"));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReleaseSessionObjectCDI"," ERROR! Invalid Player Object"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerReleaseSessionObjectCDI
 *  Description   : This function retrieves the session object using the
 *                  session handle & player object
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object,
 *                         ULONG session_handle,
 *                  Output:PLAYER_SESSION_CLASS **session_object
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerGetSessionObjectCDI(PLAYER_CLASS *player_object,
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
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetSessionObjectCDI"," Success"));
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetSessionObjectCDI"," ERROR! Invalid Player Object"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGenericMessageHandlerCDI
 *  Description   : Handles all sort of generic messages send by other
 *                  components to the player
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object,
 *                         PLAYER_SESSION_CLASS *session_object,
 *                         void *generic_payload
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerGenericMessageHandlerCDI(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload)
{
    PLAYER_GENERIC_MSG_PAYLOAD *msg = NULL;
    PLAYER_STREAM_STATUS stream_status = STREAM_NOT_STARTED;
    USHORT player_error_code = 0;
    UBYTE error_code = 0;
    STATUS status = NOT_OK;
    UBYTE extended_error_info = 0;

    if(NULL != generic_payload)
    {
        msg = (PLAYER_GENERIC_MSG_PAYLOAD *)generic_payload;

        status = msg->status;

        switch(msg->event)
        {
            case VCAL_EV_CLIENT_CREATION_STATUS:
            {
                PL_PLAYER_SESSION_CREATE_SUCCESS pl_success = {0};
                PL_PLAYER_SESSION_CREATE_FAILURE pl_failure = {0};

                if (status != OK)
                {
                    session_object->stream_status = STREAM_NOT_STARTED;
                    session_object->player_error = IP_PLAYER_CLIENT_CREATE_FAILURE;

                    SendSessionCreateFailureToApplication(player_object->player_handle,
                                                          session_object->session_handle,
                                                          IP_PLAYER_CLIENT_CREATE_FAILURE,
                                                          NOT_OK,
                                                          &pl_failure);

                    VCALCloseClient(session_object->vod_client_handle,
                                    &player_error_code,
                                    &error_code,
                                    (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI"," VCAL_EV_CLIENT_CREATION_STATUS - ERROR!"));
                }
                else
                {
                        /* ________SESSION CREATION SUCCESS_________ */

                        /* Update Stream Status and Session Error */
                        session_object->stream_status = STREAM_NOT_STARTED;
                        session_object->player_error = OK;

                        /* Post success to application */
                        memset(&pl_success, 0, sizeof(pl_success));
                        pl_success.player_handle = player_object->player_handle;
                        pl_success.session_handle = session_object->session_handle;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI"," posting EV_PLAYER_SESSION_CREATE_SUCCESS"));
                        OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_CREATE_SUCCESS);

                        status = OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI"," SESSION CREATION SUCCESS "));
                }
            }
            break;

            case VCAL_EV_START_PLAY_STATUS:
                if(OK == status)
                {
                    /* we do nothing here*/
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI"," VCAL_EV_START_PLAY_STATUS - Success!"));
                }
                else
                {
                    SVM_PL_PLAYER_STOP svm_pl = {0};

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI"," VCAL_EV_START_PLAY_STATUS - ERROR!"));


                    VCALGetError(session_object->vod_client_handle, &player_error_code);
                    session_object->player_error = player_error_code;

                    SendStopPlayToSVM(player_object,
                                      session_object,
                                      player_error_code,
                                      FALSE,
                                      &svm_pl);
                }
            break;

            case VCAL_EV_CONTINUE_STATUS:
            case VCAL_EV_PAUSE_STATUS:
            case VCAL_EV_FAST_FORWARD_STATUS:
            case VCAL_EV_FAST_BACKWARD_STATUS:
                if (OK == status)
                {
                    PL_PLAYER_SET_SPEED_SUCCESS pl_set_speed_success = {0};
                    LONG speed = 0;

                    pl_set_speed_success.player_handle = player_object->player_handle;
                    pl_set_speed_success.session_handle = session_object->session_handle;

                    session_object->player_error = 0;

                    VCALGetScale(session_object->vod_client_handle,
                                 &speed,
                                 &player_error_code,
                                 &error_code);

                    ConvertSpeedToStreamStatus(speed, &stream_status);

                    ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator = session_object->speed_numerator;

                    session_object->speed_numerator = (SHORT)speed;

                    session_object->stream_status = stream_status;
                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                    if(((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed == TRUE)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI"," JUMP with SetSpeed to %d",
                                                                                session_object->speed_numerator));

                        OSQEasyPost(&pl_set_speed_success, sizeof(pl_set_speed_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_SUCCESS);

                        ((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed = FALSE;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SET_POSITION_SUCCESS"));
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " SetSpeed to %d",
                                                                         session_object->speed_numerator));
                        OSQEasyPost(&pl_set_speed_success, sizeof(pl_set_speed_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_SUCCESS);
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SET_SPEED_SUCCESS"));
                    }
                }
                else
                {
                    PL_PLAYER_SET_SPEED_FAILURE pl_failure = {0};

                    memset(&pl_failure, 0, sizeof(pl_failure));
                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;

                    VCALGetError(session_object->vod_client_handle, &player_error_code);

                    pl_failure.error_code = player_error_code;

                    session_object->stream_status = STREAM_ERROR;
                    session_object->player_error = player_error_code;

                    if(((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed == TRUE)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " JUMP with SetSpeed to %d",
                                                                                session_object->speed_numerator));

                        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);

                        ((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed = FALSE;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SET_POSITION_FAILURE"));
                    }
                    else
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " SetSpeed to %d",
                                                                         session_object->speed_numerator));

                        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SET_SPEED_FAILURE"));
                    }
                }
            break;

            case VCAL_EV_GET_POSITION_STATUS:
                /* To do - FELIXJ */
            break;

            case VCAL_EV_SET_PLAY_POSITION_STATUS:
                if(OK == status)
                {
                    PL_PLAYER_SET_POSITION_SUCCESS pl_set_pos_success = {0};
                    LONG speed = 0;

                    session_object->player_error = 0;

                    VCALGetScale(session_object->vod_client_handle,
                                 &speed,
                                 &player_error_code,
                                 &error_code);

                    ConvertSpeedToStreamStatus(speed, &stream_status);

                    ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator = session_object->speed_numerator;

                    session_object->speed_numerator = (SHORT)speed;

                    session_object->stream_status = stream_status;

                    if(((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed == TRUE)
                    {
                        ((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed = FALSE;
                    }

                    memset(&pl_set_pos_success, 0, sizeof(pl_set_pos_success));
                    pl_set_pos_success.player_handle = player_object->player_handle;
                    pl_set_pos_success.session_handle = session_object->session_handle;

                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                    if (STREAM_PLAY == session_object->stream_status)
                    {
                        OSQEasyPost(&pl_set_pos_success, sizeof(pl_set_pos_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_SUCCESS);
                    }
                    else
                    {
                        OSQEasyPost(&pl_set_pos_success, sizeof(pl_set_pos_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_SUCCESS);
                    }

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " JUMP with SetSpeed to %d SUCCESS!",
                                                                                session_object->speed_numerator));

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SET_POSITION_SUCCESS"));
                }
                else
                {
                    PL_PLAYER_SET_POSITION_FAILURE pl_set_pos_failure = {0};

                    VCALGetError(session_object->vod_client_handle, &player_error_code);

                    session_object->stream_status = STREAM_ERROR;
                    session_object->player_error = player_error_code;

                    if(((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed == TRUE)
                    {
                        ((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed = FALSE;
                    }

                    memset(&pl_set_pos_failure, 0, sizeof(pl_set_pos_failure));
                    pl_set_pos_failure.player_handle = player_object->player_handle;
                    pl_set_pos_failure.session_handle = session_object->session_handle;
                    pl_set_pos_failure.error_code = player_error_code;

                    OSQEasyPost(&pl_set_pos_failure, sizeof(pl_set_pos_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " JUMP with SetSpeed to %d ERROR!",
                                                                                session_object->speed_numerator));

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SET_POSITION_FAILURE"));
                }
            break;

            case VCAL_EV_BEGIN_OF_STREAM:
                if(stream_status == STREAM_NOT_STARTED)
                    stream_status = STREAM_REACHED_START;
            case VCAL_EV_END_OF_STREAM:
                if(stream_status == STREAM_NOT_STARTED)
                    stream_status = STREAM_REACHED_END;

                if(stream_status != session_object->stream_status)
                {
                    SVM_PL_PLAYER_STREAM_STATUS_CHANGE payload = {0};

                    payload.player_object = player_object;
                    payload.session_object = session_object;
                    payload.stream_status = stream_status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " Notify SVM Stream EDGE, StreamStatus = %d", stream_status));
                   UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                    OSQEasyPost(&payload,
                                sizeof(payload),
                                SVM_EV_QUEUE,
                                OSGetTaskID(),
                                SVM_TASK,
                                SVM_EV_PLAYER_STREAM_REACHED_EDGE);
                }
            break;

            case VCAL_EV_CLIENT_CLOSE_STATUS:
                if(OK == status)
                {
                    session_object->vod_client_handle = INVALID_VCAL_CLIENT_HANDLE;

                    /* Call the verifier to end MD reception */
                    status = CA_MDReceptionEnd(0);

                    if(OK == status)
                    {
                        PL_PLAYER_SESSION_DESTROY_SUCCESS pl_success = {0};

                        session_object->player_error = 0;
                        pl_success.player_handle = player_object->player_handle;
                        pl_success.session_handle = session_object->session_handle;

                        OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SESSION_DESTROY_SUCCESS posted to APP"));
                    }
                    else
                    {
                        PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure = {0};

                        session_object->player_error = IP_PLAYER_ERROR;
                        pl_failure.player_handle = player_object->player_handle;
                        pl_failure.session_handle = session_object->session_handle;

                        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_FAILURE);
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SESSION_DESTROY_FAILURE - MD Recp END"));
                    }

                    /* Mark session as invalid now. */
                    player_object->PlayerReleaseSessionObject(player_object, session_object);


                }
                else
                {
                    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure = {0};

                    session_object->player_error = IP_PLAYER_CLOSE_FAILURE;

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_CLOSE_FAILURE;
                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_FAILURE);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_SESSION_DESTROY_FAILURE posted to APP"));
                }
            break;

            case VCAL_EV_STOP_PLAY_STATUS:
                {
                    PL_PLAYER_STOP_FAILURE pl_failure = {0};

                    if (status != OK)
                    {
                        VCALGetError(session_object->vod_client_handle, &player_error_code);

                        session_object->stream_status = STREAM_ERROR;
                        session_object->player_error = player_error_code;
                    }

                    if(session_object->stream_status == STREAM_NOT_STARTED)
                    {
                        session_object->stream_status = STREAM_ERROR;

                        SendStopPlayFailureToApplication(player_object->player_handle,
                                                         session_object->session_handle,
                                                         session_object->player_error,
                                                         &pl_failure);
                    }
                    else
                    {

                        if((status != OK) || (session_object->player_error != OK))
                        {

                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " Stop failure, status 0x[%x], player_error %d",
                                                            status, session_object->player_error));

                            memset(&pl_failure, 0, sizeof(pl_failure));
                            pl_failure.player_handle = player_object->player_handle;
                            pl_failure.session_handle = session_object->session_handle;
                            player_error_code = session_object->player_error;

                            if(session_object->player_error == OK)
                            {
                                player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
                            }

                            pl_failure.error_code = player_error_code;
                            session_object->stream_status = STREAM_ERROR;
                            session_object->player_error = player_error_code;

                            /* Send an error event to application */
                            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
                        }
                        else
                        {
                            PL_PLAYER_STOP_SUCCESS pl_success = {0};

                            session_object->stream_status = STREAM_STOPPED;
                            session_object->player_error = 0;

                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " Stop successful"));

                            memset(&pl_success, 0, sizeof(pl_success));
                            pl_success.player_handle = player_object->player_handle;
                            pl_success.session_handle = session_object->session_handle;
                           UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn); /* Stream state stopped.*/

                            OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_SUCCESS);
                        }
                    }
                }
            break;

            case SVM_EV_CLIENT_PLAY:
                {
                    VCALSetParameter(session_object->vod_client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &((VOD_IP_PLAYER_SESSION *)session_object)->ssrc);

                    status = VCALStartPlay(session_object->vod_client_handle,
                                           0,
                                           0,
                                           1,
                                           &player_error_code,
                                           &extended_error_info,
                                           (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                    if(status != VCAL_STATUS_IN_PROGRESS)
                    {
                        SVM_PL_PLAYER_STOP svm_pl = {0};

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " SVM_EV_CLIENT_PLAY - ERROR !!!"));

                        session_object->player_error = player_error_code;

                        SendStopPlayToSVM(player_object,
                                          session_object,
                                          player_error_code,
                                          FALSE,
                                          &svm_pl);
                   }
                }
            break;

            case SVM_EV_START_PLAY_STATUS:
                if(OK == status)
                {
                    PL_PLAYER_PLAY_SUCCESS pl_success = {0};

                    session_object->stream_status = STREAM_PLAY;
                    session_object->player_error = OK;

                    /* FIX ME !! - Need to query RTSP client and set this */
                    session_object->speed_numerator = 1;

                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn); /* stream play */

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " EV_PLAYER_PLAY_SUCCESS posted to app"));
                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_SUCCESS);
                }
                else
                {
                    BOOLEAN xconn_stop = FALSE;
                    SVM_PL_PLAYER_STOP svm_pl = {0};

                    if(status == VOD_XCONN_RUN_FAILED)
                    {
                        xconn_stop = TRUE;

                    }

                    session_object->player_error = IP_PLAYER_SVM_INTERN_ERROR;

                    SendStopPlayToSVM(player_object,
                                      session_object,
                                      player_error_code,
                                      xconn_stop,
                                      &svm_pl);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " ERROR! - SVM_EV_START_PLAY_STATUS"));

                }
            break;

            case SVM_EV_STOP_PLAY_STATUS:
                {
                    PL_PLAYER_STOP_FAILURE pl_failure = {0};

                    if (session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
                    {
                        if(session_object->stream_status != STREAM_STOPPED)
                        {
                            /* Stop VOD Client */
                            status = VCALStopPlay(session_object->vod_client_handle,
                            &player_error_code,
                            &extended_error_info,
                            (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlayCDI", " VCALStopPlay returned %x ", status));
                        }
                        else
                        {
                            status = NOT_OK;
                            player_error_code = IP_PLAYER_STREAM_ALREADY_STOPPED;
                        }
                    }
                    else
                    {
                         status = NOT_OK;
                         player_error_code = IP_PLAYER_INVALID_CLIENT_HANDLE;
                    }

                    if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
                    {
                        memset(&pl_failure, 0, sizeof(pl_failure));
                        pl_failure.player_handle = player_object->player_handle;
                        pl_failure.session_handle = session_object->session_handle;

                        pl_failure.error_code = player_error_code;

                        if (player_error_code == IP_PLAYER_CRITICAL_ERROR)
                        {
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlayCDI", " Critical Error"));
                        }

                        session_object->stream_status = STREAM_ERROR;
                        session_object->player_error = player_error_code;

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStopPlayCDI", " Stop failure, player_Error %d",
                                             session_object->player_error));

                        /* Send an error event to application */
                        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
                    }
                 }
            break;
            case SVM_EV_STREAM_EDGE_STATUS:
            {
                if(status != session_object->stream_status)
                {
                    PL_PLAYER_STREAM_STATUS_CHANGE stream_status_change_payload = {0};

                    stream_status_change_payload.player_handle = player_object->player_handle;
                    stream_status_change_payload.session_handle = session_object->session_handle;
                    stream_status_change_payload.stream_status = status;

                    /* Update the session object with the stream status */
                    session_object->stream_status = status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGenericMessageHandlerCDI", " Posting EOS/BOS to APP, StreamStatus = %d", status));

                    OSQEasyPost(&stream_status_change_payload,
                                sizeof(stream_status_change_payload),
                                APP_EV_QUEUE,
                                OSGetTaskID(),
                                APP_TASK,
                                EV_PLAYER_STREAM_STATUS_CHANGE);
                }
            }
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
*  Function Name : VodIpPlayerVcalCallbackCDI
*  Description   : Callback function that the VOD client will call to inform the
*                  status of the client calls made by the CDI VOD IP player
*
*  Parameters    : Input: ULONG client_handle,
*                         ULONG event,
*                         const void *event_payload,
*                         ULONG event_payload_size,
*                         STATUS vcal_status,
*                         USHORT player_error_code,
*                         USHORT extended_error_code,
*                         void *tag
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static void VodIpPlayerVcalCallbackCDI(ULONG client_handle,
                                       ULONG event,
                                       const void *event_payload,
                                       ULONG event_payload_size,
                                       STATUS vcal_status,
                                       USHORT player_error_code,
                                       USHORT extended_error_code,
                                       void *tag)
{
    PL_PLAYER_GENERIC_MESSAGE os_msg = {0};
    MEMORY_TAG vod_ip_msg_cmm_tag = NULL;
    PLAYER_GENERIC_MSG_PAYLOAD *vod_ip_msg = NULL;
    UBYTE *payload_ptr = NULL;
    STATUS status = NOT_OK;

    if(tag != NULL)
    {
        os_msg.player_handle = ((VOD_IP_PLAYER_VCAL_TAG *)tag)->player_object->player_handle;
        os_msg.session_handle = ((VOD_IP_PLAYER_VCAL_TAG *)tag)->session_object->session_handle;

        /* Request memory for the generic_payload in PL_PLAYER_GENERIC_MESSAGE */
        status = CMIMemoryRequest(&vod_ip_msg_cmm_tag,
                                  NO_DISCARD,
                                  sizeof(PLAYER_GENERIC_MSG_PAYLOAD));

        if(OK == status)
        {
            status = CMIMemoryLock(vod_ip_msg_cmm_tag, (void *)&vod_ip_msg);

            if((status == OK) && (vod_ip_msg != NULL))
            {
                vod_ip_msg->event = event;
                vod_ip_msg->event_payload_size = 0;
                vod_ip_msg->extended_error_code = extended_error_code;
                vod_ip_msg->status = vcal_status;
                vod_ip_msg->player_error_code = player_error_code;
                vod_ip_msg->event_payload = NULL;
            }
            else
            {
                status = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerVcalCallbackCDI", " ERROR! Memory Lock failure!"));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerVcalCallbackCDI", " ERROR! Memory Allocation failure!"));
        }

        if((OK == status) && (event_payload_size > 0))
        {
            status = CMIMemoryRequest(((MEMORY_TAG *)&(vod_ip_msg->event_payload)),
                                      NO_DISCARD,
                                      event_payload_size);

            if(OK == status)
            {
                if(CMIMemoryLock(vod_ip_msg->event_payload, (void *)&payload_ptr) == OK)
                {
                    memcpy(payload_ptr, event_payload, event_payload_size);

                    CMIMemoryUnlock(vod_ip_msg->event_payload);

                    vod_ip_msg->event_payload_size = event_payload_size;
                }
            }
            else
            {
                status = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerVcalCallbackCDI", " MEMORY ALLOC failure"));
            }
        }

        if(OK == status)
        {
            /* This memory is freed in the player task */
            os_msg.generic_payload = vod_ip_msg_cmm_tag;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerVcalCallbackCDI", " Posting Generic Msg with Event = %d to PLAYER ", vod_ip_msg->event));

            if(vod_ip_msg != NULL)
            {
                CMIMemoryUnlock(vod_ip_msg_cmm_tag);
            }

            OSQEasyPost((void *)&os_msg,
                        sizeof(PL_PLAYER_GENERIC_MESSAGE),
                        PLAYER_EV_QUEUE,
                        PLAYER_TASK,
                        PLAYER_TASK,
                        PLAYER_EV_GENERIC_MESSAGE);
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerVcalCallbackCDI", "ERROR !! Not posting message status = %d", status));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerVcalCallbackCDI", " ERROR !! TAG = NULL - Invalid parameter"));
    }
}

/*******************************************************************************
*  Function Name : VodIpPlayerSessionCreateCDI
*  Description   : Handler for EV_PLAYER_SESSION_CREATE
*
*  Parameters    : Input : player_object
*                          session_object
*                          session_info
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
static STATUS VodIpPlayerSessionCreateCDI(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info)
{
    STATUS status = NOT_OK;
    USHORT player_error_code = 0;
    PL_PLAYER_SESSION_CREATE_FAILURE pl_failure = {0};
    VCAL_CLIENT_CONFIG client_config = {0};
    PLAYER_SESSION_PARAMS session_params = {0};
    UBYTE error_code = 0;

    /* NAT Support */
    ((VOD_IP_PLAYER_SESSION *)session_object)->ssrc = GenerateSSRC();
    /* In future, this parameter would be a part of IP_SESSION_CREATE_INFO in
       apiplay.h & would allow session configuration from the application */
    ((PLAYER_SESSION_CLASS *)session_object)->session_configuration = DEFAULT_SESSION_CONFIGURATION;
    ((VOD_IP_PLAYER_SESSION *)session_object)->assetID     = session_info.ip_session_create_info.assetID;
    ((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len = session_info.ip_session_create_info.assetID_len;
    ((VOD_IP_PLAYER_SESSION *)session_object)->fecm     = session_info.ip_session_create_info.fecm;
    ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len = session_info.ip_session_create_info.fecm_len;
    ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port = DEFAULT_STB_STRM_PORT;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSessionCreateCDI", "Session Configuration %d",((PLAYER_SESSION_CLASS *)session_object)->session_configuration));
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSessionCreateCDI", "Asset Id %s\n", ((VOD_IP_PLAYER_SESSION *)session_object)->assetID));
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerSessionCreateCDI", "Fecm Length = %d\n", ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len));

    session_params.assetID     = ((VOD_IP_PLAYER_SESSION *)session_object)->assetID;
    session_params.assetID_len = ((VOD_IP_PLAYER_SESSION *)session_object)->assetID_len;
    session_params.fecm        = ((VOD_IP_PLAYER_SESSION *)session_object)->fecm;
    session_params.fecm_len    = ((VOD_IP_PLAYER_SESSION *)session_object)->fecm_len;
    session_params.session_configuration = DEFAULT_SESSION_CONFIGURATION;
    session_params.playlist_buffer_tag = &(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag);
    session_params.playlist_buff_size = 0;

    status = CreateSession(&session_params,
                           &player_error_code,
                           &error_code);

    ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size = session_params.playlist_buff_size;

    if(status != OK)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateCDI", " CreateSession - failure!!!"));

        session_object->stream_status = STREAM_NOT_STARTED;
        session_object->player_error  = player_error_code;

        if(player_error_code != IP_PLAYER_SRM_ERROR)
        {
            error_code = NOT_OK;
        }

        SendSessionCreateFailureToApplication(player_object->player_handle,
                                              session_object->session_handle,
                                              player_error_code,
                                              error_code,
                                              &pl_failure);
    }
    else
    {
        client_config.vcal_event_cb = VodIpPlayerVcalCallbackCDI;
        client_config.client_type   = BITBAND_IP_VOD_CLIENT;

        memset(client_config.config.bb_config_params.url, 0, MAX_RTSP_URL_STRING_LENGTH-1);
                client_config.config.bb_config_params.playlist_file.playlist_type = VCAL_BITBAND_ASX_PLAYLIST_FILE;

        if((status = CMIMemoryLock(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag, (void **)&(client_config.config.bb_config_params.playlist_file.playlist_buffer))) == OK)
        {
            client_config.config.bb_config_params.playlist_file.playlist_buff_size = ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size;
            client_config.config.bb_config_params.dest_port_number = DEFAULT_STB_STRM_PORT;
            GetEthernetIPAddress(((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
            strcpy(client_config.config.bb_config_params.dest_ip_address, ((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);

            /* NAT Support */
            client_config.config.bb_config_params.ssrc = ((VOD_IP_PLAYER_SESSION *)session_object)->ssrc ;
            /* Create a client instance */
            status = VCALCreateClient(&(session_object->vod_client_handle),
                                      &client_config,
                                      (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
            /* NAT Support */
            VCALSetParameter(session_object->vod_client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &((VOD_IP_PLAYER_SESSION *)session_object)->ssrc);

            CMIMemoryUnlock(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag);
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateCDI", " Client Handle = 0x%X", session_object->vod_client_handle));

        /* Call is still in progress */
        if((VCAL_STATUS_IN_PROGRESS == status) || (OK == status))
        {
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateCDI", " SUCCESS !!! "));
        }
        else
        {
            player_error_code = IP_PLAYER_CLIENT_CREATE_FAILURE;
            SendSessionCreateFailureToApplication(player_object->player_handle,
                                                  session_object->session_handle,
                                                  player_error_code,
                                                  NOT_OK,
                                                  &pl_failure);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionCreateCDI", " ERROR !!! Status = %d ", status));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerGetParameterCDI
 *  Description   : Retrieves the requried parameter from the session object
 *
 *  Parameters    : Input: struct player_class *player_object,
 *                         PLAYER_SESSION_CLASS *session_object,
 *                         PLAYER_PRIV_PARAMETER_TYPE player_param_type,
 *                  Output: void *payload
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerGetParameterCDI(struct player_class *player_object,
                                         PLAYER_SESSION_CLASS *session_object,
                                         PLAYER_PRIV_PARAMETER_TYPE player_param_type,
                                         void *payload)
{

    STATUS status = NOT_OK;
    ULONG *long_output = (ULONG*)payload;
    USHORT *short_output = (USHORT*)payload;
    UBYTE  *ipaddr = (UBYTE *)payload;
    PLAYER_TYPE *player_type = (PLAYER_TYPE *)payload;

    if(session_object != NULL)
    {
        if(session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
        {
            switch(player_param_type)
            {
                case PLAYER_PRIV_PARAM_TYPE_PLAYER_TYPE:
                    *player_type = player_object->player_type;
                    status = OK;
                    break;
                case PLAYER_PRIV_PARAM_TYPE_SSRC:
                    *long_output = ((VOD_IP_PLAYER_SESSION *)session_object)->ssrc;
                    status = OK;
                    break;
                case PLAYER_PRIV_PARAM_TYPE_SRC_IP:
                    strcpy(ipaddr,((VOD_IP_PLAYER_SESSION *)session_object)->src_ip_addr);
                    status = OK;
                    break;
                case PLAYER_PRIV_PARAM_TYPE_SRC_STRM_PORT:
                    *short_output = ((VOD_IP_PLAYER_SESSION *)session_object)->src_strm_port;
                    status = OK;
                    break;
                case PLAYER_PRIV_PARAM_TYPE_DEST_IP:
                    /* Res man.c passes pointer to character and we are typecasting it to pointer to long and filling it */
                    strcpy(ipaddr,((VOD_IP_PLAYER_SESSION *)session_object)->dest_ip_addr);
                    status = OK;
                    break;
                case PLAYER_PRIV_PARAM_TYPE_DEST_PORT:
                    *short_output = ((VOD_IP_PLAYER_SESSION *)session_object)->dest_strm_port;
                    status = OK;
                    break;
                case PLAYER_PRIV_PARAM_TYPE_STRM_PROTOCOL:
                    *long_output = ((VOD_IP_PLAYER_SESSION *)session_object)->streaming_protocol;
                    status = OK;
                    break;
                default:
                    status = NOT_OK;
                    break;
            }
        }
    }
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetParameterCDI", " status = %d", status));
    return status;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerStartPlayCDI
 *  Description   : Handler for EV_PLAYER_START_PLAY
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object,
 *                          PLAYER_SESSION_CLASS *session_object,
 *                          GENERIC_EVENT_REF ev_ref,
 *                          ULONG start_pos,
 *                          ULONG stop_pos,
 *                          MEMORY_TAG play_url,
 *                          USHORT play_url_length,
 *                          SHORT speed_num,
 *                          USHORT speed_den
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerStartPlayCDI(PLAYER_CLASS *player_object,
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
    USHORT player_error_code = 0;
    STATUS status = NOT_OK;
    SVM_PL_PLAYER_PLAY pl_svm_player_play = {0};

    client_handle = session_object->vod_client_handle;

    if (client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        IP_SERVICE_LOOKUP_TABLE_ENTRY asset;

        ((VOD_IP_PLAYER_SESSION *)session_object)->streaming_protocol = VOD_STRM_PROTOCOL_RTP;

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

        asset.delivery.tag = DT_IP_STREAM;
        asset.service_ref.service_id = ev_ref.event_ref.dvb_ref.service_id;
        asset.service_ref.transport_stream_id = ev_ref.event_ref.dvb_ref.transport_stream_id;
        asset.service_ref.original_network_id = ev_ref.event_ref.dvb_ref.original_network_id;

        SetIPServiceLookupTable(1, &asset);

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlayCDI", "Stream TS_ID = %d", ev_ref.event_ref.dvb_ref.transport_stream_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlayCDI", "Stream SER_ID = %d", ev_ref.event_ref.dvb_ref.service_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlayCDI", "Stream NET_ID = %d", ev_ref.event_ref.dvb_ref.original_network_id));

        pl_svm_player_play.player_object = player_object;
        pl_svm_player_play.session_object = session_object;

        OSQEasyPost(&pl_svm_player_play, sizeof(pl_svm_player_play), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_PLAY);

        session_object->stream_status = STREAM_NOT_STARTED;
        session_object->player_error = OK;

    }
    else
    {
        PL_PLAYER_PLAY_FAILURE pl_failure = {0};

        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;

        player_error_code = IP_PLAYER_INVALID_CLIENT_HANDLE;
        pl_failure.error_code = player_error_code;
        session_object->player_error = player_error_code;
        session_object->stream_status = STREAM_NOT_STARTED;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerStartPlayCDI", " ERROR INVALID_CLIENT_HANDLE!!!"));

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerReadyToPlayCDI
 *  Description   : Handles the ready to play event from the verifier
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object,
 *                         PLAYER_SESSION_CLASS *session_object,
 *                         ULONG xconnection
 *  Changes       :
 *  Returns       : OK - succesful creation
 *
 ******************************************************************************/
static STATUS VodIpPlayerReadyToPlayCDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection)
{
    STATUS status = NOT_OK;

    status = SVMPlayerReadyToPlay(session_object);

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerReadyToPlayCDI", " status %d",status));

    if(OK == status)
    {
        ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = CW_OK;
    }
    else
    {
        ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = CW_NOT_OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerStopPlayCDI
 *  Description   : Handler for EV_PLAYER_STOP_PLAY
 *
 *  Parameters    : Input : void *pload - payload
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerStopPlayCDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = OK;
    SVM_PL_PLAYER_STOP svm_pl = {0};

    svm_pl.xconnection = session_object->xconn;
    svm_pl.player_object = player_object;
    svm_pl.session_object = session_object;
    svm_pl.xconn_stop = TRUE;

    OSQEasyPost(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_STOP);

    return status;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerSetPositionCDI
 *  Description   : Handler for EV_PLAYER_SET_POSITION
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object,
 *                          PLAYER_SESSION_CLASS *session_object,
 *                          ULONG offset,
 *                          UBYTE whence,
 *                          SHORT speed_numerator,
 *                          USHORT speed_denominator
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerSetPositionCDI(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator)
{

    STATUS status = NOT_OK;
    ULONG content_duration = 0;
    PLAYER_STREAM_STATUS stream_status = 0;
    USHORT player_error_code = 0;
    UBYTE extended_error_info = 0;
    UBYTE error_code = 0;
    ULONG ssrc = 0;
    LONG speed_numer = 0;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPositionCDI", "Requested Speed Num %d", speed_numerator));

    /* Make sure that the stream mode is not STREAM_NOT_STARTED */
    stream_status = session_object->stream_status;

    if ((session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE) && (stream_status != STREAM_NOT_STARTED))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPositionCDI", " p_session->xconn %d", session_object->xconn));

        ssrc = GenerateSSRC();

        ((VOD_IP_PLAYER_SESSION *)session_object)->ssrc = ssrc;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPositionCDI", " Position requested %d", offset));

        status = VCALGetParameter(session_object->vod_client_handle,
                              VCAL_PARAM_TYPE_CONTENT_DURATION,
                              (void *)&content_duration);

        if(OK == status)
        {
            if(offset > content_duration)
            {
                status = NOT_OK;
                player_error_code = IP_PLAYER_INVALID_POSITION;
            }
        }
        else
        {
            player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
        }

        if(OK == status)
        {
            VCALGetScale(session_object->vod_client_handle,
                         &speed_numer,
                         &player_error_code,
                         &error_code);

            speed_numerator = (SHORT)speed_numer;

            status = SendSetSpeedToSVM(player_object,
                                       session_object,
                                       TRUE,
                                       speed_numerator,
                                       speed_denominator,
                                       offset,
                                       ((VOD_IP_PLAYER_SESSION *)session_object)->session_object.speed_numerator,
                                       ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator);

            if(status == OK)
            {
                status = VCALSetPlayPosition(session_object->vod_client_handle,
                                         offset,
                                         INVALID_VCAL_SPEED_VALUE,
                                         INVALID_VCAL_SPEED_VALUE,
                                         &player_error_code,
                                         &extended_error_info,
                                         (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
                {
                    player_error_code = IP_PLAYER_SET_POSITION_ERROR;
                }
            }
            else
            {
                player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
            }
        }
    }
    else
    {
        player_error_code  = IP_PLAYER_INVALID_CLIENT_HANDLE;

        if(stream_status != STREAM_NOT_STARTED)
        {
            player_error_code  = IP_PLAYER_STREAM_NOT_YET_STARTED;
        }
    }

    if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
    {

        PL_PLAYER_SET_POSITION_FAILURE pl_set_pos_failure = {0};

        session_object->player_error = player_error_code;

        memset(&pl_set_pos_failure, 0, sizeof(pl_set_pos_failure));
        pl_set_pos_failure.player_handle = player_object->player_handle;
        pl_set_pos_failure.session_handle = session_object->session_handle;
        pl_set_pos_failure.error_code = player_error_code;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetPositionCDI", " ERROR !! player_error %d",player_error_code ));
        OSQEasyPost(&pl_set_pos_failure, sizeof(pl_set_pos_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);

    }

    return status;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerSetSpeedCDI
 *  Description   : Handler for EV_PLAYER_SET_SPEED
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object,
 *                          PLAYER_SESSION_CLASS *session_object,
 *                          SHORT speed_numerator,
 *                          USHORT speed_denominator,
 *                          ULONG position
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS VodIpPlayerSetSpeedCDI(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SET_SPEED_FAILURE pl_failure = {0};
    ULONG content_duration = 0;
    PLAYER_STREAM_STATUS stream_status = STREAM_NOT_STARTED;
    USHORT player_error_code = 0;
    UBYTE extended_error_info = 0;
    ULONG ssrc = 0;
    BOOLEAN discontinuity = FALSE;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeedCDI", "Requested Speed Num %d", speed_numerator));

    /* Make sure that the stream mode is not STREAM_NOT_STARTED */
    stream_status = session_object->stream_status;

    if ((session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE) && (stream_status != STREAM_NOT_STARTED))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeedCDI", " p_session->xconn %d", session_object->xconn));

        discontinuity = VodIpPlayerIsDiscontinuity((VOD_IP_PLAYER_SESSION *)session_object,
                                                   speed_numerator,
                                                   speed_denominator);

        if(TRUE == discontinuity)
        {
            ssrc = GenerateSSRC();

            ((VOD_IP_PLAYER_SESSION *)session_object)->ssrc = ssrc;
        }

        /* If request is to set position, speed together */
        if((CURRENT_POSITION != position) && (END_POSITION != position))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeedCDI", " Position requested %d", position));

            status = VCALGetParameter(session_object->vod_client_handle,
                                      VCAL_PARAM_TYPE_CONTENT_DURATION,
                                      (void *)&content_duration);

            if(OK == status)
            {
                if(position > content_duration)
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_INVALID_POSITION;
                }
            }
            else
            {
                player_error_code = IP_PLAYER_INTERN_ERROR;
            }

            if(OK == status)
            {
                ((VOD_IP_PLAYER_SESSION *)session_object)->jump_and_set_speed = TRUE;

                ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = AWAITING_CW;

                status = SendSetSpeedToSVM(player_object,
                                           session_object,
                                           TRUE,
                                           speed_numerator,
                                           speed_denominator,
                                           position,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->session_object.speed_numerator,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator);

                WaitForReadyToPlay(session_object, READY_TO_PLAY_TIMEOUT);

                if(((VOD_IP_PLAYER_SESSION *)session_object)->cw_status != CW_OK)
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_DECRYPTION_FAILURE;
                }
                else
                {

                    if(OK == status)
                    {
                        VCALSetParameter(session_object->vod_client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &((VOD_IP_PLAYER_SESSION *)session_object)->ssrc);
                        status = VCALSetPlayPosition(session_object->vod_client_handle,
                                                     position,
                                                     speed_numerator,
                                                     speed_denominator,
                                                     &player_error_code,
                                                     &extended_error_info,
                                                     (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                        if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
                        {
                            player_error_code = IP_PLAYER_SET_POSITION_ERROR;
                        }
                    }
                    else
                    {
                        player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
                    }
                }
            }
        }
        else if(0 == speed_numerator) /* PAUSE Speed - FIX ME !! - Replace Magic number */
        {
              status = SendSetSpeedToSVM(player_object,
                                         session_object,
                                         FALSE,
                                         speed_numerator,
                                         speed_denominator,
                                         position,
                                         ((VOD_IP_PLAYER_SESSION *)session_object)->session_object.speed_numerator,
                                         ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator);

              if(OK == status)
              {
                    status = VCALPause(session_object->vod_client_handle,
                                   &player_error_code,
                                   &extended_error_info,
                                   (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                    if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
                    {
                        player_error_code = IP_PLAYER_SETSPEED_ERROR;
                    }
              }
              else
              {
                player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
              }
        }
        else if(1 == speed_numerator)
        {
            /* Allow RESUME, only if not at EOS & if stream is not already in PLAY mode */
            if((stream_status != STREAM_REACHED_END) &&
               (stream_status != STREAM_PLAY))
            {
                if(TRUE == discontinuity)
                {
                    ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = AWAITING_CW;
                }

                status = SendSetSpeedToSVM(player_object,
                                           session_object,
                                           FALSE,
                                           speed_numerator,
                                           speed_denominator,
                                           position,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->session_object.speed_numerator,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator);

                if(TRUE == discontinuity)
                {
                    WaitForReadyToPlay(session_object, READY_TO_PLAY_TIMEOUT);
                }

                if(CW_OK != ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status)
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_DECRYPTION_FAILURE;
                }
                else
                {

                    if(OK == status)
                    {
                        ULONG position_in_msecs = 0;

                        SVMPlayerGetPosition(session_object, &position_in_msecs);
                        VCALSetParameter(session_object->vod_client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &((VOD_IP_PLAYER_SESSION *)session_object)->ssrc);

                        status = VCALContinue(session_object->vod_client_handle,
                                              position_in_msecs,
                                              &player_error_code,
                                              &extended_error_info,
                                              (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                        if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
                        {
                            player_error_code = IP_PLAYER_SETSPEED_ERROR;
                        }
                    }
                    else
                    {
                        player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
                    }
                }
            }
            else
            {
                status = NOT_OK;
                player_error_code = IP_PLAYER_INVALID_STREAM_OPERATION;
            }
        }
        else if(speed_numerator > 0)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeedCDI", " Attempting FastForward - Speed = %d", speed_numerator));

            if((STREAM_REWIND == stream_status) ||
               (STREAM_FF == stream_status) ||
               (STREAM_PAUSED == stream_status) ||
               (STREAM_PLAY == stream_status) ||
               (STREAM_REACHED_START == stream_status))
            {
                ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = AWAITING_CW;

                status = SendSetSpeedToSVM(player_object,
                                           session_object,
                                           FALSE,
                                           speed_numerator,
                                           speed_denominator,
                                           position,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->session_object.speed_numerator,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator);

                WaitForReadyToPlay(session_object, READY_TO_PLAY_TIMEOUT);

                if(((VOD_IP_PLAYER_SESSION *)session_object)->cw_status != CW_OK)
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_DECRYPTION_FAILURE;
                }
                else
                {

                    if(status == OK)
                    {
                        ULONG position_in_msecs = 0;

                        SVMPlayerGetPosition(session_object, &position_in_msecs);
                        VCALSetParameter(session_object->vod_client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &((VOD_IP_PLAYER_SESSION *)session_object)->ssrc);

                        status = VCALFastForward(session_object->vod_client_handle,
                                                 (LONG)speed_numerator,
                                                 position_in_msecs,
                                                 &player_error_code,
                                                 &extended_error_info,
                                                 (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                        if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
                        {
                            player_error_code = IP_PLAYER_SETSPEED_ERROR;
                        }
                    }
                    else
                    {
                        player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
                    }
                }
            }
            else
            {
                status = NOT_OK;
                player_error_code = IP_PLAYER_INVALID_STREAM_OPERATION;
            }
        }
        else if(speed_numerator < 0)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeedCDI", " Attempting Rewind - Speed = %d", speed_numerator));

            if((STREAM_REWIND == stream_status) ||
               (STREAM_FF == stream_status) ||
               (STREAM_PAUSED == stream_status) ||
               (STREAM_PLAY == stream_status) ||
               (STREAM_REACHED_END == stream_status))
            {
                ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = AWAITING_CW;

                status = SendSetSpeedToSVM(player_object,
                                           session_object,
                                           FALSE,
                                           speed_numerator,
                                           speed_denominator,
                                           position,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->session_object.speed_numerator,
                                           ((VOD_IP_PLAYER_SESSION *)session_object)->prev_speed_numerator);

                WaitForReadyToPlay(session_object, READY_TO_PLAY_TIMEOUT);

                if(CW_OK != ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status)
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_DECRYPTION_FAILURE;
                }
                else
                {
                    if(OK == status)
                    {
                        ULONG position_in_msecs = 0;

                        SVMPlayerGetPosition(session_object, &position_in_msecs);
                        VCALSetParameter(session_object->vod_client_handle, VCAL_PARAM_TYPE_VOD_SSRC, &((VOD_IP_PLAYER_SESSION *)session_object)->ssrc);

                        /* VCALFastBackward takes positive speed values - So (-1 * speed)*/
                        status = VCALFastBackward(session_object->vod_client_handle,
                                          (-1 * (LONG)speed_numerator),
                                          position_in_msecs,
                                          &player_error_code,
                                          &extended_error_info,
                                          (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));

                        if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
                        {
                            player_error_code = IP_PLAYER_SETSPEED_ERROR;
                        }
                    }
                    else
                    {
                        player_error_code = IP_PLAYER_SVM_INTERN_ERROR;
                    }
                }
            }
            else
            {
                status = NOT_OK;
                player_error_code = IP_PLAYER_INVALID_STREAM_OPERATION;
            }
        }
    }
    else
    {
        player_error_code  = IP_PLAYER_INVALID_CLIENT_HANDLE;

        if(STREAM_NOT_STARTED != stream_status)
        {
            player_error_code  = IP_PLAYER_STREAM_NOT_YET_STARTED;
        }
    }

    if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
    {
        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = player_error_code;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSetSpeedCDI", " Faillure player_error_code = %d", player_error_code));
        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
    }

    return status;
}
/*******************************************************************************
*  Function Name : VodIpPlayerGetPositionCDI
*  Description   : Returns the current play position
*
*  Parameters    : Input: PLAYER_CLASS *player_object,
*                         PLAYER_SESSION_CLASS *session_object,
*                  Output: ULONG *position_in_msecs
*
*  Changes       :
*  Returns       : STATUS
******************************************************************************/
STATUS VodIpPlayerGetPositionCDI(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 ULONG *position_in_msecs)
{
    STATUS status = NOT_OK;

    if(NULL != position_in_msecs)
    {

        status = SVMPlayerGetPosition(session_object, position_in_msecs);

        if(OK == status)
        {
            session_object->position_in_msec = *position_in_msecs;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerGetPositionCDI", " NULL parameter passed "));
    }

    return status;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerSessionDestroyCDI
 *  Description   : Handler for PLAYER_EV_SESSION_DESTROY
 *
 *  Parameters    : Input : player_object - PLAYER Object
 *                          session_object - SESSION Object
 *
 *  Changes       :
 *  Returns       : STATUS
 ******************************************************************************/
STATUS VodIpPlayerSessionDestroyCDI(PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure = {0};
    USHORT player_error_code = 0;
    UBYTE extended_error_info = 0;

    if(INVALID_VCAL_CLIENT_HANDLE != session_object->vod_client_handle)
    {
        /* Session creation allocates memory for playlist
              Free it here.
        */
        if(NULL != ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag)
        {
            CMIMemoryRelease(&(((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buffer_tag));
            ((VOD_IP_PLAYER_SESSION *)session_object)->playlist_buff_size = 0;
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroyCDI", "Allocated Playlist memory deallocated "));
        }

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroyCDI", " Calling VCALCloseClient ..."));

        status = VCALCloseClient(session_object->vod_client_handle,
                                 &player_error_code,
                                 &extended_error_info,
                                 (void *)&(((VOD_IP_PLAYER_SESSION *)session_object)->vcal_tag));
    }
    else
    {
        status = NOT_OK;
        player_error_code = IP_PLAYER_INVALID_CLIENT_HANDLE;
    }

    if((OK != status) && (VCAL_STATUS_IN_PROGRESS != status))
    {
        session_object->player_error = player_error_code;

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = player_error_code;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodIpPlayerSessionDestroyCDI", "Posting Session destroy failure to APP"));
        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodIpPlayerDestroyCDI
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
STATUS VodIpPlayerDestroyCDI(PLAYER_CLASS *player_object)
{
    STATUS status = ILLEGAL_PARAMETER;

    if((player_object != NULL) &&
       (player_object->player_handle != (ULONG)ILLEGAL_HANDLE))
    {
        player_object->player_handle = (ULONG)ILLEGAL_HANDLE;

        status = OK;
    }

    return status;
}

/*******************************************************************************
 *  Function Name : GenerateSSRC
 *
 *  Description   : This function generates SSRC
 *  Parameters    : None
 *
 *  Returns       : ULONG ssrc
 ******************************************************************************/
static ULONG GenerateSSRC(void)
{
    static ULONG ssrc = SSRC_START_VALUE - 1;

    if(SSRC_END_VALUE == ssrc)
    {
        ssrc = SSRC_START_VALUE - 1;
    }

    return ++ssrc;
}


/*******************************************************************************
 *
 *  Function Name : SendSessionCreateFailureToApplication
 *  Description   : This posts session create failure event to the application.
 *
 *  Parameters    : Input: ULONG player_handle,
 *                         ULONG session_handle,
 *                         USHORT player_error_code,
 *                         USHORT srm_error_code,
 *                         PL_PLAYER_SESSION_CREATE_FAILURE *pl_failure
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
 *  Function Name : SendSetSpeedToSVM
 *  Description   : This posts set speed event to the SVM.
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object,
 *                         PLAYER_SESSION_CLASS *session_object,
 *                         BOOLEAN jump,
 *                         SHORT requested_speed_num,
 *                         USHORT requested_speed_den,
 *                         ULONG position,
 *                         SHORT current_speed_num,
 *                         SHORT prev_speed_num
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SendSetSpeedToSVM(PLAYER_CLASS *player_object,
                                PLAYER_SESSION_CLASS *session_object,
                                BOOLEAN jump,
                                SHORT requested_speed_num,
                                USHORT requested_speed_den,
                                ULONG position,
                                SHORT current_speed_num,
                                SHORT prev_speed_num)
{
    SVM_PL_SYNC_RETURN ret_pay = {0};
    SVM_PL_PLAYER_SET_SPEED svm_pl = {0};
    ULONG ret_ev = 0;

    svm_pl.player_object = player_object;
    svm_pl.session_object = session_object;
    svm_pl.jump = jump;
    svm_pl.position = position;
    svm_pl.requested_speed_num = requested_speed_num;
    svm_pl.current_speed_num = current_speed_num;
    svm_pl.prev_speed_num = prev_speed_num;
    svm_pl.requested_speed_den = requested_speed_den;

    OSQEasyPostSync(&svm_pl, sizeof(svm_pl), SVM_EV_QUEUE, PLAYER_TASK, SVM_TASK, SVM_EV_PLAYER_SET_SPEED, &ret_ev, &ret_pay, sizeof(ret_pay));

    return ret_pay.status;
}

/*******************************************************************************
 *
 *  Function Name : SendStartPlayFailureToApplication
 *  Description   : This posts start play failure event to the application.
 *
 *  Parameters    : Input: ULONG player_handle,
 *                         ULONG session_handle,
 *                         USHORT player_error_code,
 *                         PL_PLAYER_PLAY_FAILURE *pl_failure
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
#ifdef CORE_FUTURE_USE
static void SendStartPlayFailureToApplication(ULONG player_handle,
                                              ULONG session_handle,
                                              USHORT player_error_code,
                                              PL_PLAYER_PLAY_FAILURE *pl_failure)
{

    memset(pl_failure, 0, sizeof(PL_PLAYER_PLAY_FAILURE));

    pl_failure->player_handle = player_handle;
    pl_failure->session_handle = session_handle;
    pl_failure->error_code = player_error_code;

    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
}
#endif /* CORE_FUTURE_USE */

/*******************************************************************************
 *
 *  Function Name : SendStopPlayFailureToApplication
 *  Description   : This posts stop play failure event to the application.
 *
 *  Parameters    : Input: ULONG player_handle,
 *                         ULONG session_handle,
 *                         USHORT player_error_code,
 *                         PL_PLAYER_STOP_FAILURE *pl_failure
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SendStopPlayFailureToApplication(ULONG player_handle,
                                              ULONG session_handle,
                                              USHORT player_error_code,
                                              PL_PLAYER_STOP_FAILURE *pl_failure)
{

    memset(pl_failure, 0, sizeof(PL_PLAYER_STOP_FAILURE));

    pl_failure->player_handle = player_handle;
    pl_failure->session_handle = session_handle;
    pl_failure->error_code = player_error_code;

    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
}

/*******************************************************************************
 *
 *  Function Name : SendStopPlayToSVM
 *  Description   : This posts stop play event to the SVM
 *
 *  Parameters    : Input: PLAYER_CLASS *player_object,
 *                         PLAYER_SESSION_CLASS *session_object,
 *                         USHORT player_error_code,
 *                         BOOLEAN xconn_stop,
 *                         SVM_PL_PLAYER_STOP *svm_pl
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void SendStopPlayToSVM(PLAYER_CLASS *player_object,
                              PLAYER_SESSION_CLASS *session_object,
                              USHORT player_error_code,
                              BOOLEAN xconn_stop,
                              SVM_PL_PLAYER_STOP *svm_pl)
{
    svm_pl->player_object = player_object;
    svm_pl->session_object = session_object;
    svm_pl->xconn_stop = xconn_stop;

    OSQEasyPost(svm_pl, sizeof(SVM_PL_PLAYER_STOP), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_STOP);
}

/*******************************************************************************
 *
 *  Function Name : ConvertSpeedToStreamStatus
 *
 *  Description   : This fucntion converts the speed numerator to
 *                  equivalent player stream status
 *
 *  Parameters    : Input: speed_num - Speed numerator
 *                  Output: stream_status - Player stream status
 *
 *  Changes       :
 *  Returns       : STATUS
 *******************************************************************************/
STATUS ConvertSpeedToStreamStatus(SHORT speed_num,
                                  PLAYER_STREAM_STATUS *stream_status)
{
    STATUS status = OK;

    if (0 == speed_num)
    {
        *stream_status = STREAM_PAUSED;
    }
    else if (1 == speed_num)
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
 *  Function Name : WaitForReadyToPlay
 *
 *  Description   : Waits for the ReadyToPlay event from the verifer
 *                  Incase of a timeout, forcefully call CORE_ReadyToPlay
 *  Parameters    : Input: PLAYER_SESSION_CLASS *session_object,
 *                         ULONG timeout
 *
 *  Returns       : None
 ******************************************************************************/
static void WaitForReadyToPlay(PLAYER_SESSION_CLASS *session_object, ULONG timeout)
{
   BOOLEAN timed_out = FALSE;
   ULONG start_ticks = 0;

#ifdef CLEAR_VOD
    ((VOD_IP_PLAYER_SESSION *)session_object)->cw_status = CW_OK;
#else
   start_ticks = OSTimeGet();

   while((((VOD_IP_PLAYER_SESSION *)session_object)->cw_status == AWAITING_CW) &&
         !(timed_out = Util_IsTimedOut(start_ticks, timeout)) )
   {
        OSTimeDly(3);
   }

   if(timed_out)
   {
#ifndef CLEAR_VOD
        CORE_ReadyToPlay(((PLAYER_SESSION_CLASS *)session_object)->xconn);
#endif
       PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " WaitForReadyToPlay", " Timed Out waiting for ReadyToPlay from verifier"));
   }
#endif

   return;
}

/*******************************************************************************
 *  Function Name : VodIpPlayerIsDiscontinuity
 *
 *  Description   : Given the speed to change, this function tells if there will
 *                  be a discontinuity
 *
 *  Parameters    : Input: VOD_IP_PLAYER_SESSION *vod_ip_player_session_object,
 *                         USHORT speed_num_to_set,
 *                         USHORT speed_den_to_set
 *
 *  Returns       : TRUE/FALSE
 ******************************************************************************/
BOOLEAN VodIpPlayerIsDiscontinuity(VOD_IP_PLAYER_SESSION *vod_ip_player_session_object,
                                   USHORT speed_num_to_set,
                                   USHORT speed_den_to_set)
{
    BOOLEAN discontinuity = TRUE;
    USHORT current_speed_num = vod_ip_player_session_object->session_object.speed_numerator;
    USHORT prev_speed_num = vod_ip_player_session_object->prev_speed_numerator;

    /* If PLAY-PAUSE-PLAY OR PAUSE then there is no discontunity*/
    if((speed_num_to_set == 1 && current_speed_num == 0 && prev_speed_num == 1)
        || (speed_num_to_set == 0))
    {
        discontinuity = FALSE;
    }

    return discontinuity;
}
#else

static char dummy = 0;

#endif /* IP_VOD_PLAYER_USED */


