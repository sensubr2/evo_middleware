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
*  Project Name        :  VOD over Cable
*  Task/Module Name    :  PLAYER
*  File Name           :  v_cable.c
*  Author              :  Felix J
*  Originated          :  Aug 31, 2007
*
*  Description         :  VOD Cable Player Implementation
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
#ifdef CABLE_VOD_PLAYER_USED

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
#include "device.h"
#include "hditype.h"
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
#include "hdiaudio.h"
#include "hdivideo.h"
#endif

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "apiprov.h"
#include "apiofs.h"
#include "mem_obj.h"
/* Intermodule includes */
#include "coretask.h"
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "vcal.h"
#include "v_cable.h"
#include "provmgr.h"
#include "oct_nq.h"
#ifdef CDI
#include "nwtype.h"
#include "nwapi.h"
#endif
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION
#include "player_ofsinterface.h"
#endif

#define CLEAR_CABLE_VOD_SESSION_CONFIGURATION  0

#define SCRAMBLED_CABLE_VOD_SESSION_CONFIGURATION  (TICKET_USAGE_FLAG | \
                                                    PAS_USAGE_FLAG)
#define INVALID_CA_PLAY_POSITION (0xFFFFFFFF)

#ifdef CHECK_VOD_STREAM_DISCONTINUITY
#define DEFAULT_AUDIO_DECODER_DEVICE_ID (0)
#define DEFAULT_VIDEO_DECODER_DEVICE_ID (0)
#endif

/* User-Agent string for HUAWEI VOD client */
#define HUAWEI_CABLE_VOD_USER_AGENT  "NDS-RTSP-CLIENT-DTV"
#define SECS_TO_MS (1000)

/* CQ899404 */
/* User-Agent string and DEFAULT_NETWORK_ID used for Seachange VOD client */
#define SEACHANGE_VOD_USER_AGENT "NDS RTSP"
#define DEFAULT_NETWORK_ID           0xffff


static STATUS PlayerConfigClientTBGCiscoCable( PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object);

static STATUS PlayerConfigClientCiscoTraxis(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object);



static STATUS PlayerConfigClientEventis(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object);


/* CQ1105460 */
static STATUS PlayerConfigClientHuaweiCable(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object);

static STATUS PlayerConfigClientSeachangeCable(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object);

 static STATUS PlayerConfigClientCableDummy(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object);

static STATUS PlayerConfigClientCableVision(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object);
static STATUS ConfigClientCiscoTraxis(USHORT *player_error_code,PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                        VCAL_CLIENT_CONFIG *client_config);

static STATUS ConfigClientTBGCiscoCable(USHORT *player_error_code,PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                        VCAL_CLIENT_CONFIG *client_config);
static STATUS ConfigClientEventis(USHORT *player_error_code,PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                        VCAL_CLIENT_CONFIG *client_config);


/* CQ1105460 */
static STATUS ConfigClientHuaweiCable(USHORT *player_error_code,PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                        VCAL_CLIENT_CONFIG *client_config);

static STATUS ConfigClientSeachangeCable(USHORT *player_error_code,PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object,
                                        VCAL_CLIENT_CONFIG *client_config);



typedef STATUS (*PF_PLAYER_SESSION_CREATE)(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object);



PF_PLAYER_SESSION_CREATE f_VodCablePlayerVendorSessionCreateandStart[] =
{
   PlayerConfigClientTBGCiscoCable,
   PlayerConfigClientCiscoTraxis,
   PlayerConfigClientCableDummy,
   PlayerConfigClientCableVision,
   PlayerConfigClientCableDummy,
   PlayerConfigClientEventis,
   PlayerConfigClientHuaweiCable,
   PlayerConfigClientSeachangeCable,
   PlayerConfigClientCableDummy,
   PlayerConfigClientCableDummy
};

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
static STATUS VodCablePlayerCreate(PLAYER_CLASS *player_object, ULONG player_handle);
static STATUS VodCablePlayerAcquireSessionObject(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodCablePlayerReleaseSessionObject(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static STATUS VodCablePlayerGetSessionObject(PLAYER_CLASS *player_object, ULONG session_handle, PLAYER_SESSION_CLASS **session_object);
static STATUS VodCablePlayerSessionCreate(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info);
static STATUS VodCablePlayerSessionCreateAndStart(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static STATUS VodCablePlayerSetSessionParam(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object,
                                     PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter_info);

static STATUS VodCablePlayerGetParameter(struct player_class *player_object,
                                         PLAYER_SESSION_CLASS *session_object,
                                         PLAYER_PRIV_PARAMETER_TYPE param_type,
                                         void *payload);

static STATUS VodCablePlayerStartPlay(PLAYER_CLASS *player_object,
                                      PLAYER_SESSION_CLASS *session_object,
                                      GENERIC_EVENT_REF ev_ref,
                                      ULONG start_pos,
                                      ULONG stop_pos,
                                      MEMORY_TAG play_url,
                                      USHORT play_url_length,
                                      SHORT speed_num,
                                      USHORT speed_den);

static STATUS VodCablePlayerReadyToPlay(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection);

static STATUS VodCablePlayerStopPlay(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object);

static STATUS VodCablePlayerSetPosition(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator);

static STATUS VodCablePlayerSetSpeed(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position);

static STATUS VodCablePlayerGetPosition(PLAYER_CLASS *player_object,
                                 PLAYER_SESSION_CLASS *session_object,
                                 ULONG *position);

static STATUS VodCablePlayerSessionDestroy(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object);

static STATUS VodCablePlayerDestroy(PLAYER_CLASS *player_object);

static STATUS VodCablePlayerGenericMessageHandler(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload);

static STATUS FreeCableGlobalStructureMemory(void);

extern STATUS GetEthernetMacAddress(UBYTE *ethernet_mac_address);


static STATUS SetHuaweiCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info);
static STATUS SetHarmonicCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info);
static STATUS SetTandbergCiscoCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info);
static STATUS SetCiscoTraxisCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info);

extern void ReportDiagnosticParameter(DIAGNOSTIC_TYPE diag_type, void *parameter);
extern STATUS XCGetDecoderByXconn(XCONNECTION xconnection, DEVICE_NO *decoder_no);


VOD_CABLE_PLAYER_CLASS g_vod_cable_player =
{
    {
        (USHORT)ILLEGAL_HANDLE, /* Player handle */
        VOD_CABLE_PLAYER,  /* Player Type */
        0,              /* Number of VOD-CABLE Player sessions in use */
        MAX_VOD_CABLE_PLAYER_SESSIONS, /* Maximum number of VOD-CABLE player sessions supported */
        NULL, /* callback fucntion to propagate media events to unified player agent    */
        VodCablePlayerCreate,
        PlayerGetType,
        VodCablePlayerAcquireSessionObject,
        VodCablePlayerReleaseSessionObject,
        VodCablePlayerGetSessionObject,
        VodCablePlayerSessionCreate,
        VodCablePlayerSessionCreateAndStart,
        VodCablePlayerSetSessionParam,
        VodCablePlayerStartPlay,
        PlayerNotifyPositionToVerifier,
        VodCablePlayerReadyToPlay,
        VodCablePlayerGenericMessageHandler,
        VodCablePlayerGetParameter,
        VodCablePlayerSetPosition,
        VodCablePlayerSetSpeed,
        VodCablePlayerGetPosition,
        PlayerGetSpeed,
        PlayerGetError,
        PlayerGetStreamStatus,
        VodCablePlayerStopPlay,
        VodCablePlayerSessionDestroy,
        VodCablePlayerDestroy
    },

    {{{0}}} /* Session Information */
};

/* Generic session creation info structure */
typedef struct _cable_session_info
{
   MEMORY_TAG  fecm_tag;
   MEMORY_TAG  phys_cont_tag;   /* For asset ID */
   MEMORY_TAG purchase_token_tag;
   MEMORY_TAG offering_id_tag;
   MEMORY_TAG service_name_tag;
   MEMORY_TAG http_cookie_tag;  /* Tag used to store the HTTP cookie i.e JSESSIONID */
   MEMORY_TAG service_heart_beat_url_tag; /* Tag used to store the URL to which the HTTP heart beats are to be sent */
   MEMORY_TAG vod_server_url_tag; /* tag used to store the VOD server URL */
   MEMORY_TAG vod_qam_ip_addr_tag; /* Tag used to store the VOD QAM IP */
   MEMORY_TAG vod_qam_ip_port_range_tag; /* Tag used to store the VOD QAM port range */
   PLAYER_PARAMETER_TUNING_INFO tuning_info; /* tuning parameters */
   PLAYER_PARAMETER_DELIVERY_INFO delivery_info; /* Delivery descriptor */
   PLAYER_PARAMETER_EVENT_REF event_ref; /* Event reference */
   PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC player_vendor_params;/* VOD Vendor Specific Params */
} CABLE_SESSION_INFO;

