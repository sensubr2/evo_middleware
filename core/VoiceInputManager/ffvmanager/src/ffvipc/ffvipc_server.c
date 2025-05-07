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
    * File Name                : ffvipc_server.c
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
/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global Variables
 ****************************************************************************/

/*****************************************************************************
 Static Variables
 ****************************************************************************/

IPC_CONNECTED_CLIENT f_ffv_srv_cnctd_client_hndl ;
int32_t f_is_ffv_client_cnctd;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS FFVIPCServer_ControlListener(IPC_SERVER_ControlEvent event, IPC_CONNECTED_CLIENT *client_info);
static SYSTEM_STATUS FFVIPCServer_Interface_EventListener(uint32_t event_id,uint8_t *pl,uint32_t pl_sz);
static SYSTEM_STATUS FFVIPCServer_Interface_RequestHandler(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *msg);

/*****************************************************************************
 Externals
 ****************************************************************************/


/*****************************************************************************
 Function definition
 ****************************************************************************/

/*******************************************************************************
 *  Function Name : FFVIPCServer_ControlListener
 *  Description   : Control listner register for FFV server 
 *                  it shall listen the status of Client process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS FFVIPCServer_ControlListener(IPC_SERVER_ControlEvent event,IPC_CONNECTED_CLIENT *client)
{
    FFV_D_INFO(("FFV Server control listener got invoked for event = [%d]\n",event));
    switch(event)
    {
        case IPC_SERVER_ControlEventConnectionCreated:
            f_ffv_srv_cnctd_client_hndl = *client;
            f_is_ffv_client_cnctd = TRUE;
            break;
        case IPC_SERVER_ControlEventConnectionDestroyed:
            f_is_ffv_client_cnctd = FALSE;
            break;
        default:
            break;
    }
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : FFVIPCServer_Interface_EventListener
 *  Description   : Event listner register for BT server interface
 *                  it will handle the event received from MW process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS FFVIPCServer_Interface_EventListener(uint32_t event_id,uint8_t *pl,uint32_t pl_sz )
{
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : FFVIPCServer_Interface_RequestHandler
 *  Description   : Request handler to serve a request from MW process.
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS FFVIPCServer_Interface_RequestHandler(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    FFV_D_INFO(("FFVIPCServer_Interface_RequestHandler invoked for msg-id = [%d],\n",msg_id));
    switch(msg_id)
    {
        /*Need to handle All Client Request*/
        case XAUDIO_CTS_IPC_INIT_AND_CONFIGURE_AUDIO_HELPER:
        case XAUDIO_CTS_IPC_REGISTER_CLIENT_AUDIO_HELPER:
        case XAUDIO_CTS_IPC_START_AUDIO_FROM_MIC:
        case XAUDIO_CTS_IPC_STOP_AUDIO_FROM_MIC:
        case XAUDIO_CTS_IPC_ARM_TIMER_FOR_AUDIO:
            status = XAUDIO_ServerReceiveClientRequest(msg_id,pl,pl_sz,ret_msg);
            break;
        case XECHO_CTS_IPC_INIT_ECHO_HELPER:
        case XECHO_CTS_IPC_START_REF_AUDIO_CAPTURE:
        case XECHO_CTS_IPC_STOP_REF_AUDIO_CAPTURE:
            status = XECHO_ServerReceiveClientRequest(msg_id,pl,pl_sz,ret_msg);
            break;
            default:
                break;
    }
    return status;
}

/*******************************************************************************
 *  Function Name : FFVIPCServer_Init
 *  Description   : Init & Run the Audio Helper Server Process. 
 *                  The IPC clients to communicate with MW process are
 *                  created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
SYSTEM_STATUS FFVIPCServer_Init(void)
{
    IPC_SERVER_INFO         ffv_ipc_svr_info;
    IPC_INTERFACE_INFO      ffv_mw_intf_info;
    uint32_t                bufferlen = MAX_IPC_NAME_LENGTH;
    uint8_t                 strbuf[MAX_IPC_NAME_LENGTH];
    SYSTEM_STATUS           status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE     cfg_file = 0;
    IPCUTIL_SERVER_HANDLE   ffv_server_handle = 0;

    do
    {
#ifdef XFFV_DEBUG
        ffv_debug_init();
#endif
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! Not able to open {%s} file\n",PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)FFV_PROCESS_CONFIG_SECTION_ID,
               (const char *)FFV_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ffv_ipc_svr_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! Can't Read FFV_PROCESS_NAME process name\n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)FFV_PROCESS_CONFIG_SECTION_ID,
               (const char *)FFV_SERVER_COMP_NAME_ID, &bufferlen, (char *)ffv_ipc_svr_info.comp_name);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! Can't Read FFV Server component name\n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                               (const char *)FFV_PROCESS_CONFIG_SECTION_ID,
                               (const char *)FFV_SERVER_COMP_INDEX_ID,
                               &ffv_ipc_svr_info.server_comp_name_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! Can't Read FFV Server component Index\n"));
            break;
        }

        ffv_ipc_svr_info.version = (IPC_ComponentVersion)getpid();
        ffv_ipc_svr_info.listener = FFVIPCServer_ControlListener;

        status = IPCServer_Init(&ffv_ipc_svr_info, &ffv_server_handle);
        if( IPC_SERVER_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! IPCServer_Init creation failed\n"));
            break;
        }
        FFV_D_INFO(("FFV Server Initialization successful!!!\n"));
        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue (cfg_file, ( const char * ) FFV_PROCESS_CONFIG_SECTION_ID,
                        ( const char * ) FFV_PROCESS_MW_INTF_KEY_ID,
                        &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! Not able to read interface name\n"));
            break;
        }

        ffv_mw_intf_info.name = strbuf;
        ffv_mw_intf_info.event_handle = FFVIPCServer_Interface_EventListener;
        ffv_mw_intf_info.req_handler = FFVIPCServer_Interface_RequestHandler;
        status = IPCServer_RegisterInterface(ffv_server_handle,&ffv_mw_intf_info);
        if(IPC_SERVER_STATUS_OK != status)
        {
            FFV_D_ERROR(("Error !!! IPCServer_RegisterInterface Failed\n"));
            break;
        }
        FFV_D_INFO(("FFV IPC Server {Process = %s, Component = %s, componentID = %d, Interface = %s} Successfully created. {status = %d} ",
            ffv_ipc_svr_info.process_name,ffv_ipc_svr_info.comp_name,ffv_ipc_svr_info.server_comp_name_index,ffv_mw_intf_info.name,status));
    }while(0);

    if (SYSTEMCONFIG_HANDLE_INVALID != cfg_file)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : FFVIPCServer_SendMsgToClient
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS FFVIPCServer_SendMsgToClient(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    SYSTEM_STATUS   sys_status = IPC_SERVER_STATUS_ERROR;

    if(f_is_ffv_client_cnctd)
    {
        switch(msg_type)
        {
            case IPC_MSG_TYPE_SYNC:
                sys_status = IPCServer_SendSyncMsg(&f_ffv_srv_cnctd_client_hndl, msg);
                break;
            case IPC_MSG_TYPE_ASYNC:
                sys_status = IPCServer_SendMsg(&f_ffv_srv_cnctd_client_hndl, msg);
                break;
            default:
                break;
        }
    }
    FFV_D_INFO(("FFVIPCServer_SendMsgToClient:: Exited {status = %d}\n",sys_status));
    return sys_status;
}

