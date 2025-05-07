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
    * Task/Module Name         : FFV Process
    * File Name                : Xaudioipcserver.c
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
#include "ucos_ii.h"

#include "apiipc.h"
#include "process.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#include "ffvdebug.h"
#include "ffvipc.h"
#include "xaudioipc.h"
#include "xaudiohelperwrapper.h"

#define XAUDIO_CONFIG_TASK_PRIORITY     230
#define XAUDIO_CONFIG_TASK_STACK_SIZE   (16*1024)
/* !REVISIT : XAUDIO_LIB_IO_PRIORITY need to be revisited
 This is pthread priority
 */
#define XAUDIO_LIB_IO_PRIORITY          19

static void XAUDIO_ConfigPipeTask(void *arg);
static SYSTEM_STATUS XAUDIO_ServerInitializeAudio(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static SYSTEM_STATUS XAUDIO_ServerRegisterClient(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static SYSTEM_STATUS XAUDIO_ServerStartAudioFromMIC(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static SYSTEM_STATUS XAUDIO_ServerStopAudioFromMIC(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);

/*******************************************************************************
 *  Function Name : XAUDIO_ServerReceiveClientRequest
 *  Description   : Receive the Client Request
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] None
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS XAUDIO_ServerReceiveClientRequest(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    FFV_D_INFO(("XAUDIO_ServerReceiveClientRequest invoked for msg-id = [%d],\n",msg_id));
    switch(msg_id)
    {
        case XAUDIO_CTS_IPC_INIT_AND_CONFIGURE_AUDIO_HELPER:
            status = XAUDIO_ServerInitializeAudio(msg_id,pl,pl_sz,ret_msg);
            break;
        case XAUDIO_CTS_IPC_REGISTER_CLIENT_AUDIO_HELPER:
            status = XAUDIO_ServerRegisterClient(msg_id,pl,pl_sz,ret_msg);
            break;
        case XAUDIO_CTS_IPC_START_AUDIO_FROM_MIC:
            XAUDIO_ServerStartAudioFromMIC(msg_id,pl,pl_sz,ret_msg);
            break;
        case XAUDIO_CTS_IPC_STOP_AUDIO_FROM_MIC:
            XAUDIO_ServerStopAudioFromMIC(msg_id,pl,pl_sz,ret_msg);
            break;
        case XAUDIO_CTS_IPC_ARM_TIMER_FOR_AUDIO:
            break;
        default:
            break;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : XAUDIO_ServerStartAudioFromMIC
 *  Description   : Handle the start Audio Command
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XAUDIO_ServerStartAudioFromMIC(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    uint16_t client_id = XAUDIO_INVALID_CLIENT_ID;
    uint32_t voice_frmt = 0;
    int iRetVal=0;

    FFV_D_INFO(("XAUDIO_ServerStartAudioFromMIC::===>"));
    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl,(uint16_t*) &client_id);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl,(uint32_t *) &voice_frmt);
    if(SYSTEMCONFIG_STATUS_OK != xaudio_helper_warpper_start_audio())
    {
        iRetVal = -1;
    }
    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,iRetVal);

    if(SERIALIZE_OK == status)
    {
        FFV_D_INFO(("IPCUtil_SerializeUint32 SERIALIZE_OK"));
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : XAUDIO_ServerStopAudioFromMIC
 *  Description   : Handle the stop Audio Command
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XAUDIO_ServerStopAudioFromMIC(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len     = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    uint16_t client_id = XAUDIO_INVALID_CLIENT_ID;
    int iRetVal=0;

    FFV_D_INFO(("XAUDIO_ServerStopAudioFromMIC::===>"));
    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl,(uint16_t*) &client_id);
    if(SYSTEMCONFIG_STATUS_OK != xaudio_helper_warpper_stop_audio())
    {
        iRetVal = -1;
    }

    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,iRetVal);

    if(SERIALIZE_OK == status)
    {
        FFV_D_INFO(("IPCUtil_SerializeUint32 SERIALIZE_OK"));
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : XAUDIO_ServerInitializeAudio
 *  Description   : Handle the Audio Helper configuration and Initialization cmd
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XAUDIO_ServerInitializeAudio(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int iRetVal = 0;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);
    if(SYSTEMCONFIG_STATUS_OK != xaudio_helper_warpper_init_and_configure(XAUDIO_LIB_IO_PRIORITY))
    {
        iRetVal = -1;
    }
    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,iRetVal);

    if(SERIALIZE_OK == status)
    {
        FFV_D_INFO(("IPCUtil_SerializeUint32 SERIALIZE_OK"));
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : XAUDIO_ServerRegisterClient
 *  Description   : Handle the Client registration cmd
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XAUDIO_ServerRegisterClient(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    IPCUtil_Message async_msg = {0};
    SYSTEM_STATUS async_stat = SERIALIZE_FAILURE;
    uint16_t client_id = XAUDIO_INVALID_CLIENT_ID;
    char datapipe[XAUDIO_DATA_PIPE_NAME_LENGTH] = {0};
    pthread_t thread_id;
    int iRetVal=-1;

    FFV_D_INFO(("XAUDIO_ServerRegisterClient"));

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    msg_len += XAUDIO_DATA_PIPE_NAME_LENGTH;
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl,(uint16_t *) &client_id);
    sprintf(datapipe,"/fifo/AUH_%d",client_id);
    iRetVal = mkfifo(datapipe, S_IRWXU | S_IRWXG);
    perror("create /fifo/audiohelper::");
    FFV_D_INFO(("XAUDIO_ServerRegisterClient::Creating fifo Status:%d",iRetVal));

    /* ! FIXME : Need to handle multi-pipe-handler for multiclient request
    * Same voice data need to be sent through multiple pipe
    */
    /*Create PIPE Configuration Task */
    if(0 == iRetVal)
    {
        if(OSTaskCreate(
                    XAUDIO_ConfigPipeTask,
                    &thread_id,
                    (UBYTE)XAUDIO_CONFIG_TASK_PRIORITY,
                    (void *)client_id,
                    NULL,
                    (USHORT)XAUDIO_CONFIG_TASK_STACK_SIZE) != OS_NO_ERR)
        {
            FFV_D_ERROR(("XAUDIO_ServerRegisterClient::Creating XAUDIO_ConfigPipeTask Failed"));
            iRetVal = -1;
        }
    }
    status = IPCUtil_SerializeUint32(ret_msg, 0);
    status |= IPCUtil_SerializeInt32(ret_msg,iRetVal);
    status |= IPCUtil_SerializeString(ret_msg,(uint8_t *)datapipe);
    if(SERIALIZE_OK == status)
    {
        FFV_D_INFO(("IPCUtil_SerializeUint32 SERIALIZE_OK"));
    }
    return (status);
}

/*******************************************************************************
 *  Function Name : XAUDIO_ConfigPipeTask
 *  Description   : Open the Fifo in "write" mode
 *  Parameters    : [IN] arg
 *                  [OUT] None
 *  Returns       : void
 ******************************************************************************/
static void XAUDIO_ConfigPipeTask(void *arg)
{
    int write_fd = -1;
    int id = (int)((intptr_t)(arg));
    char datapipe[XAUDIO_DATA_PIPE_NAME_LENGTH] = {0};
    int num = 1000;

    /* !open for write mode is a blocking call
    * This will get released, once client open the FIFO in read mode
    */
    sprintf(datapipe,"/fifo/AUH_%d",id);
    write_fd = open(datapipe, O_WRONLY);
    perror("open /fifo/audiohelper write fd::");
    FFV_D_INFO(("XAUDIO_ServerTask::write_fd=%d",write_fd));
    xaudio_helper_warpper_set_write_fd(write_fd);
    return;
}