/* global varaible to store the Player paramters
These are set from APISetPlayerSessionParameter.*/
static CABLE_SESSION_INFO g_cable_session_info = {0};

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerCreate
 *  Description   : This function creates a Cable VOD Player.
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
static STATUS VodCablePlayerCreate(PLAYER_CLASS *player_object, ULONG player_handle)
{
    STATUS status = NOT_OK;
    UBYTE i = 0;

   /* initialize the CABLE_SESSION_INFO  variables to '0' */
    memset(&g_cable_session_info, '\0' , sizeof(CABLE_SESSION_INFO));

    status = PlayerGetInterfaceStatus();

    if(OK == status)
    {

            /* Validate the object passed */
            if(player_object == (PLAYER_CLASS *)&g_vod_cable_player)
            {
                g_vod_cable_player.player.player_handle = player_handle;

                for(; i < MAX_VOD_CABLE_PLAYER_SESSIONS; i++)
                {
                    g_vod_cable_player.vod_cable_session[i].session_object.in_use = FALSE;
                }

                status = OK;
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerCreate()"," - ERROR !! Invalid Player Object"));
            }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerCreate()"," - ERROR !! IP connectivity status = %d",status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerAcquireSessionObject
 *  Description   : Acquires a session object and returns the session handle.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                  Output : ULONG *handle
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodCablePlayerAcquireSessionObject(PLAYER_CLASS *player_object, ULONG *session_handle, PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    ULONG i = 0;

    if(player_object == (PLAYER_CLASS *)&g_vod_cable_player)
    {
        for(; i < MAX_VOD_CABLE_PLAYER_SESSIONS; i++)
        {
            if(FALSE == g_vod_cable_player.vod_cable_session[i].session_object.in_use)
            {
                *session_handle = i + 1;

                *session_object = (PLAYER_SESSION_CLASS *)&g_vod_cable_player.vod_cable_session[i];

                (*session_object)->session_handle = *session_handle;
                player_object->player_sessions_in_use += 1;
                (*session_object)->in_use = TRUE;
                (*session_object)->vod_client_handle = INVALID_VCAL_CLIENT_HANDLE;
                (*session_object)->position_in_msec = 0;

                ((VOD_CABLE_PLAYER_SESSION *)(*session_object))->vcal_tag.player_object = player_object;
                ((VOD_CABLE_PLAYER_SESSION *)(*session_object))->vcal_tag.session_object = *session_object;

                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerAcquireSessionObject()"," - ERROR !! Invalid Player Object"));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerReleaseSessionObject
 *  Description   : Releases the session object for further use.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *  Changes       :
 *  Returns       : OK - succesful creation
 *                  NOT_OK - If player session not found.
 *
 ******************************************************************************/
static STATUS VodCablePlayerReleaseSessionObject(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    if(player_object == (PLAYER_CLASS *)&g_vod_cable_player)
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
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerReleaseSessionObject()"," - ERROR !! Session Object not in use "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerReleaseSessionObject()","  - ERROR !! Invalid Player Object"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerGetSessionObject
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
static STATUS VodCablePlayerGetSessionObject(PLAYER_CLASS *player_object,
                                             ULONG session_handle,
                                             PLAYER_SESSION_CLASS **session_object)
{
    STATUS status = NOT_OK;
    ULONG i = 0;

    if(player_object == (PLAYER_CLASS *)&g_vod_cable_player)
    {
        for(; i < MAX_VOD_CABLE_PLAYER_SESSIONS; i++)
        {
            if(session_handle == g_vod_cable_player.vod_cable_session[i].session_object.session_handle)
            {
                *session_object = (PLAYER_SESSION_CLASS *)&g_vod_cable_player.vod_cable_session[i];
                status = OK;
                break;
            }
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGetSessionObject()","- ERROR !! Invalid Player Object"));
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerGenericMessageHandler
 *  Description   : A generic message handler for Cable Player.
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
 /*CQ:1277469:PIP Enabling multiple decoder based component control*/
static STATUS VodCablePlayerGenericMessageHandler(PLAYER_CLASS *player_object,
                                                  PLAYER_SESSION_CLASS *session_object,
                                                  void *generic_payload)
{
    PLAYER_GENERIC_MSG_PAYLOAD *msg = (PLAYER_GENERIC_MSG_PAYLOAD *)generic_payload;
    PLAYER_STREAM_STATUS stream_status = STREAM_NOT_STARTED;
    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;
    UBYTE error_code;
    STATUS status;
    PLAYER_PARAMETER_VOD_SERVER_URL vod_param;
    MEMORY_TAG vod_server_url;
    LONG speed = 0;
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
#ifdef CHECK_VOD_STREAM_DISCONTINUITY
    DEVICE_NO decoder = DEFAULT_VIDEO_DECODER_DEVICE_ID;
    status=XCGetDecoderByXconn(session_object->xconn, &decoder);
    if (status != OK)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodIpPlayerGenericMessageHandler()","ERROR !! "));

    }
#endif

    if(msg != NULL)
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

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()","  - ERROR !! Client creation failure"));
                }
                else
                {

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler", "Client Handle = 0x%X", session_object->vod_client_handle));

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler" ,"Session Configuration %d", session_object->session_configuration));

                    /*Get VOD URL*/
                    if(CMIMemoryRequest(&vod_server_url, NO_DISCARD, VOD_SERVER_URL_LENGTH) == OK)
                    {
                        if(CMIMemoryLock(vod_server_url, (void *)&vod_param.vod_server_url) == OK)
                        {
                            vod_param.vod_server_url_length = VOD_SERVER_URL_LENGTH;

                            VCALGetParameter(session_object->vod_client_handle,
                                             VCAL_PARAM_TYPE_VOD_CONTENT_URL,
                                             &vod_param);

                            session_object->content_url = vod_server_url;
                            session_object->content_url_length = vod_param.vod_server_url_length;

                            CMIMemoryUnlock(vod_server_url);
                        }

                    }

                    if(((VOD_CABLE_PLAYER_SESSION *)session_object)->flags & CLEAR_VOD_ASSET)
                    {
                        /* It would be better to have this parameter configurable from application */
                        session_object->session_configuration = CLEAR_CABLE_VOD_SESSION_CONFIGURATION;

                        status = OK;
                        player_error_code = 0;
                        error_code = 0;

                        /* For Clear VOD assets, we need not create ticket or receive metadata */
                    }
                    else
                    {
                        /* It would be better to have this parameter configurable from application */
                        session_object->session_configuration = SCRAMBLED_CABLE_VOD_SESSION_CONFIGURATION;

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler" ," Asset Id %s\n", ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID));
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler" ," Fecm Length = %d\n", ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm_len));

/* If assetID was set using CMIMem(set session param call), lets get it from there */
                        if(g_cable_session_info.fecm_tag != NULL)
                        {
                            if(OK != (status=CMIMemoryLock(g_cable_session_info.fecm_tag,
                                                           (void *)&((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm)))
                            {
                                PLAYER_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "VodCablePlayerGenericMessageHandler",
                                            " VCAL_EV_CLIENT_CREATION_STATUS: CMIMemoryLock(fecm_tag)Failed"));

                                player_error_code = IP_PLAYER_MEMORY_ERROR;

                                status = NOT_OK;

                            }
                        }
                        else
                        {
                                PLAYER_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "VodCablePlayerGenericMessageHandler",
                                            " VCAL_EV_CLIENT_CREATION_STATUS: fecm_tag was NULL"));
/* if the tag is NULL, it means that the fecm was set directly from the app and */
/* not using set session param. So we set the status as OK and go ahead and access */
/* the pointer below */
                                status = OK;

                        }


/* If assetID was set using CMIMem(set session param call), lets get it from there */
                        if(g_cable_session_info.phys_cont_tag != NULL)
                        {
                            if(OK != (status=CMIMemoryLock(g_cable_session_info.phys_cont_tag,
                                                   (void *)&((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID)))
                            {
                                PLAYER_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "VodCablePlayerGenericMessageHandler",
                                            " VCAL_EV_CLIENT_CREATION_STATUS: CMIMemoryLock(phys_cont_tag )Failed"));

                                player_error_code = IP_PLAYER_MEMORY_ERROR;
                                status = NOT_OK;

                            }
                        }
                        else
                        {
                                PLAYER_MSG((CORE_SEVERITY_NONE,
                                            INS_FILE_LINE,
                                            "VodCablePlayerGenericMessageHandler",
                                            " VCAL_EV_CLIENT_CREATION_STATUS: phys_cont_tag was NULL"));
/* if the tag is NULL, it means that the fecm was set directly from the app and */
/* not using set session param. So we set the status as OK and go ahead and access */
/* the pointer below */

                                status = OK;
                        }



                        if(OK == status)
                        {
                            session_params.assetID = ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID;
                            session_params.assetID_len = ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID_len;
                            session_params.fecm = ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm;
                            session_params.fecm_len = ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm_len;
                            session_params.session_configuration = SCRAMBLED_CABLE_VOD_SESSION_CONFIGURATION;
                            session_params.playlist_buffer_tag = NULL;
                            session_params.playlist_buff_size = 0;


                            status = CreateSession(&session_params,
                                                   &player_error_code,
                                                   &error_code);
                        }

                        if(status != OK)
                        {
                           ReportDiagnosticParameter(VOD_SESSION_FAILURES_COUNT, NULL);
                        }

                    }

                    if(status != OK)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"v_cable.c,\t VodCablePlayerGenericMessageHandler()" ," Session creation failure"));

                        SendSessionCreateFailureToApplication(player_object->player_handle,
                                                              session_object->session_handle,
                                                              player_error_code,
                                                              0,
                                                              &pl_failure);

                        VCALCloseClient(session_object->vod_client_handle,
                                        &player_error_code,
                                        &error_code,
                                        (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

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

                        if(g_cable_session_info.fecm_tag != NULL)
                        {
                            CMIMemoryUnlock(g_cable_session_info.fecm_tag);
                        }

                        if(g_cable_session_info.phys_cont_tag != NULL)
                        {
                            CMIMemoryUnlock(g_cable_session_info.phys_cont_tag);
                        }

                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - Session created successfully SessHandle = %d", pl_success.session_handle));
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
                     /* CQ 793222 */
                    /* In case of TSTV playback the playback start in PAUSE or
                       Rewind mode so change the stream status accordingly */

                    if(OK == VCALGetScale(session_object->vod_client_handle,
                                          &speed,
                                          &player_error_code,
                                          &error_code))
                    {
                        if( speed == 1 )
                        {
                            session_object->stream_status = STREAM_PLAY;
                        }
                        else if( speed < 0 )
                        {
                            session_object->stream_status = STREAM_REWIND;
                        }
                        else if( speed == 0 )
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

                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_SUCCESS);
                }
                else
                {
                    PL_PLAYER_PLAY_FAILURE pl_failure;

                    /* Need to handle EOS scenarios here, bcoz people may try to play
                       again after EOF */
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - ERROR !! - VCAL_EV_START_PLAY_STATUS"));

                    player_error_code = msg->player_error_code; /* ULive01712034 */

                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;


                    pl_failure.error_code = player_error_code;

                    if (player_error_code == IP_PLAYER_CRITICAL_ERROR)
                    {
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler()"," - Critical Error"));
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

                if(OK == status)
                {
                    PL_PLAYER_SET_SPEED_SUCCESS pl_success;

                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    session_object->player_error = 0;

                    session_object->stream_status = stream_status;

                    /* Disable / Enable subtitle here based on the stream status */

                    if(stream_status == STREAM_PLAY)
                    {
                        PlayerSubtitleControl(player_object, session_object, PLAYER_SUBTITLE_RESUME);
                    }
                    else
                    {
                        PlayerSubtitleControl(player_object,session_object, PLAYER_SUBTITLE_SUSPEND);
                    }

                    VCALGetScale(session_object->vod_client_handle,
                                 &speed,
                                 &player_error_code,
                                 &error_code);

                    session_object->speed_numerator = (SHORT)speed;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler()","SetSpeed to %d", session_object->speed_numerator));

                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);
                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_SUCCESS);
                }
                else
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

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGenericMessageHandler()","SetPosition speed set to %d", session_object->speed_numerator));

                    /* update stream styatus also as per speed */

#ifdef CHECK_VOD_STREAM_DISCONTINUITY
                    /* CQ 1138995 - In case of Jump, we need to stop the decoders and start it again
                                       so that decoding always starts at closed GOP boundary, i.e with I frame. */
                    if(STREAM_NOT_STARTED == stream_status)
                    {
                        HDIStopAudioXt(decoder);
                        HDIStopVideoXt(decoder, FZ_FRAME);
                        HDIStartAudioXt(decoder);

                        HDIStartVideoXt(decoder);
                    }
#endif

                    if(speed == 1)
                    {
                        session_object->stream_status = STREAM_PLAY;
                    }
                    else
                    {
                        if(speed > 1)
                        {
                            session_object->stream_status = STREAM_FF;
                        }
                        else
                        {
                            if(speed < 0)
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

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - VCAL_EV_SET_PLAY_POSITION_STATUS - OK"));

                    memset(&pl_success, 0, sizeof(pl_success));
                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_SUCCESS);
                }
                else
                {
                    PL_PLAYER_SET_POSITION_FAILURE pl_failure;
                    player_error_code = IP_PLAYER_ERROR;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - ERROR !! VCAL_EV_SET_PLAY_POSITION_STATUS - %d", status));

                    memset(&pl_failure, 0, sizeof(pl_failure));

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;

                    VCALGetError(session_object->vod_client_handle, &player_error_code);

                    pl_failure.error_code = player_error_code;

                    /*
                    If we are not able to set the Position let the stream_status
                    have previous value , if it is set to error ,
                    next trick mode commands will not work as it checks for stream status
                    */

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
                    stream_status_change_payload.stream_status  = (USHORT)stream_status;

                    /* Update the session object with the stream status */
                    session_object->stream_status = stream_status;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - Posting EOS/BOS to APP StreamStatus = %d", stream_status));
                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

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

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," Session destroy success posted to APP"));
                }
                else
                {
                    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure;

                    session_object->player_error = IP_PLAYER_ERROR;

                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;
                    pl_failure.error_code = IP_PLAYER_ERROR;
                    OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," Session destroy failure to APP"));
                }
                break;

            case VCAL_EV_STOP_PLAY_STATUS:
                if (OK == status)
                {
                    PL_PLAYER_STOP_SUCCESS pl_success;

                    session_object->stream_status = STREAM_STOPPED;
                    session_object->player_error = 0;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - Stop successful"));

                    memset(&pl_success, 0, sizeof(pl_success));
                    pl_success.player_handle = player_object->player_handle;
                    pl_success.session_handle = session_object->session_handle;
                    UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                    OSQEasyPost(&pl_success, sizeof(pl_success), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_SUCCESS);
                }
                else
                {
                    PL_PLAYER_STOP_FAILURE pl_failure;

                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," Stop failure, status 0x[%x]", status));

                    memset(&pl_failure, 0, sizeof(pl_failure));
                    pl_failure.player_handle = player_object->player_handle;
                    pl_failure.session_handle = session_object->session_handle;

                    VCALGetError(session_object->vod_client_handle, &player_error_code);

                    pl_failure.error_code = player_error_code;

                    if (player_error_code == IP_PLAYER_CRITICAL_ERROR)

                    {
                       PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()","Critical Error"));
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
                        HDIStartAudioXt(DEFAULT_AUDIO_DECODER_DEVICE_ID);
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
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," - Posting STREAM_REACHED_LIVE_PLAY_POINT to APP StreamStatus = %d", stream_status));
                        UpdatePlayerInfotoAMS( session_object->stream_status , session_object->xconn);

                        OSQEasyPost(&stream_status_change_payload, sizeof(stream_status_change_payload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STREAM_STATUS_CHANGE);
                    }
                }
                break;

            case VCAL_EV_SERVER_ANNOUNCE:
            {
                PL_PLAYER_STREAM_STATUS_CHANGE pl_failure;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," Announce error "));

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
                /* CQ 769887 */
                PL_PLAYER_HEARTBEAT_STATUS pl_status;

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGenericMessageHandler()"," Server Ping status %d ",msg->player_error_code));

                memset(&pl_status, 0, sizeof(pl_status));
                pl_status.player_handle = player_object->player_handle;
                pl_status.session_handle = session_object->session_handle;

                /* CQ 769887 For KBW the APP will close the session if the status code
                   is not 0 . Note this status code has to be enhanced so if other
                   projects can decide whether to close the session or not based on
                   this status code */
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
            default:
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
 *  Function Name : CableVodPlayerVcalCallback
 *  Description   : VOD Client Abstraction Layer(VCAL) callback for Cable VOD Player.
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
static void CableVodPlayerVcalCallback(ULONG client_handle,
                                       ULONG event,
                                       const void *event_payload,
                                       ULONG event_payload_size,
                                       STATUS vcal_status,
                                       USHORT player_error_code,
                                       USHORT extended_error_code,
                                       void *tag)
{
    PL_PLAYER_GENERIC_MESSAGE os_msg;
    MEMORY_TAG cable_msg_cmm_tag;
    PLAYER_GENERIC_MSG_PAYLOAD *cable_msg = NULL;
    UBYTE *payload_ptr = NULL;
    STATUS status = NOT_OK;

    PLAYER_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "CableVodPlayerVcalCallback()",
                "    START   client handle [%x]",
                client_handle));


    if(tag != NULL)
    {
        os_msg.player_handle = ((CABLE_PLAYER_VCAL_TAG *)tag)->player_object->player_handle;
        os_msg.session_handle = ((CABLE_PLAYER_VCAL_TAG *)tag)->session_object->session_handle;

        /* Request memory for the generic_payload in PL_PLAYER_GENERIC_MESSAGE */
        status = CMIMemoryRequest(&cable_msg_cmm_tag,
                                  NO_DISCARD,
                                  sizeof(PLAYER_GENERIC_MSG_PAYLOAD));

        if(OK == status)
        {
            status = CMIMemoryLock(cable_msg_cmm_tag, (void *)&cable_msg);

            if(OK == status)
            {
                cable_msg->event = event;
                cable_msg->event_payload_size = 0;
                cable_msg->extended_error_code = extended_error_code;
                cable_msg->status = vcal_status;
                cable_msg->player_error_code = player_error_code;
                cable_msg->event_payload = NULL;
            }
            else
            {
                status = NOT_OK;
                CMIMemoryRelease(&cable_msg_cmm_tag);/* CQ 892889 */
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "CableVodPlayerVcalCallback()",
                           " - ERROR !! Memory Lock failure "));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CableVodPlayerVcalCallback()"," ERROR !! Memory Allocation failure"));
        }

        if((OK == status) && (event_payload_size > 0) && (cable_msg != NULL))
        {
            status = CMIMemoryRequest(((MEMORY_TAG *)&(cable_msg->event_payload)),
                                      NO_DISCARD,
                                      event_payload_size);

            if(OK == status)
            {
                if(CMIMemoryLock(cable_msg->event_payload, (void *)&payload_ptr) == OK)
                {
                    memcpy(payload_ptr, event_payload, event_payload_size);

                    CMIMemoryUnlock(cable_msg->event_payload);

                    cable_msg->event_payload_size = event_payload_size;
                    /* CQ 892889 */
                    CMIMemoryUnlock(cable_msg_cmm_tag);
                }
                else
                {
                    /* CQ 892889 */
                    PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "CableVodPlayerVcalCallback()",
                               " ERROR !! Memory Lock failure for event_payload"));

                    status = NOT_OK;
                    CMIMemoryRelease(&(cable_msg->event_payload));
                    CMIMemoryUnlock(cable_msg_cmm_tag);
                    CMIMemoryRelease(&cable_msg_cmm_tag);
                }
            }
            else
            {
                status = NOT_OK;
                /* CQ 892889 */
                CMIMemoryUnlock(cable_msg_cmm_tag);
                CMIMemoryRelease(&cable_msg_cmm_tag);

                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "CableVodPlayerVcalCallback()",
                            "- MEMORY ALLOC failure for event_payload"));
            }
        }

        if(OK == status)
        {
            /* This memory is freed in the player task */
            os_msg.generic_payload = cable_msg_cmm_tag;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "CableVodPlayerVcalCallback()",
                        " - Posting Generic Msg with Event = %d to PLAYER ",
                        event));


            /* CQ 892889 */
            if(OS_NO_ERR != OSQEasyPost((void *)&os_msg,
                            sizeof(PL_PLAYER_GENERIC_MESSAGE),
                            PLAYER_EV_QUEUE,
                            PLAYER_TASK,
                            PLAYER_TASK,
                            PLAYER_EV_GENERIC_MESSAGE))
            {
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            " CableVodPlayerVcalCallback()","OSQEasyPost failed for PLAYER_EV_GENERIC_MESSAGE"));

                if(event_payload_size >0)
                {
                    status = CMIMemoryLock(cable_msg_cmm_tag, (void *)&cable_msg);
                    if(OK == status)
                    {
                        if(NULL != ((PLAYER_GENERIC_MSG_PAYLOAD *)cable_msg->event_payload))
                        {
                            CMIMemoryRelease(&cable_msg->event_payload);
                        }
                        CMIMemoryUnlock(cable_msg_cmm_tag);
                        CMIMemoryRelease(&cable_msg_cmm_tag);
                    }
                }
                else if(NULL != cable_msg_cmm_tag)
                {
                    CMIMemoryRelease(&cable_msg_cmm_tag);
                }
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CableVodPlayerVcalCallback()"," ERROR !! Not posting message status = %d", status));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "CableVodPlayerVcalCallback()"," - ERROR !! TAG = NULL - Invalid parameter"));
    }
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerSessionCreate
 *  Description   : Session creation handler for Cable VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           SESSION_CREATE_INFO session_info
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodCablePlayerSessionCreate(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object,
                                          SESSION_CREATE_INFO session_info)
{
    STATUS status = NOT_OK;
#ifdef OCT_USED
    USHORT length_to_copy = 0;
    PROVISION_INFORMATION prov_info;
    UBYTE indx=0, size=3;
    OCT_SERVER_INFORMATION serv_info[3];
    OCT_SERVER_INFO_LIST serv_list;
    UBYTE last_used_ins = 0xFF;
    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;

    VCAL_CLIENT_CONFIG client_config;

    if(CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO == session_info.cable_vod.vendor_type)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionCreate()","INFO!!! TANDBERG_CABLE_VOD_CLIENT"));

        client_config.client_type = TANDBERG_CABLE_VOD_CLIENT;

        /* If both NDS Asset ID and TDG Asset ID are same, then this can be removed */
        if(session_info.cable_vod.vod_vsp.params.offering_id_len >= MAX_OFFERING_ID_STRING_LENGTH)
        {
            length_to_copy = MAX_OFFERING_ID_STRING_LENGTH;
        }
        else
        {
            length_to_copy = session_info.cable_vod.vod_vsp.params.offering_id_len;
        }

        memset(client_config.config.tdg_config_params.offering_id, 0, MAX_OFFERING_ID_STRING_LENGTH);

        memcpy(client_config.config.tdg_config_params.offering_id,
               session_info.cable_vod.vod_vsp.params.offering_id,
               length_to_copy);

        if(session_info.cable_vod.vod_vsp.params.service_name_length >= MAX_SERVICE_NAME_STRING_LENGTH)
        {
            length_to_copy = MAX_SERVICE_NAME_STRING_LENGTH;
        }
        else
        {
            length_to_copy = session_info.cable_vod.vod_vsp.params.service_name_length;
        }

        memset(client_config.config.tdg_config_params.service_name, 0, MAX_SERVICE_NAME_STRING_LENGTH);

        memcpy(client_config.config.tdg_config_params.service_name,
               session_info.cable_vod.vod_vsp.params.service_name,
               length_to_copy);

        /* Add the trailor check here */
        if(session_info.cable_vod.flags & TRAILER)
        {
            client_config.config.tdg_config_params.content_type = CONTENT_TYPE_TRAILER;
        }
        else
        {
            client_config.config.tdg_config_params.content_type = CONTENT_TYPE_FEATURE;
        }

        memset(client_config.config.tdg_config_params.srm_url, 0, MAX_SRM_URL_STRING_LENGTH);
        memset(client_config.config.tdg_config_params.stb_mac_addr, 0, MAX_MAC_ADDRESS_STRING_LENGTH);
        memset(client_config.config.tdg_config_params.user_agent, 0, MAX_USER_AGENT_STRING_LENGTH);
        memset(client_config.config.tdg_config_params.sgw_url, 0, MAX_SGW_URL_STRING_LENGTH);

        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        status =  GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SRM_INFO,
                                           &prov_info,
                                           &last_used_ins);

        if(OK == status)
        {

/* ULive00665737 */
            length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) )+
                               strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                               strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                               URL_SYNTAX_CHARACTERS_LEN );

            if(MAX_SRM_URL_STRING_LENGTH > length_to_copy)
            {

                strcat(client_config.config.tdg_config_params.srm_url,
                       (char *)prov_info.server_name_list.oct_server_info[0].protocol);

                strcat(client_config.config.tdg_config_params.srm_url, "://");

                strcat(client_config.config.tdg_config_params.srm_url,
                       (char *)prov_info.server_name_list.oct_server_info[0].server);

                strcat(client_config.config.tdg_config_params.srm_url, ":");

                strcat(client_config.config.tdg_config_params.srm_url,
                       (char *)prov_info.server_name_list.oct_server_info[0].port);

                /* Units in Seconds */
                client_config.config.tdg_config_params.srm_timeout
                    = prov_info.server_name_list.oct_server_info[0].timeout;

                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSessionCreate()",
                            "  srm_timeout = %d ",
                            client_config.config.tdg_config_params.srm_timeout));

                DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SRM_SERVER_PROTOCOL);
            }
            else
            {
                status = NOT_OK;
                player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
            }

        }
        else
        {
            player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
        }

        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        if(OK == status)
        {
            status = GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SC_GW_INFO,
                                              &prov_info,
                                              &last_used_ins);

            if(OK == status)
            {

/* ULive00665737 */
                length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) )+
                                   strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                                   strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                                   URL_SYNTAX_CHARACTERS_LEN );


                if(MAX_SGW_URL_STRING_LENGTH > length_to_copy)
                {

                    if(prov_info.server_name_list.oct_server_info[0].protocol[0]!=0)
                    {
                        strcat(client_config.config.tdg_config_params.sgw_url,
                               (char *)prov_info.server_name_list.oct_server_info[0].protocol);
                        strcat(client_config.config.tdg_config_params.sgw_url,"://");
                    }

                    strcat(client_config.config.tdg_config_params.sgw_url,
                           (char *)prov_info.server_name_list.oct_server_info[0].server);

                    strcat(client_config.config.tdg_config_params.sgw_url,":");

                    strcat(client_config.config.tdg_config_params.sgw_url,
                           (char *)prov_info.server_name_list.oct_server_info[0].port);

                    DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SCGW_SERVER_PROTOCOL);
                }
                else
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;
                }
            }
            else
            {
                player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;
            }
        }

        if(OK == status)
        {
            status = GetStbMacAddress((UBYTE *)(client_config.config.tdg_config_params.stb_mac_addr), PLAIN_TEXT_FORMAT);


            if(OK == status)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSessionCreate()",
                            " - STB MAC Address is %s",
                            client_config.config.tdg_config_params.stb_mac_addr));

                /* FIX ME!! This string identifies the RTSP user agent..
                   So, it's better that RTSP decides this */
                strcpy(client_config.config.tdg_config_params.user_agent, "OpenTV VOD 1");

                client_config.config.tdg_config_params.group_id = session_info.cable_vod.group_id;
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSessionCreate()",
                            " - ERROR !!! Unable to get MAC Address "));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "VodCablePlayerSessionCreate()",
                        " - ERROR !!! Unable to get SRM IP Address "));
        }

    }
    else if(CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS == session_info.cable_vod.vendor_type)
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionCreate()","INFO!!! CISCO_CABLE_VOD_CLIENT"));

        client_config.client_type = CISCO_CABLE_VOD_CLIENT;

        /* If both NDS Asset ID and TDG Asset ID are same, then this can be removed */
        if(session_info.cable_vod.vod_vsp.cisco_session_params.offering_id_len >= MAX_OFFERING_ID_STRING_LENGTH)
        {
            length_to_copy = MAX_OFFERING_ID_STRING_LENGTH;
        }
        else
        {
            length_to_copy = session_info.cable_vod.vod_vsp.cisco_session_params.offering_id_len;
        }

        memset(client_config.config.aster_config_params.offering_id, 0, MAX_OFFERING_ID_STRING_LENGTH);

        memcpy(client_config.config.aster_config_params.offering_id,
               session_info.cable_vod.vod_vsp.cisco_session_params.offering_id,
               length_to_copy);

        memset(client_config.config.aster_config_params.srm_url, 0, MAX_SRM_URL_STRING_LENGTH);
        memset(client_config.config.aster_config_params.stb_mac_addr, 0, MAX_MAC_ADDRESS_STRING_LENGTH);
        memset(client_config.config.aster_config_params.user_agent, 0, MAX_USER_AGENT_STRING_LENGTH);
        memset(client_config.config.aster_config_params.sgw_url, 0, MAX_SGW_URL_STRING_LENGTH);

        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        status =  GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SRM_INFO, &prov_info, &last_used_ins);

        if(OK == status)
        {

/* ULive00665737 */
            length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) ) +
                               strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                               strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                               URL_SYNTAX_CHARACTERS_LEN );

            if(MAX_SRM_URL_STRING_LENGTH > length_to_copy)
            {

                strcat(client_config.config.aster_config_params.srm_url,
                       (char *)prov_info.server_name_list.oct_server_info[0].protocol);

                strcat(client_config.config.aster_config_params.srm_url, "://");

                strcat(client_config.config.aster_config_params.srm_url,
                       (char *)prov_info.server_name_list.oct_server_info[0].server);

                strcat(client_config.config.aster_config_params.srm_url, ":");

                strcat(client_config.config.aster_config_params.srm_url,
                       (char *)prov_info.server_name_list.oct_server_info[0].port);

                /* Units in Seconds */
                client_config.config.aster_config_params.srm_timeout
                    = prov_info.server_name_list.oct_server_info[0].timeout;

                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSessionCreate()",
                            "  srm_timeout = %d ",
                            client_config.config.tdg_config_params.srm_timeout));

                DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SRM_SERVER_PROTOCOL);
            }
            else
            {
                status = NOT_OK;
                player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
            }
        }
        else
        {
            player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
        }

        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        if(OK == status)
        {
            status = GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SC_GW_INFO, &prov_info, &last_used_ins);

            if(OK == status)
            {
/* ULive00665737 */
                length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) ) +
                                   strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                                   strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                                   URL_SYNTAX_CHARACTERS_LEN );

                if(MAX_SGW_URL_STRING_LENGTH > length_to_copy)
                {

                    if(prov_info.server_name_list.oct_server_info[0].protocol[0]!=0)
                    {
                        strcat(client_config.config.aster_config_params.sgw_url,
                               (char *)prov_info.server_name_list.oct_server_info[0].protocol);

                        strcat(client_config.config.aster_config_params.sgw_url, "://");
                    }

                    strcat(client_config.config.aster_config_params.sgw_url,
                           (char *)prov_info.server_name_list.oct_server_info[0].server);

                    strcat(client_config.config.aster_config_params.sgw_url, ":");

                    strcat(client_config.config.aster_config_params.sgw_url,
                           (char *)prov_info.server_name_list.oct_server_info[0].port);

                    DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SCGW_SERVER_PROTOCOL);
                }
                else
                {
                    status = NOT_OK;
                    player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;
                }

            }
            else
            {
                player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;
            }
        }

        if(OK == status)
        {
            status = GetStbMacAddress((UBYTE *)(client_config.config.aster_config_params.stb_mac_addr), PLAIN_TEXT_FORMAT);

            if(OK == status)
            {
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSessionCreate()",
                            " - STB MAC Address is %s",
                            client_config.config.aster_config_params.stb_mac_addr));

                /* FIX ME!! This string identifies the RTSP user agent..
                   So, it's better that RTSP decides this */
                strcpy(client_config.config.aster_config_params.user_agent,
                       "Cisco VOD Client 1");

                client_config.config.aster_config_params.group_id
                    = session_info.cable_vod.group_id;
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "VodCablePlayerSessionCreate()",
                            " - ERROR !!! Unable to get MAC Address "));
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "VodCablePlayerSessionCreate()",
                        " - ERROR !!! Unable to get SRM IP Address "));
        }
    }

    client_config.vcal_event_cb = CableVodPlayerVcalCallback;

    ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID
                        = session_info.cable_vod.assetID;

    ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID_len
                        = session_info.cable_vod.assetID_len;

    ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm
                        = session_info.cable_vod.fecm;

    ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm_len
                        = session_info.cable_vod.fecm_len;

    ((VOD_CABLE_PLAYER_SESSION *)session_object)->group_id
                        = session_info.cable_vod.group_id;

    ((VOD_CABLE_PLAYER_SESSION *)session_object)->flags
                        = session_info.cable_vod.flags;


    if(OK == status)
    {
        /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                  &client_config,
                                  (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS == status)
        {
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionCreate()"," - SUCCESS !!! "));
        }
        else
        {
            player_error_code = IP_PLAYER_CLIENT_CREATE_FAILURE;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionCreate()"," - ERROR !! Client creation failure, status is %u",status));
        }
    }

    if(status != OK)
    {
        PL_PLAYER_SESSION_CREATE_FAILURE pl_failure;

        session_object->stream_status = STREAM_NOT_STARTED;
        session_object->player_error = player_error_code;

        SendSessionCreateFailureToApplication(player_object->player_handle,
                                              session_object->session_handle,
                                              player_error_code,
                                              NOT_OK,
                                              &pl_failure);
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "VodCablePlayerSessionCreate()",
                    " - ERROR !!! Status = %d ",
                    status));
    }

