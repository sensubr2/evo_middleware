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
#include "mqueue.h"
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

    IPCTEST_ServerCreate();
    IPCTEST_ServerRegisterInterface();
    IPCTEST_ServerTermination();

    IPCTEST_ClientCreate();
    IPCTEST_ClientTerminate();
    IPCTEST_ServerSyncMsgPost();
    IPCTEST_ServerAsyncMsgPost();

    IPCTEST_ClientSyncMsgPost();
    IPCTEST_ClientAsyncMsgPost();

    return;
}

/* Server Create Test case */
void IPCTEST_ServerCreate(void)
{
    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;
    IPCUTIL_SERVER_HANDLE  handle_1;

    printf("\n\n");
    printf("************************************************\n");
    printf("**********ServerCreate Test*********************\n");
    printf("************************************************\n");

    switch(1)
    {
    case 1:
        printf("IPCTEST_ServerCreate Test 1: Invalid Argument (server info)\n");
        status = IPCServer_Init(NULL, &handle);
        if(status == IPC_SERVER_STATUS_OK)
        {
            printf("IPCTEST_ServerCreate Test 1: FAILED\n");
            break;
        }
        else
        {
            printf("IPCTEST_ServerCreate Test 1: SUCCESS\n");
        }

    case 2:
        printf("IPCTEST_ServerCreate Test 2: Invalid Argument (server handle)\n");
        strcpy(ipc_svr_info.process_name,"SERVER_PROC");
        strcpy(ipc_svr_info.comp_name,"SERVER_PROC_SERVER_COMP");
        ipc_svr_info.version        = 0x100;
        ipc_svr_info.listener       = IPCTEST_ServerControlListener;
        status = IPCServer_Init(&ipc_svr_info, NULL);
        if(status == IPC_SERVER_STATUS_OK)
        {
            printf("IPCTEST_ServerCreate Test 2: FAILED\n");
            break;
        }
        else
        {
            printf("IPCTEST_ServerCreate Test 2: SUCCESS\n");
        }

    case 3:
        printf("IPCTEST_ServerCreate Test 3: Invalid Argument (listener)\n");
        strcpy(ipc_svr_info.process_name,"SERVER_PROC");
        strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
        ipc_svr_info.version        = 0x100;
        ipc_svr_info.listener       = NULL;
        status = IPCServer_Init(&ipc_svr_info, &handle);
        if(status == IPC_SERVER_STATUS_OK)
        {
            printf("IPCTEST_ServerCreate Test 3: FAILED\n");
            break;
        }
        else
        {
            printf("IPCTEST_ServerCreate Test 3: SUCCESS\n");
        }

    case 4:
        printf("IPCTEST_ServerCreate Test 4: Proper Arguments\n");
        strcpy(ipc_svr_info.process_name,"SERVER_PROC");
        strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
        ipc_svr_info.version        = 0x100;
        ipc_svr_info.listener       = IPCTEST_ServerControlListener;
        status = IPCServer_Init(&ipc_svr_info, &handle);
        if(status == IPC_SERVER_STATUS_OK)
        {
            printf("IPCTEST_ServerCreate Test 4: SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ServerCreate Test 4: FAILED\n");
            break;
        }

    case 5:
        printf("IPCTEST_ServerCreate Test 5: Try to create more than one server\n");
        strcpy(ipc_svr_info.process_name,"SERVER_PROC_1");
        strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP_1");
        ipc_svr_info.version        = 0x100;
        ipc_svr_info.listener       = IPCTEST_ServerControlListener;
        status = IPCServer_Init(&ipc_svr_info, &handle_1);
        if(status == IPC_SERVER_STATUS_OK)
        {
            printf("IPCTEST_ServerCreate Test 5: FAILED\n");
            break;
        }
        else
        {
            printf("IPCTEST_ServerCreate Test 5: SUCCESS\n");
        }
    }

    if(handle)
    {
        status = IPCServer_Term(handle);
        if(status == IPC_SERVER_STATUS_OK)
        {
            printf("IPCTEST_ServerCreate: IPCServer_Term SUCCESS\n");
        }
        else
        {
            printf("IPCTEST_ServerCreate: IPCServer_Term FAILED\n");
        }
    }

    return;
}

