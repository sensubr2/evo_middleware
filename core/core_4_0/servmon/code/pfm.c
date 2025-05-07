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
*  Project Name        :  VOD Over IP
*  Task/Module Name    :  Service Monitor
*  File Name           :  pfm.c
*  Author              :  Felix J
*  Originated          :  26/Oct/2005
*
*  Description         :  Play from Memory module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   natarajanb  $$Date:   Aug 14 2007 14:00:38  $
*
******************************************************************************/
#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)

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
#include "hdiaudio.h"
#include "hdiscart.h"
#include "hdievent.h"
#include "hdiipstr.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apicontext.h"
#include "apiprov.h"

/* Intermodule includes*/
#include "coretask.h"
#include "xt_t048.h"
#include "svmevent.h"
#include "play.h"
#include "plevent.h"
#include "pfm.h"
#include "dbm_if.h"
#include "coredbg.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "vcal.h"
#include "vodsupt.h"

/* Intramodule includes*/
#include "svmplayr.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"

#define RECM_PAYLOAD_START_OFFSET_IN_TS    		(8)
#define PARITY_OFFSET_IN_RECM_PAYLOAD      		(1)
#define RECM_PAYLOAD_SIZE                  				(180)
#define READY_TO_PLAY_TIMEOUT  					(70)

#define PAUSE_SPEED     (0)
#define RESUME_SPEED    (1)

ULONG dma_buffer[32 * 1024];
ULONG demux_buff_size;
extern BOOLEAN f_ip_streaming_on;

OS_EVENT *PFM_EV_QUEUE;
static USHORT pfm_state = 0;
static DEVICE_NO demux_no;
#ifdef OCT_USED
#define VCAL_READ_CHUNK_SIZE	(676 * 188) /*Passing in-terms of 188 chunks. Should be concluded later - to get the same size for all Core Projects*/
#else
#define VCAL_READ_CHUNK_SIZE	(demux_buff_size)
#endif /* OIG_USED */

STATUS NotifyPfmVodConnConnected(ULONG xconn, XCONN_CONNECT_RESULT reason);

static void SendToDemux(DEVICE_NO demux_no, ULONG data_len);
static void WaitForReadyToPlay(ULONG timeout);
extern LONG VCALReadData(ULONG handle,UBYTE *buffer, ULONG size);
static void ActionPFMXConnCreated(XCONNECTION xconn, PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static void ConstructEMMRequestURL(UBYTE *emm_url, ULONG emm_group_ip, USHORT emm_port);
static void ActionPFMResume(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object);
static void ActionPFMStart(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, SERVICE_REF serv_ref);
extern void CA_SetEMMReception(ULONG xconnection, UBYTE *url);
extern STATUS VCALGetScale(ULONG client_handle, LONG * scale, USHORT * player_error_code, UBYTE * extended_error_info);
/*******************************************************************************
 *
 *  Function Name : GetPFMState
 *  Description   : Returns the PFM state.
 *
 ******************************************************************************/
USHORT GetPFMState(void)
{
    return pfm_state;
}

/*******************************************************************************
 *
 *  Function Name : SetPFMState
 *  Description   : Sets the PFM state.
 *
 ******************************************************************************/
void SetPFMState(USHORT state)
{
    OSEnterCritical();
    pfm_state = state;
	OSExitCritical();
}

/*******************************************************************************
 *  Function Name : ConstructEMMRequestURL
 *  Description   : Constructs the EMM request URL, which is of the format
 *                  "igmp://10.201.43.45:4005" i.e igmp://ipaddress:port
 *
 *  Parameters    : Input : emm_url - Where the constructed URL is to be copied into.
 *                          emm_group_ip - Multicast IP address for EMM reception.
 *                          emm_port - port to listent to for EMMs.
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void ConstructEMMRequestURL(UBYTE *emm_url, ULONG emm_group_ip, USHORT emm_port)
{
    char *p_str;
    char string_port[10];

    /* Assign a pointer to the return URL buffer */
    p_str = (char *)emm_url;

    *p_str = '\0';
    strcat((char *)p_str, "igmp://");

    /* Convert the IP address in ULONG to dotted decimal */
    strcat(p_str, ((char *)inet_ntoa(ntohl(emm_group_ip))));

    /* Append the EMM multicast port */
    strcat(p_str, ":");
    sprintf(string_port, "%d", emm_port);
    strcat(p_str, string_port);

    return;
}

