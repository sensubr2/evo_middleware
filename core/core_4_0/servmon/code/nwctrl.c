/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : HTTP Player
*  Task/Module Name    : Service Monitor
*  File Name           : nwctrl.c
*  Author              : Srikanta Agrawala
*  Originated          : 23/Feb/2011
*
*  Description         : Service monitor interface for HTTP Player.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   srikantaa  $$Date:   Feb 23 2011 14:29:26  $
*
******************************************************************************/
#ifdef ENABLE_NWFILE_PLAYBACK
/* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdievent.h"
#include "hdiipstr.h"
#include "hdiipstr.h"
#include "hx_vcr.h"
#include "shim_ip.h"

#include "shimip.h"
#ifdef CDI
#include "hdishim_common.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiplay.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicontext.h"


/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "cmi_cmm.h"
#include "play.h"
#include "coredbg.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "coredbg.h"
#include "subevent.h" /*CQ960162*/
#include "svmdiags.h"
#include "mem_obj.h"

/* Intramodule includes*/
#include "hnsm_common.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmplayr.h"
#include "hdwrctrl.h"
#include "svmevent.h"
#include "nwctrl.h"
#include "svmmain.h"
#include "subevent.h"



typedef struct svm_pl_abr_ev_handler
{
    XCONNECTION xconn;
    ULONG event;
    MEMORY_OBJECT mem_obj;
}SVM_PL_ABR_EV_HANDLER;

OS_EVENT* f_abr_sem_evnt = NULL;

/* Used to store previous playback observed bandwidth info to compare with current
   playback observed bandwidth info to detect whether playback_observed_bandwidth
   change notification should be triggered to application or not.
 */
static uint32_t  f_prev_ott_playback_observed_bandwidth = 0;


/* CQ960162: Clone of CQ870986: [IN] STB takes few seconds to display subtitle
 * after resuming the Mediashare playback */
/* Function Prototypes */
static NW_PLB_SUBTITLE_STATES NwPlbGetStateFromSpeed(LONG plb_speed);

static STATUS UpdateNwfDiagnostics_Parameter(XCONNECTION xconnection,
                                             SHIM_ABR_DIAGNOSTIC_INFO *diag_error_informations);

static void* AllocatePayloadMemory(SVM_PL_PLAYER_EVENT_HANDLER *event_payload, UBYTE payload_size);
static void PreparePayload(SVM_PL_PLAYER_EVENT_HANDLER *event_payload);
static STATUS CopySHIMpayload(void *payload, UBYTE payload_size, SVM_PL_PLAYER_EVENT_HANDLER *event_payload);
static BOOLEAN ISValidPayload(void* payload, UBYTE payload_size);
static BOOLEAN IsValidNetworkPlayackType(XCONNECTION xconnection);
static void ReleasePayloadMemory(SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload);
static void DoPostPayload(SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload, ULONG event);

