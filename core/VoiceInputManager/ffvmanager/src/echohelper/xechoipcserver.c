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
    * File Name                : Xechoipcserver.c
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

/* !REVISIT : XECHO_LIB_IO_PRIORITY need to be revisited*/
#define XECHO_LIB_IO_PRIORITY          19

static SYSTEM_STATUS XECHO_ServerInitialize(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static SYSTEM_STATUS XECHO_ServerStartAudioCapture(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);
static SYSTEM_STATUS XECHO_ServerStopAudioCapture(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg);

/*******************************************************************************
 *  Function Name : XECHO_ServerReceiveClientRequest
 *  Description   : Receive the Client Request
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
SYSTEM_STATUS XECHO_ServerReceiveClientRequest(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    FFV_D_INFO(("XECHO_ServerReceiveClientRequest invoked for msg-id = [%d],\n",msg_id));
    switch(msg_id)
    {
        case XECHO_CTS_IPC_INIT_ECHO_HELPER:
            status = XECHO_ServerInitialize(msg_id,*pl,pl_sz,ret_msg);
            break;
        case XECHO_CTS_IPC_START_REF_AUDIO_CAPTURE:
            status = XECHO_ServerStartAudioCapture(msg_id,*pl,pl_sz,ret_msg);
            break;
        case XECHO_CTS_IPC_STOP_REF_AUDIO_CAPTURE:
            status = XECHO_ServerStopAudioCapture(msg_id,*pl,pl_sz,ret_msg);
            break;
        default:
            break;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : XECHO_ServerInitialize
 *  Description   : Handle the Echo Helper configuration and Initialization cmd
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XECHO_ServerInitialize(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int iRetVal = 0;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);
    if(SYSTEMCONFIG_STATUS_OK != xecho_helper_warpper_init(XECHO_LIB_IO_PRIORITY))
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
 *  Function Name : XECHO_ServerStartAudioCapture
 *  Description   : Handle the Echo Helper start audio capture cmd
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XECHO_ServerStartAudioCapture(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int iRetVal = 0;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);
    if(SYSTEMCONFIG_STATUS_OK != xecho_helper_warpper_start_capture())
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
 *  Function Name : XECHO_ServerStopAudioCapture
 *  Description   : Handle the Echo Helper stop audio capture cmd
 *  Parameters    : [IN] msg_id, pl ,pl_sz
 *                  [OUT] ret_msg
 *  Returns       : SYSTEM_STATUS
 ******************************************************************************/
static SYSTEM_STATUS XECHO_ServerStopAudioCapture(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    int iRetVal = 0;

    msg_len = IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofInt32();
    IPCUtil_AllocateMessage(ret_msg, msg_len, 0);
    if(SYSTEMCONFIG_STATUS_OK != xecho_helper_warpper_stop_capture())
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