/*******************************************************************************
 *  Function Name : ActionPFMPlay
 *  Description   : Handler for EV_PFM_PLAY
 *                  Reads data and sends it to the demux.
 *
 *  Parameters    : Input : Player handle & Session handle
 *
 *  Returns       : STATUS
 ******************************************************************************/
static STATUS ActionPFMPlay(XCONNECTION xconn, PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    SVM_PL_PFM_EVENT pfm_ev;
    ULONG client_handle = 0;
    LONG read_size = 0, scale = 0;
    UBYTE err;
    UBYTE extended_error_info;
    USHORT player_error_code;
	USHORT set_ret;

    OSSemPend(client_sync_sem, 0, &err);

    if (IsIPStreamingOn() &&
        !(GetPFMState() & PFM_PAUSED) &&
        !(GetPFMState() & PFM_END_OF_STREAM) &&
        !(GetPFMState() & PFM_BEGIN_OF_STREAM) &&
        !(GetPFMState() & PFM_HIGH_THRESH_HOLD_REACHED))
    {
    	if(NULL == session_object)
    	{
		CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay","NULL Session Object"));
    	}
        else
        {
        client_handle = session_object->vod_client_handle;
        }

        pfm_ev.xconnection = xconn;
        pfm_ev.player_object = player_object;
        pfm_ev.session_object = session_object;

        /* Have a close look, Do we pass 4 * 512 * 1024 = 2 MB buffer here? */
        if((read_size = VCALReadData(client_handle, (UBYTE *)dma_buffer, VCAL_READ_CHUNK_SIZE)) > 0)
        {
           if((GetPFMState() & PFM_STOPPED)&& (GetPFMState() & PFM_STREAM_DISCONTINUITY))
           {
              ULONG position;

              position = session_object->position_in_msec;

              /* In case of a jump */
              if(GetPFMState() & PFM_SETPOSITION)
              {
                   SetPFMState(GetPFMState()& (~PFM_SETPOSITION));
              }

              VCALGetScale(client_handle, &scale, &player_error_code, &extended_error_info);
              SetPFMState(GetPFMState()| PFM_AWAITING_CW_READY);

              PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", "CA_SetPlayPosition, speed %d, position %d, xconn [%d] \n",scale,position,xconn));
              set_ret = CA_SetPlayPosition(xconn, position, (int)scale);
              PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", "CA_SetPlayPosition returned %d",set_ret));

              SetPFMState(GetPFMState() & (~PFM_STREAM_DISCONTINUITY));
              WaitForReadyToPlay((ULONG)(READY_TO_PLAY_TIMEOUT+230));
              PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", "ReadyToPlay received"));
           }

           if((!(GetPFMState() & PFM_STREAM_DISCONTINUITY)) && (!(GetPFMState() & PFM_STOP_SEND_TO_DEMUX)))
           {
		        SendToDemux(demux_no, read_size);
           }

           OSQEasyPost(&pfm_ev, sizeof(pfm_ev), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_PLAY);
       }
       else if(read_size == -1)
       {
            PL_PLAYER_STREAM_STATUS_CHANGE pload;
            PLAYER_STREAM_STATUS stream_status;
            USHORT pfm_state;

            pload.player_handle = player_object->player_handle;
            pload.session_handle = session_object->session_handle;

            stream_status = session_object->stream_status;
            VCALGetScale(client_handle, &scale, &player_error_code, &extended_error_info);

             pfm_state = GetPFMState();
             /* If we were doing fast-forward or play, we reached the end of stream */
            if ((stream_status == STREAM_FF) || (stream_status == STREAM_PLAY) || (stream_status == STREAM_REWIND))
            {
                if(scale >= 0)
                {
                SetPFMState(pfm_state | PFM_END_OF_STREAM);
                pload.stream_status = STREAM_REACHED_END;

				PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", "PFM_END_OF_STREAM\n"));
            }
                else
            {
                SetPFMState(pfm_state | PFM_BEGIN_OF_STREAM);
                pload.stream_status = STREAM_REACHED_START;
                }
                player_error_code = OK;
				PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", "PFM_BEGIN_OF_STREAM\n"));
            }
            else /* Error */
            {
                player_error_code = IP_PLAYER_ERROR;
                pload.stream_status = STREAM_ERROR;
            }

            session_object->stream_status = pload.stream_status;
            session_object->player_error = player_error_code;

            PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", "STREAM_STATUS CHANGE - State %d \n", pload.stream_status));

            /* This should be posted to the iEngine and then to the Player Application */
            OSQEasyPost(&pload, sizeof(pload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STREAM_STATUS_CHANGE);

       }
       else if(read_size == -2)
       {
            PL_PLAYER_STREAM_STATUS_CHANGE pload;
            pload.player_handle = player_object->player_handle;
            pload.session_handle = session_object->session_handle;
            pload.stream_status = STREAM_ERROR;

            PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMPlay", " EV_PFM_CRITICAL_ERROR occurred"));

            session_object->stream_status = STREAM_ERROR;
            session_object->player_error = IP_PLAYER_CRITICAL_ERROR;

            OSQEasyPost(&pload, sizeof(pload), APP_EV_QUEUE, OSGetTaskID(), APP_TASK, EV_PLAYER_STREAM_STATUS_CHANGE);
       }

    }

    OSSemPost(client_sync_sem);

    return OK;
}

/*******************************************************************************
 *  Function Name : ActionPFMPause
 *  Description   : Handler for EV_PFM_PAUSE
 *
 *  Parameters    : Input : Player handle & Session handle
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void ActionPFMPause(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    player_object = player_object;
    session_object = session_object;
}

/*******************************************************************************
 *  Function Name : ActionPFMResume
 *  Description   : Handler for EV_PFM_RESUME
 *                  Sends an event to the PFM to start playing again.
 *
 *  Parameters    : Input : Player handle & Session handle
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void ActionPFMResume(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    SVM_PL_PFM_EVENT pfm_ev;
    pfm_ev.player_object = player_object;
    pfm_ev.session_object = session_object;
    pfm_ev.xconnection = XCGetDefaultDecoderXconnection();

    OSQEasyPost(&pfm_ev, sizeof(pfm_ev), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_PLAY);
}

/*******************************************************************************
 *  Function Name : ActionPFMStart
 *  Description   : Handler for EV_PFM_START
 *                  Routes IP data to demux and informs the Player task
 *                  about the first chunk of data having been sent to the
 *                  demux.
 *
 *  Parameters    : Input : Player handle & Session handle
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void ActionPFMStart(PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object, SERVICE_REF serv_ref)
{
    XCONNECTION xconn;

    /* Configure XConnection & wait for EV_PFM_XCONN_RESOURCES_ALLOCATED
       event to start the data pumping to the demux */

    if(XCGetXconnByType(&xconn, XCONNTYPE_VOD_PLAYBACK) == OK)
    {
        SVM_PL_PFM_EVENT pfm_ev;

        PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMStart", "PFM_BEGIN_OF_STREAM: xconn %d ", xconn));

        pfm_ev.xconnection = session_object->xconn;
        pfm_ev.player_object = player_object;
        pfm_ev.session_object = session_object;

        SetPFMState(0);

        OSQEasyPost(&pfm_ev, sizeof(pfm_ev), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_PLAY);
    }

    else
    {
        SetPFMState(0);

        if(OK == VOD_CONN_Configure(serv_ref, &xconn))
        {
            session_object->xconn = xconn;

            PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMStart", "SUCCESS!! XConnection configure called, Waiting for resource allcation completion:xconn [%d] ",xconn));
        }
        else
        {
            PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMStart", "FAILURE!! XConnection configuration ERROR "));
        }
    }

}