static void AbrEvTypeInvalid(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvBof(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvEof(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvTimeout(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvUnderflow(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvUnderflowRecovered(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvLocked(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
#if 0
static void AbrEvInitialBufferingComplete(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
#endif
static void AbrEvUnlocked(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvPointerFileAcquisitionFailure(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvStreamingServiceFailure(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvPositionExpired(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvDiagnostic(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvSetSpeed(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvSetPosition(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvGetPosition(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvTypeDuration(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvPlayError(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvTypeDisconnected(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrEvTypeLast(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);
static void AbrVodEventHandler(SVM_PL_ABR_EV_HANDLER *ev_handler_pld);

#if defined(ENABLE_DRM_ABR) || defined(ENABLE_ABR_CLEAR)
void AbrHandleLastPlayPosition(XCONNECTION xcon,XCONNTYPE conn_type);
#endif

extern void SuspendTeletext(void);
extern void ResumeTeletext(void);

extern HDI_STATUS HDISHIMGetDurationXt(TAG tag );

/* Subtitle Display control state-table */
static NW_PLB_SUBTITLE_STATE_TABLE g_subtitle_ctrl_table[NW_PLB_STATE_MAX][NW_PLB_STATE_MAX] = {

    {/* PAUSE State: Current State, Requested State, unction handler */
        {NW_PLB_STATE_PAUSE, NW_PLB_STATE_PAUSE, NULL},             /* (0, 0) */
        {NW_PLB_STATE_PAUSE, NW_PLB_STATE_PLAY, StartSubtitles},    /* (0, 1) */
        {NW_PLB_STATE_PAUSE, NW_PLB_STATE_TRICK, SuspendSubtitles}, /* (0, 2) */
    },

    {/* PLAY State: Current State,  Requested State, Function handler */
        {NW_PLB_STATE_PLAY, NW_PLB_STATE_PAUSE, StopSubtitles},     /* (1, 0) */
        {NW_PLB_STATE_PLAY, NW_PLB_STATE_PLAY, NULL},               /* (1, 1) */
        {NW_PLB_STATE_PLAY, NW_PLB_STATE_TRICK, SuspendSubtitles},  /* (1, 2) */
    },

    {/* TRICK State: Current State, Requested State, Function handler */
        {NW_PLB_STATE_TRICK, NW_PLB_STATE_PAUSE, SuspendSubtitles}, /* (2, 0) */
        {NW_PLB_STATE_TRICK, NW_PLB_STATE_PLAY, ResumeSubtitles},   /* (2, 1) */
        {NW_PLB_STATE_TRICK, NW_PLB_STATE_TRICK, NULL},             /* (2, 2) */
    },

};


/*******************************************************************************
 *
 *  Function Name : InitializeABRDiagSemaphore
 *  Description   : Initialize the ABR diagnostics semaphore
 *  Parameters    :
 *  Changes       : None
 *  Returns       : None
 *
 *  ULive01157600: CLONE of 1273177: [PTM] Core and Engine Diagnostics enhancements
 ******************************************************************************/
void InitializeABRDiagSemaphore(void)
{
    if(NULL == f_abr_sem_evnt)
    {
        f_abr_sem_evnt = OSSemCreate(1);
    }
}


/****************************************************************************
*
*  Function Name : ABRDiagSemPend
*  Description   : Pend on ABR diagnostic semaphore
*  Parameters    : None
*  Returns       : None
*
*****************************************************************************/
void ABRDiagSemPend(void)
{
    UBYTE err;

    OSSemPend(f_abr_sem_evnt, 0, &err);
}


/****************************************************************************
*
*  Function Name : ABRDiagSemPost
*  Description   : Post ABR diagnostic semaphore
*  Parameters    : None
*  Returns       : None
*
*****************************************************************************/
void ABRDiagSemPost(void)
{
    OSSemPost(f_abr_sem_evnt);
}


/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerGeneric
 *  Description   : handle the event coming from SHIM in SVM context
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerGeneric(void *in_pload)
{
    SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload = NULL;
    SHIM_IP_EVENT_DATA          *shim_error_payload = NULL;
    SHIM_ABR_DIAGNOSTIC_INFO    *abr_diag_info = NULL;
    STATUS status = NOT_OK;
    ULONG event_type = (ULONG)SHIM_IP_EVENT_TYPE_INVALID;
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;
    void *pl_ptr = NULL;

#ifdef ENABLE_HTTP_PLAYER
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    XCONNECTION xconn;
    SVM_PL_PLAYER_PAYLOAD_INFO  player_payload_info = {0};
#endif /* ENABLE_HTTP_PLAYER */
    (void)memset(&nw_plb_frontend_status,0,sizeof(nw_plb_frontend_status));
    ev_handler_payload = (SVM_PL_PLAYER_EVENT_HANDLER*)in_pload;
    BOOLEAN buffer_underflow_status = FALSE;

    if(ev_handler_payload != NULL)
    {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "ActionSvmNwfPbkEventHandlerGeneric",
                                   "event = %d",
                                   ev_handler_payload->event));

#ifdef ENABLE_HTTP_PLAYER
            (void)XCGetXconnByType(&xconn, XCONNTYPE_NETWORK_FILE_PLAYBACK);
#endif /* ENABLE_HTTP_PLAYER */

            switch((SHIM_IP_EVENT_TYPE)ev_handler_payload->event)
            {
                case SHIM_IP_VOD_EV_BOF:
                    NWPBEdgeStatusHandler(ev_handler_payload->xconnection,XEOF_POSITION_BEGIN);
                    break;

                case SHIM_IP_VOD_EV_EOF:
                    NWPBEdgeStatusHandler(ev_handler_payload->xconnection,XEOF_POSITION_END);
                    break;

                case SHIM_IP_EVENT_TYPE_SET_SPEED:
                    {

                        SHIM_IP_NW_PB_SET_SPEED *payload = NULL;
                        if (ev_handler_payload->pl_tag != NULL)
                        {
                            (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                        }

                        if(payload != NULL)
                        {
                            NWPBSpeedStatusHandler(ev_handler_payload->xconnection,payload->speed,payload->set_speed_status);
                        }
                    }
                    break;

                case SHIM_IP_EVENT_TYPE_DURATION:
                    {
                        SHIM_IP_NW_DURATION   *payload = NULL;
                        if (ev_handler_payload->pl_tag != NULL)
                        {
                            (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                        }

                        if(payload != NULL)
                        {
                            NWPBDurationStatusHandler(ev_handler_payload->xconnection,payload->duration,(int)(payload->duration_status));
                        }
                    }
                    break;

                case SHIM_IP_EVENT_TYPE_SET_POSITION:
                     {
                         SHIM_IP_NW_PB_POSITION  *payload = NULL;
                         if (ev_handler_payload->pl_tag != NULL)
                         {
                             (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                         }

                         if(payload != NULL)
                         {
                             NWPBPositionStatusHandler(ev_handler_payload->xconnection,(LONG)(payload->position), SHIM_SET_POSITION, (int)(payload->position_status));
                         }
                     }
                     break;
                case SHIM_IP_EVENT_TYPE_GET_POSITION:
                    {
                        SHIM_IP_NW_PB_POSITION  *payload = NULL;
                        if (ev_handler_payload->pl_tag != NULL)
                        {
                            (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                        }

                        if(payload != NULL)
                        {
                            NWPBPositionStatusHandler(ev_handler_payload->xconnection,(LONG)(payload->position), SHIM_GET_POSITION, (int)(payload->position_status));
                        }
                    }
                    break;

                case SHIM_IP_ITEM_EVENT_FRAME_PRESENTED:
                    {
                        event_type = (ULONG)SVM_EV_NW_PB_COMPONENT_STATUS_CHANGED;
                        status = (STATUS)PLAYER_COMPONENT_TYPE_VIDEO;
                    }
                    break;

                case SHIM_IP_EVENT_LOCKED:
                {
                    (void)NwfPlbkFrontendLocked(ev_handler_payload->xconnection);
                }
                    break;

                /*ULive01124547 CLONE of 1001589:[porting to main] Shows No signal OSD of IP service
                    for the satellite service but the subtitles are displ ...*/
                case SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE:
                /*@@ 19th dec 2011. Mediastreamer after giving service failure, continues to
                     decoding already downloaded content. In mean time also tries to download in background.
                    If download is still unsuccessfull it raises unlocked.
                    Do we need to store this value so that when we get unlocked we propogate the same??*/
                    break;

                case SHIM_IP_EVENT_UNLOCKED:
                    {
                        if (ev_handler_payload->pl_tag != NULL)
                        {
                            (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&shim_error_payload);
                        }
                        if(NULL != shim_error_payload)
                        {
                            nw_plb_frontend_status.nw_plb_status = (ULONG)shim_error_payload->shim_ms_status;
                            nw_plb_frontend_status.xconnection=ev_handler_payload->xconnection;
                        }

                        (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
                    }
                    break;

                /*below are related to HTTP player*/
                case SHIM_IP_EVENT_TYPE_PLAY_ERROR:
                    if (ev_handler_payload->pl_tag != NULL)
                    {
                        (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&shim_error_payload);
                    }
                    if(NULL != shim_error_payload)
                    {
                        status = (USHORT)shim_error_payload->shim_ms_status;
                    }
                    event_type = SVM_EV_NW_PB_PLAY_FAILURE;
                    break;

                case SHIM_IP_ITEM_EVENT_UNDERFLOW:
                    status = (STATUS)BUFFER_UNDERFLOW;
                    event_type = (ULONG)SVM_EV_NW_PB_BUFFER_STATUS;
                    break;

                case SHIM_IP_ITEM_EVENT_UNDERFLOW_RECOVERED:
                    status = (STATUS)BUFFER_UNDERFLOW_RECOVERED;
                    event_type = (ULONG)SVM_EV_NW_PB_BUFFER_STATUS;
                    break;

                case SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC:
                    if (ev_handler_payload->pl_tag != NULL)
                    {
                        (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void **)&pl_ptr);

                        if(pl_ptr != NULL)
                        {
                            abr_diag_info = (SHIM_ABR_DIAGNOSTIC_INFO *)pl_ptr;
                            UpdateNwfDiagnostics_Parameter(ev_handler_payload->xconnection, abr_diag_info);
#ifdef ENABLE_HTTP_PLAYER
                            /* Notify VOD playback observed bandwidth change notification To Application */
                            if(f_prev_ott_playback_observed_bandwidth != abr_diag_info->observed_bitrate)
                            {
                                f_prev_ott_playback_observed_bandwidth = abr_diag_info->observed_bitrate;
                                player_payload_info.event_type = (ULONG)SVM_EV_NW_PB_OBSERVED_BANDWIDTH_CHANGED;
                                player_payload_info.svm_event_payload.plbk_bandwidth_chng_info.observed_bitrate = abr_diag_info->observed_bitrate;
                                NWPBEventGenericHandler(ev_handler_payload->xconnection, &player_payload_info);
                            }
#endif
                        }
                    }
                    break;

                case SHIM_IP_ITEM_EVENT_ABR_NETWORK_ERROR:
#ifdef ENABLE_HTTP_PLAYER
                    if (ev_handler_payload->pl_tag != NULL)
                    {
                        /* Notify ABR Network Error for VOD playback To Application */
                        SHIM_ABR_ERROR_STATUS_INFO* network_status;
                        (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void **)&pl_ptr);
                        network_status = (SHIM_ABR_ERROR_STATUS_INFO *)pl_ptr;
                        status = (uint32_t*)network_status->error_code;
                        event_type = (ULONG)SVM_EV_NW_PB_NETWORK_ERROR;
                    }
#endif
                    break;

                    case SHIM_IP_ITEM_EVENT_ABR_DISK_ERROR:
#ifdef ENABLE_HTTP_PLAYER
                    if (ev_handler_payload->pl_tag != NULL)
                    {
                        /* Notify VOD Disk Error To Application */
                        SHIM_ABR_ERROR_STATUS_INFO* disk_status;
                        (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void **)&pl_ptr);
                        disk_status = (SHIM_ABR_ERROR_STATUS_INFO *)pl_ptr;
                        status = (uint32_t*)disk_status->error_code;
                        event_type = (ULONG)SVM_EV_NW_PB_DISK_ERROR;
                    }
#endif
                    break;

                    case SHIM_IP_EVENT_TYPE_DASH_VIDEO_PROFILE_CHANGED:
#ifdef ENABLE_HTTP_PLAYER
                    if (ev_handler_payload->pl_tag != NULL)
                    {
                        /* Notify VOD video profile change notification To Application */
                        SHIM_VIDEO_PROFILE_CHANGED_INFO * new_video_profile;

                        (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void **)&pl_ptr);

                        if(pl_ptr != NULL)
                        {
                            new_video_profile = (SHIM_VIDEO_PROFILE_CHANGED_INFO *)pl_ptr;

                            NWPBVideoProfileChangeHandler(ev_handler_payload->xconnection, new_video_profile);
                        }

                    }
#endif
                    break;

                    case SHIM_IP_ITEM_EVENT_ABR_INDEX_RETRIEVAL_ERROR:
#ifdef ENABLE_HTTP_PLAYER
                        if (ev_handler_payload->pl_tag != NULL)
                        {
                            /* Notify ABR Network Error for VOD playback To Application */
                            SHIM_ABR_ERROR_STATUS_INFO* network_status;
                            (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void **)&pl_ptr);
                            network_status = (SHIM_ABR_ERROR_STATUS_INFO *)pl_ptr;
                            status = (uint32_t*)network_status->error_code;
                            event_type = (ULONG)SVM_EV_NW_PB_INDEX_RETRIEVAL_ERROR;
                        }
#endif
                        break;

                case SHIM_IP_VOD_EV_TIMEOUT:
                default:
                    status = (STATUS)STREAM_ERROR;
                    break;
            }

#ifdef ENABLE_HTTP_PLAYER
            if ((event_type == SVM_EV_NW_PB_PLAY_FAILURE) ||
                (event_type == SVM_EV_NW_PB_COMPONENT_STATUS_CHANGED)||
                (event_type == SVM_EV_NW_PB_BUFFER_STATUS) ||
                (event_type == SVM_EV_NW_PB_NETWORK_ERROR) ||
                (event_type == SVM_EV_NW_PB_DISK_ERROR) ||
                (event_type == SVM_EV_NW_PB_INDEX_RETRIEVAL_ERROR ))
            {
                if(OK == PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object))
                {
                    (void)PLAYER_PostGenericMsgPlayerTask(player_object, session_object, event_type, status);
                    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSvmNwfPbkEventHandlerGeneric", "SUCCESS!!!"));

                    if(event_type == SVM_EV_NW_PB_BUFFER_STATUS)
                    {
                        /* Notify the buffered status - underflow/ Underflow recovery to Subtitle module */
                        buffer_underflow_status = (status == BUFFER_UNDERFLOW)?TRUE:FALSE;
                        NotifyPlaybackBufferedStatus(buffer_underflow_status);
                    }
                }
                else
                {
                    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSvmNwfPbkEventHandlerGeneric", "FAILED!!!"));
                }
            }
#endif /* ENABLE_HTTP_PLAYER */

            if(ev_handler_payload->pl_tag != NULL)
            {
                (void)CMIMemoryUnlock(ev_handler_payload->pl_tag);
                (void)CMIMemoryRelease(&(ev_handler_payload->pl_tag));
            }

    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           " ActionSvmNwfPbkEventHandlerGeneric", "Payload is NULL!!!"));
    }

    return OK;
}

/****************************************************************************
*
*  Function Name : ConvertShimIpEvTypeToCore
*  Description   : Converts shim ip event type to CORE event type
*  Parameters    : [In] SHIM_IP_EVENT_TYPE shim_ev
*  Returns       : CORE_ABR_EVENT_TYPE
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrVodEventHandler(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    switch(ev_handler_pld->event)
    {
        case SHIM_IP_VOD_EV_EOF:
            AbrEvEof(ev_handler_pld);
        break;

        case SHIM_IP_VOD_EV_BOF:
            AbrEvBof(ev_handler_pld);
        break;

        case SHIM_IP_VOD_EV_TIMEOUT:
            AbrEvTimeout(ev_handler_pld);
        break;

        case SHIM_IP_ITEM_EVENT_UNDERFLOW:
            AbrEvUnderflow(ev_handler_pld);
        break;

        case SHIM_IP_ITEM_EVENT_UNDERFLOW_RECOVERED:
            AbrEvUnderflowRecovered(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_LOCKED:
            AbrEvLocked(ev_handler_pld);
        break;

#if 0
        /* Value of SHIM_IP_EVENT_LOCKED and SHIM_IP_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE is same */
        case SHIM_IP_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE:
            AbrEvInitialBufferingComplete(ev_handler_pld);
        break;
#endif

        case SHIM_IP_EVENT_UNLOCKED:
            AbrEvUnlocked(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE:
            AbrEvPointerFileAcquisitionFailure(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE:
            AbrEvStreamingServiceFailure(ev_handler_pld);
        break;

        case SHIM_IP_ITEM_EVENT_ABR_POSITION_EXPIRED:
            AbrEvPositionExpired(ev_handler_pld);
        break;

        case SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC:
            AbrEvDiagnostic(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_SET_SPEED:
            AbrEvSetSpeed(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_SET_POSITION:
            AbrEvSetPosition(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_GET_POSITION:
            AbrEvGetPosition(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_DURATION:
            AbrEvTypeDuration(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_PLAY_ERROR:
            AbrEvPlayError(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_DISCONNECTED:
            AbrEvTypeDisconnected(ev_handler_pld);
        break;

        case SHIM_IP_EVENT_TYPE_LAST:
            AbrEvTypeLast(ev_handler_pld);
        break;

        default:
        case SHIM_IP_EVENT_TYPE_INVALID:
            AbrEvTypeInvalid(ev_handler_pld);
        break;
    }
}

/****************************************************************************
*
*  Function Name : AbrEvTypeInvalid
*  Description   : Handles SHIM_IP_EVENT_TYPE_INVALID
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvTypeInvalid(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;

    /* Do nothing */
}

/****************************************************************************
*
*  Function Name : AbrEvEof
*  Description   : Handles SHIM_IP_VOD_EV_EOF
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvEof(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    NWPBEdgeStatusHandler(ev_handler_pld->xconn, XEOF_POSITION_END);
}

/****************************************************************************
*
*  Function Name : AbrEvBof
*  Description   : Handles SHIM_IP_VOD_EV_BOF
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvBof(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    NWPBEdgeStatusHandler(ev_handler_pld->xconn, XEOF_POSITION_BEGIN);
}

/****************************************************************************
*
*  Function Name : AbrEvTimeout
*  Description   : Handles SHIM_IP_VOD_EV_TIMEOUT
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvTimeout(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;

    /* Do nothing */
}

/****************************************************************************
*
*  Function Name : AbrEvUnderflow
*  Description   : Handles SHIM_IP_ITEM_EVENT_UNDERFLOW
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvUnderflow(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
#if defined(ENABLE_DRM_ABR) || defined(ENABLE_ABR_CLEAR)
    NWPBEdgeStatusHandler(ev_handler_pld->xconn, XEOF_POSITION_BUFFER_UNDERFLOW);
#else
    ev_handler_pld = ev_handler_pld;
#endif /* ENABLE_DRM_ABR */
}

/****************************************************************************
*
*  Function Name : AbrEvUnderflowRecovered
*  Description   : Handles SHIM_IP_ITEM_EVENT_UNDERFLOW_RECOVERED
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvUnderflowRecovered(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
#if defined(ENABLE_DRM_ABR) || defined(ENABLE_ABR_CLEAR)
    NWPBEdgeStatusHandler(ev_handler_pld->xconn, XEOF_POSITION_UNDERFLOW_RECOVERED);
#else
    ev_handler_pld = ev_handler_pld;
#endif /* ENABLE_DRM_ABR */
}

/****************************************************************************
*
*  Function Name : AbrEvLocked
*  Description   : Handles SHIM_IP_EVENT_LOCKED
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvLocked(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
#ifdef ENABLE_IP_ABR_SCRAMBLED
    CA_StartSession((TAG)ev_handler_pld->xconn, XCONNECTION_INVALID, SESSION_TYPE_OTT);

#endif /*ENABLE_IP_ABR_SCRAMBLED*/

    (void)NwfPlbkFrontendLocked(ev_handler_pld->xconn);

}

#if 0
/****************************************************************************
*
*  Function Name : AbrEvInitialBufferingComplete
*  Description   : Handles
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvInitialBufferingComplete(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;

    /* Do nothing */
}
#endif

/****************************************************************************
*
*  Function Name : AbrEvUnlocked
*  Description   : Handles SHIM_IP_EVENT_UNLOCKED
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvUnlocked(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;
    SHIM_IP_EVENT_DATA *shim_error_payload = (SHIM_IP_EVENT_DATA*)ev_handler_pld->mem_obj.ptr;
    if(NULL != shim_error_payload)
    {
        nw_plb_frontend_status.nw_plb_status = (ULONG)shim_error_payload->shim_ms_status;
        nw_plb_frontend_status.xconnection = ev_handler_pld->xconn;

        (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
    }
}

/****************************************************************************
*
*  Function Name : AbrHandleLastPlayPosition
*  Description   : Gets the position and set with XTV
*  Parameters    : [In] XCONNECTION xcon
*  Returns       : none
*
*****************************************************************************/

#if defined(ENABLE_DRM_ABR) || defined(ENABLE_ABR_CLEAR)
void AbrHandleLastPlayPosition(XCONNECTION xcon,XCONNTYPE conn_type)
{
    ULONG pos_in_msec = 0;
    STATUS stat = NOT_OK;
    XCONN_EXT_INFO_TYPE xcon_info_type = EXT_INFO_LAST;
    XCONN_EXT_INFO xconn_ext_info;
    SVM_PL_NW_PB_GET_POSITION payload;

    memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));

    /*Need to get  the position and set with XTV before core stopping the playback */
    payload.position_in_milliseconds = &pos_in_msec;
    payload.xconnection = xcon;

    stat = ActionSVMNWPBGetPosition((void *)&payload);
    if(stat == OK)
    {
#ifdef ENABLE_DRM_ABR
        xcon_info_type = VGSS_GetExtendedXconnType(conn_type);
#else
        xcon_info_type = ABR_VOD_CONFIG_INFO;
#endif
        if(xcon_info_type == ABR_VOD_CONFIG_INFO)
        {
            xconn_ext_info.INFO.abrvod_param.last_viewed_position = pos_in_msec;
            X48_SetXconnExtendedInfo(xcon, xcon_info_type, &xconn_ext_info);
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_WARNING,
                           INS_FILE_LINE,
                           "AbrHandleLastPlayPosition",
                           "ERROR! Not Able to Get the Position"));
    }

}
#endif

/****************************************************************************
*
*  Function Name : AbrEvPointerFileAcquisitionFailure
*  Description   : Handles SHIM_IP_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvPointerFileAcquisitionFailure(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    CORE_CONNECTION *pcc = NULL;

    if((OK == XCGetCoreConnection(ev_handler_pld->xconn, &pcc))&&
       (NULL != pcc->pprod)&&
       (NW_FILE_RUNNING == ((XC_NWFILE_PRODUCER *) pcc->pprod)->nwfile_state))
    {
        /* This case should be ignored */
        ev_handler_pld = ev_handler_pld;

        /* ULive01283450: [Viasat ott] After removing ethernet during live viewing , video
           blanks and recovers before showing no signal osd. */

        /*This also needs to be treated like  SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE
        but , this error can come at first tune and core cannot ignore it. so check nwf producer state */

    }
    else
    {
        AbrEvUnlocked(ev_handler_pld);
    }
}

/****************************************************************************
*
*  Function Name : AbrEvStreamingServiceFailure
*  Description   : Handles SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvStreamingServiceFailure(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;

    /* Do nothing */

    /*ULive01124547 CLONE of 1001589:[porting to main] Shows No signal OSD of IP service
    for the satellite service but the subtitles are displ ...*/

    /*@@ 19th dec 2011. Mediastreamer after giving service failure, continues to
    decoding already downloaded content. In mean time also tries to download in background.
    If download is still unsuccessfull it raises unlocked.
    Do we need to store this value so that when we get unlocked we propogate the same??*/

}

/****************************************************************************
*
*  Function Name : AbrEvPositionExpired
*  Description   : Handles SHIM_IP_ITEM_EVENT_ABR_POSITION_EXPIRED
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvPositionExpired(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    NWPBEdgeStatusHandler(ev_handler_pld->xconn, XEOF_POSITION_SERVER_BUFFER_DEPTH_EXPIRED);
}

/****************************************************************************
*
*  Function Name : AbrEvDiagnostic
*  Description   : Handles SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvDiagnostic(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    if(NULL != ev_handler_pld->mem_obj.ptr)
    {
        UpdateNwfDiagnostics_Parameter(ev_handler_pld->xconn, (SHIM_ABR_DIAGNOSTIC_INFO *)ev_handler_pld->mem_obj.ptr);
    }
}

/****************************************************************************
*
*  Function Name : AbrEvSetSpeed
*  Description   : Handles SHIM_IP_EVENT_TYPE_SET_SPEED
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvSetSpeed(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    SHIM_IP_NW_PB_SET_SPEED *payload = (SHIM_IP_NW_PB_SET_SPEED *)ev_handler_pld->mem_obj.ptr;

    if(NULL != payload)
    {
        NWPBSpeedStatusHandler(ev_handler_pld->xconn, payload->speed, payload->set_speed_status);
    }
}

/****************************************************************************
*
*  Function Name : AbrEvSetPosition
*  Description   : Handles SHIM_IP_EVENT_TYPE_SET_POSITION
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvSetPosition(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    SHIM_IP_NW_PB_POSITION  *payload = ev_handler_pld->mem_obj.ptr;

    if(NULL != payload)
    {
        NWPBPositionStatusHandler(ev_handler_pld->xconn, (LONG)(payload->position), SHIM_SET_POSITION, (int)(payload->position_status));
    }
}

/****************************************************************************
*
*  Function Name : AbrEvGetPosition
*  Description   : Handles SHIM_IP_EVENT_TYPE_GET_POSITION
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvGetPosition(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    AbrEvSetPosition(ev_handler_pld);
}

/****************************************************************************
*
*  Function Name : AbrEvTypeDuration
*  Description   : Handles SHIM_IP_EVENT_TYPE_DURATION
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvTypeDuration(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;
    SHIM_IP_NW_DURATION   *payload = ev_handler_pld->mem_obj.ptr;;
    if(payload != NULL)
    {
         NWPBDurationStatusHandler(ev_handler_pld->xconn,payload->duration,(int)(payload->duration_status));
    }
    /* Do nothing */
}

/****************************************************************************
*
*  Function Name : AbrEvPlayError
*  Description   : Handles SHIM_IP_EVENT_TYPE_PLAY_ERROR
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvPlayError(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;
    /* Do nothing */
}

/****************************************************************************
*
*  Function Name : AbrEvTypeDisconnected
*  Description   : Handles SHIM_IP_EVENT_TYPE_DISCONNECTED
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvTypeDisconnected(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;
    /* Do nothing */
}

/****************************************************************************
*
*  Function Name : AbrEvTypeLast
*  Description   : Handles SHIM_IP_EVENT_TYPE_LAST
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
static void AbrEvTypeLast(SVM_PL_ABR_EV_HANDLER *ev_handler_pld)
{
    ev_handler_pld = ev_handler_pld;
    /* Do nothing */
}

/****************************************************************************
*
*  Function Name : ActionSvmNwfPbkEventHandlerAbrVod
*  Description   : Handle ABR vod stream status events from SHIM
*  Parameters    : [In] SVM_PL_ABR_EV_HANDLER *ev_handler_pld
*  Returns       : none
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
STATUS ActionSvmNwfPbkEventHandlerAbrVod(void *payload)
{
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;
    SVM_PL_ABR_EV_HANDLER *ev_handler_pld = (SVM_PL_ABR_EV_HANDLER *)payload;

    memset((void *)&nw_plb_frontend_status, 0, sizeof(nw_plb_frontend_status));

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSvmNwfPbkEventHandlerAbrVod",
                       "event = %d", ev_handler_pld->event));

    AbrVodEventHandler(ev_handler_pld);

    ReleaseMemory(&(ev_handler_pld->mem_obj));

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerAbr
 *  Description   : handle the event coming from SHIM in SVM context
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerAbr(void *in_pload)
{
    SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload = NULL;
    SHIM_IP_EVENT_DATA          *shim_error_payload = NULL;
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;

    (void)memset(&nw_plb_frontend_status,0,sizeof(nw_plb_frontend_status));
    ev_handler_payload = (SVM_PL_PLAYER_EVENT_HANDLER*)in_pload;

    if(ev_handler_payload != NULL)
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ActionSvmNwfPbkEventHandlerAbr",
                               "event = %d",
                               ev_handler_payload->event));

        switch((SHIM_IP_EVENT_TYPE)ev_handler_payload->event)
        {
            case SHIM_IP_VOD_EV_BOF:
            {
                NWPBEdgeStatusHandler(ev_handler_payload->xconnection,XEOF_POSITION_BEGIN);
            }
            break;

            case SHIM_IP_VOD_EV_EOF:
            {
                NWPBEdgeStatusHandler(ev_handler_payload->xconnection,XEOF_POSITION_END);
            }
            break;

            case SHIM_IP_ITEM_EVENT_ABR_POSITION_EXPIRED:
            {
                NWPBEdgeStatusHandler(ev_handler_payload->xconnection,XEOF_POSITION_SERVER_BUFFER_DEPTH_EXPIRED);
            }
            break;

            case SHIM_IP_EVENT_TYPE_SET_SPEED:
            {
                SHIM_IP_NW_PB_SET_SPEED *payload = NULL;
                if (ev_handler_payload->pl_tag != NULL)
                {
                    (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                }

                if(payload != NULL)
                {
                    NWPBSpeedStatusHandler(ev_handler_payload->xconnection,payload->speed,payload->set_speed_status);
                }
            }
            break;

            case SHIM_IP_EVENT_TYPE_SET_POSITION:
            {
                SHIM_IP_NW_PB_POSITION  *payload = NULL;
                if (ev_handler_payload->pl_tag != NULL)
                {
                    (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                }

                if(payload != NULL)
                {
                    NWPBPositionStatusHandler(ev_handler_payload->xconnection,(LONG)(payload->position),SHIM_SET_POSITION,(int)(payload->position_status));
                }
            }
            break;

            case SHIM_IP_EVENT_TYPE_GET_POSITION:
            {
                SHIM_IP_NW_PB_POSITION  *payload = NULL;
                if (ev_handler_payload->pl_tag != NULL)
                {
                    (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&payload);
                }

                if(payload != NULL)
                {
                    NWPBPositionStatusHandler(ev_handler_payload->xconnection,(LONG)(payload->position),SHIM_GET_POSITION,(int)(payload->position_status));
                }
            }
            break;

            case SHIM_IP_EVENT_LOCKED:
            {
                (void)NwfPlbkFrontendLocked(ev_handler_payload->xconnection);
            }
            break;

             /*ULive01124547 CLONE of 1001589:[porting to main] Shows No signal OSD of IP service
                    for the satellite service but the subtitles are displ ...*/
            case SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE:
                /*@@ 19th dec 2011. Mediastreamer after giving service failure, continues to
                     decoding already downloaded content. In mean time also tries to download in background.
                    If download is still unsuccessfull it raises unlocked.
                    Do we need to store this value so that when we get unlocked we propogate the same??*/
            break;

            case SHIM_IP_EVENT_ABR_POINTER_FILE_ACQUISITION_FAILURE:
            {
                CORE_CONNECTION *pcc = NULL;

                /* ULive01283450: [Viasat ott] After removing ethernet during live viewing , video
                   blanks and recovers before showing no signal osd. */

                /*This also needs to be treated like  SHIM_IP_EVENT_STREAMING_SERVICE_FAILURE
                but , this error can come at first tune and core cannot ignore it. so check nwf producer state */

                if((OK == XCGetCoreConnection(ev_handler_payload->xconnection, &pcc))&&
                   (NULL != pcc->pprod)&&
                   (NW_FILE_RUNNING == ((XC_NWFILE_PRODUCER *) pcc->pprod)->nwfile_state))
                {
                    break;
                }
                /* else- fallthrough */
            }

            case SHIM_IP_EVENT_UNLOCKED: /* lint-fallthrough */
            {
                if (ev_handler_payload->pl_tag != NULL)
                {
                    (void)CMIMemoryLock(ev_handler_payload->pl_tag, (void**)&shim_error_payload);
                }
                if(NULL != shim_error_payload)
                {
                    nw_plb_frontend_status.nw_plb_status = (ULONG)shim_error_payload->shim_ms_status;
                    nw_plb_frontend_status.xconnection=ev_handler_payload->xconnection;
                }

                (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
            }
            break;

            /*Used for diagnostics perspective*/
            case SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC:
            {
                NwfPlbUpdateDiagnosticsValFromGernal();
            }
            break;

            default:
                break;
        }


        if(ev_handler_payload->pl_tag != NULL)
        {
            (void)CMIMemoryUnlock(ev_handler_payload->pl_tag);
            (void)CMIMemoryRelease(&(ev_handler_payload->pl_tag));
        }

    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           " ActionSvmNwfPbkEventHandlerAbr", "Payload is NULL!!!"));
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerIPMulticast
 *  Description   : handle the event coming from SHIM in SVM context
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerIPMulticast(void *in_pload)
{
    SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload = NULL;
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;



    (void)memset(&nw_plb_frontend_status,0,sizeof(nw_plb_frontend_status));
    ev_handler_payload = (SVM_PL_PLAYER_EVENT_HANDLER*)in_pload;

    if(ev_handler_payload != NULL)
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                               INS_FILE_LINE,
                               "ActionSvmNwfPbkEventHandlerIPMulticast",
                               "event = %d",
                               ev_handler_payload->event));

        switch((SHIM_IP_EVENT_TYPE)ev_handler_payload->event)
        {

            /* GET - IP  CQ1134276, for IPTV instead of SHIM_IP_EVENT_LOCKED we get
                            SHIM_IP_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE */
            case SHIM_IP_ITEM_EVENT_INITIAL_BUFFERING_COMPLETE:
            {
                (void)NwfPlbkFrontendLocked(ev_handler_payload->xconnection);

            }
            break;


            case SHIM_IP_ITEM_EVENT_UNDERFLOW:
            {
                nw_plb_frontend_status.xconnection = ev_handler_payload->xconnection;
                nw_plb_frontend_status.nw_plb_status = (ULONG)SHIM_MS_STATUS_NETWORK_IP_ERR_NO_DATA;
                NwPlbFrontEndUnderflow(&nw_plb_frontend_status);
            }
            break;

            /*NwfPlbkFrontEndNotLocked is called temporarily. This error should be handled properly by destroying the socket and creating new one*/
            case SHIM_IP_EVENT_TYPE_CONNECTION_ERROR:
            {
                nw_plb_frontend_status.xconnection = ev_handler_payload->xconnection;
                nw_plb_frontend_status.nw_plb_status = (ULONG)SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR;
                (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
            }
            break;

            /* GET - IP  CQ1134276, When ethernet cable is disconnected in case of IPTV*/
            case SVM_IP_DISCONNECTED:
            {
                nw_plb_frontend_status.xconnection=ev_handler_payload->xconnection;
                nw_plb_frontend_status.nw_plb_status = (ULONG)SHIM_MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN;
                (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
            }
            break;

            default:
                break;
        }


        if(ev_handler_payload->pl_tag != NULL)
        {
            (void)CMIMemoryUnlock(ev_handler_payload->pl_tag);
            (void)CMIMemoryRelease(&(ev_handler_payload->pl_tag));
        }

    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           " ActionSvmNwfPbkEventHandlerIPMulticast", "Payload is NULL!!!"));
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerIPUnicast
 *  Description   : handle the event coming from SHIM in SVM context
 *  Parameters    : void *in_pload
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerIPUnicast(void *in_pload)
{
    SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload = NULL;
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;

    (void)memset(&nw_plb_frontend_status,0,sizeof(nw_plb_frontend_status));
    ev_handler_payload = (SVM_PL_PLAYER_EVENT_HANDLER*)in_pload;

    if(ev_handler_payload != NULL)
    {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                   INS_FILE_LINE,
                                   "ActionSvmNwfPbkEventHandlerIPUnicast",
                                   "event = %d",
                                   ev_handler_payload->event));

            switch((SHIM_IP_EVENT_TYPE)ev_handler_payload->event)
            {

                case SHIM_IP_EVENT_LOCKED:
                {
                    (void)NwfPlbkFrontendLocked(ev_handler_payload->xconnection);

                }
                break;


                case SHIM_IP_ITEM_EVENT_UNDERFLOW:
                {
                    nw_plb_frontend_status.xconnection=ev_handler_payload->xconnection;
                    NwPlbFrontEndUnderflow(&nw_plb_frontend_status);
                }
                break;

                case SHIM_IP_VOD_EV_TIMEOUT:
                default:
                   break;
            }


            if(ev_handler_payload->pl_tag != NULL)
            {
                (void)CMIMemoryUnlock(ev_handler_payload->pl_tag);
                (void)CMIMemoryRelease(&(ev_handler_payload->pl_tag));
            }

    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           " ActionSvmNwfPbkEventHandlerIPUnicast", "Payload is NULL!!!"));
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBGetPosition
 *  Description   : Gets the current playback position from the Drivers
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBGetPosition(void *in_pload)
{
    SVM_PL_NW_PB_GET_POSITION *pl = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_NWFILE_PRODUCER *prod = NULL;
    STATUS ret_status = OK;

    /*lint -e717*/
    do
    {
        pl = (SVM_PL_NW_PB_GET_POSITION*)in_pload;

        if((ret_status = XCGetCoreConnection(pl->xconnection, &pcc)) != OK)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBGetPosition",
                              "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_NWFILE_PRODUCER *)pcc->pprod))
        {
            ret_status = NOT_OK;
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBGetPosition",
                              "ERROR! Invalid Parameter"));
            break;
        }

        ret_status = HDIGetPlayPositionXt(prod->nwfile_play_tag,pl->position_in_milliseconds);

        if(ASYNCHRONOUS == ret_status)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBGetPosition",
                             "position will be notified asynchronously for xconn %d", pcc->xconnection));
            break;
        }
        else if(OK == ret_status)
        {
            /* In case of sync call pl->position_in_milliseconds will contain the value
               and this value will go in sync payload. */

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBGetPosition",
                             "position will be notified synchronously for xconn %d", pcc->xconnection));
            break;
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "ActionSVMNWPBGetPosition",
                              "HDIGetPlayPositionXt failed!!!"));
            break;
        }


    }while(FALSE);
    /*lint +e717*/

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBGetPosition",
                      "position = %d", *(pl->position_in_milliseconds)));

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBGetPositionEx
 *  Description   : Gets the current position from required offset type
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBGetPositionEx(void *in_pload)
{
    STATUS ret_status = OK;
#ifdef CDI
    SVM_PL_NW_PB_GET_POSITION_EX *pl = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_NWFILE_PRODUCER *prod = NULL;
    OFFSET_TYPE offset_type;

    /*lint -e717*/
    do
    {
        pl = (SVM_PL_NW_PB_GET_POSITION_EX*)in_pload;

        if((ret_status = XCGetCoreConnection(pl->xconnection, &pcc)) != OK)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBGetPositionEx",
                              "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_NWFILE_PRODUCER *)pcc->pprod))
        {
            ret_status = NOT_OK;
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBGetPositionEx",
                              "ERROR! Invalid Parameter"));
            break;
        }

        switch(pl->offset)
        {
            case XPOSITION_OFFSET_CURRENT:
                offset_type = FILE_CURRENT;
                break;
            case XPOSITION_OFFSET_END:
                offset_type = FILE_END;
                break;
            case XPOSITION_OFFSET_START:
            default:
                offset_type = FILE_START;
                break;
        }
        ret_status = HDISHIM_GetPlayPosition(prod->nwfile_play_tag,offset_type,pl->position_in_milliseconds);

        if(OK == ret_status)
        {
            /* In case of sync call pl->position_in_milliseconds will contain the value
               and this value will go in sync payload. */

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBGetPositionEx",
                             "position will be notified synchronously for xconn %d", pcc->xconnection));
            break;
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              "ActionSVMNWPBGetPositionEx",
                              "HDISHIM_GetPlayPosition failed!!!"));
            break;
        }


    }while(FALSE);
    /*lint +e717*/

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBGetPosition",
                      "position = %ld", *(pl->position_in_milliseconds)));
