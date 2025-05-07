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
*  Project Name        : VOD Over IP
*  Task/Module Name    : Service Monitor
*  File Name           : svmplyr.c
*  Author              : Umesh NS
*  Originated          : 01/Aug/2005
*
*  Description         : Service monitor interface for VOD.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   aravindan  $$Date:   Feb 02 2007 21:11:26  $
*
******************************************************************************/
#if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER )
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "hditype.h"
#include "hdivideo.h"
#include "hdiaudio.h"
#include "hdiscart.h"
#include "hdievent.h"
#include "hdiipstr.h"
#include "hdiipstr.h"
#include "hx_vcr.h"

#ifdef CDI
#include "shimip.h"
#endif

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apisienq.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "pfm.h"
#include "coredbg.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "svmip.h"
#include "coredbg.h"

/* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmplayr.h"
#include "hdwrctrl.h"
#include "svmevent.h"
#include "context.h"

#if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER )

BOOLEAN f_ip_streaming_on = FALSE;

#ifdef CDI
#ifdef IP_VOD_PLAYER_USED
static STATUS SetSpeedDiscontunity(SVM_PL_PLAYER_SET_SPEED *pload);
static STATUS SetSpeedNoDiscontinuity(SVM_PL_PLAYER_SET_SPEED *pload);
#endif /* IP_VOD_PLAYER_USED */
STATUS NotifyPlayerVodConnConnected(ULONG xconn, XCONN_CONNECT_RESULT reason);
#endif /* End of #ifdef CDI */

#endif /* End of #if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER ) */

#ifdef IP_VOD_PLAYER_USED

#define PAUSE_SPEED     (0)
#define RESUME_SPEED    (1)

#define DRIVER_PAUSE_SPEED  (0)
#define DRIVER_RESUME_SPEED (1000)
#define DRIVER_FILE_START   (0)

USHORT vod_stream_recm_pid = 0;

/* Definition of the notification functions to be called when we need to inform VOD Client */
/* about the different states of the xconnection - defined in vodsupt.h header */
static XSTATUS VOD_CONN_Notify_Connected(ULONG xconn,XCONN_CONNECT_RESULT reason);
static XSTATUS VOD_CONN_Notify_Stopped(ULONG xconn, XCONN_STOP_RESULT reason);
static XSTATUS VOD_CONN_Notify_Running(ULONG xconn,XCONN_RUN_RESULT reason);
static XSTATUS VOD_CONN_Notify_Disconnected(ULONG xconn,XCONN_DISCONNECT_RESULT reason);
BOOLEAN IsVideoOrAudioRunning(void);
BOOLEAN CORE_IsIPStreamingOn(void);
void CORE_SetRECMPid(ULONG xconnection, USHORT recm_pid);

extern XSTATUS XMW_LOCATOR_MakeVODEvent(MW_EVENT_REF mw_event_ref,
                              XLOCATOR  *dvb_event_ref);


static const CLIENT_HANDLER_LIST Client_VOD_Player =
{
    VOD_CONN_Notify_Connected,
    VOD_CONN_Notify_Running,
    VOD_CONN_Notify_Stopped,
    VOD_CONN_Notify_Disconnected,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL                            /* xconn_notify_service_change */
};

BOOLEAN IsVideoOrAudioRunning(void)
{
        return FALSE;
}

/* Moved from Pfm.c */
/*******************************************************************************
 *
 *  Function Name : CORE_IsIPStreamingOn
 *  Description   : Returns whether IP streaming in ON or NOT. Wrapper function
 *                  for CASM usage.
 *
 ******************************************************************************/
BOOLEAN CORE_IsIPStreamingOn(void)
{
    return (f_ip_streaming_on);
}

/*******************************************************************************
 *
 *  Function Name : CORE_SetRECMPid
 *  Description   : Called by CASM during the beginning of IP streaming
 *                  to report the RECM pid of the currently playing stream
 ******************************************************************************/
void CORE_SetRECMPid(ULONG xconnection, USHORT recm_pid)
{
    vod_stream_recm_pid = recm_pid;
    xconnection = xconnection;  /*to remove Lint warning 715*/
    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CORE_SetRECMPid", "RECM PID  0x%x",vod_stream_recm_pid));
}

/* Moved from PFM */

/* This function creates & configures a xConnection for
   a service running from memory.
*/