/*******************************************************************************
 *  Function Name : ActionPFMStop
 *  Description   : Handler for EV_PFM_STOP
 *                  Routes satellite data to demux again.
 *
 *  Parameters    : Input : Player handle & Session handle
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void ActionPFMStop(XCONNECTION xconn, PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    CA_SetEMMReception(0, NULL);

    /* Forcely disable and enable CAT and this will also trigger X_CATInvalid() and
    X_NewCATDescripto() so that EMM reception will start soon after the switch from
    the IP to satellite mode */
    /* CA_ForceDisableAndEnableCAT(); - May not be required for xTV */

    PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMStop", "About to close xConnection %d associated....", xconn));

    VOD_CONN_Stop(xconn);

    f_ip_streaming_on = FALSE;

}

/*******************************************************************************
 *  Function Name : SendToDemux
 *  Description   : Calls the drivers to send data to the demux.
 *
 *  Parameters    : Input : data_len - Length of data to be sent.
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void SendToDemux(DEVICE_NO demux_no, ULONG data_len)
{
	HDI_STATUS status = NOT_OK;
    if((status = HDISendDataToDemuxXt(demux_no, (UBYTE*)dma_buffer, data_len)) != OK)
    {
         PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SendToDemux", "Failure ...."));
    }
}

/*******************************************************************************
 *
 *  Function Name : IsIPStreamingOn
 *  Description   : Returns whether IP streaming in ON or NOT.
 *
 ******************************************************************************/