#endif /*CDI*/
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBSetPosition
 *  Description   : Gets the current playback position from the Drivers
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBSetPosition(void *in_pload)
{
    SVM_PL_NW_PB_SET_POSITION   *pl = NULL;
    CORE_CONNECTION             *pcc = NULL;
    XC_NWFILE_PRODUCER          *prod = NULL;
    STATUS                      ret_status = OK;
    OFFSET_TYPE                 offset_type;
    ULONG                       present_position = 0;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    /*lint -e717*/
    do
    {
        pl = (SVM_PL_NW_PB_SET_POSITION*)in_pload;

        if((ret_status = XCGetCoreConnection(pl->xconnection, &pcc)) != OK)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBSetPosition",
                              "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_NWFILE_PRODUCER *)pcc->pprod))
        {
            ret_status = NOT_OK;
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBSetPosition",
                              "ERROR! Invalid Parameter"));
            break;
        }

        prod->set_pos_request_tag = pl->request_tag;

        /* Map XT-T048 into HDI4 values */
        switch(pl->offset)
        {
            case XPOSITION_OFFSET_CURRENT:
                offset_type = FILE_CURRENT;
                break;
            case XPOSITION_OFFSET_END:
                offset_type = FILE_END;
                break;
            case XPOSITION_OFFSET_START:
            default:
                offset_type = FILE_START;
                break;

        }

        /* ULive01266591: [LIVE]- Complete loss of EBU subtitles and sometimes previous subtitle
           canvas is displayed during network shift playback */
        SuspendSubtitles();
        SuspendTeletext();
        ret_status = HDISetPlayPositionXt(prod->nwfile_play_tag,
                                          offset_type,
                                          pl->position_in_milliseconds);

        /* ULive01266591: [LIVE]- Complete loss of EBU subtitles and sometimes previous subtitle
           canvas is displayed during network shift playback */
        ResumeSubtitles();
        ResumeTeletext();

        if(ASYNCHRONOUS == ret_status)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBSetPosition",
                             "position will be notified asynchronously for xconn %d", pcc->xconnection));

            break;
        }
        else
        {
            if(pcc->conn_type != XCONNTYPE_NETWORK_FILE_PLAYBACK)
            {
                if(HDIGetPlayPositionXt(prod->nwfile_play_tag,
                                        &(present_position)) != OK)
                {
                    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                      INS_FILE_LINE,
                                      "ActionSVMNWPBSetPosition",
                                      "HDIGetPlayPositionXt failed!!!"));
                    break;
                }
            }
            else
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                                  INS_FILE_LINE,
                                  "ActionSVMNWPBSetPosition",
                                  "Not Calling HDIGetPlayPositionXt for XCONNTYPE_NETWORK_FILE_PLAYBACK type!!!"));
                break;
            }

