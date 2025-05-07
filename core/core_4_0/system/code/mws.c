/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Middleware process sever handle
*  Task/Module Name    :
*  File Name           :  mws.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/

#ifdef ENABLE_MULTI_PROCESS_FRAMEWORK

/*lint -e10 -e19 -e830 -e49 -e601 -e652 */
/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

#include "type.h"
#include "ucos.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apievent.h"
#include "apigfx.h"
#include "coretask.h"

#include "system_common.h"
#include "memman_api.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"
#include "ipcutil_msg.h"
#include "ipcutil_memman.h"
#include "ipcutil.h"
#include "process.h"
#include "apiipc.h"
#include "mwipc.h"

#ifdef SYSTEMD_SUPPORT
#include "sd-daemon.h"
#endif

/*lint +e10 +e19 +e830 +e49 +e601 +e652 */


/*****************************************************************************
 Defines
 ****************************************************************************/
#define MWS_DBG(params)         printf("[MWS ] "); printf params; printf("\n")
#define MWS_ERROR_DBG(params)   printf("[MWS ERROR] "); printf params; printf("\n")

#define MWS_DBG(params)
#define MWS_ERROR_DBG(params)

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static MW_SERVER_INFO_HANDLE    f_server_info;
static int f_mwsys_init_completion_config;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS MWIPCServerListener(IPC_SERVER_ControlEvent event,
    struct _IPC_CONNECTED_CLIENT_ *client);

/*****************************************************************************
 External Variables
 ****************************************************************************/