BOOLEAN IsIPStreamingOn(void)
{
    return (f_ip_streaming_on);
}

/*******************************************************************************
 *  Function Name : ActionPFMXConnResourcesAllocated
 *  Description   :
 *
 *  Parameters    :
 *
 *  Returns       : STATUS
 ******************************************************************************/
static void ActionPFMXConnResourcesAllocated(XCONNECTION xconn, PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    SVM_PL_PFM_EVENT pfm_ev;
    ULONG emm_group_ip;
    USHORT emm_port;
    UBYTE emm_url[60];
    CORE_CONNECTION *pcc;
    HDI_STATUS status;

    pfm_ev.xconnection = xconn;
    pfm_ev.player_object = player_object;
    pfm_ev.session_object = session_object;

    if(OK == XCGetCoreConnection(xconn, &pcc))
    {
        demux_no = pcc->pdemux->device_no;
        demux_buff_size = pcc->pdemux->input_buffer_size;

#ifdef OCT_USED
        /* Set the EMM reception via IP - May not be needed for XTv */
        if(OK == DBMAN_OCT_GetEmmGroup(0, &emm_group_ip, &emm_port))
        {
            ConstructEMMRequestURL(emm_url, emm_group_ip, emm_port);
        }
#endif /*OIG_USED*/

        CA_SetEMMReception(0, emm_url);

        f_ip_streaming_on = TRUE;


        status = HDISetDemuxInputThresholdXt(demux_no, 2310144, 770048);

        PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMXConnResourcesAllocated", "HDISetDemuxInputThresholdXt ret [%d]", status));




        PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"ActionPFMXConnResourcesAllocated", "INFORMATION !!! DemuxNo = %d - Bufffer Size Demux=%d",
                                                                        demux_no,
                                                                        demux_buff_size));

        OSQEasyPost(&pfm_ev, sizeof(pfm_ev), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_PLAY);
    }

}

/*******************************************************************************
 *  Function Name : ActionPFMXConnCreated
 *  Description   :
 *
 *  Parameters    :
 *
 *  Returns       : STATUS
 ******************************************************************************/

static void ActionPFMXConnCreated(XCONNECTION xconn, PLAYER_CLASS *player_object, PLAYER_SESSION_CLASS *session_object)
{
    SVM_PL_PFM_EVENT pfm_ev;

    VOD_CONN_Run(xconn);

    pfm_ev.xconnection = xconn;
    pfm_ev.player_object = player_object;
    pfm_ev.session_object = session_object;

    OSQEasyPost(&pfm_ev, sizeof(pfm_ev), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_PLAY);
}

/*******************************************************************************
 *  Function Name : PlayFromMemoryTask
 *  Description   : Task which handles all PFM messages.
 *
 *  Parameters    : Input :
 *
 *  Returns       : None
 ******************************************************************************/
void PlayFromMemoryTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    void *payload;
    ULONG task_event = 0;
    PLAYER_CLASS *player_object;
    PLAYER_SESSION_CLASS *session_object;
    XCONNECTION xconn;

    pdata = pdata;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &err);
    OSSemPost(task_sync_sem);

    for (;;)
    {
        msg = OSQPend(PFM_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if (err != OS_TIMEOUT)
        {
            task_event = msg->msg_ev;
            payload = msg->msg_pl;

            switch (task_event)
            {
                case SVM_EV_PFM_START:
                    player_object = ((SVM_PL_PFM_START *)payload)->player_object;
                    session_object = ((SVM_PL_PFM_START *)payload)->session_object;
                    ActionPFMStart(player_object, session_object, ((SVM_PL_PFM_START *)payload)->serv_ref);
                    break;
                case SVM_EV_PFM_PAUSE:
                    player_object = ((SVM_PL_PFM_EVENT *)payload)->player_object;
                    session_object = ((SVM_PL_PFM_EVENT *)payload)->session_object;
                    ActionPFMPause(player_object, session_object);
                    break;
                case SVM_EV_PFM_RESUME:
                    player_object = ((SVM_PL_PFM_EVENT *)payload)->player_object;
                    session_object = ((SVM_PL_PFM_EVENT *)payload)->session_object;
                    ActionPFMResume(player_object, session_object);
                    break;
                case SVM_EV_PFM_STOP:
                    xconn = ((SVM_PL_PFM_EVENT *)payload)->xconnection;
                    player_object = ((SVM_PL_PFM_EVENT *)payload)->player_object;
                    session_object = ((SVM_PL_PFM_EVENT *)payload)->session_object;
                    ActionPFMStop(xconn, player_object, session_object);
                    break;
                case SVM_EV_PFM_PLAY:
                    player_object = ((SVM_PL_PFM_EVENT *)payload)->player_object;
                    session_object = ((SVM_PL_PFM_EVENT *)payload)->session_object;
                    xconn = ((SVM_PL_PFM_EVENT *)payload)->xconnection;
                    ActionPFMPlay(xconn, player_object, session_object);
                    break;
                case SVM_EV_PFM_XCONN_RESOURCES_ALLOCATED:
                    PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayFromMemoryTask", "PFM GOT SVM_EV_PFM_XCONN_RESOURCES_ALLOCATED"));
                    xconn = *((XCONNECTION *)payload);

                    PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);
                    ActionPFMXConnResourcesAllocated(xconn, player_object, session_object);
                    break;
                case SVM_EV_PFM_XCONN_CREATED:
                    PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PlayFromMemoryTask", "PFM GOT SVM_EV_PFM_XCONN_CREATED"));
                    xconn = ((SVM_PL_PFM_EVENT *)payload)->xconnection;
                    player_object = ((SVM_PL_PFM_EVENT *)payload)->player_object;
                    session_object = ((SVM_PL_PFM_EVENT *)payload)->session_object;
                    ActionPFMXConnCreated(xconn, player_object, session_object);
                    break;
                default:
                    break;
            }
            OSFreeMsgBuffer(msg);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : COREDemuxHighThresholdReachedXt
 *
 *  Description   :
 *			    Drivers informs CORE about the low threshold level on the specified demux
 *  Parameters    :
 *				DEVICE_NO - Demux device no
 *  Returns       :
 *
 *
 ******************************************************************************/
HDI_STATUS COREDemuxHighThresholdReachedXt(DEVICE_NO demux)
{

     XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDemuxHighThresholdReachedXt", "%d", demux));

    if(TRUE == IsIPStreamingOn())
    {
        SetPFMState(GetPFMState() | PFM_HIGH_THRESH_HOLD_REACHED);
    }

	return OK;
}

/*******************************************************************************
 *
 *  Function Name : COREDemuxLowThresholdReachedXt
 *
 *  Description   :
 *			    Drivers informs CORE about the low threshold level on the specified demux
 *  Parameters    :
 *				DEVICE_NO - Demux device no
 *  Returns       :
 *
 *
 ******************************************************************************/
HDI_STATUS COREDemuxLowThresholdReachedXt(DEVICE_NO demux)
{
    PLAYER_CLASS *player_object;
    PLAYER_SESSION_CLASS *session_object;
    SVM_PL_PFM_EVENT pfm_ev;
    XCONNECTION xconn;

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"COREDemuxLowThresholdReachedXt", "%d",demux));

    if(TRUE == IsIPStreamingOn())
    {
        xconn = XCGetDefaultDecoderXconnection();

        PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

        pfm_ev.xconnection = xconn;
        pfm_ev.player_object = player_object;
        pfm_ev.session_object = session_object;

        SetPFMState(GetPFMState() & (~PFM_HIGH_THRESH_HOLD_REACHED));

        OSQEasyPost(&pfm_ev, sizeof(pfm_ev), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_PLAY);
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : COREVideoLowThresholdReached
 *  Description   : Obsolete. Was used with the old driver design.
 *
 ******************************************************************************/
HDI_STATUS COREVideoLowThresholdReached(ULONG size)
{
    return (OK);
}

/*******************************************************************************
 *
 *  Function Name : COREAudioLowThresholdReached
 *  Description   : Obsolete. Was used with the old driver design.
 *
 ******************************************************************************/
HDI_STATUS COREAudioLowThresholdReached(ULONG size)
{
    return (OK);
}


/*******************************************************************************
 *  Function Name : WaitForReadyToPlay
 *
 *  Description   : Waits for the ReadyToPlay event from the verifer
 *                  Incase of a timeout, calls CoreReadyToPlay
 *  Parameters    :
 *
 *  Returns       : None
 ******************************************************************************/
static void WaitForReadyToPlay(ULONG timeout)
{
   BOOLEAN timed_out = FALSE;
   ULONG start_ticks;

   start_ticks = OSTimeGet();

   while((GetPFMState() & PFM_AWAITING_CW_READY) &&
         !(timed_out = Util_IsTimedOut(start_ticks, timeout)) )
   {
        OSTimeDly(3);
   }

   if(timed_out)
   {
       CORE_ReadyToPlay(0);
       VCAL_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"WaitForReadyToPlay", "Timed Out waiting for ReadyToPlay from verifier "));
   }
   return;
}