#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_position))
                {
                    if(pcc->client_list.hndlr_list[client_index].tag == CLIENT_HTTP_PLAYER)
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_position)
                             (pcc->xconnection, pl->position_in_milliseconds,(XULONG)ret_status);
                    }
                    else
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_position)
                             (pcc->xconnection, pl->position_in_milliseconds,(XULONG)prod->set_pos_request_tag);
                    }
                }

            }
#else
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_position))
            {
                if(pcc->notification_functions.tag == CLIENT_HTTP_PLAYER)
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_position)
                           (pcc->xconnection, pl->position_in_milliseconds,(XULONG)ret_status);
                }
                else
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_position)
                           (pcc->xconnection, pl->position_in_milliseconds,(XULONG)prod->set_pos_request_tag);
                }
            }
#endif
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBSetPosition",
                             "Notify position to App for xconn %d", pcc->xconnection));
        }

    }while(FALSE);
    /*lint +e717*/

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBGetSpeed
 *  Description   : Gets the speed for playback
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBGetSpeed(void *in_pload)
{
    SVM_PL_NW_PB_GET_SPEED *pl = NULL;
    STATUS ret_status = OK;

    if(in_pload == NULL)
    {
        ret_status = NOT_OK;

        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL,
                          INS_FILE_LINE,
                          " ActionSVMNWPBGetSpeed",
                          "in_pload is NULL"));
    }
    else
    {
        pl = (SVM_PL_NW_PB_GET_SPEED*)in_pload;

        if((ret_status = NwPlbGetFileSpeed(pl->xconnection, pl->speed_num)) != OK)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL,
                              INS_FILE_LINE,
                              " ActionSVMNWPBGetSpeed",
                              "NwPlbGetFileSpeed failed!!!"));

        }
    }
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : ActionSVMNWPBSetSpeed
 *  Description   : Sets the speed for Network playback
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ActionSVMNWPBSetSpeed(void *in_pload)
{
    SVM_PL_NW_PB_SET_SPEED *pl = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_NWFILE_PRODUCER *prod = NULL;
    STATUS ret_status = OK;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
    /*lint -e717*/
    do
    {
        pl = (SVM_PL_NW_PB_SET_SPEED*)in_pload;

        if((ret_status = XCGetCoreConnection(pl->xconnection, &pcc)) != OK)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBSetSpeed",
                              "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_NWFILE_PRODUCER *)pcc->pprod))
        {
            ret_status = NOT_OK;
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                              INS_FILE_LINE,
                              " ActionSVMNWPBSetSpeed",
                              "ERROR! Invalid Parameter"));
            break;
        }

        prod->requested_speed = pl->requested_speed_num;
        prod->set_speed_request_tag = pl->request_tag;

        /* CQ960162: Supply requested speed value in units of X000 (X: 1,2,..)*/
        ret_status = HDISetPlaySpeedXt(prod->nwfile_play_tag, prod->requested_speed);

        if(ASYNCHRONOUS == ret_status)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBSetSpeed",
                             "Speed will be notified asynchronously for xconn %d", pcc->xconnection));

            break;
        }
        else
        {
            if(OK == ret_status)
            {
                /* CQ960162: Apply Subtitle Control Operations */
                NwPlbUpdateSubtitleDisplay(prod->present_speed, prod->requested_speed);

                prod->present_speed = prod->requested_speed;
            }

#ifdef ENABLE_MHC_SUPPORT
            for(client_index = 0; client_index < pcc->client_list.num_clients; client_index++)
            {
                 if(NULL != (pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_speed))
                 {
                    if(pcc->client_list.hndlr_list[client_index].tag == CLIENT_HTTP_PLAYER)
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_speed)
                              (pcc->xconnection, prod->present_speed,(XULONG)ret_status);
                    }
                    else
                    {
                        (void)(*pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_speed)
                              (pcc->xconnection, prod->present_speed,(XULONG)prod->set_speed_request_tag);
                    }
                 }
            }
