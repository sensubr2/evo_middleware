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
    * File Name                : Xechoipcclient.c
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

#include "ffvdebug.h"
#include "ffvipc.h"
#include "xechoipc.h"

extern OS_EVENT *FFVM_EV_QUEUE;

/*******************************************************************************
 *  Function Name : XECHO_ClientReceiveServerEvent
 *  Description   : Receive the Servr events
 *  Parameters    : [IN] client_id, pl, pl_sz
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
SYSTEM_STATUS XECHO_ClientReceiveServerEvent(uint32_t evt_id,uint8_t *pl,uint32_t pl_sz)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    return status;
}

/*******************************************************************************
 *  Function Name : XECHO_ClientInit
 *  Description   : Handle the xecho lib init command
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XECHO_ClientInit(void)
{
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int ret_val;

    FFV_D_INFO(( "XECHO_ClientInit::Entry"));

    msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    *(msg.msg_id) = XECHO_CTS_IPC_INIT_ECHO_HELPER;
    stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
    if(stat == SYSTEMCONFIG_STATUS_OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeInt32(args, &ret_val);
        FFV_D_INFO(("XECHO_ClientInit::Server response::ret_val=%d ",ret_val));
    }
    else
    {
        FFV_D_ERROR(("XECHO_ClientInit::Failed to send msg {0x%x} ",*(msg.msg_id)));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

/*******************************************************************************
 *  Function Name : XECHO_ClientStartCapture
 *  Description   : Handle Start Audio capture cmd
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XECHO_ClientStartCapture(void)
{
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int ret_val;

    FFV_D_INFO(( "XECHO_ClientStartCapture::Entry"));

    msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    *(msg.msg_id) = XECHO_CTS_IPC_START_REF_AUDIO_CAPTURE;
    stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
    if(stat == SYSTEMCONFIG_STATUS_OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeInt32(args, &ret_val);
        FFV_D_INFO(("XECHO_ClientStartCapture::Server response::ret_val=%d ",ret_val));
    }
    else
    {
        FFV_D_ERROR(("XECHO_ClientStartCapture::Failed to send msg {0x%x} ",*(msg.msg_id)));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

/*******************************************************************************
 *  Function Name : XECHO_ClientStopCapture
 *  Description   : Handle Stop Audio Capture cmd
 *  Parameters    : [IN] None
 *                  [OUT] None
 *  Returns       : int
 ******************************************************************************/
int XECHO_ClientStopCapture(void)
{
    uint32_t msg_len = 0;
    uint32_t msg_out_len = 0;
    IPCUtil_Message msg = {0};
    const uint8_t *args  = NULL;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    int ret_val;

    FFV_D_INFO(( "XECHO_ClientStopCapture::Entry"));

    msg_out_len += (uint32_t)IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    *(msg.msg_id) = XECHO_CTS_IPC_STOP_REF_AUDIO_CAPTURE;
    stat= FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE_SYNC,&msg);
    if(stat == SYSTEMCONFIG_STATUS_OK)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeserializeInt32(args, &ret_val);
        FFV_D_INFO(("XECHO_ClientStopCapture::Server response::ret_val=%d ",ret_val));
    }
    else
    {
        FFV_D_ERROR(("XECHO_ClientStopCapture::Failed to send msg {0x%x} ",*(msg.msg_id)));
    }
    IPCUtil_FreeMessage(&msg);
    return ret_val;
}