#endif /* OCT_USED */

    return status;
}
/*******************************************************************************
 *
 *  Function Name : HandlePlayerSessionCreationFailure
 *  Description   : This posts player event to the application creating the payload.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/

void HandlePlayerSessionCreationFailure(PLAYER_CLASS *player_object,
                                                PLAYER_SESSION_CLASS *session_object,
                                                USHORT player_error_code)
{

    PL_PLAYER_SESSION_CREATE_FAILURE pl_failure;

    session_object->stream_status = STREAM_NOT_STARTED;
    session_object->player_error = player_error_code;

    SendSessionCreateFailureToApplication(player_object->player_handle,
                                          session_object->session_handle,
                                          player_error_code,
                                          NOT_OK, &pl_failure);
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "VodCablePlayerSessionCreate()",
                " - ERROR !!! player_error_code = %d ", player_error_code));
}

/*******************************************************************************
 *
 *  Function Name : ConfigClientCiscoTraxis
 *  Description   : Configure the client_config for vendor type
 *                  CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS.
 *
 *  Parameters    : Input  :USHORT *player_error_code,
 *                            PLAYER_CLASS *,PLAYER_SESSION_CLASS *
 *                          VCAL_CLIENT_CONFIG *
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientCiscoTraxis(USHORT *player_error_code, PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    VCAL_CLIENT_CONFIG *client_config)
{
    STATUS status = NOT_OK;
#ifdef OCT_USED
    USHORT length_to_copy = 0;
    UBYTE *offering_id_ptr = NULL;
    PROVISION_INFORMATION prov_info;
    UBYTE indx=0, size=3;
    OCT_SERVER_INFORMATION serv_info[3];
    OCT_SERVER_INFO_LIST serv_list;
    UBYTE last_used_ins = 0xFF;
    BOOLEAN false = FALSE;

    do
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ConfigClientCiscoTraxis()",
                    "INFO!!! CISCO_CABLE_VOD_CLIENT"));

        client_config->client_type = CISCO_CABLE_VOD_CLIENT;

        /* CQ 772108 */
        client_config->vcal_event_cb = CableVodPlayerVcalCallback;

        /* offering_id_tag */
        /* If both NDS Asset ID and TDG Asset ID are same, then this can be removed */

        if(g_cable_session_info.offering_id_tag == NULL)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        " ConfigClientCiscoTraxis()",
                        "offering_id_tag - NULL"));
            break;
        }

        if((status = CMIMemoryLock(g_cable_session_info.offering_id_tag, (void *)&offering_id_ptr))
            != OK )
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientCiscoTraxis(), offering_id_tag ",
                        "Lock- FAIL"));
            break;
        }

        if(g_cable_session_info.player_vendor_params.vod_vsp.cab_trx_cis.offering_id_len
           >= MAX_OFFERING_ID_STRING_LENGTH)
        {
            length_to_copy = MAX_SERVICE_NAME_STRING_LENGTH;
        }
        else
        {
            length_to_copy =
            g_cable_session_info.player_vendor_params.vod_vsp.cab_trx_cis.offering_id_len;
        }

    /* was not being updated in the normal create flow */
        client_config->config.aster_config_params.offering_id_len = length_to_copy;

        memset(client_config->config.aster_config_params.offering_id,
               0,
               MAX_OFFERING_ID_STRING_LENGTH);

        memcpy(client_config->config.aster_config_params.offering_id,
               offering_id_ptr,
               length_to_copy);

    /* unlock the memory which was locked above here */
        if( CMIMemoryUnlock(g_cable_session_info.offering_id_tag) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientCiscoTraxis(), offering_id_tag ",
                        "UnLock- FAIL"));
        }


        memset(client_config->config.aster_config_params.srm_url,
               0,
               MAX_SRM_URL_STRING_LENGTH);

        memset(client_config->config.aster_config_params.stb_mac_addr,
               0,
               MAX_MAC_ADDRESS_STRING_LENGTH);

        memset(client_config->config.aster_config_params.user_agent,
               0,
               MAX_USER_AGENT_STRING_LENGTH);

        memset(client_config->config.aster_config_params.sgw_url,
               0,
               MAX_SGW_URL_STRING_LENGTH);

        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        status =  GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SRM_INFO,
                                          &prov_info,
                                          &last_used_ins);

        if(OK != status)
        {
            *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientCiscoTraxis()",
                        " - ERROR !!! Unable to get SRM IP Address "));

            break;
        }

/* ULive00665737 */
        length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                           URL_SYNTAX_CHARACTERS_LEN );

        if(MAX_SRM_URL_STRING_LENGTH <= length_to_copy)
        {
            status = NOT_OK;
           *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientCiscoTraxis()",
                        " - ERROR !!! SRM URL is Too LONG to COPY "));

            break;
        }

        strcat(client_config->config.aster_config_params.srm_url,
               (char *)prov_info.server_name_list.oct_server_info[0].protocol);

        strcat(client_config->config.aster_config_params.srm_url, "://");

        strcat(client_config->config.aster_config_params.srm_url,
               (char *)prov_info.server_name_list.oct_server_info[0].server);

        strcat(client_config->config.aster_config_params.srm_url, ":");

        strcat(client_config->config.aster_config_params.srm_url,
               (char *)prov_info.server_name_list.oct_server_info[0].port);

        /* Units in Seconds */
        client_config->config.aster_config_params.srm_timeout
            = prov_info.server_name_list.oct_server_info[0].timeout;

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ConfigClientCiscoTraxis()",
                    "  srm_timeout = %d ",
                    client_config->config.tdg_config_params.srm_timeout));

        DVBSI_UpdateActiveServerInstance(last_used_ins,
                                         (USHORT)SRM_SERVER_PROTOCOL);


        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        status = NOT_OK;

        status = GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SC_GW_INFO,
                                          &prov_info,
                                          &last_used_ins);

        if(OK != status)
        {
            *player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientCiscoTraxis()",
                        " - ERROR !!! Unable to get SGW IP Address "));

            break;
        }

/* ULive00665737 */
        length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                           URL_SYNTAX_CHARACTERS_LEN );

        if(MAX_SGW_URL_STRING_LENGTH <= length_to_copy)
        {
            status = NOT_OK;
           *player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientCiscoTraxis()",
                        " - ERROR !!! SGW URL is Too LONG to COPY "));

            break;
        }


        if(prov_info.server_name_list.oct_server_info[0].protocol[0]!=0)
        {
            strcat(client_config->config.aster_config_params.sgw_url,
                   (char *)prov_info.server_name_list.oct_server_info[0].protocol);

            strcat(client_config->config.aster_config_params.sgw_url, "://");
        }

        strcat(client_config->config.aster_config_params.sgw_url,
               (char *)prov_info.server_name_list.oct_server_info[0].server);

        strcat(client_config->config.aster_config_params.sgw_url, ":");

        strcat(client_config->config.aster_config_params.sgw_url,
               (char *)prov_info.server_name_list.oct_server_info[0].port);

        DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SCGW_SERVER_PROTOCOL);


        status = GetStbMacAddress((UBYTE *)(client_config->config.aster_config_params.stb_mac_addr), PLAIN_TEXT_FORMAT);

        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientCiscoTraxis()",
                        " - ERROR !!! Unable to get MAC Address "));
            break;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "VodCablePlayerSessionCreate()",
                    " - STB MAC Address is %s",
                    client_config->config.aster_config_params.stb_mac_addr));

        /* FIX ME!! This string identifies the RTSP user agent..
           So, it's better that RTSP decides this */
        strcpy(client_config->config.aster_config_params.user_agent,
               "Cisco VOD Client 1");

        client_config->config.aster_config_params.group_id =
            ((VOD_CABLE_PLAYER_SESSION *)session_object)->group_id;

    }while(false);

