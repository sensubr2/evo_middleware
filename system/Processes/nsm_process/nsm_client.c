/*****************************************************************************
*  Copyright (c) 2014 : Cisco Video Technologies India Pvt Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cisco NSM(Notification server Helper) Process
*  Task/Module Name    : NSM Process
*  File Name           : nsm_client.c
*  Author              : Abhay/Surendar
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendar/Abhay     $$Date:   Jul 07 2015 $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdint.h>

 /* General includes */
#include "type.h"
#include "apitype.h"
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "process.h"
#include "apiipc.h"
#include "nsm_client.h"
#include "ucos.h"
#include "systemutil_common.h"
#include "tms.h"
#include "nsm.h"
#include "nsm_utils.h"

/*****************************************************************************
 Defines
 ****************************************************************************/


/*****************************************************************************
 Global Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_st_handle;
STATUS NSMC_StartUpClientCreate(void);

/*****************************************************************************
 Externals
 ****************************************************************************/


/*****************************************************************************
 Function definition
 ****************************************************************************/
static SYSTEM_STATUS NSMC_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz,
    IPCUtil_Message *msg)
{
    NSM_DBG(("***** NSMC_RequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
    case IPC_PROC_EVENT_INIT :
        NSM_DBG(("NSMC_RequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
        /* To Do check the NS process existence if required or do nothing */
        NSM_SERVER_IPCInit();
        NSM_Get_Prosody_ProcessInfo();
        break;
    case IPC_PROC_EVENT_RUN:
        NSM_DBG(("NSMC_RequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
        break;
    default:
        break;
    }

#ifndef SYSTEMD_SUPPORT
    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(msg, 0, 0);
    *(msg->msg_id) = 0xFF;
    IPCUtil_SerializeInt32(msg, 0);
#endif

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS NSMC_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    NSM_DBG(("***** NSMC_EventListener Event_ID:0x%x******", event_id));
    return SYSTEMUTIL_STATUS_OK;
}

STATUS NSMC_StartUpClientCreate(void)
{
    static IPC_CLIENT_INFO ipc_client_info;
    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;
#ifdef SYSTEMD_SUPPORT
    NSMC_RequestHandler(IPC_PROC_EVENT_INIT, 0, 0, 0);
#else

    memset((void *)&ipc_client_info, 0, sizeof(IPC_CLIENT_INFO));
    OSEnterCritical();

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NSM_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
            (const char *)NSM_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NSM_ERROR_DBG(("Can't Read NSM_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NSM_ERROR_DBG(("Can't Read STARTUP_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            NSM_ERROR_DBG(("Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            NSM_ERROR_DBG(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        NSM_DBG(("ipc_client_info.process_name = %s", ipc_client_info.process_name));
        NSM_DBG(("ipc_client_info.server_process_name = %s", ipc_client_info.server_process_name));
        NSM_DBG(("ipc_client_info.interface_name = %s", ipc_client_info.interface_name));
        NSM_DBG(("ipc_client_info.server_comp_name_index = %d", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = NSMC_RequestHandler;
        ipc_client_info.event_handle = NSMC_EventListener;

        NSM_DBG(("NSMC_StartUpClientCreate: IPCClient_Create: calling"));
        f_st_handle = IPCClient_Create(&ipc_client_info);
        NSM_DBG(("NSMC_StartUpClientCreate: IPCClient_Create: called::f_st_handle[%d]",f_st_handle));

        if (f_st_handle  != -1)
        {
            NSM_DBG(("NSMC_StartUpClientCreate: IPCClient_Create: Initialized"));
        }
        else
        {
            NSM_ERROR_DBG(("NSMC_StartUpClientCreate: IPCClient_Create: Failed"));
        }
        NSM_DBG(("NSMC_StartUpClientCreate: done::f_st_handle[%d]",f_st_handle));
    }while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);
    OSExitCritical();
#endif
    return OK;
}
