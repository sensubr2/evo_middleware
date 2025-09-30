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
*  Project Name        :  NDS ipcutil unit test
*  Task/Module Name    :
*  File Name           :  ipcutil_testclient.c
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

/*****************************************************************************
 Global variables
 ****************************************************************************/
bool IsTestCompleted;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS IPCTEST_ClientEventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    int magicvalue;

    switch(event_id)
    {
    case IPC_SERVER_PROC_ASYNC_MSG_ID:
        pl =  (uint8_t *)IPCUtil_DeserializeUint32(pl, &magicvalue);
        /* Allocate the serialized message object */

        if (magicvalue == IPC_SERVER_PROC_ASYNC_MSG_MAGIC_ID)
        {
            printf("IPCTEST_ServerAsyncMsgPost Test 3: SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ServerAsyncMsgPost Test 3: FAILED\n");
        }
        IsTestCompleted = TRUE;
        break;
    }
}

static SYSTEM_STATUS IPCTEST_ClientRequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz,
    IPCUtil_Message *ipcmsg)
{
    int magicvalue;

    switch(req_id)
    {
    case IPC_SERVER_PROC_SYNC_MSG_ID:
        pl =  (uint8_t *)IPCUtil_DeserializeUint32(pl, &magicvalue);

        /* Allocate the serialized message object */
        IPCUtil_AllocateMessage(ipcmsg, 4, 0);

        if (magicvalue == IPC_SERVER_PROC_SYNC_MSG_MAGIC_ID)
        {
            *(ipcmsg->msg_id) = IPC_SERVER_PROC_SYNC_MSG_ID;
            IPCUtil_SerializeUint32(ipcmsg, IPC_SERVER_PROC_SYNC_REC_MSG_SUCCESS );
        }
        else
        {
            *(ipcmsg->msg_id) = IPC_SERVER_PROC_SYNC_MSG_ID;
            IPCUtil_SerializeUint32(ipcmsg, IPC_SERVER_PROC_SYNC_REC_MSG_FAILED);
        }
        IsTestCompleted = TRUE;
        break;
    }

    return SYSTEMUTIL_STATUS_OK;
}

static int IPCTEST_ClientCreateProc(void)
{
    int count = 0;

    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;
    pid_t cpid;
    IPC_CLIENT_INFO ipc_client_info;

    IPCUTIL_CLIENT_HANDLE  client_handle[5];

    /* Start Running Client create thread */
    switch(1)
    {
    case 1:
        printf("IPCTEST_ClientCreate Test 1: Invalid arguments (NULL)\n");
        client_handle[0] = IPCClient_Create(NULL);

        if ( client_handle[0] == -1 )
        {
            printf("IPCTEST_ClientCreate Test 1: SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ClientCreate Test 1: FAILED\n");
            break;
        }

    case 2:
        printf("IPCTEST_ClientCreate Test 2: Invalid arguments Req Handler NULL\n");
        strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
        strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
        strcpy(ipc_client_info.interface_name, "TEST_Intf" );
        ipc_client_info.version        = getpid();
        ipc_client_info.req_handler    = NULL;
        ipc_client_info.event_handle = IPCTEST_ClientEventListener;

        client_handle[0] = IPCClient_Create(&ipc_client_info);

        if ( client_handle[0] == -1 )
        {
            printf("IPCTEST_ClientCreate Test 2: SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ClientCreate Test 2: FAILED\n");
            break;
        }

    case 3:
        printf("IPCTEST_ClientCreate Test 3: Invalid arguments Event Listner NULL\n");
        strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
        strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
        strcpy(ipc_client_info.interface_name, "TEST_Intf" );
        ipc_client_info.version        = getpid();
        ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
        ipc_client_info.event_handle = NULL;

        client_handle[0] = IPCClient_Create(&ipc_client_info);

        if ( client_handle[0] == -1 )
        {
            printf("IPCTEST_ClientCreate Test 3: SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ClientCreate Test 3: FAILED\n");
            break;
        }

    case 4:
        printf("IPCTEST_ClientCreate Test 4: Proper arguments\n");
        strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
        strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
        strcpy(ipc_client_info.interface_name, "TEST_Intf" );
        ipc_client_info.version        = getpid();
        ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
        ipc_client_info.event_handle = IPCTEST_ClientEventListener;

        client_handle[0] = IPCClient_Create(&ipc_client_info);

        if ( client_handle[0] == -1 )
        {
            printf("IPCTEST_ClientCreate Test 4: FAILED\n");
            break;
        }
        else
        {
            count++;
            printf("IPCTEST_ClientCreate Test 4: SUCCESS\n");
            sleep(2);
        }

    case 5:
        printf("IPCTEST_ClientCreate Test 5: Max Client Register\n");

        strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
        strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
        strcpy(ipc_client_info.interface_name, "TEST_Intf" );
        ipc_client_info.version        = getpid();
        ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
        ipc_client_info.event_handle = IPCTEST_ClientEventListener;

        while ( 1 )
        {
            client_handle[count] = IPCClient_Create(&ipc_client_info);
            if(client_handle[count] == -1)
            {
                break;
            }
            else
            {
                sleep(2);
                count++;
            }
        }

        if(count==4)
        {
            printf("IPCTEST_ClientCreate Test 5: SUCCESS\n");
            sleep(2);
        }
        else
        {
            printf("IPCTEST_ClientCreate Test 5: FAILED\n");
            break;
        }
    }

    count = 0;
    while(client_handle[count] != -1)
    {
        status = IPCClient_Term(client_handle[count]);
        if(status==IPC_CLIENT_STATUS_OK)
        {
            printf("IPCClient_Term SUCCESS \n");
        }
        else
        {
            printf("IPCClient_Term FAILED \n");
        }
        count++;
    }
    exit(-1);
}