#endif

    return status;

}
/*******************************************************************************
 *
 *  Function Name : ConfigClientTBGCiscoCable
 *  Description   : Configure the client_config for vendor type
 *                  CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO.
 *
 *  Parameters    : Input  :USHORT *player_error_code,
 *                            PLAYER_CLASS *,PLAYER_SESSION_CLASS *
 *                          VCAL_CLIENT_CONFIG *
 *                         Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientTBGCiscoCable(USHORT *player_error_code, PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    VCAL_CLIENT_CONFIG *client_config)
{

    STATUS status = NOT_OK;
#ifdef OCT_USED
    USHORT length_to_copy = 0;
    UBYTE *offering_id_ptr = NULL;
    UBYTE *service_name_ptr = NULL;
    PROVISION_INFORMATION prov_info;
    UBYTE indx=0, size=3;
    OCT_SERVER_INFORMATION serv_info[3];
    OCT_SERVER_INFO_LIST serv_list;
    UBYTE last_used_ins = 0xFF;
    BOOLEAN false = FALSE;

    do
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "ConfigClientTBGCiscoCable()",
                    "INFO!!! TANDBERG_CABLE_VOD_CLIENT"));

        client_config->client_type = TANDBERG_CABLE_VOD_CLIENT;

        /* CQ 772108 */
        client_config->vcal_event_cb = CableVodPlayerVcalCallback;

        /* offering_id_tag */
        if(g_cable_session_info.offering_id_tag == NULL)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoCable()",
                        "offering_id_tag - NULL"));

            break;
        }

        if((status = CMIMemoryLock(g_cable_session_info.offering_id_tag, (void *)&offering_id_ptr)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoCable(), offering_id_tag ",
                        "Lock- FAIL"));
            break;
        }

        if(g_cable_session_info.player_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len
            >= MAX_OFFERING_ID_STRING_LENGTH)
        {
            length_to_copy = MAX_SERVICE_NAME_STRING_LENGTH;
        }
        else
        {
            length_to_copy
            = g_cable_session_info.player_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len;
        }

        /* was not being updated in the normal create flow */
        client_config->config.tdg_config_params.offering_id_len = length_to_copy;

        memset(client_config->config.tdg_config_params.offering_id,
               0,
               MAX_OFFERING_ID_STRING_LENGTH);

        memcpy(client_config->config.tdg_config_params.offering_id,
               offering_id_ptr,
               length_to_copy);

        /* unlock the memory which was locked above here */
        if( CMIMemoryUnlock(g_cable_session_info.offering_id_tag) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoCable(), offering_id_tag ",
                        "UnLock- FAIL"));
        }



        /* service_name_tag */
        if(g_cable_session_info.service_name_tag == NULL)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoCable()",
                        "service_name_tag - NULL"));
            break;
        }

        if((status = CMIMemoryLock(g_cable_session_info.service_name_tag, (void *)&service_name_ptr)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoCable(), service_name_tag",
                        "Lock- FAIL"));
            break;
        }

        if(g_cable_session_info.player_vendor_params.vod_vsp.cab_tdg_cis.service_name_length
           >= MAX_SERVICE_NAME_STRING_LENGTH)
        {
            length_to_copy = MAX_SERVICE_NAME_STRING_LENGTH;
        }
        else
        {
            length_to_copy
            = g_cable_session_info.player_vendor_params.vod_vsp.cab_tdg_cis.service_name_length;
        }

        /* was not being updated in the normal create flow */
        client_config->config.tdg_config_params.service_name_length
        = length_to_copy;

        memset(client_config->config.tdg_config_params.service_name,
                0,
                MAX_SERVICE_NAME_STRING_LENGTH);

        memcpy(client_config->config.tdg_config_params.service_name,
               service_name_ptr,
               length_to_copy);

        /* unlock the memory which was locked above here */
        if( CMIMemoryUnlock(g_cable_session_info.service_name_tag) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientTBGCiscoCable(), service_name_tag ",
                        "UnLock- FAIL"));
        }



    /* Add the trailor check here */
        if((((VOD_CABLE_PLAYER_SESSION *)session_object)->flags) & TRAILER)
        {
            client_config->config.tdg_config_params.content_type
            = CONTENT_TYPE_TRAILER;
        }
        else
        {
            client_config->config.tdg_config_params.content_type
            = CONTENT_TYPE_FEATURE;
        }

        memset(client_config->config.tdg_config_params.srm_url,
               0,
               MAX_SRM_URL_STRING_LENGTH);

        memset(client_config->config.tdg_config_params.stb_mac_addr,
               0,
               MAX_MAC_ADDRESS_STRING_LENGTH);

        memset(client_config->config.tdg_config_params.user_agent,
               0,
               MAX_USER_AGENT_STRING_LENGTH);

        memset(client_config->config.tdg_config_params.sgw_url,
               0,
               MAX_SGW_URL_STRING_LENGTH);

        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        status =  GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SRM_INFO,
                                           &prov_info,
                                           &last_used_ins);

        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoCable()",
                        " - ERROR !!! Unable to get SRM IP Address "));

            *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;

            break;
        }

/* ULive00665737 */
        length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                           URL_SYNTAX_CHARACTERS_LEN );

        if(MAX_SRM_URL_STRING_LENGTH <= length_to_copy)
        {
            status = NOT_OK;
           *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoCable()",
                        " - ERROR !!! SRM URL is Too LONG to COPY "));

            break;
        }

        strcat(client_config->config.tdg_config_params.srm_url,
               (char *)prov_info.server_name_list.oct_server_info[0].protocol);

        strcat(client_config->config.tdg_config_params.srm_url, "://");

        strcat(client_config->config.tdg_config_params.srm_url,
               (char *)prov_info.server_name_list.oct_server_info[0].server);

        strcat(client_config->config.tdg_config_params.srm_url, ":");

        strcat(client_config->config.tdg_config_params.srm_url,
               (char *)prov_info.server_name_list.oct_server_info[0].port);

        /* Units in Seconds */
        client_config->config.tdg_config_params.srm_timeout
        = prov_info.server_name_list.oct_server_info[0].timeout;

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ConfigClientTBGCiscoCable()",
                    "  srm_timeout = %d ",
                    client_config->config.tdg_config_params.srm_timeout));

        DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SRM_SERVER_PROTOCOL);


        serv_list.oct_server_info = serv_info;
        serv_list.index = indx;
        serv_list.size = size;
        prov_info.server_name_list = serv_list;

        status = NOT_OK;

        status = GetOCTServerInformation((PRIV_PROV_INFO_TYPE)SC_GW_INFO,
                                         &prov_info,
                                         &last_used_ins);

        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoCable()",
                        " - ERROR !!! Unable to get SGW IP Address "));

            *player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;

            break;
        }

/* ULive00665737 */
        length_to_copy = ( strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].protocol) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].server) ) +
                           strlen( (const char *)(prov_info.server_name_list.oct_server_info[0].port) ) +
                           URL_SYNTAX_CHARACTERS_LEN );

        if(MAX_SGW_URL_STRING_LENGTH <= length_to_copy)
        {
            status = NOT_OK;
           *player_error_code = IP_PLAYER_SGW_INFO_UNAVAILABLE;

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoCable()",
                        " - ERROR !!! SGW URL is Too LONG to COPY "));

            break;
        }


        if(prov_info.server_name_list.oct_server_info[0].protocol[0]!=0)
        {
            strcat(client_config->config.tdg_config_params.sgw_url,
                   (char *)prov_info.server_name_list.oct_server_info[0].protocol);

            strcat(client_config->config.tdg_config_params.sgw_url,"://");
        }

        strcat(client_config->config.tdg_config_params.sgw_url,
               (char *)prov_info.server_name_list.oct_server_info[0].server);

        strcat(client_config->config.tdg_config_params.sgw_url,":");

        strcat(client_config->config.tdg_config_params.sgw_url,
               (char *)prov_info.server_name_list.oct_server_info[0].port);

        DVBSI_UpdateActiveServerInstance(last_used_ins, (USHORT)SCGW_SERVER_PROTOCOL);

        status = NOT_OK;

        status = GetStbMacAddress
                 ((UBYTE *)(client_config->config.tdg_config_params.stb_mac_addr), PLAIN_TEXT_FORMAT);


        if(OK != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientTBGCiscoCable()",
                        " - ERROR !!! Unable to get MAC Address "));
            break;
        }

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ConfigClientTBGCiscoCable()",
                    " - STB MAC Address is %s",
                    client_config->config.tdg_config_params.stb_mac_addr));

        /* FIX ME!! This string identifies the RTSP user agent..
        So, it's better that RTSP decides this */
        strcpy(client_config->config.tdg_config_params.user_agent, "OpenTV VOD 1");

        client_config->config.tdg_config_params.group_id =
        ((VOD_CABLE_PLAYER_SESSION *)session_object)->group_id;


    }while(false);

#endif

    return status;


}
/*******************************************************************************
 *
 *  Function Name : ConfigClientEventis
 *  Description   : Configure the client_config for vendor type
 *                  CABLE_VOD_VENDOR_TYPE_HARMONIC_EVENTIS.
 *
 *  Parameters    : Input  :USHORT *player_error_code,
 *                            PLAYER_CLASS *,PLAYER_SESSION_CLASS *
 *                          VCAL_CLIENT_CONFIG *
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientEventis(USHORT *player_error_code, PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    VCAL_CLIENT_CONFIG *client_config)
{

    PRIV_PROV_SERVER_INFO_LIST server_info_list;
    PRIV_PROV_SERVER_INFO  server_info[1];
    PRIV_PROV_SERVER_INFO_LIST_EX server_info_list_ex;/*CQ964348*/
    PRIV_PROV_SERVER_INFO_EX  server_info_ex[1];
    STATUS status = NOT_OK;
    UBYTE  *purchase_token = NULL;
    BOOLEAN false = FALSE;

    do
    {
        client_config->client_type = EVENTIS_CABLE_VOD_CLIENT;

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " ConfigClientEventis()",
                    "-EVENTIS_CABLE_VOD_CLIENT"));

        client_config->vcal_event_cb = CableVodPlayerVcalCallback;


        /* purchase token */
        if(g_cable_session_info.purchase_token_tag == NULL)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientEventis()",
                        "purchase_token_tag- NULL"));
            break;
        }

        if((status = CMIMemoryLock(g_cable_session_info.purchase_token_tag, (void *)&purchase_token)) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientEventis()",
                        "Lock- FAIL"));
            break;
        }

        strcpy( (char *)client_config->config.eventis_config_params.purchase_token,
                (const char*) purchase_token);

        /* unlock the memory which was locked above here */
        if( CMIMemoryUnlock(g_cable_session_info.purchase_token_tag) != OK)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientEventis(), purchase_token_tag",
                        "UnLock- FAIL"));
        }


        memset(client_config->config.eventis_config_params.srm_url,
                0,
                MAX_SRM_URL_STRING_LENGTH);

        memset(&server_info[0], 0 ,sizeof(server_info));
        server_info_list.oct_server_info = server_info;
        server_info_list.index = 0;
        server_info_list.size = 1;

        /* CQ964348: For KBW Netfront sets the SRM IP address with core using
         APISetProvisionInformation() and core internally queries it . Till now
         APP was using SRM_INFO but from now it will use SRM_INFO_EX so
         here we check both because backward compatibility shud be there
         the if part can be removed once KBW moves to main on both core and engine */

        status = GetProvisionInformation(PRIV_SRM_INFO, &server_info_list, FALSE);

        if(OK == status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientEventis()",
                        "get SRM status = %d , IP Address   %s",
                        status,server_info[0].server));

            strcat(client_config->config.eventis_config_params.srm_url,
                   (char *)server_info[0].protocol);

            strcat(client_config->config.eventis_config_params.srm_url,"://");

            strcat(client_config->config.eventis_config_params.srm_url,
                   (char *)server_info[0].server);

            strcat(client_config->config.eventis_config_params.srm_url,":");

            strcat(client_config->config.eventis_config_params.srm_url,
                   (char *)server_info[0].port);

            client_config->config.eventis_config_params.srm_timeout
            = server_info[0].timeout; /* Units in Seconds */
        }
        else
        {
            /* CQ964348: SRM_INFO not present so check whether SRM_INFO_EX is present */

            memset(&server_info_ex[0], 0 ,sizeof(server_info_ex));
            server_info_list_ex.oct_server_info_ex = server_info_ex;
            server_info_list_ex.index = 0;
            server_info_list_ex.size = 1;

            status = GetProvisionInformation(PRIV_SRM_INFO_EX, &server_info_list_ex, TRUE);

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " ConfigClientEventis()",
                        "get SRM status = %d , IP Address   %s",
                        status,server_info_ex[0].server));

            if(OK != status)
            {
                *player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE; /* IP ?? */
                break;
            }

            strcat(client_config->config.eventis_config_params.srm_url,
                   (char *)server_info_ex[0].protocol);

            strcat(client_config->config.eventis_config_params.srm_url,"://");

            strcat(client_config->config.eventis_config_params.srm_url,
                   (char *)server_info_ex[0].server);

            strcat(client_config->config.eventis_config_params.srm_url,":");

            strcat(client_config->config.eventis_config_params.srm_url,
                   (char *)server_info_ex[0].port);

            client_config->config.eventis_config_params.srm_timeout
            = server_info_ex[0].timeout; /* Units in Seconds */

        }


        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ConfigClientEventis()",
                    "  srm_timeout = %d srm_url = %s",
                    client_config->config.eventis_config_params.srm_timeout,
                    client_config->config.eventis_config_params.srm_url));

        client_config->config.eventis_config_params.group_id
        = ((VOD_CABLE_PLAYER_SESSION *)session_object)->group_id;

        strcpy(client_config->config.eventis_config_params.user_agent,
               "NGOD_EVENTIS_V1");

        strcpy(client_config->config.eventis_config_params.StreamControlProto,
               "Rtsp");

        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " ConfigClientEventis() ",
                    "vendorType = %d purchase_token_tag = %d  smart_card_id = %lu stb_serial_no = %lu "
                    , g_cable_session_info.player_vendor_params.vendor_type
                    , g_cable_session_info.purchase_token_tag
                    , g_cable_session_info.player_vendor_params.vod_vsp.cab_eventis.smart_card_id
                    , g_cable_session_info.player_vendor_params.vod_vsp.cab_eventis.stb_serial_no));


        client_config->config.eventis_config_params.client_id
        = g_cable_session_info.player_vendor_params.vod_vsp.cab_eventis.smart_card_id;

        client_config->config.eventis_config_params.stb_serial_no
        = g_cable_session_info.player_vendor_params.vod_vsp.cab_eventis.stb_serial_no;
    }while(false);


    return status;
}

/* CQ1105460 */
/*******************************************************************************
 *
 *  Function Name : ConfigClientHuaweiCable
 *  Description   : Configure the client_config for vendor type
 *                  CABLE_VOD_VENDOR_TYPE_HUAWEI.
 *
 *  Parameters    : Input  :USHORT *player_error_code,
 *                            PLAYER_CLASS *,PLAYER_SESSION_CLASS *
 *                          VCAL_CLIENT_CONFIG *
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientHuaweiCable(USHORT *player_error_code, PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    VCAL_CLIENT_CONFIG *client_config)
{
    UBYTE *vod_server_url = NULL;
    UBYTE *http_cookie = NULL;
    UBYTE *service_heart_beat_url = NULL;
    UBYTE *qam_ip_addr = NULL;
    STATUS status = OK;
    ULONG bytes_to_copy = 0;
    BOOLEAN flag = FALSE;

    session_object = session_object;

  do{
        if(NULL != client_config)
        {
            memset(&client_config->config.huawei_config_params, 0, sizeof(client_config->config.huawei_config_params));

            client_config->client_type = HUAWEI_VOD_CLIENT;
            client_config->config.huawei_config_params.transport_type = CABLE_TYPE;

            client_config->vcal_event_cb = CableVodPlayerVcalCallback;

            strcpy((char *)client_config->config.huawei_config_params.user_agent,
                    HUAWEI_CABLE_VOD_USER_AGENT);

            if((NULL != g_cable_session_info.http_cookie_tag) &&
                (OK == CMIMemoryLock(g_cable_session_info.http_cookie_tag , (void **)&http_cookie)))
            {
                if((bytes_to_copy = strlen((char *)http_cookie)) < MAX_HTTP_COOKIE_LENGTH)
                {
                    strncpy((char *)client_config->config.huawei_config_params.http_cookie,
                               (char *)http_cookie, bytes_to_copy);

                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ConfigClientHuawei() ",
                               "HTTP cookie  Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_cable_session_info.http_cookie_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_cable_session_info.http_cookie_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ConfigClientHuawei() ",
                             "Http cookie Memory Lock failure or Parameter not set"));
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                status = NOT_OK;
                break;
            }

            bytes_to_copy = 0;

            if((NULL != g_cable_session_info.service_heart_beat_url_tag ) &&
               (OK == CMIMemoryLock(g_cable_session_info.service_heart_beat_url_tag, (void **)&service_heart_beat_url)))
            {
                if((bytes_to_copy = strlen((char *)service_heart_beat_url)) < MAX_SERVICE_HEARTBEAT_URL_LEN)
                {
                    strncpy((char *)client_config->config.huawei_config_params.service_heart_beat_url,
                            (char *)service_heart_beat_url, bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                                " ConfigClientHuawei() ",
                                "Service heart beat URL  Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_cable_session_info.service_heart_beat_url_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_cable_session_info.service_heart_beat_url_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE,
                            " ConfigClientHuawei() ",
                            "Service Heart-beat URL Memory Lock failure or parameter not set"));
                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

            bytes_to_copy = 0;

            if((NULL != g_cable_session_info.vod_server_url_tag) &&
                (OK == CMIMemoryLock(g_cable_session_info.vod_server_url_tag, (void **)&vod_server_url)))
            {
                if((bytes_to_copy = strlen((char *)vod_server_url)) < MAX_VOD_SERVER_URL_STRING_LEN)
                {
                    strncpy((char *)client_config->config.huawei_config_params.vod_server_url,
                            (char *)vod_server_url,
                             bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientHuawei() ",
                               "VOD SERVER URL Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_cable_session_info.vod_server_url_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_cable_session_info.vod_server_url_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientHuawei() ",
                            "VOD Server URL Memory Lock failure or parameter not set "));
                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

            bytes_to_copy = 0;

            if((NULL != g_cable_session_info.vod_qam_ip_addr_tag) &&
                (OK == CMIMemoryLock(g_cable_session_info.vod_qam_ip_addr_tag, (void **)&qam_ip_addr)))
            {
                if((bytes_to_copy = strlen((char *)qam_ip_addr)) < MAX_QAM_IP_ADDR_LENGTH)
                {
                    strncpy((char *)client_config->config.huawei_config_params.ip_addr,
                           (char *)qam_ip_addr,
                           bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_CAUTION, INS_FILE_LINE, " ConfigClientHuawei() ",
                               "VOD QAM IP ADDR  Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_cable_session_info.vod_qam_ip_addr_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_cable_session_info.vod_qam_ip_addr_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientHuawei() ",
                          " VOD QAM IP ADDR Memory Lock failure or parameter not set "));
                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

            bytes_to_copy = 0;

            qam_ip_addr = NULL;

            if((NULL != g_cable_session_info.vod_qam_ip_port_range_tag) &&
                (OK == CMIMemoryLock(g_cable_session_info.vod_qam_ip_port_range_tag, (void **)&qam_ip_addr)))
            {
                if((bytes_to_copy = strlen((char *)qam_ip_addr)) < MAX_QAM_IP_PORT_RANGE_LENGTH)
                {
                    strncpy((char *)client_config->config.huawei_config_params.ip_port_range,
                           (char *)qam_ip_addr,
                           bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientHuawei() ",
                                "VOD QAM IP PORT RANGE Length exceeds limit" ));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_cable_session_info.vod_qam_ip_port_range_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_cable_session_info.vod_qam_ip_port_range_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " ConfigClientHuawei() ",
                           "%s", (bytes_to_copy > MAX_QAM_IP_PORT_RANGE_LENGTH) ? "VOD QAM IP PORT RANGE Length exceeds limit" : "Memory Lock failure Or parameter not set "));
                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

           /* Application sets the heart-beat interval in secs we have to convert to milliseconds */
            client_config->config.huawei_config_params.service_heartbeat_interval = (g_cable_session_info.player_vendor_params.vod_vsp.cab_huawei.service_heartbeat_interval * SECS_TO_MS);

            /* CQ 793222 */
            if((((VOD_CABLE_PLAYER_SESSION *)session_object)->flags) & TSTV_ASSET)
            {
                /* If the Asset is a TSTV asset then APP would have set the asset flags
                   so check and set the config params */

                client_config->config.huawei_config_params.content_type = CONTENT_TYPE_TSTV;
            }
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ConfigClientHuawei() ",
                       "Invalid Input Parameter"));
        }
    }while(flag);
    return status;
}