void IPCTEST_ServerRegisterInterface(void)
{
    int count;
    IPC_SERVER_INFO         ipc_svr_info;
    SYSTEM_STATUS           status;
    IPCUTIL_SERVER_HANDLE   handle;
    char intf_name[32];
    IPC_INTERFACE_INFO intf_info;

    printf("\n\n");
    printf("************************************************\n");
    printf("**********Register Intf Test********************\n");
    printf("************************************************\n");

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
    ipc_svr_info.version        = 0x100;
    ipc_svr_info.listener       = IPCTEST_ServerControlListener;
    status = IPCServer_Init(&ipc_svr_info, &handle);

    if(status == IPC_SERVER_STATUS_OK)
    {
        switch(1)
        {
        case 1:
            printf("IPCTEST_ServerRegisterInterface Test 1: Invalid arguments (intf name)\n");
            intf_info.name = NULL;
            intf_info.req_handler = IPCTEST_ServerRequestHandler;
            intf_info.event_handle = IPCTEST_ServerEventListener;
            status = IPCServer_RegisterInterface( handle, &intf_info );

            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 1: FAILED\n");
                break;
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 1: SUCCESS\n");
            }

        case 2:
            printf("IPCTEST_ServerRegisterInterface Test 2: Invalid arguments (Req handler)\n");
            intf_info.name = "TEST_Intf";
            intf_info.req_handler = NULL;
            intf_info.event_handle = IPCTEST_ServerEventListener;

            status = IPCServer_RegisterInterface( handle, &intf_info );

            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 2: FAILED\n");
                break;
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 2: SUCCESS\n");
            }

        case 3:
            printf("IPCTEST_ServerRegisterInterface Test 3: Invalid arguments (Event listener)\n");

            intf_info.name = "TEST_Intf";
            intf_info.req_handler = IPCTEST_ServerRequestHandler;
            intf_info.event_handle = NULL;

            status = IPCServer_RegisterInterface( handle, &intf_info );

            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 3: FAILED\n");
                break;
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 3: SUCCESS\n");
            }

        case 4:
            printf("IPCTEST_ServerRegisterInterface Test 4: Invalid arguments (handle)\n");
            intf_info.name = "TEST_Intf";
            intf_info.req_handler = IPCTEST_ServerRequestHandler;
            intf_info.event_handle = IPCTEST_ServerEventListener;
            status = IPCServer_RegisterInterface( 0, &intf_info );

            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 4: FAILED\n");
                break;
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 4: SUCCESS\n");
            }

        case 5:
            count = 0;
            printf("IPCTEST_ServerRegisterInterface Test 5: Proper arguments\n");

            intf_info.name = "TEST_Intf";
            intf_info.req_handler = IPCTEST_ServerRequestHandler;
            intf_info.event_handle = IPCTEST_ServerEventListener;

            status = IPCServer_RegisterInterface( handle, &intf_info);

            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 5: SUCCESS\n");
                count++;
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 5: FAILED\n");
                break;
            }

        case 6:
            printf("IPCTEST_ServerRegisterInterface Test 6: Try to Register same interface\n");

            intf_info.name = "TEST_Intf";
            intf_info.req_handler = IPCTEST_ServerRequestHandler;
            intf_info.event_handle = IPCTEST_ServerEventListener;

            status = IPCServer_RegisterInterface( handle, &intf_info );

            if(status != IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 6: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 6: FAILED %d\n" );
                break;
            }

        case 7:
            printf("IPCTEST_ServerRegisterInterface Test 7: Max Intf\n");

            intf_info.name = "TEST_Intf";
            intf_info.req_handler = IPCTEST_ServerRequestHandler;
            intf_info.event_handle = IPCTEST_ServerEventListener;

            status = IPC_SERVER_STATUS_OK;
            while(status == IPC_SERVER_STATUS_OK)
            {
                char strbuf[32];

                sprintf(strbuf, "TEST_Intf_%d", count);
                intf_info.name = strbuf;
                 status = IPCServer_RegisterInterface( handle, &intf_info );
                count++;
            }
            /* Maximum 5 interface can register with ipcutil */
            /* On 6th it should get failed */
            if((count == 6) && (status != IPC_SERVER_STATUS_OK))
            {
                printf("IPCTEST_ServerRegisterInterface Test 7: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 7: FAILED\n");
                break;
            }
        }
        if(handle)
        {
            status = IPCServer_Term(handle);
            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface: IPCServer_Term SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface: IPCServer_Term FAILED\n");
            }
        }
    }
    else
    {
        printf("IPCTEST_ServerRegisterInterface Test: FAILED\n");
    }

    return;
}

