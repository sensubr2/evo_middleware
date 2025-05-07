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
    * File Name                : Voiceinputmgr.c
    * Author                   : Suman
    * Description              : Manages Client request and send backs voice dtata.
    ***********************************************************************/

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

#include "voiceinputinit.h"
#include "ffvmanager.h"

/* Logger Macro*/
#ifdef XFFV_DEBUG
    #define VIM_DBG(params)   printf("{%s}{%d}::",__FILE__,__LINE__); printf params; printf("\n");fflush(stdout);
#else
    #define VIM_DBG(params)
#endif

static BOOLEAN  f_vim_init = FALSE;
static void *f_vim_queue[VIM_DISPATCHER_QUEUE_SIZE];
OS_EVENT *VIM_EV_QUEUE = NULL;
static VIM_ClientHandler f_VIMHandler[VIM_MAX_CLIENT] = {0};
static VIM_APP_MODE f_VIMAppMode = VIM_APP_MODE_CDI;
static void VIM_CreateClientId(int *id_number);
static int VIM_GetIdNumber(USHORT clientId);
void VIM_DispatcherTask(void *data);
static void VIM_StartVIMDispatcher(void* pld);
static void VIM_RegisterClientDispatcher(void* pld);
static void VIM_DeRegisterClientDispatcher(void* pld);
static void VIM_StartAudioDispatcher(void* pld);
static void VIM_StopAudioDispatcher(void* pld);
static void VIM_SwitchAppModeDispatcher(void* pld);
static void VIM_AudioPipeStateDispatcher(void* pld);

static VIM_DispatcherHandler f_VIMDispatcher[] =
{
    {VIM_DISPATCHER_EVENT_START_VIM,VIM_StartVIMDispatcher},
    {VIM_DISPATCHER_EVENT_REGISTER_CLIENT, VIM_RegisterClientDispatcher},
    {VIM_DISPATCHER_EVENT_DEREGISTER_CLIENT, VIM_DeRegisterClientDispatcher},
    {VIM_DISPATCHER_EVENT_START_AUDIO,VIM_StartAudioDispatcher},
    {VIM_DISPATCHER_EVENT_STOP_AUDIO,VIM_StopAudioDispatcher},
    {VIM_DISPATCHER_EVENT_SWITCH_APP_MODE,VIM_SwitchAppModeDispatcher},
    {VIM_DISPATCHER_EVENT_RESPONSE_PIPE_STATE,VIM_AudioPipeStateDispatcher}
};

/******************************************************************************
 * Function:      VIM_CreateClientId()
 * Inputs:        None
 * Ouputs:        id_number
 * Returns:       None
 * Description:   Create the ClientId for a registerd Client.
 ******************************************************************************/
static void VIM_CreateClientId(int *id_number)
{
    static int id_num = VIM_MAX_CLIENT;
    if(id_num == VIM_MAX_CLIENT)
    {
        id_num = 0;
    }
    *id_number = id_num;
    /*TODO:- Need to define a logic for generating client_id*/
    f_VIMHandler[id_num].client_id = *id_number;
    id_num +=1;
}

/******************************************************************************
 * Function:      VIM_GetIdNumber()
 * Inputs:        client_id
 * Ouputs:        None
 * Returns:       client number
 * Description:   Get the client handler number for a clientId.
 ******************************************************************************/
static int VIM_GetIdNumber(USHORT clientId)
{
    int id_number = 0;
    do
    {
        if(f_VIMHandler[id_number].client_id == clientId)
        {
            break;
        }
        id_number++;
    }while(id_number < VIM_MAX_CLIENT);
    return id_number;
}

/******************************************************************************
 * Function:      VIM_Initialise()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Initialize VIM.
 ******************************************************************************/