STATUS VOD_CONN_Configure(SERVICE_REF service, XCONNECTION *xconn)
{
    MW_EVENT_REF event_ref = {0};
    XLOCATOR src_cfg = {{{0}}}, dest_cfg = {{{0}}};
	CONTEXT *pContext = NULL;
    STATUS status = OK;
    XSTATUS x_status;

#ifdef ENABLE_MHC_SUPPORT
    NOTIFICATION_CLIENT_LIST   clientHandlerLlist = {0};
    NOTIFICATION_HANDLER_LIST  mhcHandlerList =  {CLIENT_MHC,{0}};
    NOTIFICATION_HANDLER_LIST  vodHandlerLlist = {CLIENT_VOD_PLAYER, {0}};
#else
    NOTIFICATION_HANDLER_LIST vodHandlerLlist = {CLIENT_VOD_PLAYER, {0}};
#endif

    /* Create xLocator with current_service */
    event_ref.transport_stream_id= service.transport_stream_id;
    event_ref.original_network_id = service.original_network_id;
    event_ref.service_id = service.service_id;

    XMW_LOCATOR_MakeVODEvent(event_ref, &src_cfg);
	CONTEXT_GetDefaultContext(&pContext);
    XMW_LOCATOR_MakeContext(pContext->context_id , &dest_cfg);

    /* Now, configure a new XConnection for VOD */
    if(OK == status)
    {

#ifdef ENABLE_MHC_SUPPORT

        clientHandlerLlist.num_clients = NUM_DEFAULT_CLIENTS;

        /* Handlers to be used to notify for XConn status */
        vodHandlerLlist.tag = CLIENT_VOD_PLAYER;
        vodHandlerLlist.xconn_notify_handler = Client_VOD_Player;
        clientHandlerLlist.hndlr_list[0] = vodHandlerLlist;

        mhcHandlerList.tag = CLIENT_MHC;
        mhcHandlerList.xconn_notify_handler = Client_MHC;
        clientHandlerLlist.hndlr_list[1] = mhcHandlerList;

        x_status = CORE_CONN_Configure(E_XCONNID_VOD_PLAY1, &src_cfg, &dest_cfg, xconn,
                       XCONNECTION_INVALID, (XRESOURCE_TYPE)XRESOURCE_TYPE_UNSPECIFIED,&clientHandlerLlist);

#else

          /* Handlers to be used to notify for XConn status */
          vodHandlerLlist.tag = CLIENT_VOD_PLAYER;
          vodHandlerLlist.xconn_notify_handler = Client_VOD_Player;

          x_status = CORE_CONN_Configure(E_XCONNID_VOD_PLAY1, &src_cfg, &dest_cfg, xconn,
                  XCONNECTION_INVALID, XRESOURCE_TYPE_UNSPECIFIED,&vodHandlerLlist);

#endif
        if((XSTATUS_OK == x_status) || (XSTATUS_ASYNCHRONOUS == x_status))
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VOD_CONN_Configure", "SUCCESS!! New VOD XConnection created XConn = 0x%X", *xconn));
        }
        else
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VOD_CONN_Configure", "FAILURE !!! Error in creating xConnection ...Status = %d", x_status));
            status = NOT_OK;
        }
    }

    return status;
}

#endif

#if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER )

/* This function runs a xConnection for
   a service running from memory.
*/
STATUS VOD_CONN_Run(XCONNECTION xconn)
{
    STATUS status = NOT_OK;
    XSTATUS x_status;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    SVM_PL_NW_PB_SET_SPEED  payload;

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);
    if(OK == status)
    {
        payload.requested_speed_num =  ((session_object->speed_numerator * DRIVER_RESUME_SPEED)/(SHORT)session_object->speed_denonminator);

        /* Default speed at start is 1000. Apply speed only if we have to set some other value*/
        if(payload.requested_speed_num != DRIVER_RESUME_SPEED)
        {
            payload.xconnection = xconn ;
            payload.request_tag = 0UL;

            /* Send event to SVM task asking it to Set the speed */
            if (OSQEasyPost(&payload,
                                       sizeof(payload),
                                       SVM_EV_QUEUE,
                                       OSGetTaskID(),
                                       SVM_TASK,
                                       SVM_EV_NW_PB_SET_SPEED) != OS_NO_ERR)
            {
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VOD_CONN_Run" , "SVM_EV_NW_PB_SET_SPEED Failed "));
            }
        }
    }

    x_status = XMW_CONN_Run(xconn);

    if((XSTATUS_ASYNCHRONOUS == x_status) || (XSTATUS_OK == x_status))
    {
        status = OK;
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"VOD_CONN_Run" , "XCONN Running - service running "));
    }

    return status;
}