/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *
 *  Function Name : APIRegisterInterfaceWithIPCServer
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS APIRegisterInterfaceWithIPCServer(MW_INTERFACE_INFO *intf_info)
{
    STATUS       status = ERROR;
    SYSTEM_STATUS   sys_status = IPC_SERVER_STATUS_OK;
    MW_INTERFACE_NODE  *intf_node;
    IPC_INTERFACE_INFO  intf;

    MWS_DBG(("APIRegisterInterfaceWithIPCServer: Starting"));

    if (!intf_info)
        goto Exit;

    intf_node = APIMalloc(sizeof(MW_INTERFACE_NODE));
    if (!intf_node)
    {
        MWS_ERROR_DBG(("Memory allocation is failed for intf info in middleware process"));
        goto Exit;
    }

    intf_node->intf_info = *intf_info;
    intf_node->next  = NULL;

    if(f_server_info.intf_list == NULL)
    {
        f_server_info.intf_list = intf_node;
    }
    else
    {
        intf_node->next = f_server_info.intf_list;
        f_server_info.intf_list = intf_node;
    }
    f_server_info.intf_count++;

    MWS_DBG(("APIRegisterInterfaceWithIPCServer: Server Handle:%d", f_server_info.handle));
    if (f_server_info.handle != 0)
    {
         MWS_DBG(("APIRegisterInterfaceWithIPCServer: Register Interface:%s", intf_info->intf_name));
        intf.name          = intf_info->intf_name;
        intf.event_handle  = intf_info->event_listener;
        intf.req_handler   = intf_info->req_handler;
        sys_status = IPCServer_RegisterInterface(f_server_info.handle,&intf);
    }
    else
    {
         MWS_DBG(("APIRegisterInterfaceWithIPCServer: Server not initialized yet"));
        sys_status = IPC_SERVER_STATUS_OK;
        /* Server is not created yet. Register these interface once server gets created */
    }

    if (sys_status == IPC_SERVER_STATUS_OK)
        status = OK;

Exit:
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISendMsgToClient
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS APISendMsgToClient(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    SYSTEM_STATUS   sys_status;

    MWS_DBG(("APISendMsgToClient: %d Starting", client->client_handle));

    switch(msg_type)
    {
    case IPC_MSG_TYPE_SYNC:
        sys_status = IPCServer_SendSyncMsg(client, msg);
        break;

    case IPC_MSG_TYPE_ASYNC:
        sys_status = IPCServer_SendMsg(client, msg);
        break;

    default:
        MWS_DBG(("Unknown IPC MESG send type"));
        break;
    }

    MWS_DBG(("APISendMsgToClient: Exited"));

    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : APIClientSelfDestroy
 *  Description   :
 *
 *  Parameters    : IPC_CONNECTED_CLIENT *client
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS APIClientSelfDestroy(IPC_CONNECTED_CLIENT *client)
{
    IPCServer_SelfClientConnectionClose(client);
	return OK;
}

/*******************************************************************************
 *  Function Name : APIGetClientHandler
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
IPC_CONNECTED_CLIENT *APIGetClientHandler( uint8_t *interface_name)
{
    MW_INTERFACE_NODE      *intf_node;

    CONNECTED_CLIENT_NODE    *client_node;
    CONNECTED_CLIENT_NODE    *temp_node;

    IPC_CONNECTED_CLIENT *client = NULL;

    MWS_DBG(("APIGetClientHandler: for the interface %s", interface_name));

    client_node = f_server_info.client_list;
    while (client_node)
    {
        if(!( strcmp((char *)interface_name, (char *)client_node->client.interface_name)))
        {
            client = (&(client_node->client));;
            MWS_DBG(("The requested interface name is connected with one of the client"));
            break;
        }
        else
        {
            client_node = client_node->next;
        }
    }

    return client;
}

/*******************************************************************************
 *  Function Name : MWIPCServerInit
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void MWIPCServerInit(void)
{
	IPC_SERVER_INFO          f_ipc_svr_info;
    MW_INTERFACE_NODE  *intf_node;
    ST_PROCESS_INFO     *tmp_procinfo;
    SYSTEM_STATUS       status;
    SYSTEMCONFIG_HANDLE cfg_file;

    IPC_INTERFACE_INFO  intf_info;
    char                proc_name[MAX_IPC_NAME_LENGTH];
    uint32_t            bufferlen;
    uint8_t            key[4*MAX_IPC_NAME_LENGTH];
    uint32_t                server_comp_name_index = 0;

    MWS_DBG(("MWIPCServerInit: Starting"));

    bufferlen = MAX_IPC_NAME_LENGTH;
    SYSTEMUTIL_THR_GetProcessName( proc_name, &bufferlen );
    strcpy((char *)f_ipc_svr_info.process_name, (char *)proc_name);

    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        MWS_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
        return;
    }

    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_SERVER_COMP_NAME", proc_name);
    bufferlen = MAX_IPC_NAME_LENGTH;
    status = SYSTEMCONFIG_GetStringValue( cfg_file, MW_PROCESS_CONFIG_SECTION_ID,
        key, &bufferlen, f_ipc_svr_info.comp_name );
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        MWS_DBG(("Can't Read %s interface name \n", key));
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
        return;
    }
    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                               MW_PROCESS_CONFIG_SECTION_ID,
                               "MW_SERVER_COMP_NAME_INDEX",
                               &server_comp_name_index);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
         MWS_ERROR_DBG(("Can't Read MW_SERVER_COMP_NAME_INDEX \n"));
         (void)SYSTEMCONFIG_CloseFile(cfg_file);
         return;
    }
    MWS_DBG(("MWIPCServerInit: server_comp_name_index:0x%x ",server_comp_name_index));

#ifdef SYSTEMD_SUPPORT
    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                               MW_PROCESS_CONFIG_SECTION_ID,
                               "MW_SYSTEM_INIT_NOTIFICATION_CONFIG",
                               &f_mwsys_init_completion_config);

    if( SYSTEMCONFIG_STATUS_OK != status)
    {
         MWS_ERROR_DBG(("Can't Read MW_SYSTEM_INIT_NOTIFICATION_CONFIG \n"));
         (void)SYSTEMCONFIG_CloseFile(cfg_file);
         return;
    }
#endif

    f_ipc_svr_info.version      = (IPC_ComponentVersion)getpid();
    f_ipc_svr_info.server_comp_name_index = server_comp_name_index;
    f_ipc_svr_info.listener     = MWIPCServerListener;

    MWS_DBG(("MWIPCServerInit: IPCServer_Init Starting"));

    status = IPCServer_Init(&f_ipc_svr_info, &f_server_info.handle);

    if(status == IPC_SERVER_STATUS_OK)
    {
        MWS_DBG(("MWIPCServerInit: Server Handle:%d", f_server_info.handle));
        /* Register interface which are added before Server creation */
        intf_node = f_server_info.intf_list;
        while (intf_node)
        {
            MWS_DBG(("MWIPCServerInit: Register Interface:%s", intf_node->intf_info.intf_name));

            intf_info.name          = intf_node->intf_info.intf_name;
            intf_info.event_handle  = intf_node->intf_info.event_listener;
            intf_info.req_handler   = intf_node->intf_info.req_handler;

            IPCServer_RegisterInterface(f_server_info.handle,&intf_info);

            intf_node = intf_node->next;
            MWS_DBG(("Next Node : %d", intf_node));
        }
    }

	/*Creating MW server dedicated for	verifier process and registering all the interfaces*/
#ifdef VERIFIER_AS_SEPARATE_PROCESS
			 if ( SYSTEMCONFIG_STATUS_OK !=  MWIPC_CreateServerForVerifier(cfg_file, proc_name, f_ipc_svr_info.version) )
			 {
				MWS_DBG(("MWIPCServerInit: MWIPC_CreateServerForVerifier failed"));
			 }

#endif /* VERIFIER_AS_SEPARATE_PROCESS */

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    MWS_DBG(("MWIPCServerInit() Exited"));

    return;
}

