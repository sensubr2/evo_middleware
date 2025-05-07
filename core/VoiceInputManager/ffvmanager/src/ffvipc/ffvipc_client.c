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
    * File Name                : ffvipc_client.c
    * Author                   : Suman
    * Description              : Interfaces between MW Process and ffv Process.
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
#include "xaudioipc.h"
#include "xechoipc.h"


static IPCUTIL_CLIENT_HANDLE f_ffv_ipc_client_handle ;

/*******************************************************************************
 *  Function Name : FFVIPCClientRequestHandler
 *  Description   : Handle the server request
 *  Parameters    : [IN]req_id,req_id,pl,pl_sz
 *                : [OUT]msg
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS FFVIPCClientRequestHandler(uint32_t req_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg)
{
    FFV_D_INFO(("FFVIPCClientRequestHandler::req_id[%d]",req_id));
    return 0;
}

/*******************************************************************************
 *  Function Name : FFVIPCClientEventHandler
 *  Description   : Handle the server events
 *  Parameters    : [IN]event_id,req_id,pl,pl_sz
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS FFVIPCClientEventHandler(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    FFV_D_INFO(("FFVIPCClientEventHandler::event_id[%d]",event_id));
    /* Async call. Client should notify internally and handle all server events 
    *[TODO] Need to handle all the server events and events shall be bifuricated to
    * XAUDIO_ClientReceiveServerEvent and XECHO_ClientReceiveServerEvent
    */

    return status;
}

/*******************************************************************************
 *  Function Name : FFVIPCClient_SendMsgToServer
 *  Description   : Send the events to server
 *  Parameters    : [IN]msg_type,msg
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
SYSTEM_STATUS FFVIPCClient_SendMsgToServer(IPC_MSG_TYPE msg_type, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_ERROR;
    if (msg)
    {
        if ((IPC_MSG_TYPE_SYNC == msg_type) && (f_ffv_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE))
        {
            if(0 == IPCClient_SendSyncMsg(f_ffv_ipc_client_handle, msg))
            {
                status = SYSTEMCONFIG_STATUS_OK;
            }
            else
            {
                FFV_D_ERROR(("IPCClient_SendSyncMsg Failed"));
            }
        }
        else
        {
            FFV_D_ERROR(("FFVIPCClient_SendMsgToServer::msg_type not supported or invalid client handler"));
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : FFVIPCClient_Init
 *  Description   : Init & Run the Audio Helper Client Interface.
 *                  The IPC clients to communicate with FFV process are
 *                  created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
SYSTEM_STATUS FFVIPCClient_Init()
{
    SYSTEM_STATUS       status          = 0;
    SYSTEMCONFIG_HANDLE cfg_file        = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            bufferlen       = MAX_IPC_NAME_LENGTH;;
    int32_t              api_status      = -1;
    IPC_CLIENT_INFO     ipc_client_info = {{0}};

    FFV_D_INFO(("FFVIPCClient_Init Enter!!!"));
    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Can't Open %s process configuration file ", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                    (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char*)ipc_client_info.process_name );
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Can't Read process name"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)FFV_PROCESS_CONFIG_SECTION_ID,
            (const char *)FFV_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Can't Read BT_PROCESS_NAME process name "));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)FFV_PROCESS_CONFIG_SECTION_ID,
            (const char *)FFV_PROCESS_MW_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Can't Read BT_SERVER_MW_INTERFACE interface name "));
            break;
        }

         /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              FFV_PROCESS_CONFIG_SECTION_ID,
                                              FFV_SERVER_COMP_INDEX_ID,
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Can't Read BT_SERVER_COMP_NAME_INDEX configured in process.cfg file "));
            break;
        }
        FFV_D_INFO(("ipc_client_info.process_name = %s",ipc_client_info.process_name));
        FFV_D_INFO(("ipc_client_info.server_process_name = %s",ipc_client_info.server_process_name));
        FFV_D_INFO(("ipc_client_info.interface_name = %s",ipc_client_info.interface_name));
        FFV_D_INFO(("ipc_client_info.server_comp_name_index = %d",ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (IPC_ComponentVersion)getpid(); /* Need to modify */
        ipc_client_info.req_handler  = FFVIPCClientRequestHandler;
        ipc_client_info.event_handle = FFVIPCClientEventHandler;

        f_ffv_ipc_client_handle = IPCClient_Create(&ipc_client_info);
        FFV_D_INFO(("Handle[0x%x]", f_ffv_ipc_client_handle));

        if (f_ffv_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
        {
            api_status = 0;
            FFV_D_INFO(("FFVIPCClient_Init: IPCClient_Create: Initialized"));
        }
        else
        {
            FFV_D_ERROR(("FFVIPCClient_Init: IPCClient_Create: Failed"));
        }
    }while(0);

    if (cfg_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }
    return api_status;
}

