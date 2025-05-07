/*****************************************************************************
        Copyright (c) Synamedia Limited

        P R O P R I E T A R Y & C O N F I D E N T I A L

        The copyright of this code and related documentation together with
        any other associated intellectual property rights are vested in
        Synamedia Limited and may not be used except in accordance with the terms
        of the licence that you have entered into with Synamedia Limited.
        Use of this material without an express license from Synamedia Limited
        shall be an infringement of copyright and any other intellectual
        property rights that may be incorporated with this material.
    *******************************************************************************
    *
    * Project Name             : FFV
    * Task/Module Name         : MW Process
    * File Name                : Ffvmanager.c
    * Author                   : Suman
    * Description              : Process FFV voice data and send backs  to VIM.
***********************************************************************************/

#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>


/* POSIX headers. */
#include <sys/mman.h>
#include <poll.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "ucos.h"

#include "apiipc.h"
#include "process.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "voiceinputmanager.h"
#include "ffvmanager.h"
#include "ffvdebug.h"
#include "ffvipc.h"
#include "xaudioipc.h"
#include "xechoipc.h"

#define FFVM_DISPATCHER_TASK_PRIORITY        232
#define FFVM_DISPATCHER_TASK_STACK_SIZE      (16*1024)
#define FFVM_DISPATCHER_QUEUE_SIZE  8

static BOOLEAN  f_ffvm_init = FALSE;
static void *f_ffvm_queue[FFVM_DISPATCHER_QUEUE_SIZE];
OS_EVENT *FFVM_EV_QUEUE = NULL;

static NotificationEventhandler notification_handler = NULL;

static void FFVM_EventHandler(ULONG event, void *payload);
void FFVM_EventDispatcherTask(void *data);

/******************************************************************************
 * Function:      FFVM_Initialise()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Initialize FFVM.
 ******************************************************************************/
