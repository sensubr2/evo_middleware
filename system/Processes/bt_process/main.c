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
* Project Name             : EvoConnect
* Task/Module Name         : BT Process
* File Name                : Main.c
* Author                   : Suman
* Description              : BT Process Creation.
***********************************************************************/
#include <dirent.h>
#include <semaphore.h>
#include <stdint.h>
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
#include "xbtipc.h"
#include "btipc_server.h"

#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
#include "mtk_audio.h"
#include "mtk_bt_service_gap_wrapper.h"
#include "mtk_bt_service_a2dp_wrapper.h"
#include "mtk_bt_service_hidh_wrapper.h"
#include "mtk_bt_service_gattc_wrapper.h"
#include "rw_init_mtk_bt_service.h"
#endif /*XBT_ENABLE_UEI_RCU_OTA_FEATURE*/

#include "bt_rcu_server_if.h"
/*****************************************************************************
 Defines
 ****************************************************************************/
typedef SYSTEM_STATUS (*BTIPC_ClientFunc) ( uint32_t msg_id, uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg );


/*****************************************************************************
 Global Variables
 ****************************************************************************/

/*****************************************************************************
 Static Variables
 ****************************************************************************/

IPC_CONNECTED_CLIENT f_bt_srv_cnctd_client_hndl ;
int32_t f_is_client_cnctd;

static bt_server_rcu_ota_ops_t* f_pst_rcu_ota_ops = 0;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS BT_IPC_Server_ControlListener(IPC_SERVER_ControlEvent event, IPC_CONNECTED_CLIENT *client_info);
static SYSTEM_STATUS BT_IPC_Server_Interface_EventListener(uint32_t event_id,uint8_t *pl,uint32_t pl_sz);
static SYSTEM_STATUS BT_IPC_Server_Interface_RequestHandler(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *msg);


/*****************************************************************************
 Externals
 ****************************************************************************/


/*****************************************************************************
 Function definition
 ****************************************************************************/
#ifdef BT_PROC_DEBUG
    void BT_Proc_Log(FILE *file, const char* format, ...)
    {
        va_list args;
        va_start(args, format);
        vfprintf(file, format, args);
        va_end(args);
    }
#endif