void IPCTEST_ServerTermination(void)
{
    IPC_SERVER_INFO         ipc_svr_info;
    SYSTEM_STATUS           status;
    IPCUTIL_SERVER_HANDLE   handle;

    printf("\n\n");
    printf("************************************************\n");
    printf("**********Server Term Test**********************\n");
    printf("************************************************\n");

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
    ipc_svr_info.version        = 0x100;
    ipc_svr_info.listener       = IPCTEST_ServerControlListener;
    status = IPCServer_Init(&ipc_svr_info, &handle);
    if(status == IPC_SERVER_STATUS_OK)
    {
        switch(1)
        {
        case 1:
            printf("IPCTEST_ServerTermination Test 1: Invalid arguments (null handle)\n");
            status = IPCServer_Term(0);

            if(status == IPC_SERVER_STATUS_ERROR)
            {
                printf("IPCTEST_ServerRegisterInterface Test 1: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 1: FAILED\n");
                break;
            }

        case 2:
            printf("IPCTEST_ServerTermination Test 2: Proper arguments\n");
            status = IPCServer_Term(handle);

            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ServerRegisterInterface Test 2: SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ServerRegisterInterface Test 2: FAILED\n");
                break;
            }
        }
    }
    else
    {
        printf("IPCTEST_ServerTermination Test: FAILED\n");
    }

    return;
}

/*****************************************************************************/
/* Cient Test                                                                */
/*****************************************************************************/
void IPCTEST_ClientCreate(void)
{
    IPC_INTERFACE_INFO intf_info;

    int ret;
    char *args[5];
    int count = 0;

    IPC_SERVER_INFO     ipc_svr_info;
    SYSTEM_STATUS       status;
    IPCUTIL_SERVER_HANDLE  handle;

    int   cpid;
    IPC_CLIENT_INFO ipc_client_info;

    IPCUTIL_CLIENT_HANDLE  client_handle[5];

    printf("\n\n");
    printf("************************************************\n");
    printf("**********Client Create*************************\n");
    printf("************************************************\n");

    IsClientConnected = FALSE;
    NoOfClientConnected = 0;

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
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

        cpid = vfork();

        if (cpid == 0)
        {
            args[0] = (char *)"mor_epg_ClientProc";
            args[1] = (char *)"1";
            args[2] = NULL;
            args[3] = NULL;
            args[4] = NULL;
            ret = execvp(args[0], args);
            printf("After execvp Ret:%d, errno:%d", ret, errno);
        }
        else
        {
            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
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
                printf("IPCTEST_ClientCreate: IPCServer_Term SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientCreate: IPCServer_Term FAILED\n");
            }
        }
    }
    else
    {
        printf("IPCTEST_ClientCreate Test: FAILED in Server Initalization\n");
    }
}