#else
            if(NULL != (pcc->notification_functions.xconn_notify_handler.xconn_notify_speed))
            {
                if(pcc->notification_functions.tag == CLIENT_HTTP_PLAYER)
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_speed)
                           (pcc->xconnection, prod->present_speed,(XULONG)ret_status);
                }
                else
                {
                    (void)(*pcc->notification_functions.xconn_notify_handler.xconn_notify_speed)
                           (pcc->xconnection, prod->present_speed,(XULONG)prod->set_speed_request_tag);
                }

            }
#endif
            NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMNWPBSetSpeed",
                             "Notify speed to App for xconn %d", pcc->xconnection));

        }

    }while(FALSE);
    /*lint +e717*/

    return ret_status;
}

STATUS NwPlbGetFileDuration(XCONNECTION xconnection)
{
    CORE_CONNECTION *pcc = NULL;
    XC_NWFILE_PRODUCER *prod = NULL;
    STATUS ret_status;

    /*lint -e717*/
    do
    {
        if((ret_status = XCGetCoreConnection(xconnection, &pcc)) != OK)
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              " NwPlbGetFileDuration",
                              "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_NWFILE_PRODUCER *)pcc->pprod))
        {
            ret_status = NOT_OK;
            NWF_STREAMING_MSG((CORE_SEVERITY_WARNING,
                              INS_FILE_LINE,
                              " NwPlbGetFileDuration",
                              "ERROR! Invalid Parameter"));
            break;
        }

        ret_status = (STATUS)HDISHIMGetDurationXt(prod->nwfile_play_tag);

    }while(FALSE);
    /*lint +e717*/

    NWF_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NwPlbGetFileDuration",
                      "ret_status = %d", ret_status));

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : NwPlbGetFileSpeed
 *  Description   : Returns network file playback speed for given xconnection.
 *
 *  Parameters    : IN:  xconnection
 *                  OUT: *speed
 *  Changes       : None
 *  Returns       : OK:
 *                  NOT_OK: no playback_file for given xconnection
 *
 ******************************************************************************/
STATUS NwPlbGetFileSpeed(XCONNECTION xconnection, LONG *speed_num)
{
    STATUS status = NOT_OK;
    CORE_CONNECTION *pccon;
    XC_NWFILE_PRODUCER *pfp;

    if (XCGetCoreConnection(xconnection, &pccon) == OK)
    {
       pfp = (XC_NWFILE_PRODUCER *)pccon->pprod;
       *speed_num = pfp->present_speed;
       /* *speed_den = pfp->speed_den;*/
       status = OK;
    }

    return(status);
}

/****************************************************************************
*
*  Function Name : NwfPlbkServmonCallback_StreamFromVerticalDevice
*  Description   : A callback function called in SHIM context
*  Parameters    : [IN] XCONNECTION xconnection
*                  [IN] SHIM_IP_EVENT_TYPE event
*                  [IN] void *payload
*                  [IN] UBYTE payload_size
*  Changes       : None
*  Returns       : None
*
*****************************************************************************/
void NwfPlbkServmonCallback_StreamFromVerticalDevice(XCONNECTION xconnection,
                                   SHIM_IP_EVENT_TYPE event,
                                   void *payload,
                                   UBYTE payload_size)
{
    STATUS status = NOT_OK;
    SVM_PL_PLAYER_EVENT_HANDLER ev_handler_payload;
    void *pl_ptr = NULL;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                             INS_FILE_LINE,
                             "NwfPlbkServmonCallback_StreamFromVerticalDevice()",
                             " event = %d",
                             event));

    memset((void*)&ev_handler_payload, 0, sizeof(ev_handler_payload));
    ev_handler_payload.xconnection = xconnection;
    ev_handler_payload.event = (ULONG)event;
    ev_handler_payload.pl_tag = NULL;

    if((NULL != payload) && (0 != payload_size))
    {
        status = CMIMemoryRequest(&(ev_handler_payload.pl_tag), NO_DISCARD, payload_size);
        if(OK == status)
        {
            if((status = CMIMemoryLock(ev_handler_payload.pl_tag, (void **)&pl_ptr)) == OK)
            {
                (void)memcpy((void *)pl_ptr, (void *)payload, payload_size);
                NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_StreamFromVerticalDevice", "shim_ms_status = %d ",((SHIM_IP_EVENT_DATA *)payload)->shim_ms_status));
                (void)CMIMemoryUnlock(ev_handler_payload.pl_tag);
            }
            else
            {
                NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_StreamFromVerticalDevice", "CMIMemoryLock Failed!!!! "));
                (void)CMIMemoryRelease(&(ev_handler_payload.pl_tag));
            }
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_StreamFromVerticalDevice", "CMIMemoryRequest Failed!!!! "));
        }
    }
    else
    {
        ev_handler_payload.pl_tag = NULL;
    }
    if(OK != OSQEasyPost(&ev_handler_payload,
                        sizeof(ev_handler_payload),
                        SVM_EV_QUEUE,
                        OSGetTaskID(),
                        SVM_TASK,
                        SVM_EV_NW_PB_EVENT_HANDLER_STREAM_FROM_VERTICAL_DEVICE))
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "NwfPlbkServmonCallback_StreamFromVerticalDevice",
                        "OSQEasyPost Failed!!!! with status = %d ",status));

            if(NULL != ev_handler_payload.pl_tag)
            {
                (void)CMIMemoryRelease(&(ev_handler_payload.pl_tag));
            }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                                    "NwfPlbkServmonCallback_StreamFromVerticalDevice",
                                    "SVM_EV_NW_PB_EVENT_HANDLER_STREAM_FROM_VERTICAL_DEVICE is posted to SVM task"));
    }
    return;
}

/****************************************************************************
*
*  Function Name : NwfPlbkServmonCallback_AbrVod
*  Description   : A callback function called in SHIM context
*  Parameters    : [IN] XCONNECTION xconnection
*                  [IN] SHIM_IP_EVENT_TYPE event
*                  [IN] void *payload
*                  [IN] UBYTE payload_size
*  Changes       : None
*  Returns       : None
*
*****************************************************************************/
/* ULive01170731-OTT VOD development in CORE */
void NwfPlbkServmonCallback_AbrVod(XCONNECTION xconnection,
                                   SHIM_IP_EVENT_TYPE event,
                                   void *payload,
                                   UBYTE payload_size)
{
    STATUS status = NOT_OK;
    SVM_PL_ABR_EV_HANDLER pld;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;

    memset((void*)&pld, 0, sizeof(pld));
    pld.xconn = xconnection;
    pld.event = (ULONG)event;

    status = XCGetNwProducerSubTypeByXconn(xconnection,&nw_prod_sub_type);

    if((OK == status) && (NULL != payload) && (0 != payload_size))
    {
        pld.mem_obj.size = payload_size;
        status = RequestMemory(&(pld.mem_obj));

        if(OK == status)
        {
            MemoryCopyToMemoryObject(&(pld.mem_obj), payload, payload_size);
        }
    }

    if(OK == status)
    {
        if(OK != OSQEasyPost(&pld,
                             sizeof(pld),
                             SVM_EV_QUEUE,
                             OSGetTaskID(),
                             SVM_TASK,
                             SVM_EV_NW_PB_EVENT_HANDLER_ABR_VOD))
        {
            ReleaseMemory(&(pld.mem_obj));
        }
    }

    return;
}

/*******************************************************************************
 *
 *  Function Name : AbrNwPlbSetPosition
 *  Description   : Set play position
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] LONG playback_position
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
STATUS AbrNwPlbSetPosition(XCONNECTION xconnection, LONG playback_position)
{
    SVM_PL_NW_PB_SET_POSITION position = {0};
    STATUS status = NOT_OK;

    position.position_in_milliseconds = playback_position;
    position.xconnection = xconnection;
    position.offset = XPOSITION_OFFSET_START;
    position.request_tag = 0;
    status = ActionSVMNWPBSetPosition(&position);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_abr
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void NwfPlbkServmonCallback_Abr(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             UBYTE payload_size)
{
    STATUS status = OK;
    SVM_PL_PLAYER_EVENT_HANDLER ev_handler_payload;
    void *pl_ptr = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "NwfPlbkServmonCallback_Abr()",
                       " event = %d",
                       event));

    ev_handler_payload.xconnection = xconnection;
    ev_handler_payload.event = (ULONG)event;
    ev_handler_payload.pl_tag = NULL;

    if(OK != XCGetNwProducerSubTypeByXconn(xconnection,&nw_prod_sub_type))
    {
         NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "NwfPlbkServmonCallback_Abr()",
                       "invalid subtype"));
        return;
    }

    /*TODO - this function is having multiple returns, need to remove them*/
    if(SHIM_IP_ITEM_EVENT_ABR_DIAGNOSTIC == event)
    {
        NWF_DIAG_MSG((CORE_SEVERITY_ENTRY,
                      INS_FILE_LINE,
                      "NwfPlbkServmonCallback()",
                      "Diagnotics message .."));

        UpdateNwfDiagnostics_Parameter(xconnection, payload);

        return;
    }
    if((payload != NULL) && (payload_size != 0))
    {
        status = CMIMemoryRequest(&(ev_handler_payload.pl_tag), NO_DISCARD, payload_size);
        if(OK == status)
        {
            if((status = CMIMemoryLock(ev_handler_payload.pl_tag, (void **)&pl_ptr)) == OK)
            {
                (void)memcpy((void *)pl_ptr, (void *)payload, payload_size);
                NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_Abr", "shim_ms_status = %d ",((SHIM_IP_EVENT_DATA *)payload)->shim_ms_status));
                (void)CMIMemoryUnlock(ev_handler_payload.pl_tag);
            }
            else
            {
                 NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_Abr", "CMIMemoryLock Failed!!!! "));
                 (void)CMIMemoryRelease(&(ev_handler_payload.pl_tag));
            }
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_Abr", "CMIMemoryRequest Failed!!!! "));
        }
    }
    else
    {
        ev_handler_payload.pl_tag = NULL;
    }

    /* Send event to SVM task for further processing */

    if(OK == status)
    {
        if (( status = OSQEasyPost(&ev_handler_payload,
                    sizeof(ev_handler_payload),
                    SVM_EV_QUEUE,
                    OSGetTaskID(),
                    SVM_TASK,
                    SVM_EV_NW_PB_EVENT_HANDLER_ABR)) != OK )
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "NwfPlbkServmonCallback_Abr",
                               "OSQEasyPost Failed!!!! with status = %d ",status));

            if(NULL != ev_handler_payload.pl_tag)
            {

                (void)CMIMemoryRelease(&(ev_handler_payload.pl_tag));
            }
        }
        else
        {

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "NwfPlbkServmonCallback_Abr",
                    "SVM_EV_NW_PB_EVENT_HANDLER_ABR is posted to SVM task"));
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "NwfPlbkServmonCallback_Abr",
                           "OSQEasyPost Failed!!!! with status = %d ",status));

    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_Generic
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                  [IN] SHIM_IP_EVENT_TYPE event
 *                  [IN] void *payload
 *                  [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void NwfPlbkServmonCallback_Generic(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             size_t payload_size)
{
    STATUS status = OK;
    SVM_PL_PLAYER_EVENT_HANDLER ev_handler_payload;
    void *pl_ptr = NULL;
    NWF_PLAYBACK_TYPE nw_prod_sub_type;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "NwfPlbkServmonCallback_Generic()",
                       " event = %d",
                       event));

    ev_handler_payload.xconnection = xconnection;
    ev_handler_payload.event = (ULONG)event;
    ev_handler_payload.pl_tag = NULL;

    if(OK != XCGetNwProducerSubTypeByXconn(xconnection,&nw_prod_sub_type))
    {
         NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "NwfPlbkServmonCallback_Generic()",
                       "invalid subtype"));
        return;
    }

    if((payload != NULL) && (payload_size != 0))
    {
        status = CMIMemoryRequest(&(ev_handler_payload.pl_tag), NO_DISCARD, payload_size);
        if(OK == status)
        {
            if((status = CMIMemoryLock(ev_handler_payload.pl_tag, (void **)&pl_ptr)) == OK)
            {
                (void)memcpy((void *)pl_ptr, (void *)payload, payload_size);
                NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_Generic", "shim_ms_status = %d ",((SHIM_IP_EVENT_DATA *)payload)->shim_ms_status));
                (void)CMIMemoryUnlock(ev_handler_payload.pl_tag);
            }
            else
            {
                 NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_Generic", "CMIMemoryLock Failed!!!! "));
                 (void)CMIMemoryRelease(&(ev_handler_payload.pl_tag));
            }
        }
        else
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "NwfPlbkServmonCallback_Generic", "CMIMemoryRequest Failed!!!! "));
        }
    }
    else
    {
        ev_handler_payload.pl_tag = NULL;
    }

    /* Send event to SVM task for further processing */

    if(OK == status)
    {
        if (( status = OSQEasyPost(&ev_handler_payload,
                    sizeof(ev_handler_payload),
                    SVM_EV_QUEUE,
                    OSGetTaskID(),
                    SVM_TASK,
                    SVM_EV_NW_PB_EVENT_HANDLER_GENERIC)) != OK )
        {
            NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "NwfPlbkServmonCallback_Generic",
                               "OSQEasyPost Failed!!!! with status = %d ",status));

            if(NULL != ev_handler_payload.pl_tag)
            {

                (void)CMIMemoryRelease(&(ev_handler_payload.pl_tag));
            }
        }
        else
        {

            NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "NwfPlbkServmonCallback_Generic",
                    "SVM_EV_NW_PB_EVENT_HANDLER_GENERIC is posted to SVM task"));
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                           "NwfPlbkServmonCallback_Generic",
                           "OSQEasyPost Failed!!!! with status = %d ",status));

    }
    return;
}

