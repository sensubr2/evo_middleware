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
*  Project Name        :  NDS ipcutil test
*  Task/Module Name    :
*  File Name           :  ipcutil_test.c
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <stropts.h>
#include <signal.h>
#include "stddef.h"
#include <pthread.h>
#include <semaphore.h>
#include "errno.h"
//#include "mqueue.h"
#include "sys/types.h"
#include "sys/stat.h"
#include "sys/wait.h"
#include "sys/shm.h"
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/utsname.h>

#include <sched.h>
#include <linux/unistd.h>
/* General includes */
#include "type.h"
#include "apitype.h"

#include "xprivs.h"

#include "ipc_client.h"
#include "ipc_server.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"

#include "ipcutil_test.h"

#define NOT_REQ     0

/*****************************************************************************
 Global variables
 ****************************************************************************/
int NoOfClientConnected;
bool IsClientConnected;
bool IsClientDestroyed;

IPC_CONNECTED_CLIENT clienthandle;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS IPCTEST_ServerRequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *ipcmsg);
static SYSTEM_STATUS IPCTEST_ServerEventListener(uint32_t event_id, uint8_t *pl,
    uint32_t pl_sz);

/*****************************************************************************
 Function definition
 ****************************************************************************/
static SYSTEM_STATUS IPCTEST_ServerRequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *ipcmsg)
{
    int magicvalue;

    switch(req_id)
    {
    case IPC_CLIENT_PROC_SYNC_MSG_ID:
        pl =  (uint8_t *)IPCUtil_DeserializeUint32(pl, &magicvalue);

        /* Allocate the serialized message object */
        IPCUtil_AllocateMessage(ipcmsg, 4, 0);

        if (magicvalue == IPC_CLIENT_PROC_SYNC_MSG_MAGIC_ID)
        {
            *(ipcmsg->msg_id) = IPC_CLIENT_PROC_SYNC_MSG_ID;
            IPCUtil_SerializeUint32(ipcmsg, IPC_CLIENT_PROC_SYNC_REC_MSG_SUCCESS );
        }
        else
        {
            *(ipcmsg->msg_id) = IPC_CLIENT_PROC_SYNC_MSG_ID;
            IPCUtil_SerializeUint32(ipcmsg, IPC_CLIENT_PROC_SYNC_REC_MSG_FAILED);
        }
        break;
    }

    return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS IPCTEST_ServerEventListener(uint32_t event_id, uint8_t *pl,
    uint32_t pl_sz)
{
    int magicvalue;

    switch(event_id)
    {
    case IPC_CLIENT_PROC_ASYNC_MSG_ID:
        pl =  (uint8_t *)IPCUtil_DeserializeUint32(pl, &magicvalue);
        /* Allocate the serialized message object */

        if (magicvalue == IPC_CLIENT_PROC_ASYNC_MSG_MAGIC_ID)
        {
            printf("IPCTEST_ClientSendAsyncMsg Test 3: SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ClientSendAsyncMsg Test 3: FAILED\n");
        }
        break;
    }
}

static SYSTEM_STATUS IPCTEST_ServerControlListener( IPC_SERVER_ControlEvent event,
    IPC_CONNECTED_CLIENT *client)
{
    switch(event)
    {
    case IPC_SERVER_ControlEventConnectionCreated:
        //printf("IPC_SERVER_ControlEventConnectionCreated Event received in Server \n");
        clienthandle = *client;
        IsClientConnected = TRUE;
        NoOfClientConnected++;
    break;

    case IPC_SERVER_ControlEventConnectionDestroyed:
        NoOfClientConnected--;
        //printf("IPC_SERVER_ControlEventConnectionDestroyed Event received in Server\n");
    }

    return 0;
}

int g_signal_catched = 0;

void ctrl_c_sig_handler(int signo)
{
    printf("ctrl_c_sig_handler: signal catched\n");
    g_signal_catched = 1;
}


/*****************************************************************************/
/* Server Message Handling                                                   */
/*****************************************************************************/
void IPCTEST_ServerSyncMsgPost(void)
{
    IPC_INTERFACE_INFO intf_info;
    char *args[5];
    int count = 0;
    IPCUtil_Message msg = {0};
    uint32_t        msg_len = 0;

    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;

    int   cpid;

    printf("\n\n");
    printf("************************************************\n");
    printf("**********Server SYNC Msg post******************\n");
    printf("************************************************\n");

    IsClientConnected = FALSE;
    NoOfClientConnected = 0;

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
    ipc_svr_info.server_comp_name_index = 1;
    ipc_svr_info.version        = 0x100;
    ipc_svr_info.listener       = IPCTEST_ServerControlListener;
    status = IPCServer_Init(&ipc_svr_info, &handle);

    if(status==IPC_SERVER_STATUS_OK)
    {
        intf_info.name = "TEST_Intf";
        intf_info.req_handler = IPCTEST_ServerRequestHandler;
        intf_info.event_handle = IPCTEST_ServerEventListener;

        /* Register Test interface */
        status = IPCServer_RegisterInterface( handle, &intf_info );

#if NOT_REQ
        cpid = vfork();

        if (cpid == 0)
        {
            args[0] = (char *)"mor_epg_ClientProc";
            args[1] = (char *)"3";
            args[2] = NULL;
            args[3] = NULL;
            args[4] = NULL;
            execvp(args[0], args);
        }
        else
#else
        {
            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
            while(!IsClientConnected)
            {
                sleep(1);
            }

            switch(3)
            {
            case 1:
                printf("IPCTEST_ServerSyncMsgPost Test 1: Invalid arguments (null msg)\n");
                status = IPCServer_SendSyncMsg ( &clienthandle, NULL );

                if(status == -1 )
                {
                    printf("IPCTEST_ServerSyncMsgPost Test 1: SUCCESS\n");
                }
                else
                {
                    printf("IPCTEST_ServerSyncMsgPost Test 1: FAILED\n");
                    break;
                }

            case 2:
                printf("IPCTEST_ServerSyncMsgPost Test 2: Invalid arguments (null handle)\n");
                /* Calculate the size of the serialized message */
                msg_len = sizeof(uint32_t);
                /* Allocate the serialized message object */
                IPCUtil_AllocateMessage(&msg, msg_len, 0);
                if (!msg.msg_id)
                {
                    printf("IPCTEST_ServerSyncMsgPost Test 2: FAILED\n");
                    break;
                }
                else
                {
                    *(msg.msg_id) = IPC_SERVER_PROC_SYNC_MSG_ID;
                    IPCUtil_SerializeUint32(&msg, IPC_SERVER_PROC_SYNC_MSG_MAGIC_ID );
                    status = IPCServer_SendSyncMsg ( NULL, &msg );

                    if(status == -1)
                    {
                        printf("IPCTEST_ServerSyncMsgPost Test 2: SUCCESS\n");
                    }
                    else
                    {
                        printf("IPCTEST_ServerSyncMsgPost Test 2: FAILED\n");
                        break;
                    }

                    IPCUtil_FreeMessage(&msg);
                }

            case 3:
                printf("IPCTEST_ServerSyncMsgPost Test 3: Proper arguments\n");
                /* Calculate the size of the serialized message */
                msg_len = sizeof(uint32_t);
                /* Allocate the serialized message object */
                IPCUtil_AllocateMessage(&msg, msg_len, 0);
                if (!msg.msg_id)
                {
                    printf("IPCTEST_ServerSyncMsgPost Test 3: FAILED\n");
                    break;
                }
                else
                {
                    *(msg.msg_id) = IPC_SERVER_PROC_SYNC_MSG_ID;
                    IPCUtil_SerializeUint32(&msg, IPC_SERVER_PROC_SYNC_MSG_MAGIC_ID );
                    status = IPCServer_SendSyncMsg ( &clienthandle, &msg );

                    if(status == IPC_SERVER_PROC_SYNC_REC_MSG_SUCCESS)
                    {
                        printf("IPCTEST_ServerSyncMsgPost Test 3: SUCCESS\n");
                    }
                    else
                    {
                        printf("IPCTEST_ServerSyncMsgPost Test 3: FAILED\n");
                        break;
                    }

                    IPCUtil_FreeMessage(&msg);
                }
            }

#if NOT_REQ
            while(1)
            {
                if (waitpid(cpid, NULL, 0) > 0)    /* Wait for child */
                {
                    printf("Child Process Terminated \n");
                    break;
                }
            }

            status = IPCServer_Term(handle);
            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerSyncMsgPost: IPCServer_Term SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ServerSyncMsgPost: IPCServer_Term FAILED\n");
            }
#else
            #include <signal.h>
            while (1)
            {
                if (signal(SIGINT, ctrl_c_sig_handler) == SIG_ERR) {
                    printf("IPCTEST_ServerSyncMsgPost: can't catch SIGINT\n");
                }

                if (g_signal_catched == 1) {
                    status = IPCServer_Term(handle);
                    if(status == IPC_SERVER_STATUS_OK)
                    {
                        printf("IPCTEST_ServerSyncMsgPost: IPCServer_Term SUCCESS\n");
                    }
                    else
                    {
                        printf("IPCTEST_ServerSyncMsgPost: IPCServer_Term FAILED\n");
                    }
                    break;
                }
                else {
                    sleep(1);
                }
            }
#endif
        }
#endif
    }
    else
    {
        printf("IPCTEST_ServerSyncMsgPost Test: FAILED in Server Initalization\n");
    }
}

void IPCTEST_Start(void)
{
    SYSTEM_STATUS status;

    /* IPC Init for Parent process */
    status = IPCUtil_Init((uint8_t *)"SERVER_PROC");
    if(status == IPCUTIL_STATUS_OK)
    {
        printf("\SERVER_PROC IPCUtil_Init SUCCESS \n");
    }
    else
    {
        printf("\SERVER_PROC IPCUtil_Init FAILED \n");
        return;
    }

    IPCTEST_ServerSyncMsgPost();

    return;
}

int main(void)
{
    OSInit();
    
    IPCTEST_Start();
    return 0;
}