STATUS VIM_Initialise()
{
    STATUS status = NOT_OK;
    pthread_t thread_id;
    int id_num = 0;
    int id_src = 0;

    VIM_DBG(("VIM_Initialise"));
    do
    {
        if(NOT_OK == FFVM_Initialise())
        {
            VIM_DBG(("VIM_Initialise::FFVM_Initialise Failed"));
            break;
        }
        /* Initialize the client Handler*/
        for(id_num=0; id_num < VIM_MAX_CLIENT; id_num++)
        {
            f_VIMHandler[id_num].clientcallbk = NULL;
            f_VIMHandler[id_num].client_id = VIM_INVALID_CLIENT_ID;
            for(id_src = 0; id_src < VIM_SRC_TYPE_MAX; id_src++)
            {
                f_VIMHandler[id_num].voice_data[id_src].src_type = id_src;
                f_VIMHandler[id_num].voice_data[id_src].pipe_state = VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE;
                f_VIMHandler[id_num].voice_data[id_src].vim_mode = VIM_APP_MODE_CDI;
                f_VIMHandler[id_num].voice_data[id_src].audio_pipe_name[0] = '\0';
            }
        }
        /* Create VIM Event Queue */
        if (VIM_EV_QUEUE == NULL)
        {
            VIM_EV_QUEUE  = OSQCreate(f_vim_queue, (UBYTE)VIM_DISPATCHER_QUEUE_SIZE);
            if (VIM_EV_QUEUE == NULL)
            {
                VIM_DBG(("Creating VIM Message Queue Failed"));
                break;
            }
        }
        /* Create VIM Dispatcher Task */
        if (OSTaskCreate(
                    VIM_DispatcherTask,
                    &thread_id,
                    (UBYTE)VIM_DISPATCHER_TASK_PRIORITY,
                    NULL,
                    NULL,
                    (USHORT)VIM_DISPATCHER_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            VIM_DBG(("Creating VIM Dispatcher Task Failed"));
            break;
        }
        status = OK;
        f_vim_init = TRUE;
        VIM_DBG(("VIM_Initialise::Successful!!!!!"));
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      VIM_Start()
 * Inputs:        None
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Start VIM.
 ******************************************************************************/
STATUS VIM_Start(void)
{
    STATUS status = NOT_OK;

    VIM_DBG(("VIM_Start"));
    if (f_vim_init == TRUE)
    {
        if (OSQEasyPost(
                    NULL,
                    (UBYTE)0,
                    VIM_EV_QUEUE,
                    (UBYTE)0XFF,
                    (UBYTE)0XFF,
                    (ULONG)VIM_DISPATCHER_EVENT_START_VIM) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            VIM_DBG(("VIM_Start::Posting Start Event Failed"));
        }
    }
    else
    {
        VIM_DBG(("VIM_Start::VIM Manager Not Alive."));
    }
    VIM_DBG(("VIM_Start::returns %u", status));
    return status;
}

/******************************************************************************
 * Function:      VIM_RegisterClient()
 * Inputs:        client_callback_fn
 * Ouputs:        client_id
 * Returns:       STATUS
 * Description:   Client shall be registered with VIM through this API.
 ******************************************************************************/
STATUS VIM_RegisterClient(USHORT *client_id, VIM_notification_event_handler client_callback_fn)
{
    STATUS status = NOT_OK;
    int idNumber = VIM_MAX_CLIENT;
    VIM_DispatcherRegisterClientPld pld = {0};

    VIM_DBG(("VIM_RegisterClient"));
    if(f_vim_init == TRUE)
    {
        VIM_CreateClientId(&idNumber);
        f_VIMHandler[idNumber].clientcallbk = client_callback_fn;

        pld.client_id = f_VIMHandler[idNumber].client_id;
        VIM_DBG(("VIM_RegisterClient::Client_id=%d",f_VIMHandler[idNumber].client_id));
        if(OSQEasyPost(
                    &pld,
                    sizeof(VIM_DispatcherRegisterClientPld),
                    VIM_EV_QUEUE,
                    0XFF,
                    0XFF,
                    VIM_DISPATCHER_EVENT_REGISTER_CLIENT) == OS_NO_ERR)
        {
            status = OK;
            *client_id = f_VIMHandler[idNumber].client_id;
        }
        else
        {
            VIM_DBG(("VIM_RegisterClient::Posting VIM_DISPATCHER_EVENT_REGISTER_CLIENT Failed"));
        }
    }
    else
    {
        VIM_DBG(("VIM_RegisterClient::VIM Manager Not Alive."));
    }
    VIM_DBG(("VIM_RegisterClient::returns %u", status));
    return status;
}

/******************************************************************************
 * Function:      VIM_EventHandler()
 * Inputs:        client_id, payload
 * Ouputs:        None
 * Returns:       Status
 * Description:   Notifies the VIM events
 ******************************************************************************/
void VIM_EventHandler(int client_id, void *payload)
{
    VIM_VoiceData_t *pld = (VIM_VoiceData_t*)payload;
    VIM_DispatcherPipeStatePld pipe_state_pld = {0};

    pipe_state_pld.client_id = client_id;
    pipe_state_pld.pipe_state_data.pipe_state = pld->pipe_state;
    pipe_state_pld.pipe_state_data.src_type = pld->src_type;
    if(pld->pipe_state == VIM_AUDIO_PIPE_STATE_AVAILABLE)
    {
        strcpy_s(pipe_state_pld.pipe_state_data.audio_pipe_name,VIM_AUDIO_PIPE_NAME_LENGTH,pld->audio_pipe_name);
    }
    if(OSQEasyPost(
                &pipe_state_pld,
                sizeof(VIM_DispatcherPipeStatePld),
                VIM_EV_QUEUE,
                0XFF,
                0XFF,
                VIM_DISPATCHER_EVENT_RESPONSE_PIPE_STATE) == OS_NO_ERR)
    {
        VIM_DBG(("VIM_EventHandler:: VIM_DISPATCHER_EVENT_RESPONSE_PIPE_STATE Posted in Vim event queue"));
    }
    else
    {
        VIM_DBG(("VIM_EventHandler::Posting VIM_DISPATCHER_EVENT_RESPONSE_PIPE_STATE Failed"));
    }
    return;
}
/******************************************************************************
 * Function:      VIM_DeRegisterClient()
 * Inputs:        client_id
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Client may call this API to get de-registered with VIM.
 ******************************************************************************/
STATUS VIM_DeRegisterClient(USHORT client_id)
{
    STATUS status = NOT_OK;
    int id_number = VIM_MAX_CLIENT;
    int itr = 0;

    VIM_DBG(("VIM_DeRegisterClient"));
    if (f_vim_init == TRUE)
    {
        id_number = VIM_GetIdNumber(client_id);
        if((id_number < VIM_MAX_CLIENT) &&
            (f_VIMHandler[id_number].clientcallbk != NULL))
        {
            f_VIMHandler[id_number].client_id = VIM_INVALID_CLIENT_ID;
            f_VIMHandler[id_number].clientcallbk = NULL;
            for(itr = 0; itr < VIM_SRC_TYPE_MAX; itr++)
            {
                f_VIMHandler[id_number].voice_data[itr].pipe_state = VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE;
                f_VIMHandler[id_number].voice_data[itr].audio_pipe_name[0] = '\0';
            }
            status = OK;
            VIM_DBG(("VIM_DeRegisterClient::Deregistered Successfully"));
        }
    }
    else
    {
        VIM_DBG(("VIM_DeRegisterClient::VIM Manager Not Alive."));
    }
    return status;
}

/******************************************************************************
 * Function:      VIM_StartAudio()
 * Inputs:        client_id
 *                voice_src_type
 *                audio_format_type
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Client shall call this API to start capturing of VoiceData.
 ******************************************************************************/
STATUS VIM_StartAudio(USHORT client_id,VIM_SRC_TYPE voice_src_type,VIM_AUDIO_FORMAT_TYPE audio_format_type)
{
    STATUS status = NOT_OK;
    VIM_DispatcherStartAudioPld pld = {0};
    int id_number = VIM_MAX_CLIENT;

    VIM_DBG(("VIM_StartAudio"));
    do
    {
        if(f_vim_init == FALSE)
        {
            VIM_DBG(("VIM_StartAudio :: VIM not initialized!!!"));
            break;
        }
        id_number = VIM_GetIdNumber(client_id);
        if((id_number >= VIM_MAX_CLIENT) ||
            (f_VIMHandler[id_number].clientcallbk == NULL) ||
            (f_VIMHandler[id_number].voice_data[voice_src_type].pipe_state == VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE))
        {
            VIM_DBG(("VIM_StartAudio :: Client Not Registered!!!"));
            break;
        }
        if(f_VIMHandler[id_number].voice_data[voice_src_type].pipe_state == VIM_AUDIO_PIPE_STATE_PUMPING)
        {
            VIM_DBG(("VIM_StartAudio :: Failed to Start the Audio its already in Captured state!!!"));
            break;
        }
        pld.client_id = client_id;
        pld.src_type = voice_src_type;
        pld.audio_format = audio_format_type;
        if(OSQEasyPost(
                    &pld,
                    sizeof(VIM_DispatcherStartAudioPld),
                    VIM_EV_QUEUE,
                    0XFF,
                    0XFF,
                    VIM_DISPATCHER_EVENT_START_AUDIO) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            VIM_DBG(("VIM_StartAudio::Posting VIM_DISPATCHER_EVENT_START_AUDIO Failed"));
        }
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      VIM_StopAudio()
 * Inputs:        client_id
 *                voice_src_type
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Client shall call this API to stop capturing of AudioData.
 ******************************************************************************/
STATUS VIM_StopAudio(USHORT client_id,VIM_SRC_TYPE voice_src_type)
{
    STATUS status = NOT_OK;
    VIM_DispatcherStopAudioPld pld = {0};
    int id_number = VIM_MAX_CLIENT;

    VIM_DBG(("VIM_StopAudio"));
    do
    {
        if(f_vim_init == FALSE)
        {
            VIM_DBG(("VIM_StopAudio :: VIM not initialized!!!"));
            break;
        }
        id_number = VIM_GetIdNumber(client_id);
        if((id_number >= VIM_MAX_CLIENT) ||
            (f_VIMHandler[id_number].clientcallbk == NULL))
        {
            VIM_DBG(("VIM_StopAudio :: Client Not Registered!!!"));
            break;
        }
        if(f_VIMHandler[id_number].voice_data[voice_src_type].pipe_state != VIM_AUDIO_PIPE_STATE_PUMPING)
        {
            VIM_DBG(("VIM_StopAudio :: Failed to Stop the Audio since its not in Captured state!!!"));
            break;
        }
        pld.client_id = client_id;
        pld.src_type = voice_src_type;
        if(OSQEasyPost(
                    &pld,
                    sizeof(VIM_DispatcherStopAudioPld),
                    VIM_EV_QUEUE,
                    0XFF,
                    0XFF,
                    VIM_DISPATCHER_EVENT_STOP_AUDIO) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            VIM_DBG(("Posting VIM_DISPATCHER_EVENT_START_AUDIO Failed"));
        }
    }while(0);
    return status;
}

/***********************************************************************************
 * Function:      VIM_SwitchAppMode()
 * Inputs:        client_id
 *                voice_src_type
 *                app_mode
 * Ouputs:        None
 * Returns:       STATUS
 * Description:   Client shall call this API for switching the app mode.
 ***********************************************************************************/
STATUS VIM_SwitchAppMode(USHORT client_id,VIM_SRC_TYPE voice_src_type,VIM_APP_MODE req_app_mode)
{
    STATUS status = NOT_OK;
    VIM_DispatcherSwitchAppModePld pld = {0};
    int id_number = VIM_MAX_CLIENT;

    VIM_DBG(("VIM_SwitchAppMode"));
    do
    {
        if(f_vim_init == FALSE)
        {
            VIM_DBG(("VIM_SwitchAppMode :: VIM not initialized!!!"));
            break;
        }
        if((req_app_mode < VIM_APP_MODE_CDI) || (req_app_mode >= VIM_APP_MODE_UNKNOWN))
        {
            VIM_DBG(("VIM_SwitchAppMode:: App mode not Supported!!!"));
            break;
        }
        if(f_VIMAppMode == req_app_mode)
        {
            VIM_DBG(("VIM_SwitchAppMode:: VIM is already in {%d} state",req_app_mode));
            break;
        }
        id_number = VIM_GetIdNumber(client_id);
        if((id_number >= VIM_MAX_CLIENT) ||
            (f_VIMHandler[id_number].clientcallbk == NULL) ||
            (f_VIMHandler[id_number].voice_data[voice_src_type].pipe_state == VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE))
        {
            VIM_DBG(("VIM_SwitchAppMode :: Client Not Registered!!!"));
            break;
        }
        if(voice_src_type != VIM_SRC_TYPE_MIC)
        {
            VIM_DBG(("VIM_SwitchAppMode:: Source type is not Mic, so no need of switching the underlying components!!!"));
            status = OK;
            break;
        }
        pld.client_id = client_id;
        pld.src_type = voice_src_type;
        pld.app_mode = req_app_mode;
        if(OSQEasyPost(
                    &pld,
                    sizeof(VIM_DispatcherSwitchAppModePld),
                    VIM_EV_QUEUE,
                    0XFF,
                    0XFF,
                    VIM_DISPATCHER_EVENT_SWITCH_APP_MODE) == OS_NO_ERR)
        {
            status = OK;
        }
        else
        {
            VIM_DBG(("Posting VIM_DISPATCHER_EVENT_SWITCH_APP_MODE Failed"));
        }
    }while(0);
    return status;
}

/******************************************************************************
 * Function:      VIM_StartVIMDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_StartVIMDispatcher.
 ******************************************************************************/
static void VIM_StartVIMDispatcher(void* pld)
{
    VIM_DBG(("VIM_StartVIMDispatcher"));
    if (FFVM_Start(VIM_EventHandler) == OK)
    {
        VIM_DBG(("VIM_StartVIMDispatcher::FFVM_Start Successful"));
    }
    else
    {
        VIM_DBG(("VIM_StartVIMDispatcher::FFVM_Start Failed"));
        f_vim_init = FALSE;
    }
    return;
}

/******************************************************************************
 * Function:      VIM_RegisterClientDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_RegisterClientDispatcher.
 ******************************************************************************/
static void VIM_RegisterClientDispatcher(void *pld)
{
    VIM_DispatcherRegisterClientPld *data = (VIM_DispatcherRegisterClientPld *)pld;

    /* [TODO] We may need to register with other helpers,
    * for other type of voice src like BT
    */
    if(OK == FFVM_Register_Client(data->client_id))
    {
        VIM_DBG(("VIM_RegisterClientDispatcher: FFVM_Register_Client Successful"))
    }
    else
    {
        VIM_DBG(("VIM_RegisterClientDispatcher: FFVM_Register_Client Failed"));
    }
    return;
}

/******************************************************************************
 * Function:      VIM_DeRegisterClientDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_DeRegisterClientDispatcher.
 ******************************************************************************/
static void VIM_DeRegisterClientDispatcher(void *pld)
{
    VIM_DispatcherRegisterClientPld *data = (VIM_DispatcherRegisterClientPld *)pld;
    return;
}

/******************************************************************************
 * Function:      VIM_StartAudioDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_StartAudioDispatcher.
 ******************************************************************************/
static void VIM_StartAudioDispatcher(void* pld)
{
    FFVM_AUDIO_FORMAT_TYPE ffvm_audio_frmt = FFVM_AUDIO_FORMAT_TYPE_UNKNOWN;
    VIM_DispatcherStartAudioPld *data = (VIM_DispatcherStartAudioPld *)pld;

    VIM_DBG(("VIM_StartAudioDispatcher"));
    ffvm_audio_frmt = data->audio_format;
    if(data->src_type == VIM_SRC_TYPE_MIC)
    {
        if(OK == FFVM_Start_Audio(data->client_id,ffvm_audio_frmt))
        {
            VIM_DBG(("VIM_StartAudioDispatcher::FFVM_Start_Audio Successful"));
        }
    }
    return;
}

/******************************************************************************
 * Function:      VIM_StopAudioDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_StopAudioDispatcher.
 ******************************************************************************/
static void VIM_StopAudioDispatcher(void* pld)
{
    VIM_DispatcherStopAudioPld *data = (VIM_DispatcherStopAudioPld *)pld;

    VIM_DBG(("VIM_StopAudioDispatcher"));
    if(data->src_type == VIM_SRC_TYPE_MIC)
    {
        if(OK == FFVM_Stop_Audio(data->client_id))
        {
            VIM_DBG(("VIM_StopAudioDispatcher::FFVM_Stop_Audio Successful"));
        }
    }
    return;
}

/******************************************************************************
 * Function:      VIM_SwitchAppModeDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_SwitchAppModeDispatcher.
 ******************************************************************************/
static void VIM_SwitchAppModeDispatcher(void* pld)
{
    int id_num = VIM_MAX_CLIENT;
    VIM_VoiceData_t event_data = {0};
    STATUS status = NOT_OK;
    FFVM_APP_MODE ffvm_app_mode = FFVM_APP_MODE_UNKNOWN;
    VIM_DispatcherSwitchAppModePld *data = (VIM_DispatcherSwitchAppModePld *)pld;

    VIM_DBG(("VIM_SwitchModeDispatcher"));
    if(data->src_type == VIM_SRC_TYPE_MIC)
    {
        ffvm_app_mode = data->app_mode;
        status = FFVM_Switch_App_Mode(ffvm_app_mode);
        VIM_DBG(("VIM_SwitchModeDispatcher::FFVM_Switch_App_Mode returned=%d",status));
    }
    if(status == OK)
    {
        f_VIMAppMode = data->app_mode;
    }
    id_num = VIM_GetIdNumber(data->client_id);
    if((id_num < VIM_MAX_CLIENT) && f_VIMHandler[id_num].clientcallbk != NULL)
    {
        event_data.src_type = data->src_type;
        event_data.pipe_state = f_VIMHandler[id_num].voice_data[data->src_type].pipe_state;
        strcpy_s(event_data.audio_pipe_name,VIM_AUDIO_PIPE_NAME_LENGTH,f_VIMHandler[id_num].voice_data[data->src_type].audio_pipe_name);
        event_data.vim_mode = f_VIMAppMode;
        f_VIMHandler[id_num].voice_data[data->src_type].vim_mode = f_VIMAppMode;
        /*!FIXME : Need to revisit for multiclient scenario,
        * we may need to inform each client
        */
        f_VIMHandler[id_num].clientcallbk(&event_data);
    }
    return;
}

/******************************************************************************
 * Function:      VIM_AudioPipeStateDispatcher()
 * Inputs:        pld
 * Ouputs:        None
 * Returns:       None
 * Description:   VIM_AudioPipeStateDispatcher.
 ******************************************************************************/
static void VIM_AudioPipeStateDispatcher(void* pld)
{
    int id_num = VIM_MAX_CLIENT;
    VIM_DispatcherPipeStatePld *pipe_pld = (VIM_DispatcherPipeStatePld *)pld;
    VIM_VoiceData_t data = {0};
    id_num = VIM_GetIdNumber(pipe_pld->client_id);
    if((id_num < VIM_MAX_CLIENT) && f_VIMHandler[id_num].clientcallbk != NULL)
    {
        data.pipe_state = pipe_pld->pipe_state_data.pipe_state;
        data.src_type = pipe_pld->pipe_state_data.src_type;
        if(pipe_pld->pipe_state_data.pipe_state == VIM_AUDIO_PIPE_STATE_NOT_AVAILABLE)
        {
            data.audio_pipe_name[0] = '\0';
        }
        else if(pipe_pld->pipe_state_data.pipe_state == VIM_AUDIO_PIPE_STATE_AVAILABLE)
        {
            strcpy_s(data.audio_pipe_name,VIM_AUDIO_PIPE_NAME_LENGTH,pipe_pld->pipe_state_data.audio_pipe_name);
            strcpy_s(f_VIMHandler[id_num].voice_data[data.src_type].audio_pipe_name,VIM_AUDIO_PIPE_NAME_LENGTH,pipe_pld->pipe_state_data.audio_pipe_name);
        }
        else
        {
            /* Client should already have the Pipe name on PIPE_STATE_AVAILABLE event,
             * but MW is poviding the Pipe name in PAUSED and START/RESUME state as well
             * just to prevent accidental read of Pipe name from client
             */
            strcpy_s(data.audio_pipe_name,VIM_AUDIO_PIPE_NAME_LENGTH,f_VIMHandler[id_num].voice_data[data.src_type].audio_pipe_name);
        }
        data.vim_mode = f_VIMAppMode;
        f_VIMHandler[id_num].voice_data[data.src_type].vim_mode = f_VIMAppMode;
        f_VIMHandler[id_num].voice_data[data.src_type].pipe_state = pipe_pld->pipe_state_data.pipe_state;
        f_VIMHandler[id_num].clientcallbk(&data);
    }
}
/******************************************************************************
 * Function:      VIM_DispatcherTask()
 * Inputs:        data
 * Ouputs:        None
 * Returns:       None
 * Description:   DispatcherTask.
 ******************************************************************************/
void VIM_DispatcherTask(void *data)
{
    OSMsg *msg = NULL;
    UBYTE err;
    ULONG event = 0;
    void *payload;
    VIM_DispatcherHandler *h;
    do
    {
        msg = OSQPend(VIM_EV_QUEUE, OS_NO_TIMEOUT, &err);
        if(msg != NULL)
        {
            event = msg->msg_ev;
            payload = msg->msg_pl;
        }
        h = f_VIMDispatcher;
        while(h->handler)
        {
            if (event == h->event)
            {
                (*h->handler)(payload);
                break;
            }
            else
            {
                h++;
            }
        }
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }while(1);
    return;
}