STATUS FFVM_Initialise()
{
    STATUS status = NOT_OK;
    pthread_t thread_id;

    do
    {
#ifdef XFFV_DEBUG
        ffv_debug_init();
#endif
        FFV_D_INFO(("FFVM_Initialise"));
        if(0 != FFVIPCClient_Init())
        {
            FFV_D_ERROR(("FFVM_Initialise::FFVIPCClient_Init Failed !!!"));
            break;
        }
        FFV_D_INFO(("FFVM_Initialise::FFVIPCClient_Init Successfull !!!"));

        /* Create FFVM Event Queue */
        if (FFVM_EV_QUEUE == NULL)
        {
            FFVM_EV_QUEUE  = OSQCreate(f_ffvm_queue, (UBYTE)FFVM_DISPATCHER_QUEUE_SIZE);
            if (FFVM_EV_QUEUE == NULL)
            {
                FFV_D_ERROR(("FFVM_Initialise::Creating FFVM Message Queue Failed"));
                break;
            }
        }
        /* Create FFVM Dispatcher Task */
        if (OSTaskCreate(
                    FFVM_EventDispatcherTask,
                    &thread_id,
                    (UBYTE)FFVM_DISPATCHER_TASK_PRIORITY,
                    NULL,
                    NULL,
                    (USHORT)FFVM_DISPATCHER_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            FFV_D_ERROR(("FFVM_Initialise::Creating FFVM Dispatcher Task Failed"));
            break;
        }
        f_ffvm_init = TRUE;
        status = OK;
        FFV_D_INFO(("FFVM_Initialise::Success"));
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      FFVM_Start()
 * Inputs:        clbk
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start FFVM.
 ******************************************************************************/
STATUS FFVM_Start(NotificationEventhandler clbk)
{
    STATUS status = NOT_OK;
    FFV_D_INFO(("FFVM_Start"));
    do
    {
        if(f_ffvm_init == FALSE)
        {
            FFV_D_ERROR(("FFVM_Start:: FFV Manager Not Initialized!!!"));
            break;
        }
        if(XAUDIO_ClientConfigureAudio())
        {
            FFV_D_ERROR(("FFVM_Start::XAUDIO_ClientConfigureAudio Failed"));
            break;
        }
        if(XECHO_ClientInit())
        {
            FFV_D_ERROR(("FFVM_Start::XECHO_ClientInit Failed"));
            break;
        }
        notification_handler = clbk;
        status = OK;
        FFV_D_INFO(("FFVM_Start::Success"));
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      FFVM_Register_Client()
 * Inputs:        client_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   FFVM_Register_Client.
 ******************************************************************************/
STATUS FFVM_Register_Client(USHORT client_id)
{
    STATUS status = NOT_OK;

    FFV_D_INFO(("FFVM_Register_Client::client_id=%d",client_id));
    if((f_ffvm_init == TRUE) &&
        (0 == XAUDIO_ClientRegister(client_id)))
    {
        status = OK;
    }
    return status;
}

/******************************************************************************
 * Function:      FFVM_Start_Audio()
 * Inputs:        client_id
 *                ffvm_audio_src_type
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   FFVM_Start_Audio.
 ******************************************************************************/
STATUS FFVM_Start_Audio(USHORT client_id, FFVM_AUDIO_FORMAT_TYPE ffvm_audio_src_type)
{
    STATUS status = NOT_OK;
    XAUDIO_FORMAT_TYPE audio_format = XAUDIO_FORMAT_TYPE_UNKNOWN;

    FFV_D_INFO(("FFVM_Start_Audio"));
    do
    {
        if(f_ffvm_init == FALSE)
        {
            FFV_D_ERROR(("FFVM_Start_Audio::FFV Manager Not Initialized!!!"));
            break;
        }
        audio_format = ffvm_audio_src_type;
        if(0 != XAUDIO_ClientStartAudio(client_id,audio_format))
        {
            FFV_D_ERROR(("FFVM_Start_Audio::XECHO_ClientStartCapture Failed"));
            break;
        }
        /*REVISIT : XECHO_ClientStartCapture need to be called after configuring
        * audio capture device in FFV mode!
        */
        if(0 != XECHO_ClientStartCapture())
        {
            FFV_D_ERROR(("FFVM_Start_Audio::XECHO_ClientStartCapture Failed"));
            break;
        }
        FFV_D_INFO(("FFVM_Start_Audio::Success!!!"));
        status = OK;
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      FFVM_Stop_Audio()
 * Inputs:        client_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   FFVM_Stop_Audio.
 ******************************************************************************/
STATUS FFVM_Stop_Audio(USHORT client_id)
{
    STATUS status = NOT_OK;
    FFV_D_INFO(("FFVM_Stop_Audio"));
    do
    {
        if(f_ffvm_init == FALSE)
        {
            FFV_D_ERROR(("FFVM_Stop_Audio::FFV Manager Not Initialized!!!"));
            break;
        }
        if(0 != XECHO_ClientStopCapture())
        {
            FFV_D_ERROR(("FFVM_Stop_Audio::XECHO_ClientStopCapture Failed"));
            break;
        }
        if(0 != XAUDIO_ClientStopAudio(client_id))
        {
            FFV_D_ERROR(("FFVM_Stop_Audio::XAUDIO_ClientStopAudio Failed"));
            break;
        }
        status = OK;
        FFV_D_INFO(("FFVM_Stop_Audio::Success !!!"));
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      FFVM_Switch_App_Mode()
 * Inputs:        app_mode
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   FFVM_Switch_App_Mode.
 ******************************************************************************/
STATUS FFVM_Switch_App_Mode(FFVM_APP_MODE req_app_mode)
{
    STATUS status = NOT_OK;
    FFV_D_INFO(("FFVM_Stop_Audio"));
    do
    {
        if(f_ffvm_init == FALSE)
        {
            FFV_D_ERROR(("FFVM_Switch_App_Mode::FFV Manager Not Initialized!!!"));
            break;
        }
        if(req_app_mode == FFVM_APP_MODE_OTT)
        {
            if(0 != XECHO_ClientStopCapture())
            {
                FFV_D_ERROR(("FFVM_Switch_App_Mode::XECHO_ClientStopCapture Failed"));
                break;
            }
            /*TODO: Need to close SHIM capture device*/
            status = OK;
        }
        else if(req_app_mode == FFVM_APP_MODE_CDI)
        {
            if(0 != XECHO_ClientStartCapture())
            {
                FFV_D_ERROR(("FFVM_Switch_App_Mode::XECHO_ClientStartCapture Failed"));
                break;
            }
            /*TODO: Need to re-configure and start the SHIM capture device*/
            status = OK;
        }
        else
        {
            FFV_D_ERROR(("FFVM_Switch_App_Mode:: Requested App Mode not suported!!!"));
            break;
        }
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      FFVM_EventHandler()
 * Inputs:        event
 *                payload
 * Ouputs:        None
 * Returns:       None
 * Description:   FFVM_EventHandler, send the events to VIM.
 ******************************************************************************/
static void FFVM_EventHandler(ULONG event, void *payload)
{
    USHORT client_id = FFVM_INVALID_CLIENT_ID;
    FFVM_Pipe_Event_Payload_t *pld = NULL;
    VIM_VoiceData_t data = {0};

    /*REVISIT : We may need to unify XAUDIO helper & XECHO helper events
    * and send to VIM
    */
    switch(event)
    {
        case FFVM_AUDIO_PIPE_STATE_NOT_AVAILABLE:
        case FFVM_AUDIO_PIPE_STATE_AVAILABLE:
        case FFVM_AUDIO_PIPE_STATE_PUMPING:
        case FFVM_AUDIO_PIPE_STATE_PAUSED:
            pld = (FFVM_Pipe_Event_Payload_t *)payload;
            client_id = pld->client_id;
            data.src_type = VIM_SRC_TYPE_MIC;
            data.pipe_state = pld->pipe_state;
            if(event == FFVM_AUDIO_PIPE_STATE_AVAILABLE)
            {
                strcpy_s(data.audio_pipe_name,VIM_AUDIO_PIPE_NAME_LENGTH,pld->audio_pipe_name);
            }
            break;
        default:
            break;
    }
    if(notification_handler != NULL)
    {
        notification_handler(client_id,(void*)&data);
    }
}

/******************************************************************************
 * Function:      FFVM_EventDispatcherTask()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   FFVM EventDispatcher Task
 ******************************************************************************/
void FFVM_EventDispatcherTask(void *data)
{
    OSMsg *msg = NULL;
    UBYTE err;
    ULONG event = 0;
    void *payload;

    do
    {
        msg = OSQPend(FFVM_EV_QUEUE, OS_NO_TIMEOUT, &err);
        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;
        }
        FFVM_EventHandler(event,payload);
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }while(1);
    return;
}