static int IPCTEST_ClientTerminateProc(void)
{
    SYSTEM_STATUS       status;
    pid_t cpid;
    IPC_CLIENT_INFO ipc_client_info;

    IPCUTIL_CLIENT_HANDLE  client_handle;

    strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
    strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
    strcpy(ipc_client_info.interface_name, "TEST_Intf" );
    ipc_client_info.version        = getpid();
    ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
    ipc_client_info.event_handle = IPCTEST_ClientEventListener;

    client_handle = IPCClient_Create(&ipc_client_info);

    if ( client_handle == -1 )
    {
        printf("IPCTEST_ClientTerminate Test: FAILED\n");
    }
    else
    {
        /* Start Running Client terminate test case */
        switch(1)
        {
        case 1:
            printf("IPCTEST_ClientTerminate Test 1: Invalid Arguments (NULL)\n");
            status = IPCClient_Term(0);
            if ( status == IPC_CLIENT_STATUS_ERROR )
            {
                printf("IPCTEST_ClientCreate Test 1: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientCreate Test 1: FAILED\n");
                break;
            }

        case 2:
            printf("IPCTEST_ClientTerminate Test 2: Proper Arguments\n");
            status = IPCClient_Term(client_handle);
            if ( status == IPC_CLIENT_STATUS_OK)
            {
                printf("IPCTEST_ClientCreate Test 2: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientCreate Test 2: FAILED\n");
                break;
            }
        }
    }
    exit(-1);
}

static int IPCTEST_ClientReceiveServerMsgProc(void)
{
    int count = 0;

    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;
    pid_t cpid;
    IPC_CLIENT_INFO ipc_client_info;

    IPCUTIL_CLIENT_HANDLE  client_handle;

    IsTestCompleted = FALSE;
    strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
    strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
    strcpy(ipc_client_info.interface_name, "TEST_Intf" );
    ipc_client_info.server_comp_name_index = 1;
    ipc_client_info.version        = getpid();
    ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
    ipc_client_info.event_handle = IPCTEST_ClientEventListener;
    client_handle = IPCClient_Create(&ipc_client_info);
    if ( client_handle == -1 )
    {
        printf("IPCTEST_ClientReceiveServerMsg Test: FAILED\n");
    }
    else
    {
        while(!IsTestCompleted)
        {
            sleep(5);
        }

        IPCClient_Term(client_handle);
        
        printf("IPCTEST_ClientReceiveServerMsg Test: SUCCESS\n");
    }
    
    exit(-1);
}