/* This function stops and frees the xConnection for
   a memory service.
*/
STATUS VOD_CONN_Stop(XCONNECTION xconn)
{
    STATUS status = NOT_OK;
    XSTATUS x_status;

    x_status = XMW_CONN_Stop(xconn, XSTOP_MODE_BLACK);

    if((XSTATUS_OK != x_status) && (XSTATUS_ASYNCHRONOUS != x_status))
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Stop", "FAILURE !!! XCONN NOT STOPPED. Status = %d", x_status));
    }
    else
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VOD_CONN_Stop","INFORMATION !!! XCONN Stopped or STOP msg sent."));
    }

    /* Ulive01741005: [ORNT]After loading an invalid video URL, quitting Netfront will crash the STB */
    x_status = XMW_CONN_FreeConn(xconn);

    if((XSTATUS_OK == x_status) || (XSTATUS_ASYNCHRONOUS == x_status))
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Stop", "INFORMATION !!! XCONN freed or MSG posted to Freeee Conn.."));
        status = OK;
    }
    else
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Stop", "FAILURE !!! XCONN NOT freed. Status = %d", x_status));
    }

    return status;
}

/* This function only frees the xConnection */
STATUS VOD_CONN_Free(XCONNECTION xconn)
{
    STATUS status = NOT_OK;
    XSTATUS x_status;

    x_status = XMW_CONN_FreeConn(xconn);

    if((XSTATUS_OK == x_status) || (XSTATUS_ASYNCHRONOUS == x_status))
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Free", "INFORMATION!! XCONN freed or MSG posted to Freeee Conn.."));
        status = OK;
    }
    else
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Free", "FAILURE! XCONN NOT FREED. Status = %d", x_status));
    }

    return status;
}

#endif /* #if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER )*/

#ifdef IP_VOD_PLAYER_USED
/*******************************************************************************
 *
 *  Function Name : VOD_CONN_Notify_Connected
 *  Description   : Call the notification function called whenever there is XConnection state
 *            chagnes to the conneted state - ie when PMT arrives
 *
 *  Parameters    :
 *            XCONNECTION : xconnection for which PMT arrived
 *            XCONN_CONNECT_RESULT : Result of the connection
 *  Changes       :
 *            None
 *  Returns       :
 *            XSTATUS
 *
 ******************************************************************************/

static STATUS VOD_CONN_Notify_Connected(ULONG xconn, XCONN_CONNECT_RESULT reason)
{
#ifndef CDI
    NotifyPfmVodConnConnected(xconn, reason);
#else
    NotifyPlayerVodConnConnected(xconn, reason);
#endif
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VOD_CONN_Notify_Running
 *  Description   : Call the notification function called whenever there is XConnection state
 *            chagnes to the running state - ie if we are waiting for CA to authorize then this function is
 *      is called once CA authorizes the AV Pids
 *
 *  Parameters    :
 *            XCONNECTION : xconnection for which PMT arrived
 *            XCONN_RUN_RESULT : Result of the connection
 *  Changes       :
 *            None
 *  Returns       :
 *            XSTATUS
 *
 ******************************************************************************/

static STATUS VOD_CONN_Notify_Running(ULONG xconn,XCONN_RUN_RESULT reason)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;

    status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

    if(OK == status)
	{
	    if(XCONN_RUN_RESULT_OKAY == reason)
	    {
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
		IP_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VOD_CONN_Notify_Running", "PLAYER session not found"));
	}

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Notify_Running", "Called Result = %d",reason));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VOD_CONN_Notify_Stopped
 *  Description   : Call the notification function called whenever there is XConnection is
 *            stopped.
 *  Parameters    :
 *            XCONNECTION : xconnection for which PMT arrived
 *            XCONN_STOP_RESULT : Result of the connection
 *  Changes       :
 *            None
 *  Returns       :
 *            XSTATUS
 *
 ******************************************************************************/

static STATUS VOD_CONN_Notify_Stopped(ULONG xconn, XCONN_STOP_RESULT reason)
{
    xconn = xconn;  /*to remove Lint warning 715*/
    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Notify_Stopped", "Called Result = %d",reason));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : VOD_CONN_Notify_Disconnected
 *  Description   : Call the notification function called whenever there is XConnection is
 *            Disconnected.
 *  Parameters    :
 *            XCONNECTION : xconnection for which PMT arrived
 *            XCONN_DISCONNECT_RESULT : Result of the connection
 *  Changes       :
 *            None
 *  Returns       :
 *            XSTATUS
 *
 ******************************************************************************/

static STATUS VOD_CONN_Notify_Disconnected(ULONG xconn,XCONN_DISCONNECT_RESULT reason)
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
		IP_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "VOD_CONN_Notify_Disconnected", "PLAYER session not found"));
	}

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "VOD_CONN_Notify_Disconnected", "Called Result = %d",reason));

    return status;
}
#endif /* #ifdef IP_VOD_PLAYER_USED */

#if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER)
#ifdef CDI