void IPCTEST_ClientTerminate(void)
{
    IPC_INTERFACE_INFO intf_info;
    char *args[5];
    int count = 0;
    IPC_SERVER_INFO     ipc_svr_info;
    IPCUTIL_SERVER_HANDLE  handle;
    SYSTEM_STATUS       status;
    int   cpid;

    printf("\n\n");
    printf("************************************************\n");
    printf("**********Client Terminate**********************\n");
    printf("************************************************\n");

    IsClientConnected = FALSE;

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
    ipc_svr_info.version        = 0x100;
    ipc_svr_info.listener       = IPCTEST_ServerControlListener;
    printf("IPCServer_Init()\n");
    status = IPCServer_Init(&ipc_svr_info, &handle);

    if(status==IPC_SERVER_STATUS_OK)
    {
        intf_info.name = "TEST_Intf";
        intf_info.req_handler = IPCTEST_ServerRequestHandler;
        intf_info.event_handle = IPCTEST_ServerEventListener;

        /* Register Test interface */
        status = IPCServer_RegisterInterface( handle, &intf_info );

        IsClientDestroyed = TRUE;

        cpid = vfork();

        if (cpid == 0)
        {
            args[0] = (char *)"mor_epg_ClientProc";
            args[1] = (char *)"2";
            args[2] = NULL;
            args[3] = NULL;
            args[4] = NULL;
            execvp(args[0], args);
        }
        else
        {
            printf("Wait till child process terminate ()\n");

            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
            while(1)
            {
                if (waitpid(cpid, NULL, 0) > 0 )    /* Wait for child */
                {
                    printf("Child Process Terminated \n");
                    break;
                }
            }

            status = IPCServer_Term(handle);
            if(status == IPC_SERVER_STATUS_OK)
            {
                printf("IPCTEST_ClientTerminate: IPCServer_Term SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientTerminate: IPCServer_Term FAILED\n");
            }
        }
    }
    else
    {
        printf("IPCTEST_ClientTerminate Test: FAILED in Server Initalization\n");
    }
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
        {
            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
            while(!IsClientConnected)
            {
                sleep(1);
            }

            switch(1)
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
        }
    }
    else
    {
        printf("IPCTEST_ServerSyncMsgPost Test: FAILED in Server Initalization\n");
    }
}

void IPCTEST_ServerAsyncMsgPost(void)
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
    printf("**********Server ASYNC Msg post*****************\n");
    printf("************************************************\n");

    IsClientConnected = FALSE;
    NoOfClientConnected = 0;

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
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

        cpid = vfork();

        if (cpid == 0)
        {
            args[0] = (char *)"mor_epg_ClientProc";
            args[1] = (char *)"4";
            args[2] = NULL;
            args[3] = NULL;
            args[4] = NULL;
            execvp(args[0], args);
        }
        else
        {
            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
            while(!IsClientConnected)
            {
                sleep(1);
            }

            switch(1)
            {
            case 1:
                printf("IPCTEST_ServerAsyncMsgPost Test 1: Invalid arguments (null msg)\n");
                status = IPCServer_SendMsg ( &clienthandle, NULL );

                if(status == -1 )
                {
                    printf("IPCTEST_ServerAsyncMsgPost Test 1: SUCCESS\n");
                }
                else
                {
                    printf("IPCTEST_ServerAsyncMsgPost Test 1: FAILED\n");
                    break;
                }

            case 2:
                printf("IPCTEST_ServerAsyncMsgPost Test 2: Invalid arguments (null handle)\n");
                /* Calculate the size of the serialized message */
                msg_len = sizeof(uint32_t);
                /* Allocate the serialized message object */
                IPCUtil_AllocateMessage(&msg, msg_len, 0);
                if (!msg.msg_id)
                {
                    printf("IPCTEST_ServerAsyncMsgPost Test 2: FAILED\n");
                    break;
                }
                else
                {
                    *(msg.msg_id) = IPC_SERVER_PROC_ASYNC_MSG_ID;
                    IPCUtil_SerializeUint32(&msg, IPC_SERVER_PROC_ASYNC_MSG_MAGIC_ID );
                    status = IPCServer_SendMsg ( NULL, &msg );

                    if(status == -1)
                    {
                        printf("IPCTEST_ServerAsyncMsgPost Test 2: SUCCESS\n");
                    }
                    else
                    {
                        printf("IPCTEST_ServerAsyncMsgPost Test 2: FAILED\n");
                        break;
                    }

                    IPCUtil_FreeMessage(&msg);
                }

            case 3:
                printf("IPCTEST_ServerAsyncMsgPost Test 3: Proper arguments\n");
                /* Calculate the size of the serialized message */
                msg_len = sizeof(uint32_t);
                /* Allocate the serialized message object */
                IPCUtil_AllocateMessage(&msg, msg_len, 0);
                if (!msg.msg_id)
                {
                    printf("IPCTEST_ServerAsyncMsgPost Test 3: FAILED\n");
                    break;
                }
                else
                {
                    *(msg.msg_id) = IPC_SERVER_PROC_ASYNC_MSG_ID;
                    IPCUtil_SerializeUint32(&msg, IPC_SERVER_PROC_ASYNC_MSG_MAGIC_ID );
                    status = IPCServer_SendMsg ( &clienthandle, &msg );

                    if(status != 0 )
                    {
                        printf("IPCTEST_ServerAsyncMsgPost Test 3: FAILED\n");
                        break;
                    }

                    IPCUtil_FreeMessage(&msg);
                }
            }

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
        }
    }
    else
    {
        printf("IPCTEST_ServerSyncMsgPost Test: FAILED in Server Initalization\n");
    }
}