static int IPCTEST_ClientSendSyncMsgProc(void)
{
    IPCUtil_Message msg = {0};
    uint32_t        msg_len = 0;

    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;
    pid_t cpid;
    IPC_CLIENT_INFO ipc_client_info;

    IPCUTIL_CLIENT_HANDLE  client_handle;

    IsTestCompleted = FALSE;
    strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
    strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
    strcpy(ipc_client_info.interface_name, "TEST_Intf" );
    ipc_client_info.version        = getpid();
    ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
    ipc_client_info.event_handle = IPCTEST_ClientEventListener;
    client_handle = IPCClient_Create(&ipc_client_info);
    if ( client_handle == -1 )
    {
        printf("IPCTEST_ClientSendSyncMsg Test: FAILED\n");
    }
    else
    {
        switch(3)
        {
        case 1:
            printf("IPCTEST_ClientSendSyncMsg Test 1: Invalid arguments (null msg)\n");
            status = IPCClient_SendSyncMsg( client_handle, NULL );

            if(status == -1 )
            {
                printf("IPCTEST_ClientSendSyncMsg Test 1: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientSendSyncMsg Test 1: FAILED\n");
                break;
            }

        case 2:
            printf("IPCTEST_ClientSendSyncMsg Test 2: Invalid arguments (null handle)\n");
            /* Calculate the size of the serialized message */
            msg_len = sizeof(uint32_t);
            /* Allocate the serialized message object */
            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            if (!msg.msg_id)
            {
                printf("IPCTEST_ClientSendSyncMsg Test 2: FAILED\n");
                break;
            }
            else
            {
                *(msg.msg_id) = IPC_CLIENT_PROC_SYNC_MSG_ID;
                IPCUtil_SerializeUint32(&msg, IPC_CLIENT_PROC_SYNC_MSG_MAGIC_ID );
                status = IPCClient_SendSyncMsg ( NULL, &msg );

                if(status == -1)
                {
                    printf("IPCTEST_ClientSendSyncMsg Test 2: SUCCESS\n");
                }
                else
                {
                    printf("IPCTEST_ClientSendSyncMsg Test 2: FAILED\n");
                    break;
                }

                IPCUtil_FreeMessage(&msg);
            }

        case 3:
            printf("IPCTEST_ClientSendSyncMsg Test 3: Proper arguments\n");
            /* Calculate the size of the serialized message */
            msg_len = sizeof(uint32_t);
            /* Allocate the serialized message object */
            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            if (!msg.msg_id)
            {
                printf("IPCTEST_ClientSendSyncMsg Test 3: FAILED\n");
                break;
            }
            else
            {
                *(msg.msg_id) = IPC_CLIENT_PROC_SYNC_MSG_ID;
                IPCUtil_SerializeUint32(&msg, IPC_CLIENT_PROC_SYNC_MSG_MAGIC_ID );
                status = IPCClient_SendSyncMsg ( client_handle, &msg );

                if(status == IPC_CLIENT_PROC_SYNC_REC_MSG_SUCCESS)
                {
                    printf("IPCTEST_ClientSendSyncMsg Test 3: SUCCESS\n");
                }
                else
                {
                    printf("IPCTEST_ClientSendSyncMsg Test 3: FAILED\n");
                    break;
                }

                IPCUtil_FreeMessage(&msg);
            }
        }
        sleep(3);
        IPCClient_Term(client_handle);
    }

    exit(-1);
}