/*******************************************************************************
 *  Function Name : ActionSVMPlayerStop
 *  Description   : Stops/Frees the Xconnection
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerStop(void *pload)
{
    SVM_PL_PLAYER_STOP *svm_pl_player_stop = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    PLAYER_CLASS *player_object = NULL;
    STATUS status = NOT_OK;

    if(NULL != pload)
    {
        svm_pl_player_stop = (SVM_PL_PLAYER_STOP *)pload;

/* CQ 1135278 -  [Non-TS]- Technical Problem, AV loss and Intermittent Coredumps on selecting another asset to play before playback of one starts */
        if(TRUE == svm_pl_player_stop->xconn_stop)
        {
            status = VOD_CONN_Stop(svm_pl_player_stop->xconnection);
        }
        else
        {
            status = VOD_CONN_Free(svm_pl_player_stop->xconnection);
        }

        if(status != OK)
        {
			status = PLAYER_FindSessionByXConnection(svm_pl_player_stop->xconnection, &player_object, &session_object);

			if(OK == status)
			{
				status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_STOP_PLAY_STATUS, NOT_OK);
			}
			else
			{
				IP_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "ActionSVMPlayerStop", "PLAYER session not found"));
			}
        }
    }

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSVMPlayerStop", "Stop status = %d", status));

    return status;
}
/*******************************************************************************
 *
 *  Function Name : SVM_PlayerGetPosition
 *  Description   : Gets the current player position from the Drivers
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMPlayerGetPosition(void *session_object, ULONG *position)
{
    PLAYER_SESSION_CLASS *player_session_object;
    CORE_CONNECTION *pcc = NULL;
    XC_IPFE_PRODUCER *prod = NULL;
    STATUS status = OK;

    player_session_object = (PLAYER_SESSION_CLASS*)session_object;

    do
    {
        if((status = XCGetCoreConnection(player_session_object->xconn, &pcc)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerGetPosition", "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_IPFE_PRODUCER *)pcc->pprod))
        {
            status = NOT_OK;
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerGetPosition", "ERROR! Invalid Parameter"));
            break;
        }

        if((status = HDIGetPlayPositionXt(prod->play_info.ipfe_play_tag, position)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerGetPosition", "HDIGetPlayPositionXt failed!!!"));
            break;
        }
    }while(FALSE);

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerGetPosition", "status = %d pos = %d",status, *position));
    return status;
}

#ifdef IP_VOD_PLAYER_USED
/*******************************************************************************
 *  Function Name : ActionSVMPlayerSetSpeed
 *  Description   : Handles all Shim & driver interactions for change in speed.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerSetSpeed(void *pload)
{
    STATUS status = NOT_OK;
    SVM_PL_PLAYER_SET_SPEED *svm_pl_set_speed = NULL;
    BOOLEAN discontinuity = TRUE;

    if(NULL != pload)
    {
        svm_pl_set_speed = (SVM_PL_PLAYER_SET_SPEED *)pload;

        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMPlayerSetSpeed"," Speed - Req[%d] Cur[%d] Prev[%d]",
                                                                                       svm_pl_set_speed->requested_speed_num,
                                                                                       svm_pl_set_speed->current_speed_num,
                                                                                       svm_pl_set_speed->prev_speed_num));

        if(((1 == svm_pl_set_speed->requested_speed_num)
           && (0 == svm_pl_set_speed->current_speed_num)
           && (1 == svm_pl_set_speed->prev_speed_num))
           || (0 == svm_pl_set_speed->requested_speed_num))
        {
            discontinuity = FALSE;
        }

        if(discontinuity == TRUE)
        {
            status = SetSpeedDiscontunity(svm_pl_set_speed);
        }
        else
        {
            status = SetSpeedNoDiscontinuity(svm_pl_set_speed);
        }
    }

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSVMPlayerSetSpeed"," SetSpeed status = %d", status));
    return status;
}
/*******************************************************************************
 *
 *  Function Name : SetSpeedDiscontunity
 *  Description   : Makes all the required HDI & SHIM calls for a discontinuous
 *                  speed change.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SetSpeedDiscontunity(SVM_PL_PLAYER_SET_SPEED *pload)
{
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_IPFE_PRODUCER *prod = NULL;
    SHIM_IP_PARAM param_ssrc;
    ULONG position = 0;
    ULONG xconn;
    STATUS status = NOT_OK;

    session_object = (PLAYER_SESSION_CLASS *)pload->session_object;
    player_object  = (PLAYER_CLASS *)pload->player_object;

    xconn = session_object->xconn;

    memset((void*)&param_ssrc, 0, sizeof(SHIM_IP_PARAM));

    do
    {
        if((status = XCGetCoreConnection(xconn, &pcc)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "XCGetCoreConnection Failed!"));
            break;
        }

        if(NULL == (prod = (XC_IPFE_PRODUCER *)pcc->pprod))
        {
            status = NOT_OK;
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "ERROR! Invalid Parameter"));
            break;
        }

        if((status = HDIStopPlayXt(prod->play_info.ipfe_play_tag)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "HDIStopPlayXt Failed!"));
            break;
        }

        if((status = HDIStopVideoXt(pcc->pcons->cons_device.dev_no, FZ_FRAME)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "HDIStopVideoXt Failed!"));
            break;
        }

        PLAYER_GetParameter(player_object, session_object, PLAYER_PRIV_PARAM_TYPE_SSRC, &param_ssrc.ssrc);

        if((status = HDISHIM_SetIPParams (xconn, SHIM_PARAM_IP_VOD_SSRC, &param_ssrc)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "HDISHIM_SetIPParams Failed!"));
            break;
        }

        if(pload->jump != TRUE)
        {
            if((status = HDISetPlaySpeedXt(prod->play_info.ipfe_play_tag,
                            pload->requested_speed_num * DRIVER_RESUME_SPEED)) != OK)
            {
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "HDISetPlaySpeedXt Failed!"));
                break;
            }

            if((status = HDIGetPlayPositionXt(prod->play_info.ipfe_play_tag, &position)) != OK)
            {
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "HDIGetPlayPositionXt Failed!"));
                break;
            }
        }
        else
        {
            if((status = HDISetPlayPositionXt(prod->play_info.ipfe_play_tag,
                                    (OFFSET_TYPE)DRIVER_FILE_START, pload->position)) != OK)
            {
                IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "HDISetPlayPositionXt Failed!"));
                break;
            }

            position = pload->position;
        }

        if((status = CA_SetPlayPosition(xconn, position, pload->requested_speed_num)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "CA_SetPlayPosition Failed!"));
            break;
        }
    }while(FALSE);

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedDiscontunity", "status = %d",status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SetSpeedNoDiscontinuity
 *  Description   : Makes all the required HDI & SHIM calls for a continuous
 *                  speed change.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS SetSpeedNoDiscontinuity(SVM_PL_PLAYER_SET_SPEED *pload)
{
    PLAYER_SESSION_CLASS *session_object = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_IPFE_PRODUCER *prod = NULL;
    ULONG xconn;
    STATUS status = NOT_OK;

    session_object = (PLAYER_SESSION_CLASS*)pload->session_object;
    xconn = session_object->xconn;

    do
    {
        if((status = XCGetCoreConnection(xconn, &pcc)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedNoDiscontinuity", "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_IPFE_PRODUCER *)pcc->pprod))
        {
            status = NOT_OK;
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedNoDiscontinuity", "ERROR! Invalid Parameter"));
            break;
        }

        if((status = HDISetPlaySpeedXt(prod->play_info.ipfe_play_tag,
                        pload->requested_speed_num * DRIVER_RESUME_SPEED)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedNoDiscontinuity", "HDISetPlaySpeedXt failed!!!"));
            break;
        }
    }while(FALSE);

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SetSpeedNoDiscontinuity", "status = %d",status));
    return status;
}

/*******************************************************************************
 *  Function Name : ActionSVMPlayerPlay
 *  Description   : Triggers the Xconnection configuration.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerPlay(void *pload)
{
    SVM_PL_PLAYER_PLAY *payload = NULL;
    SERVICE_REF service = {0};
    STATUS status = NOT_OK;

    if(NULL != pload)
    {
        payload = (SVM_PL_PLAYER_PLAY *)pload;

        service.transport_stream_id = (((PLAYER_SESSION_CLASS *)payload->session_object)->ev_ref).event_ref.dvb_ref.transport_stream_id;
        service.original_network_id = (((PLAYER_SESSION_CLASS *)payload->session_object)->ev_ref).event_ref.dvb_ref.original_network_id;
        service.service_id = (((PLAYER_SESSION_CLASS *)payload->session_object)->ev_ref).event_ref.dvb_ref.service_id;

        if(OK == (status = VOD_CONN_Configure(service, &(payload->xconnection))))
        {
            ((PLAYER_SESSION_CLASS *)payload->session_object)->xconn = payload->xconnection;
        }
        else
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSVMPlayerPlay", "FAILURE !!! XConnection configuration ERROR "));

            status = PLAYER_PostGenericMsgPlayerTask((PLAYER_CLASS *)payload->player_object,
                                                     (PLAYER_SESSION_CLASS *)payload->session_object,
                                                     SVM_EV_START_PLAY_STATUS, VOD_XCONN_CONFIG_FAILED);
        }
    }
    else
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSVMPlayerPlay", "ERROR !! Parameter Invalid "));
    }

    return status;
}
/*********************************************************************
 * Function: ActionSVMPlayerNotifyStreamEdge
 *
 * Description: Called from the SVM task to notify EOS/BOS to MS.
 * Parameters:  IN   *payload
 * Returns:
 *            OK: if resources running.
 *        NOT_OK: error running some resource.
 *
 *********************************************************************/