/* CQ899404 */
/*******************************************************************************
 *
 *  Function Name : ConfigClientSeachangeCable
 *  Description   : Configure the client_config for vendor type
 *                  VOD_VENDOR_TYPE_SEACHANGE.
 *
 *  Parameters    : Input  :USHORT *player_error_code,
 *                            PLAYER_CLASS *,PLAYER_SESSION_CLASS *
 *                          VCAL_CLIENT_CONFIG *
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS ConfigClientSeachangeCable(USHORT *player_error_code, PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object,
                                    VCAL_CLIENT_CONFIG *client_config)
{
    UBYTE *vod_server_url = NULL;
    STATUS status = OK;
    ULONG bytes_to_copy = 0;


  do{
        if(NULL != client_config)
        {
            memset(&client_config->config.seachange_config_params, 0, sizeof(SEACHANGE_VOD_CONFIG));

            client_config->client_type = SEACHANGE_VOD_CLIENT;
            client_config->config.seachange_config_params.transport_type = CABLE_TYPE;

            client_config->vcal_event_cb = CableVodPlayerVcalCallback;

            strcpy((char *)client_config->config.seachange_config_params.user_agent,
                    SEACHANGE_VOD_USER_AGENT);



            bytes_to_copy = 0;

            if((NULL != g_cable_session_info.vod_server_url_tag) &&
                (OK == CMIMemoryLock(g_cable_session_info.vod_server_url_tag, (void **)&vod_server_url)))
            {
                if((bytes_to_copy = strlen((char *)vod_server_url)) < MAX_VOD_SERVER_URL_STRING_LEN)
                {
                    strncpy((char *)client_config->config.seachange_config_params.vod_server_url,
                            (char *)vod_server_url,
                             bytes_to_copy);
                }
                else
                {
                    PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ConfigClientSeachangeCable() ",
                               "VOD SERVER URL Length exceeds limit"));
                    status = NOT_OK;
                    CMIMemoryUnlock(g_cable_session_info.vod_server_url_tag);
                    *player_error_code = IP_PLAYER_MEMORY_ERROR;
                    break;
                }
                CMIMemoryUnlock(g_cable_session_info.vod_server_url_tag);
            }
            else
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ConfigClientSeachangeCable() ",
                            "VOD Server URL Memory Lock failure or parameter not set "));
                status = NOT_OK;
                *player_error_code = IP_PLAYER_MEMORY_ERROR;
                break;
            }

            client_config->config.seachange_config_params.stb_serial_no
                   = g_cable_session_info.player_vendor_params.vod_vsp.seachange.stb_serial_no;


            client_config->config.seachange_config_params.group_id
                    = ((VOD_CABLE_PLAYER_SESSION *)session_object)->group_id;

            client_config->config.seachange_config_params.content_duration
                    = ((VOD_CABLE_PLAYER_SESSION *)session_object)->content_duration;

            status = GetStbMacAddress((UBYTE *)(client_config->config.seachange_config_params.stb_mac_addr), PLAIN_TEXT_FORMAT);


            if(OK != status)
            {
                PLAYER_MSG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "ConfigClientSeachangeCable()",
                            " - ERROR !!! Unable to get MAC Address "));
                break;
            }

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ConfigClientSeachangeCable()",
                        " - STB MAC Address is %s",
                        client_config->config.seachange_config_params.stb_mac_addr));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, " ConfigClientSeachangeCable() ",
                       "Invalid Input Parameter"));
        }
    }while(0);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : SetHarmonicCableVendorSpecificParams
 *  Description   : Copies all the Huawei Vendor specific params into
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

static STATUS SetHarmonicCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    STATUS status = NOT_OK;
    UBYTE *param_ptr = NULL;
    UBYTE purchase_token_length = 0;
    BOOLEAN flag = FALSE;

    /* This being a Core internal helper function we are not doing any NULL check intentionally */
    do
    {
        purchase_token_length = (UBYTE)strlen((const char*)parameter_info->vod_vendor_params.vod_vsp.cab_eventis.purchase_token) + 1;

        if((parameter_info->vod_vendor_params.vod_vsp.cab_eventis.purchase_token != NULL)
                 && (purchase_token_length <= MAX_ASSET_ID_STRING_LENGTH))
        {
            status = CMIMemoryRequest(&g_cable_session_info.purchase_token_tag, NO_DISCARD, purchase_token_length);

            if(OK == status)
            {
                status = CMIMemoryLock(g_cable_session_info.purchase_token_tag,(void *)&param_ptr);

                if(OK == status)
                {
                    strcpy((char *)param_ptr,
                           (char *)parameter_info->vod_vendor_params.vod_vsp.cab_eventis.purchase_token);

                    CMIMemoryUnlock(g_cable_session_info.purchase_token_tag);
                }
                else
                {
                    status = NOT_OK;
                    CMIMemoryRelease(&g_cable_session_info.purchase_token_tag);
                    g_cable_session_info.purchase_token_tag = NULL;/* CQ 892889 */

                    PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                INS_FILE_LINE,
                                "SetHarmonicCableVendorSpecificParams()",
                                "Purchase Token Tag MEMORY LOCK failure"));
                    break;
                }
            }
            else
            {
                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            "SetHarmonicCableVendorSpecificParams()",
                            "Purchase Token Tag MEMORY ALLOC failure"));
                break;
            }

            /* Store the smart card -id */
            g_cable_session_info.player_vendor_params.vod_vsp.cab_eventis.smart_card_id
                         = parameter_info->vod_vendor_params.vod_vsp.cab_eventis.smart_card_id;

            /* store the STB serial no. */
            g_cable_session_info.player_vendor_params.vod_vsp.cab_eventis.stb_serial_no
                         = parameter_info->vod_vendor_params.vod_vsp.cab_eventis.stb_serial_no;
        }
        else
        {
            status = NOT_OK;
            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                        INS_FILE_LINE,
                        " SetHarmonicCableVendorSpecificParams() %s ",
                        ((parameter_info->vod_vendor_params.vod_vsp.cab_eventis.purchase_token == NULL)? "Invalid Purchase Token": "Purchase Token Length exceeds Limit")));
        }
    }while(flag);

    return status;
}
/*******************************************************************************
 *
 *  Function Name : SetTandbergCiscoCableVendorSpecificParams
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

static STATUS SetTandbergCiscoCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    UBYTE *param_ptr = NULL;
    STATUS status = NOT_OK;
    BOOLEAN flag = FALSE;

    /* This being a Core internal helper function we are not doing any NULL check intentionally */
    do
    {
        /* storing service name */
        if(parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.service_name_length > 0)
        {
            status = CMIMemoryRequest(&g_cable_session_info.service_name_tag,
                                      NO_DISCARD,
                                      parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.service_name_length );

            if(OK == status)
            {
                status = CMIMemoryLock(g_cable_session_info.service_name_tag,
                                       (void *)&param_ptr);
                if(OK == status)
                {
                    memset((void *)param_ptr,
                           0,
                           parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.service_name_length);

                    memcpy((void *)param_ptr,
                           (UBYTE*)parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.service_name,
                            parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.service_name_length);

                    CMIMemoryUnlock(g_cable_session_info.service_name_tag);

                    g_cable_session_info.player_vendor_params.vod_vsp.cab_tdg_cis.service_name_length =
                          parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.service_name_length;
                }
                else
                {
                    status = NOT_OK;

                    CMIMemoryRelease(&g_cable_session_info.service_name_tag);

                    g_cable_session_info.service_name_tag = NULL;/* CQ 892889 */

                    PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                INS_FILE_LINE,
                                " SetTandbergCiscoCableVendorSpecificParams()",
                                "VENDOR SPECIFIC SERVICE Name MEMORY LOCK failure"));
                    break;
                }

            }
            else
            {

                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " SetTandbergCiscoCableVendorSpecificParams()",
                            "VENDOR SPECIFIC SERVICE Name MEMORY ALLOC failure"));
                break;
            }
        }

        /* storing offering id */
        param_ptr = NULL;
        if(parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len> 0)
        {
            status = CMIMemoryRequest(&g_cable_session_info.offering_id_tag,
                                      NO_DISCARD,
                                      parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len);

            if(OK == status)
            {
                status = CMIMemoryLock(g_cable_session_info.offering_id_tag, (void *)&param_ptr);

                if(OK == status)
                {
                    memset(param_ptr,
                           0,
                           parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len);

                    memcpy(param_ptr,
                           (UBYTE*)parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.offering_id,
                           parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len);

                    CMIMemoryUnlock(g_cable_session_info.offering_id_tag);

                    g_cable_session_info.player_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len
                        =  parameter_info->vod_vendor_params.vod_vsp.cab_tdg_cis.offering_id_len;
                }
                else
                {
                    status = NOT_OK;

                    CMIMemoryRelease(&g_cable_session_info.offering_id_tag);

                    g_cable_session_info.offering_id_tag = NULL;/* CQ 892889 */

                    PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                INS_FILE_LINE,
                                " SetTandbergCiscoCableVendorSpecificParams()",
                                "VENDOR SPECIFIC Offering ID MEMORY LOCK failure"));
                    break;
                }

            }
            else
            {
                status = NOT_OK;
                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " SetTandbergCiscoCableVendorSpecificParams()",
                            "VENDOR SPECIFIC OFFERING ID MEMORY ALLOC failure"));
            }
        }
    }while(flag);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetCiscoTraxisCableVendorSpecificParams
 *  Description   : Copies all the Cisco Traxis Vendor specific params into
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

static STATUS SetCiscoTraxisCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    UBYTE *param_ptr = NULL;
    STATUS status = NOT_OK;

    /* This being a Core internal helper function we are not doing any NULL check intentionally */

    /* storing offering id */
    if(parameter_info->vod_vendor_params.vod_vsp.cab_trx_cis.offering_id_len > 0)
    {
        status = CMIMemoryRequest(&g_cable_session_info.offering_id_tag,
                                  NO_DISCARD,
                                  parameter_info->vod_vendor_params.vod_vsp.cab_trx_cis.offering_id_len);

        if(OK == status)
        {
            status = CMIMemoryLock(g_cable_session_info.offering_id_tag, (void *)&param_ptr);

            if(OK == status)
            {
                memset(param_ptr,
                       0,
                       parameter_info->vod_vendor_params.vod_vsp.cab_trx_cis.offering_id_len);

                memcpy(param_ptr,
                       (UBYTE*)parameter_info->vod_vendor_params.vod_vsp.cab_trx_cis.offering_id,
                       parameter_info->vod_vendor_params.vod_vsp.cab_trx_cis.offering_id_len);

                CMIMemoryUnlock(g_cable_session_info.offering_id_tag);

                g_cable_session_info.player_vendor_params.vod_vsp.cab_trx_cis.offering_id_len
                    = parameter_info->vod_vendor_params.vod_vsp.cab_trx_cis.offering_id_len;
            }
            else
            {
                status = NOT_OK;

                CMIMemoryRelease(&g_cable_session_info.offering_id_tag);

                g_cable_session_info.offering_id_tag = NULL;/* CQ 892889 */

                PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            " SetCiscoTraxisCableVendorSpecificParams()",
                            "VENDOR SPECIFIC Offering ID MEMORY LOCK failure"));

            }

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " SetCiscoTraxisCableVendorSpecificParams()",
                        "VENDOR SPECIFIC OFFERING ID MEMORY ALLOC failure"));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetHuaweiCableVendorSpecificParams
 *  Description   : Copies all the Huawei Vendor specific params into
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
static STATUS SetHuaweiCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{
    STATUS status = NOT_OK;
    UBYTE *param_ptr = NULL;
    ULONG param_length = 0;
    BOOLEAN flag = FALSE;

    /* This being a Core internal helper function we are not doing any NULL check intentionally */
    do
    {
        if(NULL != parameter_info)
        {
            if((parameter_info->vod_vendor_params.vod_vsp.cab_huawei.http_cookie != NULL) &&
               (parameter_info->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url != NULL))
            {
                /* Copy the HTTP cookie here */
                param_length = strlen((char *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.http_cookie);

                if((param_length > 0) && (param_length < (MAX_HTTP_COOKIE_LENGTH - 1)))
                {
                   status = CMIMemoryRequest(&g_cable_session_info.http_cookie_tag,
                                             NO_DISCARD,
                                             param_length + 1);

                   if(OK == status)
                   {
                       status = CMIMemoryLock(g_cable_session_info.http_cookie_tag, (void *)&param_ptr);

                       if(OK == status)
                       {
                           memset((void *)param_ptr, 0, param_length + 1);

                           memcpy((void *)param_ptr,
                                  (void *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.http_cookie,
                                  param_length);

                           PLAYER_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       " SetHuaweiCableVendorSpecificParams()",
                                       "HTTP Cookie = %s len = %d",param_ptr, param_length ));

                           CMIMemoryUnlock(g_cable_session_info.http_cookie_tag);

                       }
                       else
                       {
                           status = NOT_OK;

                           CMIMemoryRelease(&g_cable_session_info.http_cookie_tag);

                           g_cable_session_info.http_cookie_tag = NULL;/* CQ 892889 */

                           PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                       INS_FILE_LINE,
                                       " SetHuaweiCableVendorSpecificParams()",
                                       "VENDOR SPECIFIC HTTP Cookie MEMORY LOCK failure"));

                           break;
                       }

                   }
                   else
                   {
                       status = NOT_OK;

                       PLAYER_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   " SetHuaweiCableVendorSpecificParams()",
                                   "VENDOR SPECIFIC HTTP Cookie MEMORY ALLOC failure"));

                       break;
                    }
                }

                param_ptr = NULL;
                param_length = strlen((void *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url);

                /* Copy the HTTP heart-beat URL here */
                if((param_length > 0) && (param_length < (MAX_SERVICE_HEARTBEAT_URL_LEN - 1)))
                {
                     status = CMIMemoryRequest(&g_cable_session_info.service_heart_beat_url_tag,
                                          NO_DISCARD,
                                          param_length + 1);

                     if(OK == status)
                     {
                         status = CMIMemoryLock(g_cable_session_info.service_heart_beat_url_tag, (void *)&param_ptr);

                         if(OK == status)
                         {
                            memset(param_ptr,
                                   0,
                                   param_length + 1);

                            memcpy((void *)param_ptr,
                                   (void *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_url,
                                   param_length);

                            PLAYER_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        " SetHuaweiCableVendorSpecificParams()",
                                        "Heartbeat URL = %s len = %d",param_ptr, param_length ));

                            CMIMemoryUnlock(g_cable_session_info.service_heart_beat_url_tag);

                         }
                         else
                         {
                            status = NOT_OK;

                            CMIMemoryRelease(&g_cable_session_info.service_heart_beat_url_tag);

                            g_cable_session_info.service_heart_beat_url_tag = NULL;/* CQ 892889 */

                            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                        INS_FILE_LINE,
                                        " SetHuaweiCableVendorSpecificParams()",
                                        "VENDOR SPECIFIC service_heart_beat_url_tag MEMORY LOCK failure"));
                            break;

                         }
                     }
                     else
                     {
                         status = NOT_OK;

                         PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                     INS_FILE_LINE,
                                     " SetHuaweiCableVendorSpecificParams()",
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
                            " SetHuaweiCableVendorSpecificParams()",
                           "VENDOR SPECIFIC Searvice HeartBeat or HTTP Cookie URL is Null"));
                break;
            }

            param_ptr = NULL;

            if((parameter_info->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr != NULL) &&
               (parameter_info->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range != NULL))
            {
                param_length = strlen((char *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr);

                /* Copy the VOD QAM IP address here */
                if((param_length > 0) && (param_length < (MAX_QAM_IP_ADDR_LENGTH - 1)))
                {
                    status = CMIMemoryRequest(&g_cable_session_info.vod_qam_ip_addr_tag,
                                                 NO_DISCARD,
                                                 param_length + 1);

                   if(OK == status)
                   {
                       status = CMIMemoryLock(g_cable_session_info.vod_qam_ip_addr_tag, (void *)&param_ptr);

                       if(OK == status)
                       {
                           memset((void *)param_ptr, 0, param_length + 1);

                           memcpy((void *)param_ptr,
                                  (void *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_addr,
                                  param_length);

                           PLAYER_MSG((CORE_SEVERITY_NONE,
                                       INS_FILE_LINE,
                                       " SetHuaweiCableVendorSpecificParams()",
                                       "VOD QAM IP Address = %s len = %d",param_ptr, param_length ));

                           CMIMemoryUnlock(g_cable_session_info.vod_qam_ip_addr_tag);

                       }
                       else
                       {
                           status = NOT_OK;

                           CMIMemoryRelease(&g_cable_session_info.vod_qam_ip_addr_tag);

                           g_cable_session_info.vod_qam_ip_addr_tag = NULL;/* CQ 892889 */

                           PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                       INS_FILE_LINE,
                                       " SetHuaweiCableVendorSpecificParams()",
                                       "VENDOR SPECIFIC VOD QAM IP Address MEMORY LOCK failure"));

                           break;

                       }

                   }
                   else
                   {
                       status = NOT_OK;

                       PLAYER_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   " SetHuaweiCableVendorSpecificParams()",
                                   "VENDOR SPECIFIC VOD QAM IP Address MEMORY ALLOC failure"));
                       break;
                    }
                }

                param_ptr = NULL;
                param_length = strlen((void *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range);

                /* Copy the VOD QAM IP PORT Range here */
                if((param_length > 0) && (param_length < (MAX_QAM_IP_PORT_RANGE_LENGTH - 1)))
                {
                     status = CMIMemoryRequest(&g_cable_session_info.vod_qam_ip_port_range_tag,
                                          NO_DISCARD,
                                          param_length + 1);

                     if(OK == status)
                     {
                         status = CMIMemoryLock(g_cable_session_info.vod_qam_ip_port_range_tag, (void *)&param_ptr);

                         if(OK == status)
                         {
                            memset(param_ptr,
                                   0,
                                   param_length + 1);

                            memcpy((void *)param_ptr,
                                   (void *)parameter_info->vod_vendor_params.vod_vsp.cab_huawei.vod_qam_ip_port_range,
                                   param_length);

                            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                        INS_FILE_LINE,
                                        " SetHuaweiCableVendorSpecificParams()",
                                        "VOD QAM IP Port Range = %s len = %d",param_ptr, param_length ));

                            CMIMemoryUnlock(g_cable_session_info.vod_qam_ip_port_range_tag);

                         }
                         else
                         {
                            status = NOT_OK;

                            CMIMemoryRelease(&g_cable_session_info.vod_qam_ip_port_range_tag);

                            g_cable_session_info.vod_qam_ip_port_range_tag = NULL;/* CQ 892889 */

                            PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                        INS_FILE_LINE,
                                        " SetHuaweiCableVendorSpecificParams()",
                                        "VENDOR SPECIFIC VOD QAM IP Port Range MEMORY LOCK failure"));
                            break;

                         }
                     }
                     else
                     {
                         status = NOT_OK;

                         PLAYER_MSG((CORE_SEVERITY_NONE,
                                     INS_FILE_LINE,
                                     " SetHuaweiCableVendorSpecificParams()",
                                     "VENDOR SPECIFIC VOD QAM IP Port Range MEMORY ALLOC failure"));
                         break;
                      }

                }
            }
            else
            {
                status = NOT_OK;

                PLAYER_MSG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            " SetHuaweiCableVendorSpecificParams()",
                           "VENDOR SPECIFIC VOD QAM IP or Port address is Null"));
                break;
            }

            /* Set the HeartBeat interval here */
            g_cable_session_info.player_vendor_params.vod_vsp.cab_huawei.service_heartbeat_interval
                          = parameter_info->vod_vendor_params.vod_vsp.cab_huawei.service_heartbeat_interval;

        }
    }while(flag);

    return status;
}