/*******************************************************************************
 *
 *  Function Name : AllocatePayloadMemory
 *  Description   : Allocates memory for Payload
 *
 *  Parameters    : SVM_PL_PLAYER_EVENT_HANDLER: pointer to event_payload
 *                        UBYTE : Payload size
 *
 *  Changes       : None
 *  Returns        : Pointer to allocated memory
 *
 ******************************************************************************/
static void* AllocatePayloadMemory(SVM_PL_PLAYER_EVENT_HANDLER *event_payload, UBYTE payload_size)
{
    STATUS ret_status = NOT_OK;
    void *alloc_ptr = NULL;
    ret_status = CMIMemoryRequest(&(event_payload->pl_tag), NO_DISCARD, payload_size);

    if(ret_status == OK)
    {
        ret_status = CMIMemoryLock(event_payload->pl_tag, (void **)&alloc_ptr);

        if(ret_status != OK)
        {
            alloc_ptr = NULL;
            (void)CMIMemoryRelease(&(event_payload->pl_tag));
        }
    }

    return alloc_ptr;

}

/*******************************************************************************
 *
 *  Function Name : PreparePayload
 *  Description     : Unlocks the memory
 *
 *  Parameters    : SVM_PL_PLAYER_EVENT_HANDLER: pointer to event_payload
 *
 *
 *  Changes       : None
 *  Returns        : None
 *
 ******************************************************************************/
static void PreparePayload(SVM_PL_PLAYER_EVENT_HANDLER *event_payload)
{
    (void)CMIMemoryUnlock(event_payload->pl_tag);
}

/*******************************************************************************
 *
 *  Function Name : CopySHIMpayload
 *  Description      : Copies the payload returned by SHIM to a new allocated payload
 *
 *  Parameters    : void * : payload
 *                         UBYTE: payload size
 *                        SVM_PL_PLAYER_EVENT_HANDLER: pointer to event_payload to be copied
 *
 *
 *  Changes       : None
 *  Returns        : OK/NOT_OK
 *
 ******************************************************************************/
static STATUS CopySHIMpayload(void *payload, UBYTE payload_size, SVM_PL_PLAYER_EVENT_HANDLER *event_payload)
{
    STATUS ret_status = OK;
    void* pl_ptr = NULL;

    event_payload->pl_tag = NULL;

    if(ISValidPayload(payload,payload_size))
    {
        pl_ptr = AllocatePayloadMemory(event_payload, payload_size);

        if(pl_ptr != NULL)
        {
            memcpy(pl_ptr,payload,payload_size);
            PreparePayload(event_payload);
            ret_status = OK;
        }
        else
        {
            ret_status = NOT_OK;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : ISValidPayload
 *  Description      : Checks the validity of payload
 *
 *  Parameters    : void * : payload
 *                         UBYTE: payload size
 *
 *  Changes       : None
 *  Returns        : OK/NOT_OK
 *
 ******************************************************************************/
static BOOLEAN ISValidPayload(void* payload, UBYTE payload_size)
{
    BOOLEAN ret_val = FALSE;

    if((payload != NULL) && (payload_size != 0))
        ret_val = TRUE;

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : IsValidNetworkPlayackType
 *  Description      : Checks whether producer of Xconnection is of type Network file playback
 *
 *  Parameters    : XCONNECTION : xconnection
 *
 *  Changes       : None
 *  Returns        : TRUE/FALSE
 *
 ******************************************************************************/
static BOOLEAN IsValidNetworkPlayackType(XCONNECTION xconnection)
{
    NWF_PLAYBACK_TYPE nw_prod_sub_type;
    return ((OK == XCGetNwProducerSubTypeByXconn(xconnection,&nw_prod_sub_type))?TRUE:FALSE);
}

/*******************************************************************************
 *
 *  Function Name : ReleasePayloadMemory
 *  Description      : Releases the memory allocated for event handler payload
 *
 *  Parameters    :  SVM_PL_PLAYER_EVENT_HANDLER: pointer to event_payload to be released
 *
 *
 *  Changes       : None
 *  Returns        : None
 *
 ******************************************************************************/
static void ReleasePayloadMemory(SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload)
{
    if(ev_handler_payload->pl_tag != NULL)
    {
        (void)CMIMemoryRelease(&(ev_handler_payload->pl_tag));
    }
}

/*******************************************************************************
 *
 *  Function Name : DoPostPayload
 *  Description      : Post an event to SVM_TASK
 *
 *  Parameters    :  SVM_PL_PLAYER_EVENT_HANDLER: pointer to event_payload to be posted
 *                          ULONG: event to be posted
 *
 *  Changes       : None
 *  Returns        : None
 *
 ******************************************************************************/
static void DoPostPayload(SVM_PL_PLAYER_EVENT_HANDLER *ev_handler_payload, ULONG event)
{
    STATUS status = OK;


    status = OSQEasyPost(ev_handler_payload,
                        sizeof(SVM_PL_PLAYER_EVENT_HANDLER),
                        SVM_EV_QUEUE,
                        OSGetTaskID(),
                        SVM_TASK,
                        event);

    if(status != OK)
    {


        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                         "DoPostPayload",
                         "OSQEasyPost Failed!!!! posting event %u with status = %d ",
                         event,
                         status));

        ReleasePayloadMemory(ev_handler_payload);
    }
    else
    {
         NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "DoPostPayload",
                        "event %x is posted to SVM task",
                        event));
    }
}

/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_IPMulticast
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                         [IN] SHIM_IP_EVENT_TYPE event
 *                         [IN] void *payload
 *                         [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void NwfPlbkServmonCallback_IPMulticast(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             UBYTE payload_size)
{
    STATUS status = OK;
    SVM_PL_PLAYER_EVENT_HANDLER ev_handler_payload;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "NwfPlbkServmonCallback_IPMulticast()",
                       " event = %d",
                       event));

    ev_handler_payload.xconnection = xconnection;
    ev_handler_payload.event = (ULONG)event;
    ev_handler_payload.pl_tag = NULL;

   if(IsValidNetworkPlayackType(xconnection) == TRUE)
   {
        status = CopySHIMpayload(payload, payload_size, &ev_handler_payload);

        if(status == OK)
        {
            DoPostPayload(&ev_handler_payload, SVM_EV_NW_PB_EVENT_HANDLER_IP_MULTICAST);
        }

   }

}


/*******************************************************************************
 *
 *  Function Name : NwfPlbkServmonCallback_IPUnicast
 *  Description   : A callback function called in SHIM context, should be treated
 *                  as signal lock
 *
 *  Parameters    : [IN] XCONNECTION xconnection
 *                         [IN] SHIM_IP_EVENT_TYPE event
 *                         [IN] void *payload
 *                         [IN] UBYTE payload_size
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/

void NwfPlbkServmonCallback_IPUnicast(XCONNECTION xconnection,
                             SHIM_IP_EVENT_TYPE event,
                             void *payload,
                             UBYTE payload_size)
{

    STATUS status = OK;
    SVM_PL_PLAYER_EVENT_HANDLER ev_handler_payload;

    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY,
                       INS_FILE_LINE,
                       "NwfPlbkServmonCallback_IPUnicast()",
                       " event = %d",
                       event));

    ev_handler_payload.xconnection = xconnection;
    ev_handler_payload.event = (ULONG)event;
    ev_handler_payload.pl_tag = NULL;

    if(IsValidNetworkPlayackType(xconnection) == TRUE)
    {
        status = CopySHIMpayload(payload, payload_size, &ev_handler_payload);

        if(status == OK)
        {
            DoPostPayload(&ev_handler_payload, SVM_EV_NW_PB_EVENT_HANDLER_IP_UNICAST);
        }

    }

}

/****************************************************************************
 *
 *  Function Name : NwPlbGetStateFromSpeed
 *  Description   : This function returns the Playback status parameter from given
 *          playback speed value.
 *  Parameters    : IN :  SHORT plb_speed - 0 - For Pause,  1 - For Play
 *                                         >1 - For Forward, <0 - For Rewind
 *                  OUT: None
 *  Returns       : NW_PLB_STATE_PAUSE or NW_PLB_STATE_PLAY
 *                  or NW_PLB_STATE_TRICK or NW_PLB_STATE_MAX
 *
 ******************************************************************************/
static NW_PLB_SUBTITLE_STATES NwPlbGetStateFromSpeed(LONG plb_speed)
{   /*CQ960162*/

    NW_PLB_SUBTITLE_STATES ret_status = NW_PLB_STATE_MAX;

    if((DRIVER_RESUME_SPEED == plb_speed) || (NW_PB_RESUME_SPEED == plb_speed))
    {/* NW_PLB_PLAY_SPEED */
        ret_status = NW_PLB_STATE_PLAY;
    }
    else if(NW_PB_PAUSE_SPEED == plb_speed)
    {/* NW_PB_PAUSE_SPEED */
        ret_status = NW_PLB_STATE_PAUSE;
    }
    else if( (plb_speed > DRIVER_RESUME_SPEED) || (plb_speed < NW_PB_PAUSE_SPEED) )
    {/* FORWARD or REWIND */
        ret_status = NW_PLB_STATE_TRICK;
    }

    return ret_status;
}

/****************************************************************************
 *
 *  Function Name : NwPlbUpdateSubtitleDisplay
 *  Description   : This function embedds the control logic of Subtitle display.
 *                  This function uses/implements the state table lookup procedures.
 *                  Based on given event and current playback context, it initiates
 *                  the corresponding susbtitle display control functions.
 *                  e.g.:
 *                  Current Context     Given Event     Target function call
 *                  PLAY                Pause           StopSubtitles
 *                  PLAY                Tric(FF/RWND)   SuspendSubtitles
 *                  PAUSE               Play            StartSubtitles
 *                  PAUSE               Tric(FF/RWND)   SuspendSubtitles
 *                  etc...
 *
 *  Parameters    : IN :  Current Playback speed, Requested Playback speed values
 *                  OUT:  None
 *  Returns       : None
 *
 ******************************************************************************/