STATUS ActionSVMPlayerNotifyStreamEdge( void* payload)
{
    STATUS status = NOT_OK;
    PLAYER_SESSION_CLASS *session_object = NULL;
    SVM_PL_PLAYER_STREAM_STATUS_CHANGE *pload= (SVM_PL_PLAYER_STREAM_STATUS_CHANGE *)payload;
    IP_STREAMING_EVENT_TYPE event;

    if(NULL != pload)
    {
        session_object = (PLAYER_SESSION_CLASS*)pload->session_object;

        switch(pload->stream_status)
        {
            case STREAM_REACHED_START:
                event = IP_STREAMING_EVENT_REACHED_BOS;
            break;

            case STREAM_REACHED_END:
                event = IP_STREAMING_EVENT_REACHED_EOS;
            break;

            default:
                event = IP_STREAMING_STOPPED;
            break;
        }

        status = HDISHIM_NotifyIPStreamingEvent(session_object->xconn, event);
    }

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMPlayerNotifyStreamEdge"," status = %d",status));
    return status;
}

#endif

/*********************************************************************
 * Function: ActionSVMPlayerRunXconn
 *
 * Description: Called from the SVM task to run xconn resources.
 * Parameters:  IN   *payload
 * Returns:
 *            OK: if resources running.
 *        NOT_OK: error running some resource.
 *
 *********************************************************************/
