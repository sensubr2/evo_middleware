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
    * File Name                : Xaudioipcclient.c
    * Author                   : Suman
    * Description              : Interfaces between MW Process and AUH Process.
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

#include "ffvmanager.h"
#include "ffvdebug.h"
#include "ffvipc.h"
#include "xaudioipc.h"

#define XAUDIO_CLIENT_TASK_PRIORITY          230
#define XAUDIO_CLIENT_TASK_STACK_SIZE        (16*1024)

extern OS_EVENT *FFVM_EV_QUEUE;

static void XAUDIO_ClientTask(void *arg);

/*******************************************************************************
 *  Function Name : XAUDIO_ClientReceiveServerEvent
 *  Description   : Get the Server events
 *  Parameters    : [IN] evt_id, pl, pl_sz
 *                  [OUT] None
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS XAUDIO_ClientReceiveServerEvent(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    return status;
}

/*******************************************************************************
 *  Function Name : XAUDIO_ClientConfigureAudio
 *  Description   : Configure
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XAUDIO_ClientConfigureAudio()
{
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int ret_val;

    FFV_D_INFO(( "XAUDIO_ClientConfigureAudio::Entry"));

    msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    *(msg.msg_id) = XAUDIO_CTS_IPC_INIT_AND_CONFIGURE_AUDIO_HELPER;
    stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
    if(stat == SYSTEMCONFIG_STATUS_OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeInt32(args, &ret_val);
        FFV_D_INFO(("XAUDIO_ClientConfigureAudio::Server response::ret_val=%d ",ret_val));
    }
    else
    {
        FFV_D_ERROR(("XAUDIO_ClientConfigureAudio::Failed to send msg {0x%x} ",*(msg.msg_id)));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

/*******************************************************************************
 *  Function Name : XAUDIO_ClientRegister
 *  Description   : Register the Client
 *  Parameters    : [IN] client_id
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XAUDIO_ClientRegister(USHORT client_id)
{
    int ret_val = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    FFVM_Pipe_Event_Payload_t evt_pld = {0};
    uint32_t pipe_state = FFVM_AUDIO_PIPE_STATE_NOT_AVAILABLE;
    char datapipe[XAUDIO_DATA_PIPE_NAME_LENGTH] = {0};

    do
    {
        FFV_D_INFO(("XAUDIO_ClientRegister"));
        msg_len += (uint32_t)IPCUtil_SizeofUint16();
        msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
        msg_out_len += XAUDIO_DATA_PIPE_NAME_LENGTH;
        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        stat = IPCUtil_SerializeUint16(&msg, (uint16_t)client_id);
        if(stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = XAUDIO_CTS_IPC_REGISTER_CLIENT_AUDIO_HELPER;
            stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
            if(stat == SYSTEMCONFIG_STATUS_OK)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeInt32(args, &ret_val);
                args = IPCUtil_DeSerializeString(args,datapipe);
                if(ret_val == 0)
                {
                    pipe_state = FFVM_AUDIO_PIPE_STATE_AVAILABLE;
                    strcpy_s(evt_pld.audio_pipe_name,FFVM_AUDIO_PIPE_NAME_LENGTH,datapipe);
                }
                evt_pld.pipe_state = pipe_state;
                evt_pld.client_id = client_id;
                if(OSQEasyPost(
                    &evt_pld,
                    sizeof(FFVM_Pipe_Event_Payload_t),
                    FFVM_EV_QUEUE,
                    0XFF,
                    0XFF,
                    pipe_state) == OS_NO_ERR)
                {
                    FFV_D_INFO(("XAUDIO_ClientRegister::[%d] posted on FFVM_EV_QUEUE",pipe_state));
                }
                FFV_D_INFO(("XAUDIO_ClientConfigureAudio::Server response::ret_val=%d ",ret_val));
            }
            else
            {
                FFV_D_ERROR(("XAUDIO_ClientConfigureAudio::Failed to send msg {0x%x} ",*(msg.msg_id)));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }while(0);
    return ret_val;
}

/*******************************************************************************
 *  Function Name : XAUDIO_ClientStartAudio
 *  Description   : Start the Audio
 *  Parameters    : [IN] client_id, audio_format
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XAUDIO_ClientStartAudio(USHORT client_id, XAUDIO_FORMAT_TYPE audio_format)
{
    int ret_val = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    FFVM_Pipe_Event_Payload_t evt_pld = {0};
    uint32_t pipe_state = FFVM_AUDIO_PIPE_STATE_NOT_AVAILABLE;

    FFV_D_INFO(("XAUDIO_ClientStartAudio"));
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint32();
    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint16(&msg, (uint16_t)client_id);
    stat |= IPCUtil_SerializeUint32(&msg, (uint32_t)audio_format);
    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = XAUDIO_CTS_IPC_START_AUDIO_FROM_MIC;
        stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(stat == SYSTEMCONFIG_STATUS_OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            if(ret_val == 0)
            {
                pipe_state = FFVM_AUDIO_PIPE_STATE_PUMPING;
            }
            evt_pld.pipe_state = pipe_state;
            evt_pld.client_id = client_id;
            if(OSQEasyPost(
                &evt_pld,
                sizeof(FFVM_Pipe_Event_Payload_t),
                FFVM_EV_QUEUE,
                0XFF,
                0XFF,
                pipe_state) == OS_NO_ERR)
            {
                FFV_D_INFO(("XAUDIO_ClientStartAudio::[%d] posted on FFVM_EV_QUEUE",pipe_state));
            }
            FFV_D_INFO(("XAUDIO_ClientStartAudio::Server response::ret_val=%d ",ret_val));
        }
        else
        {
            FFV_D_ERROR(("XAUDIO_ClientStartAudio::Failed to send msg {0x%x} ",*(msg.msg_id)));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

/*******************************************************************************
 *  Function Name : XAUDIO_ClientStopAudio
 *  Description   : Stop the Audio
 *  Parameters    : [IN] client_id
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XAUDIO_ClientStopAudio(USHORT client_id)
{
    int ret_val = -1;
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    FFVM_Pipe_Event_Payload_t evt_pld = {0};
    uint32_t pipe_state = FFVM_AUDIO_PIPE_STATE_NOT_AVAILABLE;

    FFV_D_INFO(("XAUDIO_ClientStopAudio"));
    msg_len += IPCUtil_SizeofUint16();
    msg_out_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeUint16(&msg, (uint16_t)client_id);
    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = XAUDIO_CTS_IPC_STOP_AUDIO_FROM_MIC;
        stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
        if(stat == SYSTEMCONFIG_STATUS_OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeInt32(args, &ret_val);
            if(ret_val == 0)
            {
                pipe_state = FFVM_AUDIO_PIPE_STATE_PAUSED;
            }
            evt_pld.pipe_state = pipe_state;
            evt_pld.client_id = client_id;
            if(OSQEasyPost(
                &evt_pld,
                sizeof(FFVM_Pipe_Event_Payload_t),
                FFVM_EV_QUEUE,
                0XFF,
                0XFF,
                pipe_state) == OS_NO_ERR)
            {
                FFV_D_INFO(("XAUDIO_ClientStopAudio::[%d] posted on FFVM_EV_QUEUE",pipe_state));
            }
            FFV_D_INFO(("XAUDIO_ClientStopAudio::Server response::ret_val=%d ",ret_val));
        }
        else
        {
            FFV_D_ERROR(("XAUDIO_ClientStopAudio::Failed to send msg {0x%x} ",*(msg.msg_id)));
        }
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