void NwPlbUpdateSubtitleDisplay(LONG current_plb_speed, LONG requested_plb_speed)
{   /*CQ960162*/

    NW_PLB_SUBTITLE_STATES plb_state1 = NW_PLB_STATE_MAX;
    NW_PLB_SUBTITLE_STATES plb_state2 = NW_PLB_STATE_MAX;
    void (* trick_func_ptr)(void);
    static BOOLEAN b_disable_subtitle = FALSE;

    trick_func_ptr = SuspendSubtitles;

    /* Get Playback status param from the given playback speed value */
    plb_state1 = NwPlbGetStateFromSpeed(current_plb_speed);
    plb_state2 = NwPlbGetStateFromSpeed(requested_plb_speed);

    if((plb_state1 < NW_PLB_STATE_MAX) && (plb_state2 < NW_PLB_STATE_MAX))
    {
        /* Verify whether Subtitle capture operation is suspended or not, from previous call to function */
        if(TRUE == b_disable_subtitle)
        {/* Suspended. So, initiate RESUME operation to restart subtitle capturing and display */
            plb_state1 = NW_PLB_STATE_TRICK ;
        }

        /* Call the susbtitle control function */
        if(NULL != g_subtitle_ctrl_table[plb_state1][plb_state2].func_ptr)
        {
            g_subtitle_ctrl_table[plb_state1][plb_state2].func_ptr();

            /* Verify whether subtitle capture operation is suspended or not */
            if(trick_func_ptr == g_subtitle_ctrl_table[plb_state1][plb_state2].func_ptr)
            {/* Subtitle capture operation is suspended */
                b_disable_subtitle = TRUE;
            }
            else
            {/* Subtitle capture operation is NOT suspended */
                b_disable_subtitle = FALSE;
            }
        }/* Else, case should not be hit */

        /* Just to avoid PC Lint warnings */
        (void) g_subtitle_ctrl_table[plb_state1][plb_state2].current_state;
        (void) g_subtitle_ctrl_table[plb_state1][plb_state2].next_state;
    }
    else
    {
      NWF_STREAMING_MSG((CORE_SEVERITY_WARNING,
                          INS_FILE_LINE,
                          " NwPlbUpdateSubtitleDisplay",
                          "Request for invalid playback state...[Speed:%u - %u]",
                          current_plb_speed, requested_plb_speed));
    }
}
/*******************************************************************************
 *
 *  Function Name : ConvertSHIMErrCodetoStopErrCode
 *  Description   : Converts SHIM Error codes to Xconnection error code.
 *
 *  Parameters    : [IN]SHIM_MS_STATUS shim_status
 *                  [OUT]XCONN_STOP_RESULT *stop_result
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void ConvertSHIMErrCodetoStopErrCode( SHIM_MS_STATUS shim_status,
                                      XCONN_STOP_RESULT *stop_result)
{

#ifdef ENABLE_ABR_LIVE_STREAMING_EX
   switch (shim_status)
   {
      case SHIM_MS_STATUS_OK:
           *stop_result = XCONN_STOP_RESULT_OKAY;
           break;

      case SHIM_MS_STATUS_NETWORK_TIMED_OUT:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_BAD_SYNTAX;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
           *stop_result = XCONN_STOP_RESULT_ERROR_IP_CONNECT_REQ_FAILED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
           *stop_result = XCONN_STOP_RESULT_ERROR_CONTENT_NOT_FOUND ;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
           *stop_result = XCONN_STOP_RESULT_ERROR_INVALID_URL;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_OBJECT_REDIRECTED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_INTERNAL:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_INTERNAL;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
           *stop_result = XCONN_STOP_RESULT_HTTP_SERVER_ERROR;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_NETWORK_DOWN;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
           *stop_result = XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
           *stop_result = XCONN_STOP_RESULT_ERROR_NAME_LOOKUP_FAILED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
           *stop_result = XCONN_STOP_RESULT_ERROR_HTTP_CONTENT_GONE;
           break;


      case SHIM_MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
           *stop_result = XCONN_STOP_RESULT_ERROR_UNSPECIFIED_IP_ERROR;
            break;

      case SHIM_MS_STATUS_NOT_ALLOWED:
      case SHIM_MS_STATUS_OS_ERROR:
      case SHIM_MS_STATUS_UNSUPPORTED_SPEED:
      case SHIM_MS_STATUS_POSITION_OUT_OF_BOUNDS:
      case SHIM_MS_STATUS_SET_SPEED_POSITION_ERROR:
      case SHIM_MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
      case SHIM_MS_STATUS_TRICK_MODE_ERROR:
      case SHIM_MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
      case SHIM_MS_STATUS_DECODERS_ERROR:
      case SHIM_MS_STATUS_ES_FILTER_ERROR:
      case SHIM_MS_STATUS_DEMUX_INPUT_ERROR:
      case SHIM_MS_STATUS_DEMUX_OUTPUT_ERROR:
      case SHIM_MS_STATUS_DEMUX_REMUX_ERROR:
      case SHIM_MS_STATUS_FILE_ERROR:
      case SHIM_MS_STATUS_FILE_READ_ERROR:
      case SHIM_MS_STATUS_FILE_WRITE_ERROR:
      case SHIM_MS_STATUS_NO_SPACE_ON_DISK:
      case SHIM_MS_STATUS_BUFFER_ERROR:
      case SHIM_MS_STATUS_NETWORK_ERROR:
      case SHIM_MS_STATUS_NETWORK_RESET:
      case SHIM_MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
      case SHIM_MS_STATUS_NETWORK_IP_USER_ABORT:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_NO_DATA:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
      case SHIM_MS_STATUS_RESOLVE_DEVICE_ERROR:
      case SHIM_MS_STATUS_MDI_ERROR:
      case SHIM_MS_STATUS_CA_RANGE_ERROR:
      case SHIM_MS_STATUS_ERROR:
      case SHIM_MS_STATUS_INVALID_ITEM:
      case SHIM_MS_STATUS_NO_MEMORY:
      case SHIM_MS_STATUS_NO_PECM:
      case SHIM_MS_STATUS_NOT_IMPLEMENTED:
      case SHIM_MS_STATUS_FATAL_ERROR:
      case SHIM_MS_STATUS_LAST:

      default:
           *stop_result =  XCONN_STOP_RESULT_ERROR_UNKNOWN;
         break;

   }

        NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                           "ConvertSHIMErrCodetoStopErrCode()",
                           "Error From SHIM = %d , Connectin error = %x" ,
                           shim_status,
                           *stop_result));

#else /* !ENABLE_ABR_LIVE_STREAMING_EX */
    *stop_result = XCONN_STOP_RESULT_WARN_TUNE_FAILED;
#endif /* ENABLE_ABR_LIVE_STREAMING_EX */

}




/*******************************************************************************
 *
 *  Function Name : ConvertNwPlbShimErrCodetoConnectErrCode
 *  Description   : Converts SHIM Error codes to connection(core_connection) related error code.
 *
 *  Parameters    : [IN]SHIM_MS_STATUS shim_status
 *                  [OUT]XCONN_CONNECT_RESULT *connect_result
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

 void ConvertNwPlbShimErrCodetoConnectErrCode( SHIM_MS_STATUS nw_plb_status,
                                          XCONN_CONNECT_RESULT *connect_result)
{
#ifdef ENABLE_ABR_LIVE_STREAMING_EX
  switch (nw_plb_status)
  {
      case SHIM_MS_STATUS_OK:
           *connect_result = XCONN_CONNECT_RESULT_OKAY;
           break;

      case SHIM_MS_STATUS_NETWORK_TIMED_OUT:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_REQUEST_TIMED_OUT;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_BAD_SYNTAX;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_PROTO_ERROR:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_PROTO_NOT_SUPPORTED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_ERROR:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_IP_CONNECT_REQ_FAILED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_CONTENT_NOT_FOUND ;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_INVALID_URL:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_INVALID_URL;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_OBJECT_REDIRECTED:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_OBJECT_REDIRECTED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_INTERNAL:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_INTERNAL;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR:
           *connect_result = XCONN_CONNECT_RESULT_HTTP_SERVER_ERROR;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_IP_NETWORK_DOWN:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_NETWORK_DOWN;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONNECTION_REFUSED:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_CONNECTION_REFUSED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_ACCESS_FORBIDDEN;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_NAME_LOOKUP_FAILED:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_NAME_LOOKUP_FAILED;
           break;

      case SHIM_MS_STATUS_NETWORK_IP_ERR_CONTENT_GONE:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_HTTP_CONTENT_GONE;
           break;


      case SHIM_MS_STATUS_NETWORK_IP_ERR_UNSPECIFIED:
            *connect_result = XCONN_CONNECT_RESULT_ERROR_UNSPECIFIED_IP_ERROR;
      break;

      case SHIM_MS_STATUS_NOT_ALLOWED:
      case SHIM_MS_STATUS_OS_ERROR:
      case SHIM_MS_STATUS_UNSUPPORTED_SPEED:
      case SHIM_MS_STATUS_POSITION_OUT_OF_BOUNDS:
      case SHIM_MS_STATUS_SET_SPEED_POSITION_ERROR:
      case SHIM_MS_STATUS_DEMUX_OUTPUT_OVERFLOW:
      case SHIM_MS_STATUS_TRICK_MODE_ERROR:
      case SHIM_MS_STATUS_PACKET_2_TIME_CONVERSION_ERROR:
      case SHIM_MS_STATUS_DECODERS_ERROR:
      case SHIM_MS_STATUS_ES_FILTER_ERROR:
      case SHIM_MS_STATUS_DEMUX_INPUT_ERROR:
      case SHIM_MS_STATUS_DEMUX_OUTPUT_ERROR:
      case SHIM_MS_STATUS_DEMUX_REMUX_ERROR:
      case SHIM_MS_STATUS_FILE_ERROR:
      case SHIM_MS_STATUS_FILE_READ_ERROR:
      case SHIM_MS_STATUS_FILE_WRITE_ERROR:
      case SHIM_MS_STATUS_NO_SPACE_ON_DISK:
      case SHIM_MS_STATUS_BUFFER_ERROR:
      case SHIM_MS_STATUS_NETWORK_ERROR:
      case SHIM_MS_STATUS_NETWORK_RESET:
      case SHIM_MS_STATUS_NETWORK_IP_IMPORT_BAD_FILE:
      case SHIM_MS_STATUS_NETWORK_IP_USER_ABORT:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_NO_DATA:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_TCP_ERROR:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_ERROR:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_CONTENT_NOT_FOUND:
      case SHIM_MS_STATUS_NETWORK_IP_ERR_CA_INTERNAL:
      case SHIM_MS_STATUS_RESOLVE_DEVICE_ERROR:
      case SHIM_MS_STATUS_MDI_ERROR:
      case SHIM_MS_STATUS_CA_RANGE_ERROR:
      case SHIM_MS_STATUS_ERROR:
      case SHIM_MS_STATUS_INVALID_ITEM:
      case SHIM_MS_STATUS_NO_MEMORY:
      case SHIM_MS_STATUS_NO_PECM:
      case SHIM_MS_STATUS_NOT_IMPLEMENTED:
      case SHIM_MS_STATUS_FATAL_ERROR:
      case SHIM_MS_STATUS_LAST:

      default:
           *connect_result = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
            break;

   }
    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "ConvertNwPlbShimErrCodetoConnectErrCode()",
                "Error From SHIM = %d , Connection error = %x" ,
                 nw_plb_status,
                *connect_result));

#else /* !ENABLE_ABR_LIVE_STREAMING_EX */
    *connect_result = XCONN_CONNECT_RESULT_WARN_TUNE_FAILED;
#endif /* ENABLE_ABR_LIVE_STREAMING_EX */

}


NWF_DIAG_ERROR_INFO nwf_diagnotics_val = {0};

UBYTE diag_read_lock = 0;
UBYTE diag_write_lock = 0;

void NwfPlbUpdateDiagnosticsValFromGernal(void)
{

    if(nwf_diagnotics_val.abr_diag_info[0].time_stamp >
        nwf_diagnotics_val.abr_diag_info[1].time_stamp)
    {
        NWF_DIAG_MSG((CORE_SEVERITY_WARNING,
                      INS_FILE_LINE,
                      " NwfPlbUpdateDiagnosticsValFromGernal",
                      "we are already having lattest so not updating"));
    }
    else
    {
        memcpy(&nwf_diagnotics_val.abr_diag_info[0],
               &nwf_diagnotics_val.abr_diag_info[1],
                sizeof(CORE_DIAG_ERROR_INFO));
    }
    return;

}