STATUS ActionSVMPlayerRunXconn(void *payload)
{
    STATUS status = NOT_OK;

    SVM_PL_PLAYER_PLAY *pload= (SVM_PL_PLAYER_PLAY *)payload;

    if(NULL != pload)
    {
        status = VOD_CONN_Run(pload->xconnection);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVMPlayerReadyToPlay
 *  Description   : Handles the Ready to Play event from the Verifier by starting the
 *                  Audio & Video Decoding.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS SVMPlayerReadyToPlay(void *pload)
{
    PLAYER_SESSION_CLASS *session_object = NULL;
    CORE_CONNECTION *pcc = NULL;
    XC_IPFE_PRODUCER *prod= NULL;
    STATUS status = NOT_OK;
    
    session_object = (PLAYER_SESSION_CLASS*)pload;

    do
    {
        if((status = XCGetCoreConnection(session_object->xconn, &pcc)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerReadyToPlay", "XCGetCoreConnection failed!!!"));
            break;
        }

        if(NULL == (prod = (XC_IPFE_PRODUCER *)pcc->pprod))
        {
            status = NOT_OK;
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerReadyToPlay", "ERROR! Invalid Parameter"));
            break;
        }
       
        if((status = HDIStartVideoXt(pcc->pcons->cons_device.dev_no)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerReadyToPlay", "HDIStartVideoXt failed!!!"));
            break;
        }

        if((status = HDIStartPlayXt(prod->play_info.ipfe_play_tag)) != OK)
        {
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerReadyToPlay", "HDIStartPlayXt failed!!!"));
            break;
        }

    }while(FALSE);

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," SVMPlayerReadyToPlay", "status = %d",status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : NotifyPlayerVodConnConnected
 *  Description   : Call the notification function called whenever there is XConnection state
 *                  chagnes to the conneted state - ie when PMT arrives
 *
 *  Parameters    :
 *                  XCONNECTION : xconnection for which PMT arrived
 *                  XCONN_CONNECT_RESULT : Result of the connection
 *  Changes       :
 *                  None
 *  Returns       :
 *                  XSTATUS
 *
 ******************************************************************************/
STATUS NotifyPlayerVodConnConnected(ULONG xconn, XCONN_CONNECT_RESULT reason)
{
    SVM_PL_PLAYER_PLAY ply_ev_xconn_created = {0};
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;

        status = PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

	if(OK == status)
	{
	    if(XCONN_CONNECT_RESULT_OKAY == reason)
	    {
	        f_ip_streaming_on = TRUE;

	        ply_ev_xconn_created.xconnection = xconn;
	        ply_ev_xconn_created.player_object = player_object;
	        ply_ev_xconn_created.session_object = session_object;

	        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NotifyPlayerVodConnConnected","Posting SVM_EV_PLAYER_RUN_XCONN"));
	        OSQEasyPost(&ply_ev_xconn_created, sizeof(ply_ev_xconn_created), SVM_EV_QUEUE, OSGetTaskID(), SVM_TASK, SVM_EV_PLAYER_RUN_XCONN);
	    }
	    else if((XCONN_CONNECT_RESULT_WARN_PENDING == reason) || (XCONN_CONNECT_RESULT_OKAY_CONFIGURED == reason))
	    {
	        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NotifyPlayerVodConnConnected", "XCONN_CONNECT_RESULT_WARN_PENDING"));
	    }
	    else
	    {
	        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," NotifyPlayerVodConnConnected", "Reason = %d", reason));
	        status = PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_START_PLAY_STATUS, VOD_XCONN_CONFIG_FAILED);
	    }
	}
	else
	{
		IP_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "NotifyPlayerVodConnConnected", "PLAYER session not found"));
	}

    return status;
}