/* CQ899404 */
/*******************************************************************************
 *
 *  Function Name : SetSeachangeVendorSpecificParams
 *  Description   : Copies all the Seachange Vendor specific params into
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

static STATUS SetSeachangeCableVendorSpecificParams(PLAYER_PARAMETER *parameter_info)
{

    /* store the STB serial no. */
    g_cable_session_info.player_vendor_params.vod_vsp.seachange.stb_serial_no
                     = parameter_info->vod_vendor_params.vod_vsp.seachange.stb_serial_no;


    PLAYER_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                " SetSeachangeVendorSpecificParams()",
                "STB Serial no = %u",g_cable_session_info.player_vendor_params.vod_vsp.seachange.stb_serial_no ));
    return OK;
}
/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientCiscoTraxis
 *  Description   :
 *
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object

 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS PlayerConfigClientCiscoTraxis(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;
    VCAL_CLIENT_CONFIG client_config;
    do
    {
        status = ConfigClientCiscoTraxis(&player_error_code,player_object,session_object,&client_config);

        if(OK != status)
        {
            /* there was some error with configuring the client */
            PLAYER_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      " PlayerConfigClientCiscoTraxis()",
                      " Configuring client failed - status = %u", status));
            /* CQ 775921 : If failed to configure release the memory allocate
             for storing session params */
            (void)FreeCableGlobalStructureMemory();
            break;
        }

            /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                    &client_config,
                                    (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSessionCreateAndStart() ","- ERROR !!! Status = %d ", status));
            break;
        }

        status = OK;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSessionCreateAndStart() ","- SUCCESS !!! "));

    }while(FALSE);

    if(status != OK)
    {
        HandlePlayerSessionCreationFailure(player_object, session_object,
                                        player_error_code);
    }


    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerConfigClientCiscoTraxis() ","- END"));

return status;
}

/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientEventis
 *  Description   :
 *
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS PlayerConfigClientEventis(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;
    VCAL_CLIENT_CONFIG client_config;

  do{

        status = ConfigClientEventis(&player_error_code,player_object,session_object,&client_config);
        if(OK != status)
        {
            /* there was some error with configuring the client */
            PLAYER_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      " PlayerConfigClientEventis()",
                      " Configuring client failed - status = %u", status));
            /* CQ 775921 : If failed to configure release the memory allocate
             for storing session params */
            (void)FreeCableGlobalStructureMemory();
            break;
        }

            /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                      &client_config,
                                      (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientEventis() ","- ERROR !!! Status = %d ", status));
            break;
        }

        status = OK;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientEventis() ","- SUCCESS !!! "));

    }while(FALSE);

    if(status != OK)
    {
        HandlePlayerSessionCreationFailure(player_object, session_object,
                                        player_error_code);
    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerConfigClientCiscoTraxis() ","- END"));


    return status;
}
/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientHuaweiCable
 *  Description   :
 *
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object
 *                           SESSION_CREATE_INFO_EX   session_info
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/

static STATUS PlayerConfigClientHuaweiCable(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;
    VCAL_CLIENT_CONFIG client_config;

  do{
        status = ConfigClientHuaweiCable(&player_error_code,player_object,session_object,&client_config);
        if(OK != status)
        {
            /* there was some error with configuring the client */
            PLAYER_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      " PlayerConfigClientHuaweiCable()",
                      " Configuring client failed - status = %u", status));
            /* CQ 775921 : If failed to configure release the memory allocate
             for storing session params */
            (void)FreeCableGlobalStructureMemory();
            break;
        }

            /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                        &client_config,
                                        (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientHuaweiCable() ","- ERROR !!! Status = %d ", status));
            break;
        }

        status = OK;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientHuaweiCable() ","- SUCCESS !!! "));

    }while(FALSE);

    if(status != OK)
    {
        HandlePlayerSessionCreationFailure(player_object, session_object,
                                        player_error_code);

    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerConfigClientHuaweiCable() ","- END"));


    return status;
}
/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientSeachangeCable
 *  Description   :
 *
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS PlayerConfigClientSeachangeCable(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;

    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;
    VCAL_CLIENT_CONFIG client_config;

  do{

        status = ConfigClientSeachangeCable(&player_error_code,player_object,session_object,&client_config);
        if(OK != status)
        {
            /* there was some error with configuring the client */
            PLAYER_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      " PlayerConfigClientSeachangeCable()",
                      " Configuring client failed - status = %u", status));
            /* CQ 775921 : If failed to configure release the memory allocate
             for storing session params */
            (void)FreeCableGlobalStructureMemory();
            break;
        }

            /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                        &client_config,
                                        (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientSeachangeCable() ","- ERROR !!! Status = %d ", status));
            break;
        }

        status = OK;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientSeachangeCable() ","- SUCCESS !!! "));

    }while(FALSE);

    if(status != OK)
    {
        HandlePlayerSessionCreationFailure(player_object, session_object,
                                        player_error_code);

    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerConfigClientCiscoTraxis() ","- END"));


    return status;
}
/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientCableDummy
 *  Description   : Dummy handler
 *
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS PlayerConfigClientCableDummy(PLAYER_CLASS *player_object,
                                       PLAYER_SESSION_CLASS *session_object)
{
    return OK;
}
/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientTBGCiscoCable
 *  Description   : Configure the client_config for vendor type
 *                  VOD_VENDOR_TYPE_XTEND.
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS PlayerConfigClientTBGCiscoCable( PLAYER_CLASS *player_object,
                                    PLAYER_SESSION_CLASS *session_object)

{
    STATUS status = NOT_OK;

    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;
    VCAL_CLIENT_CONFIG client_config;

  do{

        status = ConfigClientTBGCiscoCable(&player_error_code,player_object,session_object,&client_config);
        if(OK != status)
        {
            /* there was some error with configuring the client */
            PLAYER_MSG((CORE_SEVERITY_NONE,
                      INS_FILE_LINE,
                      " PlayerConfigClientTBGCiscoCable()",
                      " Configuring client failed - status = %u", status));
            /* CQ 775921 : If failed to configure release the memory allocate
             for storing session params */
            (void)FreeCableGlobalStructureMemory();
            break;

        }


            /* Create a client instance */
        status = VCALCreateClient(&(session_object->vod_client_handle),
                                        &client_config,
                                        (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        /* Call is still in progress */
        if(VCAL_STATUS_IN_PROGRESS != status)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientTBGCiscoCable() ","- ERROR !!! Status = %d ", status));
            break;
        }

        status = OK;
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " PlayerConfigClientTBGCiscoCable() ","- SUCCESS !!! "));


    }while(FALSE);

    if(status != OK)
    {
        HandlePlayerSessionCreationFailure(player_object, session_object,
                                        player_error_code);

    }

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "PlayerConfigClientTBGCiscoCable() ","- END"));


    return status;
}

/*******************************************************************************
 *
 *  Function Name : PlayerConfigClientCableVision
 *  Description   : Configure the client_config for vendor type
 *                  VOD_VENDOR_TYPE_XTEND.
 *
 *  Parameters    : Input  : PLAYER_CLASS *
 *                           PLAYER_SESSION_CLASS *session_object
 *                  Output :
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/


static STATUS PlayerConfigClientCableVision(PLAYER_CLASS *player_object,
                                          PLAYER_SESSION_CLASS *session_object)

{
    STATUS status = OK;
#ifdef ENABLE_PLAYER_VOD_SERVER_SELECTION

    PRIV_PROV_SERVER_INFO_LIST_EX server_info_list_ex;
    PRIV_PROV_SERVER_INFO_EX  server_info_ex[1];

    UBYTE srm_url[MAX_SRM_URL_STRING_LENGTH] = {0};
    USHORT player_error_code = IP_PLAYER_INTERN_ERROR;

    memset(&server_info_ex[0], 0 ,sizeof(server_info_ex));
    server_info_list_ex.oct_server_info_ex = server_info_ex;
    server_info_list_ex.index = 0;
    server_info_list_ex.size = 1;

    status = GetProvisionInformation(PRIV_SRM_INFO_EX, &server_info_list_ex, TRUE);

    PLAYER_MSG((CORE_SEVERITY_NONE,
      INS_FILE_LINE,
      " PlayerConfigClientCableVision()",
      "get SRM status = %d , IP Address   %s",
      status,server_info_ex[0].server));

    if( OK == status )
    {

        strncat((char *)srm_url,(char *)server_info_ex[0].protocol,sizeof(server_info_ex[0].protocol));

        strncat((char *)srm_url,"://",sizeof("://"));

        strncat((char *)srm_url,(char *)server_info_ex[0].server,sizeof(server_info_ex[0].server));

        strncat((char *)srm_url,":",sizeof(":"));

        strncat((char *)srm_url,(char *)server_info_ex[0].port,sizeof(server_info_ex[0].port));



        status = VodCablePlayerSendHttpRequest((VOD_CABLE_PLAYER_SESSION *)session_object,srm_url);
    }
    else
    {
        player_error_code = IP_PLAYER_SRM_INFO_UNAVAILABLE;
    }


    if(status != OK)
    {
        HandlePlayerSessionCreationFailure(player_object, session_object,
                                  player_error_code);

    }
#endif
return status;
}


/*******************************************************************************
 *
 *  Function Name : VodCablePlayerSessionCreateAndStart
 *  Description   : Session creation handler for Cable VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/


static STATUS VodCablePlayerSessionCreateAndStart(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object)

{

    STATUS status = NOT_OK;
    ULONG vendor = (ULONG)g_cable_session_info.player_vendor_params.vendor_type;


    if( OK == player_object->PlayerGetSessionObject(player_object,
                                      session_object->session_handle,
                                      &session_object) )
    {
        status = f_VodCablePlayerVendorSessionCreateandStart[vendor](player_object,
                                                                                                                    session_object);
    }


    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerSetSessionParam
 *  Description   : Sets the session params in Cable VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           PLAYER_PARAMETER_TYPE parameter_type
 *                           PLAYER_PARAMETER *parameter
 *
 *  Changes       : g_cable_session_info
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *                  ILLEGAL_PARAMETER - invalid input params
 ******************************************************************************/