static SYSTEM_STATUS BT_IPC_Server_ControlListener(IPC_SERVER_ControlEvent event,IPC_CONNECTED_CLIENT *client)
{
    BT_PROC_DBG_S((dbg_buff,"Server control listener got invoked for event = [%d]\n",event));
    switch(event)
    {
        case IPC_SERVER_ControlEventConnectionCreated:
            f_bt_srv_cnctd_client_hndl = *client;
            f_is_client_cnctd = TRUE;
            break;
        case IPC_SERVER_ControlEventConnectionDestroyed:
            //f_bt_srv_cnctd_client_hndl = NULL;
            f_is_client_cnctd = FALSE;
            break;
        default:
            break;
    }
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : BT_IPC_Server_Interface_EventListener
 *  Description   : Event listner register for BT server interface
 *                  it will handle the event received from MW process
 *  Parameters    : [in] event_id   - Event ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS BT_IPC_Server_Interface_EventListener(uint32_t event_id,uint8_t *pl,uint32_t pl_sz )
{
    return SYSTEMUTIL_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : BT_IPC_Server_Interface_RequestHandler
 *  Description   : Request handler to serve a request from MW process.
 *
 *  Parameters    : [in] msg_id     - Message ID
 *                  [in] pl         - Message buffer
 *                  [in] pl_sz      - Message buffer size
 *                  [out] msg       - Sync message reply buffer
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/

static SYSTEM_STATUS BT_IPC_Server_Interface_RequestHandler(uint32_t msg_id,uint8_t *pl,uint32_t pl_sz,IPCUtil_Message *ret_msg)
{
    BT_PROC_DBG_S((dbg_buff,"BT_IPC_Server_Interface_RequestHandler invoked for msg-id = [%d],\n",msg_id));
    switch(msg_id)
    {
#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
        case BT_CLIENT_TO_SERVER_IPC_INIT_BLUETOOTH:
            /*MTK Init shall be done on process bootup, need to revisit*/
            BTServer_IPC_Init_Bluetooth(msg_id, pl, pl_sz, ret_msg); 
            break;
        case BT_CLIENT_TO_SERVER_IPC_START_SCAN:
            BTServer_IPC_Start_Scan(msg_id, pl, pl_sz, ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_STOP_SCAN:
            BTServer_IPC_Stop_Scan(msg_id, pl, pl_sz, ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_PAIR_DEVICE:
            BTServer_IPC_Pair_Device(msg_id, pl, pl_sz, ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_REMOVE_REMOTE_DEVICE:
            BTServer_IPC_Remove_Remote_Device(msg_id, pl, pl_sz, ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_CONNECT_REMOTE_DEVICE:
            BTServer_IPC_Connect_Remote_Device(msg_id, pl, pl_sz, ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_DISCONNECT_REMOTE_DEVICE:
            BTServer_IPC_Disconnect_Remote_Device(msg_id, pl, pl_sz, ret_msg);
            break;
        case BT_CLIENT_TO_SERVER_IPC_GET_BATTERY_PERCENTAGE:
            BTServer_IPC_Get_Battery_Percentage(msg_id, pl, pl_sz, ret_msg);
            break;
#endif /*XBT_ENABLE_UEI_RCU_OTA_FEATURE*/
        case BT_CLIENT_TO_SERVER_IPC_RCU_INIT_SERVICE:
        case BT_CLIENT_TO_SERVER_IPC_RCU_GET_CURRENT_VERSION:
        case BT_CLIENT_TO_SERVER_IPC_RCU_GET_OTA_IMAGE_VERSION:
        case BT_CLIENT_TO_SERVER_IPC_RCU_OTA_STOP:
        case BT_CLIENT_TO_SERVER_IPC_RCU_CLOSE_SESSION:
        case BT_CLIENT_TO_SERVER_IPC_RCU_DEVICE_DATA_AVAILABLE:
        case BT_CLIENT_TO_SERVER_IPC_RCU_REGISTER_DEVICE:
            if((f_pst_rcu_ota_ops != NULL) && (f_pst_rcu_ota_ops->ota_rcv_client_req != NULL))
            {
                f_pst_rcu_ota_ops->ota_rcv_client_req(msg_id,pl,pl_sz,ret_msg);
            }
            break;
    }
    return SYSTEMUTIL_STATUS_OK;
}


/*******************************************************************************
 *  Function Name : BT_IPC_Server_Init
 *  Description   : Init & Run the BT application. 
 *                  The IPC clients to communicate with MW process are
 *                  created at this stage
 *  Parameters    : none
 *  Changes       :
 *  Returns       : @ SYSTEMUTIL_STATUS_OK
 ******************************************************************************/
static SYSTEM_STATUS BT_IPC_Server_Init(void)
{
    IPC_SERVER_INFO         bt_ipc_svr_info;
    IPC_INTERFACE_INFO      bt_mw_intf_info;
    uint32_t                bufferlen = MAX_IPC_NAME_LENGTH;
    uint8_t                 strbuf[MAX_IPC_NAME_LENGTH];
    SYSTEM_STATUS           status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE     cfg_file = 0;
    IPCUTIL_SERVER_HANDLE   bt_server_handle = 0;

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if(SYSTEMCONFIG_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! Not able to open {%s} file\n",PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)BT_PROCESS_CONFIG_SECTION_ID,
               (const char *)BT_PROCESS_NAME_KEY_ID, &bufferlen, (char *)bt_ipc_svr_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! Can't Read BT_PROCESS_NAME process name\n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)BT_PROCESS_CONFIG_SECTION_ID,
               (const char *)BT_SERVER_COMP_NAME_ID, &bufferlen, (char *)bt_ipc_svr_info.comp_name);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! Can't Read BT Server component name\n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                               (const char *)BT_PROCESS_CONFIG_SECTION_ID,
                               (const char *)BT_SERVER_COMP_INDEX_ID,
                               &bt_ipc_svr_info.server_comp_name_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! Can't Read BT Server component Index\n"));
            break;
        }

        bt_ipc_svr_info.version = (IPC_ComponentVersion)getpid();
        bt_ipc_svr_info.listener = BT_IPC_Server_ControlListener;

        status = IPCServer_Init(&bt_ipc_svr_info, &bt_server_handle);
        if( IPC_SERVER_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! IPCServer_Init creation failed\n"));
            break;
        }
        BT_PROC_DBG_S((dbg_buff,"BT Server Initialization successful!!!\n"));
        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue (cfg_file, ( const char * ) BT_PROCESS_CONFIG_SECTION_ID,
                        ( const char * ) BT_PROCESS_MW_INTF_KEY_ID,
                        &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! Not able to read interface name\n"));
            break;
        }

        bt_mw_intf_info.name = strbuf;
        bt_mw_intf_info.event_handle = BT_IPC_Server_Interface_EventListener;
        bt_mw_intf_info.req_handler = BT_IPC_Server_Interface_RequestHandler;
        status = IPCServer_RegisterInterface(bt_server_handle,&bt_mw_intf_info);
        if(IPC_SERVER_STATUS_OK != status)
        {
            BT_PROC_DBG_S((dbg_buff,"Error !!! IPCServer_RegisterInterface Failed\n"));
            break;
        }
        BT_PROC_DBG_S((dbg_buff,"BT IPC Server {Process = %s, Component = %s, componentID = %d, Interface = %s} Successfully created. {status = %d} \n",
                    bt_ipc_svr_info.process_name,bt_ipc_svr_info.comp_name,bt_ipc_svr_info.server_comp_name_index,bt_mw_intf_info.name,status));
    }while(0);

    if (SYSTEMCONFIG_HANDLE_INVALID != cfg_file)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }
    BT_PROC_DBG_S((dbg_buff,"xmtk_bluetooth_init invoked from IPC servewr Init !!!!!\n"));
    return status; 
}
/*******************************************************************************
 *
 *  Function Name : APISendBTServerMsgToClient
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS APISendBTServerMsgToClient(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    SYSTEM_STATUS   sys_status = IPC_SERVER_STATUS_ERROR;

    if(f_is_client_cnctd)
    {
        switch(msg_type)
        {
            case IPC_MSG_TYPE_SYNC:
                sys_status = IPCServer_SendSyncMsg(&f_bt_srv_cnctd_client_hndl, msg);
                break;

            case IPC_MSG_TYPE_ASYNC:
                sys_status = IPCServer_SendMsg(&f_bt_srv_cnctd_client_hndl, msg);
                break;

            default:
                break;
        }
    }
    BT_PROC_DBG_S((dbg_buff,"APISendBTServerMsgToClient:: Exited {status = %d}\n",sys_status));

    return sys_status;
}
/*******************************************************************************
 *  Function Name : main
 *  Description   : The entry function of the BT process
 *
 *  Parameters    : command line arguments -
 *                      argc    - Number of argument list
 *                      argv[0] - have the executable name
 *                      argv[1] - have the process name
 *  Changes       :
 *  Returns       : Will run till the execution terminate by MW process
 ******************************************************************************/
int main(int argc, char **argv)
{
    SYSTEM_STATUS status;
#ifdef MIGRATE_OWNER
    APIProcessMigrateOwner(argv[2]);
#endif

#ifdef FEATURE_PROCESS_PRIVILEGE
    APIProcessSetPrivilege(argv[2]);
#endif /* FEATURE_PROCESS_PRIVILEGE */


    OSInit();
    BT_PROC_DBG_S((dbg_buff,"BT Process main:::{argv[0]= %s,argv[1]=%s,argv[2]=%s}\n",argv[0],argv[1],argv[2]));
    status = IPCUtil_Init((uint8_t *)argv[1]);
#ifndef XBT_ENABLE_UEI_RCU_OTA_FEATURE
    BTServer_createtask();
#endif
    bt_server_rcu_ota_init(&f_pst_rcu_ota_ops);
    OSEnterCritical();
    BT_IPC_Server_Init();
    OSExitCritical();
    for (;;)
    {
        sleep(5000);
    }

    return 0;
}