/*******************************************************************************
 *
 *  Function Name : VodServmonCallback
 *  Description   : This is a SHIM callback function to notify stream edge to PLAYER
 *
 *  Parameters    : XCONNECTION : xconnection for which stream edge arrived
 *                  SHIM_IP_EVENT_TYPE : event type
 *
 *  Changes       : None
 *
 *  Returns       : XSTATUS
 *
 ******************************************************************************/
void VodServmonCallback(XCONNECTION xconnection, SHIM_IP_EVENT_TYPE event, void *payload, UBYTE payload_size)
{
    XCONNECTION xconn;
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;
    STATUS status = NOT_OK;

    payload = payload;              /*to remove Lint warning 715*/
    payload_size = payload_size;
    XCGetXconnByType(&xconn, XCONNTYPE_VOD_PLAYBACK);

    if(xconn == xconnection)
    {
        switch(event)
        {
            case SHIM_IP_VOD_EV_BOF:
                status = (STATUS)STREAM_REACHED_START;
            break;

            case SHIM_IP_VOD_EV_EOF:
                status = (STATUS)STREAM_REACHED_END;
            break;

            case SHIM_IP_VOD_EV_TIMEOUT:
            default:
                status = (STATUS)STREAM_ERROR;
            break;
        }
		if(OK == PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object))
		{
		    PLAYER_PostGenericMsgPlayerTask(player_object, session_object, SVM_EV_STREAM_EDGE_STATUS, status);

		    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VodServmonCallback", "SUCCESS!!!"));
		}
		else
		{
			IP_STREAMING_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE," VodServmonCallback", "FAILED to find the Player session !!!"));
		}
    }
    else
    {
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," VodServmonCallback", "FAILED!!!"));
    }
    return;
}

#else
/*******************************************************************************
 *  Function Name : ActionSVMPlayerDecoderControl
 *  Description   : Handles stopping of Audio and Video decoding.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerDecoderControl(void *pload)
{
    STATUS status = OK;

   SVM_PL_PLAYER_DECODER_CONTROL *payload = (SVM_PL_PLAYER_DECODER_CONTROL *)pload;
   CORE_CONNECTION *pcc;        /* XTV_VOD_PORTING_FROM_XTEND */
   XC_IPFE_PRODUCER *prod;
   LONG speed_num;

    if(OK == XCGetCoreConnection(payload->xconnection, &pcc))
    {
        prod = (XC_IPFE_PRODUCER *)pcc->pprod;
        speed_num = payload->speed_num*1000;

        switch(payload->decoding_state)
        {

            case STOP_AV_DECODING:
                 status = HDISetPlaySpeedXt(prod->play_info.ipfe_play_tag, speed_num);
                break;
            case START_AV_DECODING:
            case RESET_AV_DECODING:
            default:
               break;
        }
    }
    else
    {
        /*status = NOT_OK;*/
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerDecoderControl", "FAILURE !!! - XConnection invalid "));
    }
    return status;
}