/*****************************************************************************/
/* Client Message Handling                                                   */
/*****************************************************************************/
void IPCTEST_ClientSyncMsgPost(void)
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
    printf("**********Client SYNC Msg post******************\n");
    printf("************************************************\n");

    IsClientConnected = FALSE;
    NoOfClientConnected = 0;

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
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

        cpid = vfork();

        if (cpid == 0)
        {
            args[0] = (char *)"mor_epg_ClientProc";
            args[1] = (char *)"5";
            args[2] = NULL;
            args[3] = NULL;
            args[4] = NULL;
            execvp(args[0], args);
        }
        else
        {
            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
            while(!IsClientConnected)
            {
                sleep(1);
            }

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
                printf("IPCTEST_ClientSyncMsgPost: IPCServer_Term SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientSyncMsgPost: IPCServer_Term FAILED\n");
            }
        }
    }
    else
    {
        printf("IPCTEST_ClientSyncMsgPost Test: FAILED in Server Initalization\n");
    }
}

void IPCTEST_ClientAsyncMsgPost(void)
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
    printf("**********Client ASYNC Msg post*****************\n");
    printf("************************************************\n");

    IsClientConnected = FALSE;
    NoOfClientConnected = 0;

    strcpy(ipc_svr_info.process_name,"SERVER_PROC");
    strcpy(ipc_svr_info.comp_name, "SERVER_PROC_SERVER_COMP");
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

        cpid = vfork();

        if (cpid == 0)
        {
            args[0] = (char *)"mor_epg_ClientProc";
            args[1] = (char *)"6";
            args[2] = NULL;
            args[3] = NULL;
            args[4] = NULL;
            execvp(args[0], args);
        }
        else
        {
            /* Parent Process Handler  */
            /* Wait till Client Connection notification */
            while(!IsClientConnected)
            {
                sleep(1);
            }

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
                printf("IPCTEST_ClientAsyncMsgPost: IPCServer_Term SUCCESS\n");
            }
            else
            {
                printf("IPCTEST_ClientAsyncMsgPost: IPCServer_Term FAILED\n");
            }
        }
    }
    else
    {
        printf("IPCTEST_ClientAsyncMsgPost Test: FAILED in Server Initalization\n");
    }
}

