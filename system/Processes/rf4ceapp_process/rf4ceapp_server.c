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
*  Project Name            : Processes
*  Task/Module Name        : rf4ceapp process
*  File Name               : rf4ceapp_server.c
*  Author                  : Vasundhara Kamat
*  Originated              : 10-Aug-2017
*  Description             : rf4ceapp server process interfaces
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:vasundhara kamat     $$Date:  aug 8 2017 12:03:00  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

/* General includes */
#include "type.h"
#include "systemconfig_common.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "diag_log.h"
#include "process.h"
#include "apiipc.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */
#include "rf4ceapp_common.h"

/*****************************************************************************
 Defines
 ****************************************************************************/


/*****************************************************************************
 Global Variables
 ****************************************************************************/

 UBYTE **f_cmd_line_arguments;
 ULONG f_cmd_line_arg_count;

/*****************************************************************************
 static Variables
 ****************************************************************************/
 static IPCUTIL_CLIENT_HANDLE f_st_handle;
 static SYSTEM_STATUS Rf4ceAppClient_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);
 static SYSTEM_STATUS Rf4ceAppClient_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz);


/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *  Function Name : APIRf4ceAppStartUpClientCreate
 *  Description   : This api is used to create a rf4ce app client for startup process
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
void APIRf4ceAppStartUpClientCreate (void)
{
    static IPC_CLIENT_INFO ipc_client_info = {0};
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file = 0;
    uint32_t bufferlen = 0;

    RF4CEAPP_PROC_DBG(("APIRf4ceAppStartUpClientCreate: Entry !!"));

    /* The client creation is happening in Main thread. But its connection
    * done in startup process handler thread. */
    OSEnterCritical();

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if ( SYSTEMCONFIG_STATUS_OK != status)
        {
            RF4CEAPP_PROC_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)RF4CEAPP_PROCESS_CONFIG_SECTION_ID,
                (const char *)RF4CEAPP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if ( SYSTEMCONFIG_STATUS_OK != status)
        {
            RF4CEAPP_PROC_ERROR_DBG(("Can't Read RF4CE APP process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
                (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if ( SYSTEMCONFIG_STATUS_OK != status)
        {
            RF4CEAPP_PROC_ERROR_DBG(("Can't Read START UP process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
                 (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if ( SYSTEMCONFIG_STATUS_OK != status)
        {
            RF4CEAPP_PROC_ERROR_DBG(("Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, STARTUP_PROCESS_CONFIG_SECTION_ID,
                 "STARTUP_SERVER_COMP_NAME_INDEX", &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            RF4CEAPP_PROC_ERROR_DBG(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        RF4CEAPP_PROC_DBG(("APIRf4ceAppStartUpClientCreate: ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        RF4CEAPP_PROC_DBG(("APIRf4ceAppStartUpClientCreate: ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        RF4CEAPP_PROC_DBG(("APIRf4ceAppStartUpClientCreate: ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        RF4CEAPP_PROC_DBG(("APIRf4ceAppStartUpClientCreate: ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version = (uint32_t)getpid();
        ipc_client_info.req_handler = Rf4ceAppClient_RequestHandler;
        ipc_client_info.event_handle = Rf4ceAppClient_EventListener;

    #ifndef SYSTEMD_SUPPORT
        f_st_handle = IPCClient_Create(&ipc_client_info);
    #endif

        if (f_st_handle != -1)
        {
                RF4CEAPP_PROC_DBG(("APIRf4ceAppStartUpClientCreate: IPCClient_Create: Initialized"));
        }
        else
        {
                RF4CEAPP_PROC_ERROR_DBG(("APIRf4ceAppStartUpClientCreate: IPCClient_Create: Failed"));
        }
    }while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    OSExitCritical();
}


/*******************************************************************************
 *
 *  Function Name : Rf4ceAppSetCommandLineArguments
 *  Description   : This API set the command line arguments comes to nds_main function.
 *
 *  Parameters    : ULONG argc  - in - Set the count of command line arguments to global variable f_cmd_line_arg_count
 *                  UBYTE** argv - in - Set the command line arguments to global 2D pointer f_cmd_line_arguments
 *  Returns       : void
 *
 ******************************************************************************/
void Rf4ceAppSetCommandLineArguments(ULONG argc, UBYTE** argv)
{
    f_cmd_line_arg_count = argc;
    f_cmd_line_arguments = argv;
}


/*******************************************************************************
 *  Function Name : Rf4ceAppClient_RequestHandler
 *  Description   : Request handler to serve a request from startup process.
 *
 *  Parameters    : [in] req_id     - Request ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS Rf4ceAppClient_RequestHandler(uint32_t req_id, uint8_t *pl,
                                            uint32_t pl_sz, IPCUtil_Message *msg)
{

    RF4CEAPP_PROC_DBG(("***** Rf4ceAppClient_RequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
        case IPC_PROC_EVENT_INIT:
            RF4CEAPP_PROC_DBG(("Rf4ceAppClient_RequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
            break;
        case IPC_PROC_EVENT_RUN:
            RF4CE_AppInit();
            RF4CEAPP_PROC_DBG(("Rf4ceAppClient_RequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
            break;
        default:
            break;
    }

    /* Allocate the serialized message object */
    IPCUtil_AllocateMessage(msg, 0, 0);
    *(msg->msg_id) = 0xFF;
    IPCUtil_SerializeInt32(msg, 0);

    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : Rf4ceAppClient_EventListener
 *  Description   : Event listner register for startup server startup interface
 *                  it will handle the event received from startup process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS Rf4ceAppClient_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{

    RF4CEAPP_PROC_DBG(("***** Rf4ceAppClient_EventListener Event_ID:0x%x******", event_id));

    return SYSTEMUTIL_STATUS_OK;
}