/*******************************************************************************
 *  Function Name : ActionSVMPlayerStop
 *  Description   : Sends EV_PFM_STOP to the PFM.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerStop(void *pload)
{
    OS_STATUS os_status = OS_NO_ERR;
    STATUS status = OK;
    SVM_PL_PLAYER_STOP *payload = (SVM_PL_PLAYER_STOP *)pload;
    SVM_PL_PFM_EVENT pl;
    USHORT pfm_state;
    CORE_CONNECTION *pcc;
    XC_IPFE_PRODUCER *prod;

    IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE," ActionSVMPlayerStop", "Stop entered XConnection = %d", payload->xconnection));

    pfm_state = GetPFMState();

    if( pfm_state & PFM_PAUSED )
    {
        if(OK == XCGetCoreConnection(payload->xconnection, &pcc))
        {
            prod = (XC_IPFE_PRODUCER *)pcc->pprod;
            HDISetPlaySpeedXt();
            pfm_state = pfm_state & (~PFM_PAUSED);
            SetPFMState(pfm_state);
        }
    }

    /* Clear the IP service lookup table */
    status = ClearIPServiceLookupTable();

    if (status == OK)
    {
        /* Inform PFM about Player stop */
        pl.xconnection = payload->xconnection;
        pl.player_object = payload->player_object;
        pl.session_object = payload->session_object;
        os_status = OSQEasyPostDlyLoop(&pl,
                                       sizeof(pl),
                                       PFM_EV_QUEUE,
                                       SVM_TASK, PFM_TASK, SVM_EV_PFM_STOP, 1, 0);

        if(os_status != OS_NO_ERR)
        {
            status = ERROR;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : ActionSVMPlayerSetSpeed
 *  Description   : Handles all driver interactions for trick modes.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerSetSpeed(void *pload)
{
    STATUS status = OK;
    SVM_PL_PLAYER_SET_SPEED *payload = (SVM_PL_PLAYER_SET_SPEED *)pload;
    SVM_PL_PFM_EVENT pl;
    ULONG event_to_send = EV_NONE;

    pl.xconnection = payload->xconnection;
    pl.player_object = payload->player_object;
    pl.session_object = payload->session_object;

    if (GetPFMState()& PFM_PAUSED)
    {
        SetPFMState(GetPFMState()&(~PFM_PAUSED));
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerSetSpeed", "event_to_send = SVM_EV_PFM_RESUME"));
        event_to_send = SVM_EV_PFM_RESUME;
    }

    if (payload->jump == TRUE)
    {
        USHORT pfm_state;

        pfm_state = GetPFMState();
        pfm_state = pfm_state | PFM_STOPPED;
        pfm_state = pfm_state | PFM_SETPOSITION;
        SetPFMState(pfm_state);
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerSetSpeed", "set PFM_STOPPED|PFM_SETPOSITION"));
    }

    if (payload->requested_speed_num == PAUSE_SPEED)
    {
        SetPFMState(GetPFMState()|PFM_PAUSED);
        event_to_send = SVM_EV_PFM_PAUSE;
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerSetSpeed", "set PFM_PAUSED"));
    }
    else if (payload->requested_speed_num == RESUME_SPEED)
    {
        USHORT pfm_state = GetPFMState();
        if ((pfm_state & PFM_FAST_FWD) || (pfm_state & PFM_REWIND))
        {
            pfm_state = pfm_state | PFM_STOPPED;
            pfm_state = pfm_state & (~PFM_FAST_FWD);
            pfm_state = pfm_state & (~PFM_REWIND);
            SetPFMState(pfm_state);
            IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerSetSpeed", "PFM_STOPPED, ~PFM_FAST_FWD,~PFM_REWIND"));
        }

    }
    else if (payload->requested_speed_num > 0)
    {
        USHORT pfm_state;
        pfm_state = GetPFMState();
        pfm_state = pfm_state | PFM_STOPPED;
        pfm_state = pfm_state | PFM_FAST_FWD;

        SetPFMState(pfm_state);
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerSetSpeed", "PFM_STOPPED|PFM_FAST_FWD"));
    }
    else if (payload->requested_speed_num < 0)
    {
        USHORT pfm_state;
        pfm_state = GetPFMState();
        pfm_state = pfm_state | PFM_STOPPED;
        pfm_state = pfm_state | PFM_REWIND;

        SetPFMState(pfm_state);
        IP_STREAMING_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionSVMPlayerSetSpeed", "PFM_STOPPED|PFM_REWIND"));
    }
    if (status == OK && event_to_send != EV_NONE)
    {
        /* Inform PFM about Pause / Resume */
        OSQEasyPostDlyLoop(&pl, sizeof(pl), PFM_EV_QUEUE,
                            SVM_TASK, PFM_TASK, event_to_send, 1, 0);
    }

    return status;
}

/*******************************************************************************
 *  Function Name : ActionSVMPlayerPlay
 *  Description   : Triggers the PFM play.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
STATUS ActionSVMPlayerPlay(void *pload)
{
    SVM_PL_PFM_EVENT *payload = (SVM_PL_PFM_EVENT *)pload;
    USHORT pfm_state;

    if(GetPFMState() & PFM_END_OF_STREAM)
    {
        pfm_state = ( (GetPFMState()) & (~PFM_END_OF_STREAM) );
    }
    else if(GetPFMState() & PFM_BEGIN_OF_STREAM)
    {
        pfm_state = ( (GetPFMState()) & (~PFM_BEGIN_OF_STREAM) );
    }

    SetPFMState(pfm_state);

    /* Ask PFM to play */
    OSQEasyPostDlyLoop(payload, sizeof(SVM_PL_PFM_EVENT), PFM_EV_QUEUE,
                            SVM_TASK, PFM_TASK, SVM_EV_PFM_PLAY, 1, 0);
    return OK;
}
#endif

#endif

#else /**/
static char dummy = 0;
#endif /* #if ( defined IP_VOD_PLAYER_USED || defined ENABLE_HTTP_PLAYER) */