/*******************************************************************************
 *
 *  Function Name : MWIPCServerListener
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS MWIPCServerListener(IPC_SERVER_ControlEvent event,
    struct _IPC_CONNECTED_CLIENT_ *client)
{
    MW_INTERFACE_NODE      *intf_node;

    CONNECTED_CLIENT_NODE    *client_node;
    CONNECTED_CLIENT_NODE    *temp_node;

    MWS_DBG(("****************** MWIPCServerListener: *********************"));

    switch (event)
    {
    case IPC_SERVER_ControlEventUNDEF:
        MWS_DBG(("MWS_ServerListener: IPC_SERVER_ControlEventUNDEF"));
        break;

    case IPC_SERVER_ControlEventConnectionCreated:
        if (f_server_info.client_count < MAX_IPC_CLIENT)
        {
            MWS_DBG(("MWS_ServerListener: IPC_SERVER_ControlEventConnectionCreated"));

            client_node = APIMalloc(sizeof(CONNECTED_CLIENT_NODE));
            if (client_node)
            {
                client_node->client = *client;
                client_node->next  = NULL;

                MWS_DBG(("Connected Client Info"));
                MWS_DBG(("Client Handle %d ", client_node->client.client_handle));
                MWS_DBG(("Intf Name %s ", client_node->client.interface_name));
                MWS_DBG(("Client Version ", client_node->client.version));

                if(f_server_info.client_list == NULL)
                {
                    f_server_info.client_list = client_node;
                }
                else
                {
                    client_node->next = f_server_info.client_list;
                    f_server_info.client_list = client_node;
                }

                /* Notify to Interface owner */
                intf_node = f_server_info.intf_list;
                while (intf_node)
                {
                    if(!( strcmp((char *)intf_node->intf_info.intf_name, (char *)client_node->client.interface_name)))
                    {
                        MWS_DBG(("The connected client interface is registered with this server"));

                        /* So notify the client info to interface component
                            by registered client handle  */
                        intf_node->intf_info.client_handler(IPC_CLIENT_CREATED,
                            &(client_node->client));
                        break;
                    }
                    else
                    {
                        intf_node = intf_node->next;
                    }
                }
            }
            else
            {
                MWS_ERROR_DBG(("Memory allocation is failed for client info in middleware process"));
            }
        }
        else
        {
            MWS_ERROR_DBG(("More no of clients are connected with Middleware server"));
        }
        break;

    case IPC_SERVER_ControlEventConnectionDestroyed:
        MWS_DBG(("MWS_ServerListener: IPC_SERVER_ControlEventConnectionDestroyed"));

        client_node = f_server_info.client_list;
        temp_node = 0;

        while (client_node)
        {
            if(client_node->client.client_handle == client->client_handle)
            {
                if (temp_node)
                    temp_node->next = client_node->next;
                else
                    f_server_info.client_list = client_node->next;

                /* Notify to Interface owner */
                intf_node = f_server_info.intf_list;
                while (intf_node)
                {
                    if(!( strcmp((char *)intf_node->intf_info.intf_name, (char *)client_node->client.interface_name)))
                    {
                        MWS_DBG(("The connected client interface is registered with this server"));

                        /* So notify the client info to interface component
                            by registered client handle  */
                        intf_node->intf_info.client_handler(IPC_CLIENT_DESTROYED,
                            &(client_node->client));
                        break;
                    }
                    else
                    {
                        intf_node = intf_node->next;
                    }
                }
                APIFree(client_node);
                break;
            }
            else
            {
                temp_node = client_node;
                client_node = client_node->next;
            }
        }
        break;

    default:
        MWS_DBG(("MWS_ServerListener: default"));
        break;
    }

    return 0;
}

#ifdef SYSTEMD_SUPPORT
STATUS APINotifySystemd(SD_MW_STATE_NOTIFY index)
{
	STATUS status = ERROR;
        int ret = 0;
        static int notification_value = 0;
        notification_value |= index;
        if((f_mwsys_init_completion_config & notification_value) == f_mwsys_init_completion_config)
        {
            ret = sd_notify(SET_ENVIRONMENT, READY_STATE);
            status = OK;
        }
        
        return status;
}
#endif

#endif