static STATUS VodCablePlayerSetSessionParam(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object,
                                     PLAYER_PARAMETER_TYPE parameter_type, PLAYER_PARAMETER *parameter_info)
{
    STATUS status = OK;
    UBYTE *param_ptr = NULL;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParam() ", "START"));

    if ((parameter_info != NULL) && (player_object != NULL))
    {
        switch(parameter_type)
        {
            case PLAYER_PARAM_TYPE_VOD_SERVICE_GROUP_ID:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerSetSessionParam " ," vod_service_group_id is = %d", parameter_info->vod_service_group_id));

                ((VOD_CABLE_PLAYER_SESSION *)session_object)->group_id = parameter_info->vod_service_group_id;
                break;

            case PLAYER_PARAM_TYPE_ASSET_FLAGS:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerSetSessionParam " ," Flags is = %d", parameter_info->asset_flags));

                ((VOD_CABLE_PLAYER_SESSION *)session_object)->flags = parameter_info->asset_flags;
                break;

            /* CQ899404 */
            case PLAYER_PARAM_TYPE_CONTENT_DURATION:
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerSetSessionParam " ," content_duration is = %u", parameter_info->content_duration.duration));

                ((VOD_CABLE_PLAYER_SESSION *)session_object)->content_duration = parameter_info->content_duration.duration;
                break;

            case PLAYER_PARAM_TYPE_VENDOR_SPECIFIC:

                /* Note : If APP calls APISetSessionParameter() for setting Vendor specific params
                   more than once then the memory allocated previously will not be released
                   Ideally it is not expected to happen but if it does it should be handled for
                   all the clients */

                 {
                    PLAYER_MSG((CORE_SEVERITY_NONE,
                                INS_FILE_LINE,
                                "VodCablePlayerSetSessionParam()",
                                "VENDOR SPECIFIC -- Vendor type = %d",
                                parameter_info->vod_vendor_params.vendor_type));

                    /* CQ 793222 */
                    switch(parameter_info->vod_vendor_params.vendor_type)
                    {
                        case CABLE_VOD_VENDOR_TYPE_HARMONIC_EVENTIS:
                             g_cable_session_info.player_vendor_params.vendor_type = CABLE_VOD_VENDOR_TYPE_HARMONIC_EVENTIS;
                             status = SetHarmonicCableVendorSpecificParams(parameter_info);
                             break;

                        case CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO:
                             g_cable_session_info.player_vendor_params.vendor_type = CABLE_VOD_VENDOR_TYPE_TANDBERG_CISCO;
                             status = SetTandbergCiscoCableVendorSpecificParams(parameter_info);
                             break;

                        case CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS:
                             g_cable_session_info.player_vendor_params.vendor_type = CABLE_VOD_VENDOR_TYPE_CISCO_TRAXIS;
                             status = SetCiscoTraxisCableVendorSpecificParams(parameter_info);
                             break;

                        case CABLE_VOD_VENDOR_TYPE_HUAWEI:
                             g_cable_session_info.player_vendor_params.vendor_type = CABLE_VOD_VENDOR_TYPE_HUAWEI;
                             status = SetHuaweiCableVendorSpecificParams(parameter_info);
                             break;

                        /* CQ899404 */
                        case VOD_VENDOR_TYPE_SEACHANGE:
                             g_cable_session_info.player_vendor_params.vendor_type = VOD_VENDOR_TYPE_SEACHANGE;
                             status = SetSeachangeCableVendorSpecificParams(parameter_info);
                             break;

                        case VOD_VENDOR_TYPE_XTEND:
                             g_cable_session_info.player_vendor_params.vendor_type = VOD_VENDOR_TYPE_XTEND;
                             break;

                        default :
                             status = NOT_OK;
                             g_cable_session_info.player_vendor_params.vendor_type = VOD_VENDOR_TYPE_INVALID;

                             PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                         INS_FILE_LINE,
                                         " VodCablePlayerSetSessionParam() ",
                                         " Invalid VENDOR_SPECIFIC  type"));
                         break;

                    }
                }
                break;

            case PLAYER_PARAM_TYPE_ASSET_FECM:

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","FECM len = %d ",parameter_info->fecm.fecm_len));

                if(parameter_info->fecm.fecm_len > 0)
                {
                    status = CMIMemoryRequest(&g_cable_session_info.fecm_tag, NO_DISCARD, parameter_info->fecm.fecm_len);

                    if(OK == status)
                    {
                        if(CMIMemoryLock(g_cable_session_info.fecm_tag, (void *)&param_ptr) == OK)
                        {
                            memset(param_ptr,'\0',parameter_info->fecm.fecm_len);
                            memcpy(param_ptr, (UBYTE*)parameter_info->fecm.fecm, parameter_info->fecm.fecm_len);
                            ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm_len = parameter_info->fecm.fecm_len;
                            ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm = param_ptr;
                            CMIMemoryUnlock(g_cable_session_info.fecm_tag);
                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","FECM len = %d ", ((VOD_CABLE_PLAYER_SESSION *)session_object)->fecm_len));
                        }
                        else
                        {
                            status = NOT_OK;
                            CMIMemoryRelease(&g_cable_session_info.fecm_tag);
                            g_cable_session_info.fecm_tag = NULL;/* CQ 892889 */

                            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","FECM MEMORY LOCK  failure"));
                            break;
                        }

                    }
                    else
                    {
                        status = NOT_OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","FECM MEMORY ALLOC failure"));
                    }
                }
                else
                {
                    status = NOT_OK;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","Invalid FECM Length"));
                }

                break;

            case PLAYER_PARAM_TYPE_ASSET_PHYSICAL_CONTENT_ID:

                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()"," PHYSICAL CONTENT ID Length=%d",parameter_info->phys_cont_id.physical_content_id_len));
                if(parameter_info->phys_cont_id.physical_content_id_len > 0)
                {
                    status = CMIMemoryRequest(&g_cable_session_info.phys_cont_tag, NO_DISCARD, parameter_info->phys_cont_id.physical_content_id_len);

                    if(OK == status)
                    {
                        if(CMIMemoryLock(g_cable_session_info.phys_cont_tag, (void *)&param_ptr) == OK)
                        {
                            memset(param_ptr, '\0', parameter_info->phys_cont_id.physical_content_id_len);

                            memcpy(param_ptr, (UBYTE*)parameter_info->phys_cont_id.physical_content_id,  parameter_info->phys_cont_id.physical_content_id_len);

                            ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID_len =  parameter_info->phys_cont_id.physical_content_id_len;
                            ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID = param_ptr;

                            CMIMemoryUnlock(g_cable_session_info.phys_cont_tag);

                            PLAYER_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "VodCablePlayerSetSessionParams()",
                                        " PHYSICAL Length=%d",
                                        ((VOD_CABLE_PLAYER_SESSION *)session_object)->assetID_len ));
                        }
                        else
                        {
                            status = NOT_OK;

                            CMIMemoryRelease(&g_cable_session_info.phys_cont_tag);

                            g_cable_session_info.phys_cont_tag = NULL;/* CQ 892889 */

                            PLAYER_MSG((CORE_SEVERITY_NONE,
                                        INS_FILE_LINE,
                                        "VodCablePlayerSetSessionParams()",
                                        "PHYSICAL CONTENT ID MEMORY  LOCK  failure"));
                            break;
                        }
                    }
                    else
                    {
                        status = NOT_OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","PHYSICAL CONTENT MEMORY ALLOC failure"));
                    }
                }
                else
                {
                    status = NOT_OK;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","Invalid PHYSICAL CONTENT ID Length"));
                }

                break;

            case PLAYER_PARAM_TYPE_TUNING_INFO:

                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             " VodCablePlayerSetSessionParams()",
                             " PLAYER_PARAM_TYPE_TUNING_INFO"));

                 memcpy((void *)&g_cable_session_info.tuning_info,
                        (void *)&parameter_info->tuning_info,
                        sizeof(parameter_info->tuning_info));
                 break;

            case PLAYER_PARAM_TYPE_VOD_EVENT_REF:

                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "VodCablePlayerSetSessionParams()",
                             " PLAYER_PARAM_TYPE_VOD_EVENT_REF"));

                 memcpy((void *)&g_cable_session_info.event_ref,
                        (void *)&parameter_info->vod_event_ref,
                        sizeof(parameter_info->vod_event_ref));
                 break;

            case PLAYER_PARAM_TYPE_DELIVERY_INFO:

                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             " VodCablePlayerSetSessionParams()",
                             " PLAYER_PARAM_TYPE_DELIVERY_INFO"));

                 memcpy((void *)&g_cable_session_info.delivery_info,
                        (void *)&parameter_info->delivery_info,
                         sizeof(parameter_info->delivery_info));
                 break;

            case PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX:

                 PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "VodCablePlayerSetSessionParams()",
                             " PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX"));

                 if((parameter_info->vod_serv_url_ex.vod_server_url != NULL) &&
                    (parameter_info->vod_serv_url_ex.vod_server_url_length > 0))
                 {
                    status = CMIMemoryRequest(&g_cable_session_info.vod_server_url_tag,
                                              NO_DISCARD,
                                              parameter_info->vod_serv_url_ex.vod_server_url_length + 1);
                    if(OK == status)
                    {
                      status = CMIMemoryLock(g_cable_session_info.vod_server_url_tag,
                                             (void *)&param_ptr);
                      if((OK == status) && (NULL != param_ptr))
                      {
                          memset(param_ptr,
                                 0,
                                 parameter_info->vod_serv_url_ex.vod_server_url_length + 1);

                          memcpy((void *)param_ptr,
                                 (void *)parameter_info->vod_serv_url_ex.vod_server_url,
                                 parameter_info->vod_serv_url_ex.vod_server_url_length);

                          CMIMemoryUnlock(g_cable_session_info.vod_server_url_tag);
                      }
                      else
                      {
                          status = NOT_OK;
                          CMIMemoryRelease(&g_cable_session_info.vod_server_url_tag);
                          g_cable_session_info.vod_server_url_tag = NULL;/* CQ 892889 */

                          PLAYER_MSG((CORE_SEVERITY_CRITICAL,
                                      INS_FILE_LINE,
                                      " VodCablePlayerSetSessionParam()",
                                      "VENDOR SPECIFIC PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX MEMORY LOCK failure"));
                      }
                    }
                    else
                    {
                        status = NOT_OK;
                        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " VodCablePlayerSetSessionParams()","PLAYER_PARAM_TYPE_VOD_SERVER_URL_EX memory alloc failure"));
                    }
                 }
                 else
                 {
                     status = ILLEGAL_PARAMETER;
                 }
                 break;

            default:
                status = ILLEGAL_PARAMETER;
                PLAYER_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, " VodCablePlayerSetSessionParams() ", "Invalid Parameter type  -  %u",parameter_type));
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
 *  Function Name : VodCablePlayerGetParameter
 *  Description   : GetParameter handler for Cable VOD Player.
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
static STATUS VodCablePlayerGetParameter(struct player_class *player_object,
                                         PLAYER_SESSION_CLASS *session_object,
                                         PLAYER_PRIV_PARAMETER_TYPE player_param_type,
                                         void *payload)
{
    STATUS status = NOT_OK;
    VCAL_PARAMETER_TYPE vcal_param_type;
    VCAL_PARAM_CABLE_VOD_TUNING_DETAILS tuning_details = {0};
    VCAL_PARAM_TSTV_WINDOW_INFO tstv_window_info = {0};

    VCAL_PARAM_CONTENT_URL vcal_content_url;
    PLAYER_PARAMETER_TUNING_INFO *player_tuning_info = (PLAYER_PARAMETER_TUNING_INFO *)payload;
    PLAYER_PARAMETER_DELIVERY_INFO *player_delivery_info = (PLAYER_PARAMETER_DELIVERY_INFO *)payload;
    PLAYER_PARAMETER_EVENT_REF *player_event_ref = (PLAYER_PARAMETER_EVENT_REF *)payload;
    PLAYER_PARAMETER_VOD_SERVER_URL *server_url = (PLAYER_PARAMETER_VOD_SERVER_URL *)payload;
    PLAYER_PARAMETER_VOD_SERVER_URL_EX *server_url_ex = (PLAYER_PARAMETER_VOD_SERVER_URL_EX *)payload;
    PLAYER_PARAMETER_TSTV_WINDOW *tstv_window = (PLAYER_PARAMETER_TSTV_WINDOW *)payload;
    PLAYER_TYPE *player_type = (PLAYER_TYPE *)payload;
    UBYTE *ptr = NULL;
    USHORT length = 0;
    USHORT bytes_to_copy = 0;

    if((session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
        && (NULL != payload))
    {
        switch(player_param_type)
        {
            case PLAYER_PRIV_PARAM_TYPE_PLAYER_TYPE:
                *player_type = player_object->player_type;
                status = OK;
                break;

            case PLAYER_PRIV_PARAM_TYPE_DELIVERY_INFO:
                if(g_cable_session_info.player_vendor_params.vendor_type == CABLE_VOD_VENDOR_TYPE_HUAWEI)

                {
                    /* For Wenzhou we won't be getting the Delivery info from RTSP so
                       APP will set it with core during session creation and again query the same
                       to keep the flow common for all Projects */
                    memcpy((void *)player_delivery_info,(void *)&g_cable_session_info.delivery_info,
                           sizeof(g_cable_session_info.delivery_info));
                    status = OK;
                }
                else
                /* CQ899404
                                 In Seachange Cable VOD, application sets the tuning parameters got from XML.
                                 However not all the parameters have valid values hence we overwrite the parameters got from RTSP server
                                 which are valid*/
                if(g_cable_session_info.player_vendor_params.vendor_type ==  VOD_VENDOR_TYPE_SEACHANGE)
                {
                    memcpy((void *)player_delivery_info,(void *)&g_cable_session_info.delivery_info,
                                  sizeof(g_cable_session_info.delivery_info));
                    vcal_param_type = VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS;

                    status = VCALGetParameter(session_object->vod_client_handle,
                                                      vcal_param_type,
                                                      &tuning_details);

                    player_delivery_info->tag = CABLE_DELIVERY_TAG;
                    /* As of now RTSP server gives frequency and modulation only, but in future
                                        it may give all the parameters*/
                    if(tuning_details.modulation != 0)
                    {
                        player_delivery_info->network.cable.modulation = tuning_details.modulation;
                    }
                    if(tuning_details.symbol_rate != 0)
                    {
                        player_delivery_info->network.cable.symbol_rate = tuning_details.symbol_rate;
                    }
                    if(tuning_details.tuning_freq != 0)
                    {
                        player_delivery_info->network.cable.frequency = tuning_details.tuning_freq;
                    }
                    if(tuning_details.fec_inner != 0)
                    {
                        player_delivery_info->network.cable.FEC_inner = tuning_details.fec_inner;
                    }
                    if(tuning_details.fec_outer != 0)
                    {
                        player_delivery_info->network.cable.FEC_outer = tuning_details.fec_outer;
                    }
                    status = OK;
                }
                else
                {

                    vcal_param_type = VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS;

                    status = VCALGetParameter(session_object->vod_client_handle,
                                              vcal_param_type,
                                              &tuning_details);

                    player_delivery_info->tag = CABLE_DELIVERY_TAG;
                    player_delivery_info->network.cable.modulation = tuning_details.modulation;
                    player_delivery_info->network.cable.symbol_rate = tuning_details.symbol_rate;
                    player_delivery_info->network.cable.frequency = tuning_details.tuning_freq;
                    player_delivery_info->network.cable.FEC_inner = tuning_details.fec_inner;
                    player_delivery_info->network.cable.FEC_outer = tuning_details.fec_outer;
                }
                break;

            case PLAYER_PRIV_PARAM_TYPE_TUNING_INFO:
                if(g_cable_session_info.player_vendor_params.vendor_type == CABLE_VOD_VENDOR_TYPE_HUAWEI)
                {
                    /* For Wenzhou we won't be getting the tuning info from RTSP so
                       APP will set it with core during session creation and again query the same
                       to keep the flow common for all Projects */

                    memcpy((void *)player_tuning_info,(void *)&g_cable_session_info.tuning_info,
                           sizeof(g_cable_session_info.tuning_info));
                    status = OK;
                }
                else
                {
                    vcal_param_type = VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS;

                    status = VCALGetParameter(session_object->vod_client_handle,
                                              vcal_param_type,
                                              &tuning_details);

                    player_tuning_info->modulation = tuning_details.modulation;
                    player_tuning_info->symbol_rate = tuning_details.symbol_rate;
                    player_tuning_info->tuning_freq = tuning_details.tuning_freq;
                }
                break;

            case PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF:
                if(g_cable_session_info.player_vendor_params.vendor_type == CABLE_VOD_VENDOR_TYPE_HUAWEI)
                {
                    /* For Wenzhou we won't be getting the event ref  from RTSP so
                       APP will set it with core during session creation and again query the same
                       to keep the flow common for all Projects */
                    memcpy((void *)player_event_ref,(void *)&g_cable_session_info.event_ref,
                            sizeof(g_cable_session_info.event_ref));
                    status = OK;
                }
                else
                {
                    vcal_param_type = VCAL_PARAM_TYPE_CABLE_VOD_TUNING_DETAILS;

                    status = VCALGetParameter(session_object->vod_client_handle,
                                              vcal_param_type,
                                              &tuning_details);

                    player_event_ref->event_ref.tag = (UBYTE)EVENT_REF_TAG_DVB;
                    player_event_ref->event_ref.event_ref.dvb_ref.event_id = 0;
                    player_event_ref->event_ref.event_ref.dvb_ref.transport_stream_id = tuning_details.ts_id;
                    player_event_ref->event_ref.event_ref.dvb_ref.service_id = tuning_details.service_id;
                    /* CQ899404, we set the Network_id as 0xffff for seachange */
                    if(g_cable_session_info.player_vendor_params.vendor_type ==  VOD_VENDOR_TYPE_SEACHANGE)
                    {
                        player_event_ref->event_ref.event_ref.dvb_ref.original_network_id = DEFAULT_NETWORK_ID;
                    }
                    else
                    {
                        player_event_ref->event_ref.event_ref.dvb_ref.original_network_id = session_object->ev_ref.event_ref.dvb_ref.original_network_id;
                    }
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGetParameter()"," Stream TS_ID = %d", tuning_details.ts_id));
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGetParameter()"," Stream SER_ID = %d", tuning_details.service_id));
                }
                break;

            case PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL:
                {
                    vcal_param_type = VCAL_PARAM_TYPE_VOD_CONTENT_URL;

                    vcal_content_url.content_url = server_url->vod_server_url;
                    vcal_content_url.content_url_length = server_url->vod_server_url_length;

                    status = VCALGetParameter(session_object->vod_client_handle,
                                              vcal_param_type,
                                              &vcal_content_url);

                    server_url->vod_server_url_length = vcal_content_url.content_url_length;
                }
                break;

            case PLAYER_PRIV_PARAM_TYPE_VOD_SERVER_URL_EX:
                if(g_cable_session_info.player_vendor_params.vendor_type == CABLE_VOD_VENDOR_TYPE_HUAWEI)
                {
                    /* For Wenzhou we won't be getting the Vod server URL from RTSP so
                       APP will set it with core during session creation and again query the same
                       to keep the flow common for all Projects */

                    if(CMIMemoryLock(g_cable_session_info.vod_server_url_tag, (void *)&ptr) == OK)
                    {
                        length = (USHORT)strlen((void *)ptr);
                        bytes_to_copy = ( (length <= server_url_ex->vod_server_url_length) ? (length) : (server_url_ex->vod_server_url_length));
                        memcpy((void *)server_url_ex->vod_server_url ,(void *)ptr,
                                bytes_to_copy);
                        server_url_ex->vod_server_url_length = bytes_to_copy;

                        CMIMemoryUnlock(g_cable_session_info.vod_server_url_tag);

                        status = OK;
                    }
                }

                break;

            case PLAYER_PRIV_PARAM_TYPE_FLAGS:
                if(OK == player_object->PlayerGetSessionObject(player_object, session_object->session_handle, &session_object))
                {
                    *((ULONG *)payload) = (ULONG)((VOD_CABLE_PLAYER_SESSION *)session_object)->flags;
                    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerGetParameter " ," Flags is = %d", *((ULONG *)payload)));
                    status = OK;
                }
                break;

                /* CQ 793222 */
            case PLAYER_PRIV_PARAM_TYPE_TSTV_WINDOW:
                {

                     PLAYER_MSG((CORE_SEVERITY_NONE,
                                 INS_FILE_LINE,
                                 "VodCablePlayerGetParameter()",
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
                                    "VodCablePlayerGetParameter()",
                                    " Current TSTV window start_time = %lu, end-time = %lu",
                                    tstv_window_info.window_start_time,
                                    tstv_window_info.window_end_time));

                     }
                     else
                     {
                         PLAYER_MSG((CORE_SEVERITY_WARNING,
                                     INS_FILE_LINE,
                                     "VodCablePlayerGetParameter()",
                                     "Failed to get the TSTV window status = %d",status));

                        status = NOT_OK;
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
 *  Function Name : VodCablePlayerStartPlay
 *  Description   : StartPlay handler for Cable VOD Player.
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
static STATUS VodCablePlayerStartPlay(PLAYER_CLASS *player_object,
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

    if (client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        session_object->stream_status = STREAM_NOT_STARTED;

        /* Add service reference to SVM's Table */
        session_object->ev_ref.event_ref.dvb_ref.service_id = ev_ref.event_ref.dvb_ref.service_id;
        session_object->ev_ref.event_ref.dvb_ref.transport_stream_id = ev_ref.event_ref.dvb_ref.transport_stream_id;
        session_object->ev_ref.event_ref.dvb_ref.original_network_id = ev_ref.event_ref.dvb_ref.original_network_id;

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VodCablePlayerStartPlay " ,"Stream TS_ID = %d", ev_ref.event_ref.dvb_ref.transport_stream_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VodCablePlayerStartPlay " ,"Stream SER_ID = %d", ev_ref.event_ref.dvb_ref.service_id));
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VodCablePlayerStartPlay" ," Stream NET_ID = %d", ev_ref.event_ref.dvb_ref.original_network_id));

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
            /* CQ 793222 */
            /* We should not hard code the speed to 1 because for TSTV
               it can start with PAUSE or REWIND also */
            status = VCALStartPlay(client_handle,
                                   0,
                                   start_pos,
                                   speed_num,
                                   &player_error_code,
                                   &extended_error_info,
                                   (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerStartPlay()","  - ERROR !! Unable to set VOD URL"));
        }
    }

    if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
    {
        PL_PLAYER_PLAY_FAILURE pl_failure;

        /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_INVALID_SESSION;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_PLAY_FAILURE);
    }
    else
    {
        /* Note : For TSTV the position is in EPOCH time even the session
           object variable reads as milliseconds , not modified the name as
           the session class is common for all the player clients  */
        session_object->position_in_msec = start_pos;
    }


    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerReadyToPlay
 *  Description   : ReadyToPlay handler for Cable VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *                           XCONNECTION xconnection
 *
 *  Changes       :
 *  Returns       : OK - Success (NOT IMPLEMENTED).
 *
 ******************************************************************************/
static STATUS VodCablePlayerReadyToPlay(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG xconnection)
{
    PLAYER_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "VodCablePlayerReadyToPlay()  ",
                "Does Nothing : player_object %x, session_object %x, xconn %u ",
                player_object,session_object,xconnection));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerStopPlay
 *  Description   : StopPlay handler for Cable VOD Player.
 *
 *  Parameters    : Input  : PLAYER_CLASS *player_object
 *                           PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodCablePlayerStopPlay(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    PL_PLAYER_STOP_FAILURE pl_failure;
    USHORT player_error_code;
    UBYTE extended_error_info;

    if (session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        if(session_object->stream_status != STREAM_STOPPED)
        {
            /* Stop VOD Client */
            status = VCALStopPlay(session_object->vod_client_handle,
                                  &player_error_code,
                                  &extended_error_info,
                                  (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerStopPlay()","  - StopPlay returned %x ", status));
        }

        if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
        {

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerStopPlay()"," Stop failure, status 0x[%x]", status));

            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;

            VCALGetError(session_object->vod_client_handle, &player_error_code);

            pl_failure.error_code = player_error_code;

            if (player_error_code == IP_PLAYER_CRITICAL_ERROR)

            {
               PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerStopPlay()",": Critical Error"));
            }

            if(session_object->stream_status != STREAM_STOPPED)
            {
                session_object->stream_status = STREAM_ERROR;

            }else
            {
                player_error_code = IP_PLAYER_STREAM_ALREADY_STOPPED;
            }
            session_object->player_error = player_error_code;

            /* Send an error event to application */
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STOP_FAILURE);
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerStopPlay()"," - IN PROGRESS !!! "));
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
 *
 *  Function Name : VodCablePlayerSetPosition
 *  Description   : SetPosition handler for Cable VOD Player.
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
static STATUS VodCablePlayerSetPosition(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG offset,
                                        UBYTE whence,
                                        SHORT speed_numerator,
                                        USHORT speed_denominator)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SET_POSITION_FAILURE pl_failure;
    ULONG content_duration = 0;
    USHORT player_error_code;
    UBYTE extended_error_info;

    if (session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE)
    {
        if(OK == VCALGetParameter(session_object->vod_client_handle,
                                  VCAL_PARAM_TYPE_CONTENT_DURATION,
                                 (void *)&content_duration))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetPosition()"," - Actual Content Duration = %d offset = %d ", content_duration,offset));

            if(offset <= content_duration)
            {
                status = OK;
            }
            else
            {
                /*If application is trying to jump to location greater then
                    asset duration just inform the same dont do anything*/
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetPosition()"," - ERROR !! - Position Out of Bounds ", offset));
            }
        }
        else
        {
            /* We continue to set position, even if we are unable to retrieve
               content duration - Let the client bounce back with an error */
            status = OK;
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetPosition()"," - INFO !!! Unable to retrieve content duration .. "));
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
                                        (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

            /*
            If we are not able to set the Position let the stream_status
            have previous value , if it is set to error ,
            next trick mode commands will not work as it checks for stream status
            */
        }

        if((status != OK) &&
           (status != VCAL_STATUS_IN_PROGRESS))
        {
            player_error_code = IP_PLAYER_ERROR;

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetPosition()","- Failed %d",status));
            memset(&pl_failure, 0, sizeof(pl_failure));
            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;


            pl_failure.error_code = player_error_code;


            session_object->player_error = player_error_code;

            /* Send an error event to application */
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);
        }
    }
    else
    {   /* Session object not found or client not set */
        memset(&pl_failure, 0, sizeof(pl_failure));

        pl_failure.player_handle = player_object->player_handle;
        pl_failure.session_handle = session_object->session_handle;
        pl_failure.error_code = IP_PLAYER_INVALID_SESSION;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_POSITION_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerSetSpeed
 *  Description   : SetSpeed handler for Cable VOD Player.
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
static STATUS VodCablePlayerSetSpeed(PLAYER_CLASS *player_object,
                                     PLAYER_SESSION_CLASS *session_object,
                                     SHORT speed_numerator,
                                     USHORT speed_denominator,
                                     ULONG position)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SET_SPEED_FAILURE pl_failure;
    ULONG content_duration;
    PLAYER_STREAM_STATUS stream_status;
    USHORT player_error_code;
    UBYTE extended_error_info;

    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetSpeed()","- Requested Speed Num %d", speed_numerator));

    /* Make sure that the stream mode is not STREAM_NOT_STARTED */
    stream_status = session_object->stream_status;

    if ((session_object->vod_client_handle != INVALID_VCAL_CLIENT_HANDLE) && (stream_status != STREAM_NOT_STARTED))
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetSpeed()",": p_session->xconn %d", session_object->xconn));

        /* If request is to set position, speed together */
        if((position != CURRENT_POSITION) && (position != END_POSITION))
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerSetSpeed()"," - Position requested %d", position));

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
                                             (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }
        else if ( TRUE == IsSameSpeedInSameState(player_object, session_object, speed_numerator)) /* ULive01284910 */
        {
            PostSetSpeedSuccess(player_object, session_object);
            return OK ;
        }
        else if(0 == speed_numerator) /* PAUSE Speed - FIX ME !! - Replace Magic number */
        {
            status = VCALPause(session_object->vod_client_handle,
                               &player_error_code,
                               &extended_error_info,
                               (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));
        }
        else if(1 == speed_numerator)
        {
            /* Allow RESUME, only if not at EOS & if stream is not already in PLAY mode */
            if((stream_status != STREAM_REACHED_END) &&
               (stream_status != STREAM_PLAY))
            {
                status = VCALContinue(session_object->vod_client_handle,
                                      INVALID_VCAL_PTS_VALUE,
                                      &player_error_code,
                                      &extended_error_info,
                                      (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }
        else if(speed_numerator > 0)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetSpeed()"," - Attempting FastForward - Speed = %d", speed_numerator));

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
                                         (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }
        else if(speed_numerator < 0)
        {
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSetSpeed()"," - Attempting Rewind - Speed = %d", speed_numerator));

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
                                          (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));
            }
        }

        if (((status == OK) || (status == VCAL_STATUS_IN_PROGRESS))
             && (STREAM_REWIND == stream_status)
             && (speed_numerator >= 0))
        {
                PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"v_cable.c,\t VodCablePlayerSetSpeed()", " CA SetPlayPosition called with +ve"));

              /* Tell verifier about the play position */
                player_object->PlayerNotifyPositionToVerifier(player_object,
                                                              session_object,
                                                              session_object->xconn,
                                                              INVALID_CA_PLAY_POSITION,
                                                              1);
        }


        if ((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
        {
            player_error_code = IP_PLAYER_ERROR;
            memset(&pl_failure, 0, sizeof(pl_failure));

            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;

            VCALGetError(session_object->vod_client_handle, &player_error_code);

            pl_failure.error_code = player_error_code;

            session_object->player_error = player_error_code;

            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
        }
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
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerSetSpeed()"," Returning error STREAM_NOT_STARTED\n"));
        }

        session_object->session_handle = status;

        OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SET_SPEED_FAILURE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerGetPosition
 *  Description   : SetSpeed handler for Cable VOD Player.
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
static STATUS VodCablePlayerGetPosition(PLAYER_CLASS *player_object,
                                        PLAYER_SESSION_CLASS *session_object,
                                        ULONG *position)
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

    if(position != NULL)
    {
        status = VCALGetPlayPosition(session_object->vod_client_handle,
                                     position,
                                     INVALID_VCAL_PTS_VALUE,
                                     FALSE,
                                     &player_error_code,
                                     &extended_error_code,
                                     (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        if(OK == status)
        {
            /* Note : For TSTV the position is in EPOCH time even the session
               object variable reads as milliseconds , not modified the name as
               the session class is common for all the player clients */
            session_object->position_in_msec = *position;
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerGetPosition()"," - NULL parameter passed "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerSessionDestroy
 *  Description   : SessionDestroy handler for Cable VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *                          PLAYER_SESSION_CLASS *session_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodCablePlayerSessionDestroy(PLAYER_CLASS *player_object,
                                           PLAYER_SESSION_CLASS *session_object)
{
    STATUS status = NOT_OK;
    PL_PLAYER_SESSION_DESTROY_FAILURE pl_failure;
    USHORT player_error_code;
    UBYTE extended_error_info;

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
            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionDestroy()"," Allocated Content URL memory deallocated "));
        }

        /* Free  the  memory allocation */
        FreeCableGlobalStructureMemory();

        PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionDestroy()"," - Calling VCALCloseClient ..."));

        status = VCALCloseClient(session_object->vod_client_handle,
                                 &player_error_code,
                                 &extended_error_info,
                                 (void *)&(((VOD_CABLE_PLAYER_SESSION *)session_object)->vcal_tag));

        if((status != OK) && (status != VCAL_STATUS_IN_PROGRESS))
        {
            session_object->player_error = IP_PLAYER_ERROR;

            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_ERROR;
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VodCablePlayerSessionDestroy()"," Session destroy failure to APP"));
        }

        DestroySession(session_object->session_configuration);

    }
    else
    {
            session_object->player_error = IP_PLAYER_INVALID_SESSION;

            pl_failure.player_handle = player_object->player_handle;
            pl_failure.session_handle = session_object->session_handle;
            pl_failure.error_code = IP_PLAYER_ERROR;
            OSQEasyPost(&pl_failure, sizeof(pl_failure), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_SESSION_DESTROY_SUCCESS);

            PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VodCablePlayerSessionDestroy()"," Session destroy failure to APP"));

    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodCablePlayerDestroy
 *  Description   : PlayerDestroy handler for Cable VOD Player.
 *
 *  Parameters    : Input : PLAYER_CLASS *player_object
 *
 *  Changes       :
 *  Returns       : OK - Success.
 *                  NOT_OK - Failure.
 *
 ******************************************************************************/
static STATUS VodCablePlayerDestroy(PLAYER_CLASS *player_object)
{
    STATUS status = ILLEGAL_PARAMETER;

    if((player_object != NULL) &&
       (player_object->player_handle != (ULONG)ILLEGAL_HANDLE))
    {
        player_object->player_handle = (ULONG)ILLEGAL_HANDLE;

        status = OK;
    }

    /* Free  the  memory allocation */
    FreeCableGlobalStructureMemory();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeCableGlobalStructureMemory
 *  Description   : Free global memory for Cable VOD Player.
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       : status
 ******************************************************************************/
static STATUS  FreeCableGlobalStructureMemory(void)
{

   /* Free memory allocated for the Global cable VOD structure */
    PLAYER_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, " FreeCableGlobalStructureMemory()"," Memory deallocating!!!!! "));

    if(g_cable_session_info.purchase_token_tag != NULL)
    {
        /* CQ 892889 */
        if(OK != CMIMemoryRelease(&g_cable_session_info.purchase_token_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release purchase_token memory !!! "));

        }
        else
        {

            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific purchase_token memory deallocated "));
        }

    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific purchase_token memory NULL "));
    }

    if(g_cable_session_info.fecm_tag != NULL)
    {
        /* CQ 892889 */
        if(OK != CMIMemoryRelease(&g_cable_session_info.fecm_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for fecm_tag memory !!!!"));

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific fecm_tag memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific fecm_tag memory NULL "));
    }

    if(g_cable_session_info.phys_cont_tag != NULL)
    {
        /* CQ 892889 */
        if(OK != CMIMemoryRelease(&g_cable_session_info.phys_cont_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for  phys_cont_tag !!!!"));

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific phys_cont_tag memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific phys_cont_tag memory NULL "));
    }

    if(g_cable_session_info.offering_id_tag != NULL)
    {
        /* CQ 892889 */
        if(OK != CMIMemoryRelease(&g_cable_session_info.offering_id_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for offering_id_tag !! "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific offering_id_tag memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific offering_id_tag memory NULL "));
    }

    if(g_cable_session_info.service_name_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_cable_session_info.service_name_tag ))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for service_name_tag"));

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific service_name_tag  memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific service_name_tag  memory NULL "));
    }
    if(g_cable_session_info.http_cookie_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_cable_session_info.http_cookie_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for http_cookie "));

        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific http_cookie memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific http_cookie memory NULL "));
    }
    if(g_cable_session_info.service_heart_beat_url_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_cable_session_info.service_heart_beat_url_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for service_heart_beat_url "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific service_heart_beat_url memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific service_heart_beat_url memory NULL "));
    }
    if(g_cable_session_info.vod_server_url_tag != NULL)
    {
        if( OK != CMIMemoryRelease(&g_cable_session_info.vod_server_url_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for vod_server_url "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific vod_server_url memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific vod_server_url memory NULL "));
    }
    if(g_cable_session_info.vod_qam_ip_addr_tag != NULL)
    {
        if( OK != CMIMemoryRelease(&g_cable_session_info.vod_qam_ip_addr_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for vod_qam_ip_addr_tag "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific vod_qam_ip_addr_tag memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific vod_qam_ip_addr_tag memory NULL "));
    }
    if(g_cable_session_info.vod_qam_ip_port_range_tag != NULL)
    {
        if(OK != CMIMemoryRelease(&g_cable_session_info.vod_qam_ip_port_range_tag))
        {
            PLAYER_MSG((CORE_SEVERITY_WARNING,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Failed to release memory for vod_qam_ip_port_range_tag "));
        }
        else
        {
            PLAYER_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        " FreeCableGlobalStructureMemory()",
                        " Allocated Vendor Specific vod_qam_ip_port_range_tag memory deallocated "));
        }
    }
    else
    {
        PLAYER_MSG((CORE_SEVERITY_WARNING,
                    INS_FILE_LINE,
                    " FreeCableGlobalStructureMemory()",
                    " Allocated Vendor Specific vod_qam_ip_port_range_tag memory NULL "));
    }

    /* CQ 892889 Initialise the global structure to zero for next session */
    memset(&g_cable_session_info, 0 , sizeof(CABLE_SESSION_INFO));

    return OK;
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
#endif