/****************************************************************************
*
*  Function Name : UpdateNwfDiagnostics_Parameter
*  Description   : Updates nwf diagnostic parameters in to a global storage
*  Parameters    : [In] XCONNECTION xconnection,
*                  [In] SHIM_ABR_DIAGNOSTIC_INFO *diag_error_informations,
*  Returns       : Status
*
*****************************************************************************/
static STATUS UpdateNwfDiagnostics_Parameter(XCONNECTION xconnection,
                                             SHIM_ABR_DIAGNOSTIC_INFO *diag_error_informations)
{
    /* ULive01157600: CLONE of 1273177: [PTM] Core and Engine Diagnostics enhancements */

    ABRDiagSemPend();

    nwf_diagnotics_val.diag_xconnection = xconnection;

    memset(&nwf_diagnotics_val.abr_diag_info[0].diag_error_informations, 0, sizeof(SHIM_ABR_DIAGNOSTIC_INFO));
    memcpy(&nwf_diagnotics_val.abr_diag_info[0].diag_error_informations,
            diag_error_informations,
            sizeof(SHIM_ABR_DIAGNOSTIC_INFO));

    nwf_diagnotics_val.abr_diag_info[0].time_stamp = 0;

    ABRDiagSemPost();

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : NWF_DiagnosticHandler
 *  Description   : Diagnostic Handler for network streaming
 *
 *  Parameters    : DIAGNOSTIC_TYPE diagnostic_type :- diagnostic type
 *                  [OUT]DIAGNOSTIC_PARAMETER* diagnostic_parameter
 *
 *  Changes       :
 *  Returns       : DIAG_HANDLER_STATUS ret_status
 *                  NOT_HANDLED :- if this handler cannot handle such diagnostic
 *                                 type
 *                  HANDLED_ERROR :- If application is requesting ntw file
 *                              diagnostic type, but current decoder xconnection
 *                              is not of type network file playback
 *                  HANDLED_OK :- If we are able to copy the required this to
 *                      application
 ******************************************************************************/
DIAG_HANDLER_STATUS NWF_DiagnosticHandler(DIAGNOSTIC_TYPE diagnostic_type,
                                          DIAGNOSTIC_PARAMETER* diagnostic_parameter)
{
    XCONNECTION decoding_xconnection = XCONNECTION_INVALID;
    DIAG_HANDLER_STATUS ret_status = NOT_HANDLED;
    NWF_PLAYBACK_TYPE nw_prod_sub_type = HTTP_INVALID_TYPE;
    /*lint -e717*/
    do
    {
        decoding_xconnection = XCGetDefaultDecoderXconnection();
        switch(diagnostic_type)
        {
            case CURRENT_AVERAGE_STREAMING_BITRATE:
            case ABR_CURRENT_DECODED_CHUNK_BITRATE:
            case ABR_CURRENT_DECODED_CHUNK_NUMBER:
            case ABR_NUMBER_OF_SUB_CHANNEL:
            case ABR_CURRENT_DOWNLOADING_CHUNK_BITRATE:
            if((decoding_xconnection == XCONNECTION_INVALID)||
               /*(decoding_xconnection != nwf_diagnotics_val.diag_xconnection)||*/
               (OK != XCGetNwProducerSubTypeByXconn(decoding_xconnection,&nw_prod_sub_type)))
            {
                ret_status = HANDLED_ERROR;
            }
            else
            {
                /*OK we are having proper xconnection and its network file playback*/
                if(nw_prod_sub_type != HTTP_ABR_PLAYBACK)
                {
                    ret_status = HANDLED_ERROR;
                }
                else{
                    ret_status = HANDLED_OK;
                }
            }
            break;
            default:
            break;

        }

        if(ret_status != HANDLED_OK)
        {
            break;
        }

        diag_read_lock++;

        switch(diagnostic_type)
        {
            case CURRENT_AVERAGE_STREAMING_BITRATE:
            diagnostic_parameter->current_average_streaming_bitrate = \
                nwf_diagnotics_val.abr_diag_info[0].diag_error_informations.observed_bitrate;
            break;

            case ABR_CURRENT_DECODED_CHUNK_BITRATE:
            diagnostic_parameter->abr_current_decoding_bitrate = \
                nwf_diagnotics_val.abr_diag_info[0].diag_error_informations.decoded_chunk_bitrate;
            break;

            case ABR_CURRENT_DECODED_CHUNK_NUMBER:
            diagnostic_parameter->abr_current_decoding_chunk_number = \
                nwf_diagnotics_val.abr_diag_info[0].diag_error_informations.decoded_chunk_no;
            break;

            case ABR_NUMBER_OF_SUB_CHANNEL:
            diagnostic_parameter->abr_number_of_sub_channel = \
                nwf_diagnotics_val.abr_diag_info[0].diag_error_informations.actual_sub_channels_num;
            break;

            case ABR_CURRENT_DOWNLOADING_CHUNK_BITRATE:
            diagnostic_parameter->abr_current_downloading_chunk_bitrate = \
                nwf_diagnotics_val.abr_diag_info[0].diag_error_informations.downloaded_chunk_bitrate;
            break;

            default:
                break;
        }
        diag_read_lock--;
    }while(0);
    /*lint +e717*/


    return ret_status;
}

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

/*******************************************************************************
 *
 *  Function Name : ConvertNwPlbHNSMErrCodetoConnectErrCode
 *  Description   : Converts HNSM Error codes to connection(core_connection) related error code.
 *
 *  Parameters    : [IN]HNSM_MGW_STATUS: Media gateway status as reported by HNSM
 *                  [OUT]XCONN_CONNECT_RESULT *connect_result
 *
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

void ConvertNwPlbHNSMErrCodetoConnectErrCode( HNSM_MGW_STATUS nw_plb_status,
                                          XCONN_CONNECT_RESULT *connect_result)
{
    switch (nw_plb_status)
    {
        case HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED:
           *connect_result = XCONN_CONNECT_RESULT_WARN_TUNE_FAILED;
        break;

        default:
            *connect_result = XCONN_CONNECT_RESULT_ERROR_UNKNOWN;
        break;
    }
    NWF_STREAMING_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "ConvertNwPlbHNSMErrCodetoConnectErrCode()",
                "Error From HNSM = %d , Connection error = %x" ,
                 nw_plb_status,
                *connect_result));
}



/*******************************************************************************
 *
 *  Function Name : ActionSignalStatusFromMGW
 *  Description     :This funciton handles signal status update notifications as received from MGW
 *                         via HNSM.
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
STATUS ActionSignalStatusFromMGW(void *payload)
{
    STATUS status = OK;

    SVM_PL_SIGNAL_STATUS_FROM_MGW* mgw_signal_status_info = NULL;
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;
    CORE_CONNECTION *pcc = {0};

    mgw_signal_status_info = (SVM_PL_SIGNAL_STATUS_FROM_MGW*)payload;

    NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL,
                    INS_FILE_LINE,
                    " ActionSignalStatusFromMGW",
                    "Signal Status info received by SVM as 0x[%x]",
                    mgw_signal_status_info->signal_status));

    if(OK == XCGetCoreConnection(mgw_signal_status_info->xconnection, &pcc))
    {
        if(pcc != NULL)
        {
            nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;

            if(mgw_signal_status_info->signal_status == HNSM_MGW_STATUS_SIGNAL_LOCKED)
            {
                /*Updating the vertical device status as signal locked and calling frontend locked*/
                nw_fe_prod->vertical_device_status = STREAM_FROM_VERTICAL_DEVICE_STATUS_SIGNAL_LOCKED_FROM_MGW;

                (void)NwfPlbkFrontendLocked(mgw_signal_status_info->xconnection);
            }
            else if(mgw_signal_status_info->signal_status == HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED)
            {
                if(pcc->state == XC_RUNNING)/*No signal handling on decoder run state*/
                {
                    /*Updating the vertical device status as signal not locked as per the cached status and calling frontend not locked*/
                    if(nw_fe_prod->vertical_device_status == STREAM_FROM_VERTICAL_DEVICE_STATUS_BUFFER_UNDERFLOW)
                    {
                        nw_plb_frontend_status.nw_plb_status = HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED;
                        nw_plb_frontend_status.xconnection = mgw_signal_status_info->xconnection;

                        (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
                    }
                    else  if(nw_fe_prod->vertical_device_status == STREAM_FROM_VERTICAL_DEVICE_STATUS_NONE)
                    {
                        nw_fe_prod->vertical_device_status = STREAM_FROM_VERTICAL_DEVICE_STATUS_NO_SIGNAL_FROM_MGW;
                    }
                }
                else if(pcc->state >= XC_CONFIGURED)/*No signal handling when decoder not running e.g. channel zap on no signal*/
                {
                        nw_plb_frontend_status.nw_plb_status = HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED;
                        nw_plb_frontend_status.xconnection = mgw_signal_status_info->xconnection;
                        (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
                }
            }
            else
            {
                status = NOT_OK;
                NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL,
                        INS_FILE_LINE,
                        " ActionSignalStatusFromMGW",
                        "This signal statuis is not handled"));
            }
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL,
                    INS_FILE_LINE,
                    " ActionSignalStatusFromMGW",
                    "XCGetCoreConnection Function Call Failed"));
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice
 *  Description     :This funciton handles network playback status update notifications as received
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 ******************************************************************************/
STATUS ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice(void *payload)
{
    SVM_PL_PLAYER_EVENT_HANDLER *evt_handler = NULL;
    NW_PLB_FRONTEND_STATUS nw_plb_frontend_status;
    XC_NWFILE_PRODUCER *nw_fe_prod = NULL;
    CORE_CONNECTION *pcc = {0};

    (void)memset(&nw_plb_frontend_status,0,sizeof(nw_plb_frontend_status));
    evt_handler = (SVM_PL_PLAYER_EVENT_HANDLER*)payload;

    if(OK == XCGetCoreConnection(evt_handler->xconnection, &pcc))
    {
        nw_fe_prod = (XC_NWFILE_PRODUCER *)pcc->pprod;
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL,
                    INS_FILE_LINE,
                    " ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice",
                    "XCGetCoreConnection Function Call Failed"));
    }

    if(evt_handler != NULL && nw_fe_prod != NULL)
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice",
                    "event = %d",
                    evt_handler->event));

        switch((SHIM_IP_EVENT_TYPE)evt_handler->event)
        {
            case SHIM_IP_ITEM_EVENT_UNDERFLOW:
            {
                /*Checking the vertical device status for signal not locked as per the previous cached status and calling frontend not locked*/
                if(nw_fe_prod->vertical_device_status == STREAM_FROM_VERTICAL_DEVICE_STATUS_NO_SIGNAL_FROM_MGW)
                {
                    nw_plb_frontend_status.nw_plb_status = HNSM_MGW_STATUS_SIGNAL_NOT_LOCKED;
                    nw_plb_frontend_status.xconnection=evt_handler->xconnection;

                    (void)NwfPlbkFrontEndNotLocked(&nw_plb_frontend_status);
                }
                /*Checking the vertical device status for signal locked or default value and caching the status as buffer underflow for furture processing*/
                else if((nw_fe_prod->vertical_device_status == STREAM_FROM_VERTICAL_DEVICE_STATUS_NONE)
                    || (nw_fe_prod->vertical_device_status == STREAM_FROM_VERTICAL_DEVICE_STATUS_SIGNAL_LOCKED_FROM_MGW))
                {
                    nw_fe_prod->vertical_device_status = STREAM_FROM_VERTICAL_DEVICE_STATUS_BUFFER_UNDERFLOW;
                }
                else
                {
                    NWF_STREAMING_MSG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice",
                        "vertical_device_network_status is already in Buffer_Underflow state!!!"));
                }
            }
            break;

            default:
            break;
        }
    }
    else
    {
        NWF_STREAMING_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    " ActionSvmNwfPbkEventHandlerStreamFromVerticalDevice", "Payload is NULL!!!"));
    }
    return OK;
}

#endif

#ifdef TEST_NWF_DIAG
void TestNWFDiag(void)
{
    DIAGNOSTIC_TYPE type[] = {CURRENT_AVERAGE_STREAMING_BITRATE,
                              ABR_CURRENT_DECODED_CHUNK_BITRATE,
                              ABR_CURRENT_DECODED_CHUNK_NUMBER,
                              ABR_NUMBER_OF_SUB_CHANNEL,
                              ABR_CURRENT_DOWNLOADING_CHUNK_BITRATE};
    int iterator;
    DIAGNOSTIC_PARAMETER parameter;

    for(iterator = 0; iterator < 5; iterator++)
    {

        APIGetDiagnosticParameter(type[iterator], &parameter);

        switch(type[iterator])
        {
            case CURRENT_AVERAGE_STREAMING_BITRATE:
                printf("CURRENT_AVERAGE_STREAMING_BITRATE = ");
                printf("%d \n", parameter.current_average_streaming_bitrate);
                break;
            case ABR_CURRENT_DECODED_CHUNK_BITRATE:
                printf("ABR_CURRENT_DECODED_CHUNK_BITRATE = ");
                printf("%d \n", parameter.abr_current_decoding_bitrate);
                break;
            case ABR_CURRENT_DECODED_CHUNK_NUMBER:
                printf("ABR_CURRENT_DECODED_CHUNK_BITRATE = ");
                printf("%d \n", parameter.abr_current_decoding_chunk_number);
                break;
            case ABR_NUMBER_OF_SUB_CHANNEL:
                printf("ABR_NUMBER_OF_SUB_CHANNEL = ");
                printf("%d \n", parameter.abr_number_of_sub_channel);
                break;
            case ABR_CURRENT_DOWNLOADING_CHUNK_BITRATE:
                printf("ABR_CURRENT_DOWNLOADING_CHUNK_BITRATE = ");
                printf("%d \n", parameter.abr_current_downloading_chunk_bitrate);
                break;
        }
    }
    return;
}
#endif /*TEST_NWF_DIAG*/

#endif /* ENABLE_NWFILE_PLAYBACK */