/*******************************************************************************
 *
 *  Function Name : NotifyPfmVodConnConnected
 *  Description   : This notification function is called whenever there is XConnection state
 *            chagnes to the conneted state - ie when PMT arrives
 *
 *  Parameters    :
 *            XCONNECTION : xconnection for which PMT arrived
 *            XCONN_CONNECT_RESULT : Result of the connection
 *
 *  Changes       : None
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS NotifyPfmVodConnConnected(ULONG xconn, XCONN_CONNECT_RESULT reason)
{
    SVM_PL_PFM_EVENT pfm_ev_xconn_created = {0};
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *session_object = NULL;

    if(XCONN_CONNECT_RESULT_OKAY == reason)
    {
        PLAYER_FindSessionByXConnection(xconn, &player_object, &session_object);

        pfm_ev_xconn_created.xconnection = xconn;
        pfm_ev_xconn_created.player_object = player_object;
        pfm_ev_xconn_created.session_object = session_object;

        OSQEasyPost(&pfm_ev_xconn_created, sizeof(pfm_ev_xconn_created), PFM_EV_QUEUE, OSGetTaskID(), PFM_TASK, SVM_EV_PFM_XCONN_CREATED);

        PFM_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"NotifyPfmVodConnConnected", "Result = %d",reason));
    }
    else
    {
    /* Decide what to do in failure case */
    }

    return OK;
}

/*******************************************************************************
 *  Function Name : GetLastVideoPTS
 *  Description   : Gets the Video PTS from the drivers & converts it to a 32 bit
 *                  value.
 *
 *  Parameters    : Input :
 *
 *  Returns       : STATUS
 ******************************************************************************/
ULONG GetLastVideoPTS()
{
    PTS last_pts;
    ULONG pts_32;
    HDI_STATUS status;

    /* Get Last Video PTS */
    status = HDIGetVideoPTSXt(0, &last_pts);

    /* Convert it to 32 bits */
    pts_32 = (ULONG)((ULONG)last_pts.pts_value[3] | ((ULONG)last_pts.pts_value[2] << 8) \
                   | ((ULONG)last_pts.pts_value[1] << 16) \
                   |((ULONG)last_pts.pts_value[0] << 24));

    return pts_32;
}
#endif /* IP_VOD_PLAYER_USED */