static int IPCTEST_ClientSendAsyncMsgProc(void)
{
    IPCUtil_Message msg = {0};
    uint32_t        msg_len = 0;

    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;
    pid_t cpid;
    IPC_CLIENT_INFO ipc_client_info;

    IPCUTIL_CLIENT_HANDLE  client_handle;

    IsTestCompleted = FALSE;
    strcpy(ipc_client_info.process_name, "CLIENT_PROC" );
    strcpy(ipc_client_info.server_process_name, "SERVER_PROC" );
    strcpy(ipc_client_info.interface_name, "TEST_Intf" );
    ipc_client_info.version        = getpid();
    ipc_client_info.req_handler    = IPCTEST_ClientRequestHandler;
    ipc_client_info.event_handle = IPCTEST_ClientEventListener;
    client_handle = IPCClient_Create(&ipc_client_info);
    if ( client_handle == -1 )
    {
        printf("IPCTEST_ClientSendAsyncMsg Test: FAILED\n");
    }
    else
    {
        switch(1)
        {
        case 1:
            printf("IPCTEST_ClientSendAsyncMsg Test 1: Invalid arguments (null msg)\n");
            status = IPCClient_SendMsg( client_handle, NULL );

            if(status == -1 )
            {
                printf("IPCTEST_ClientSendAsyncMsg Test 1: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientSendAsyncMsg Test 1: FAILED\n");
                break;
            }

        case 2:
            printf("IPCTEST_ClientSendAsyncMsg Test 2: Invalid arguments (null handle)\n");
            /* Calculate the size of the serialized message */
            msg_len = sizeof(uint32_t);
            /* Allocate the serialized message object */
            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            if (!msg.msg_id)
            {
                printf("IPCTEST_ClientSendAsyncMsg Test 2: FAILED\n");
                break;
            }
            else
            {
                *(msg.msg_id) = IPC_CLIENT_PROC_ASYNC_MSG_ID;
                IPCUtil_SerializeUint32(&msg, IPC_CLIENT_PROC_ASYNC_MSG_MAGIC_ID );
                status = IPCClient_SendMsg ( NULL, &msg );

                if(status == -1)
                {
                    printf("IPCTEST_ClientSendAsyncMsg Test 2: SUCCESS\n");
                }
                else
                {
                    printf("IPCTEST_ClientSendAsyncMsg Test 2: FAILED\n");
                    break;
                }

                IPCUtil_FreeMessage(&msg);
            }

        case 3:
            printf("IPCTEST_ClientSendAsyncMsg Test 3: Proper arguments\n");
            /* Calculate the size of the serialized message */
            msg_len = sizeof(uint32_t);
            /* Allocate the serialized message object */
            IPCUtil_AllocateMessage(&msg, msg_len, 0);
            if (!msg.msg_id)
            {
                printf("IPCTEST_ClientSendAsyncMsg Test 3: FAILED\n");
                break;
            }
            else
            {
                *(msg.msg_id) = IPC_CLIENT_PROC_ASYNC_MSG_ID;
                IPCUtil_SerializeUint32(&msg, IPC_CLIENT_PROC_ASYNC_MSG_MAGIC_ID );
                status = IPCClient_SendMsg ( client_handle, &msg );
                IPCUtil_FreeMessage(&msg);
            }
        }
        sleep(3);
        IPCClient_Term(client_handle);
    }

    exit(-1);
}


int main(int argc, char *argv[])
{
    SYSTEM_STATUS       status;

    OSInit();

    /* Child process handling */
    status = IPCUtil_Init((uint8_t *)"CLIENT_PROC");

    if( !( strcmp(argv[1], "1") ) )
    {
        IPCTEST_ClientCreateProc();
    }
    else if( !( strcmp(argv[1], "2") ) )
    {
        IPCTEST_ClientTerminateProc();
    }
    else if( !( strcmp(argv[1], "3") ) )
    {
        IPCTEST_ClientReceiveServerMsgProc();
    }
    else if( !( strcmp(argv[1], "4") ) )
    {
        IPCTEST_ClientReceiveServerMsgProc();
    }
    else if( !( strcmp(argv[1], "5") ) )
    {
        IPCTEST_ClientSendSyncMsgProc();
    }
    else if( !( strcmp(argv[1], "6") ) )
    {
        IPCTEST_ClientSendAsyncMsgProc();
    }
    else
    {
        printf("Invalid command line argument %s", argv[1] );
    }
    return;
}

