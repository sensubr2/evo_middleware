/* ******************************************************************************************
*  Copyright (c) 2013  : Cisco Video Technologies India Private Limited.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies India Private Limited, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : gfx_ipc_tl_server.c
*  Description     : server threads to clients in Multiprocess environment.
*                               
*  Assumption    :   
*  Author          : Toshiba R
*  Module/Component: Graphics
*  Date            : 25-09-2013
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include<common.h>
#include <ucos.h>
#include "type.h"
#include "apitype.h"
#include "davinciapi.h"
#include "davinciheap.h"
#include "davincidebug.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "ipc_tl_common.h"
#include "systemutil_ctx.h"
#include "gfx_clientapi.h"
#include "gfx_ipc_msg_id.h"
#include "gfx_ipc_common_config.h"
#include "gfx_ipc_server_client_manager.h"
#include "ipc_tl_server.h"
#include "ucos_ii.h"
#include "gfx_ipc_tl_server.h"

#define INVALID_FILE_DESCRIPTOR -1
#define SERVER_THREAD_PRIORITY 226

void perClientThreadMain(void *pdata);

extern SYSTEM_STATUS DavinciService_blit(uint8_t *payload, uint32_t payloadSize);

STATUS createIPCConnectionForThisClient(int32_t key, GFXIPCServerConnectionNode *connection)
{
    STATUS status = ERR_DAVINCI_BADPARAM;
    SYSTEM_STATUS tlstatus = 0;
    OS_STATUS stat = 0;
    uint8_t const *componentConfig = "ipc.cfg";
    int fd = INVALID_FILE_DESCRIPTOR;
    
    sprintf(&connection->name[0] , "DV3_SERVICE_%d", key);
    tlstatus = IPC_TL_SERVER_Init();
    if (tlstatus != IPC_TL_STATUS_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "createServerforBlitter:SERVER_Init Failed status %d\n", tlstatus));
        goto exit;
    }
    tlstatus = IPC_TL_SERVER_Create(&connection->name[0], &connection->threadParam.ipcTlHandle, IPC_TL_getContext(), componentConfig, &fd);
    if (tlstatus != IPC_TL_STATUS_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "createServerforBlitter:SERVER_Create Failed status %d\n", tlstatus));
        goto exit;
    }
    
    connection->threadParam.priority = SERVER_THREAD_PRIORITY;       //Task Priority of Webkit:TODO:change it if required

    stat = OSTaskCreate(perClientThreadMain, &connection->threadParam.threadID, connection->threadParam.priority, &connection->threadParam, &connection->threadParam.serverthreadStack[0], SERVER_THREAD_STACK_ARRAY_SIZE);
    
    if (stat != OS_NO_ERR)
    {
        DBG((CVR_API, MOD_SRV, "createIPCConnectionForThisClient:OSAddTask:Failed stat is %d",stat));
        goto exit;
    }
    status = ERR_DAVINCI_OK;
    exit:
    DBG((CVR_API, MOD_SRV, "createIPCConnectionForThisClient:name is %s status is %d f_threadService.ipcTlHandle is %d", &connection->name[0], status, connection->threadParam.ipcTlHandle));
    return status;
}

static void ServeEvent(uint32_t eventIdReceived, uint8_t *messageReceive, uint16_t msgReceivesize, uint8_t *messageSend, uint32_t *eventIdSend)
{       
      int32_t status = CLIENT_ERROR_OK;
      switch(eventIdReceived)
      {
        case GFX_IPC_TL_EVENT_ID_BLIT:
            status = DavinciService_blit(messageReceive, msgReceivesize);	
            *eventIdSend = GFX_IPC_TL_EVENT_ID_BLIT_DONE;
            break;
        default:
            status = CLIENT_ERROR_UNKNOWN;
            *eventIdSend = 0;
           break;
      }
      strcpy(messageSend,(status != CLIENT_ERROR_OK ?"FAIL":"SUCCESS"));
      return;
}

void destroyTLServer(GFXIPCServerConnectionNode *connection)
{
    SYSTEM_STATUS tlstatus = IPC_TL_STATUS_FAIL;
    OS_STATUS osstatus;
 
    tlstatus = IPC_TL_SERVER_SendToSelf(connection->threadParam.ipcTlHandle, GFX_IPC_TL_EVENT_ID_THREAD_EXIT ,NULL ,0);
    if (tlstatus != IPC_TL_STATUS_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "IPC_TL_SERVER_SendToSelf Failed %d", tlstatus));
    }
   
    osstatus = OSThreadJoin(connection->threadParam.threadID, NULL);
    if (osstatus != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_SRV, "OSThreadJoin:Failed osstatus is %d", osstatus));
    }
    
    tlstatus = IPC_TL_SERVER_Terminate(connection->threadParam.ipcTlHandle);
    if (tlstatus != IPC_TL_STATUS_OK)
    {
        DBG((CVR_ERR, MOD_SRV, "destroyTLServer:IPC_TL_SERVER_Terminate Failed tlstatus is %d", tlstatus));
    }
    tlstatus = IPC_TL_SERVER_Term();
    if (tlstatus != IPC_TL_STATUS_OK)
    {
         DBG((CVR_ERR, MOD_SRV, "destroyTLServer:IPC_TL_SERVER_Term Failed tlstatus is %d", tlstatus));
    }
}

void perClientThreadMain(void *pdata)
{
    SYSTEM_STATUS tlstatus = 0;
    ThreadParameters *service = NULL;
    uint8_t clientNumber = 0;
    uint8_t *messageRecieve = NULL;
    uint16_t messageRecieve_size = 0;
    uint32_t eventIdReceive = 0;
    uint8_t messageSend[50] = {0};
    uint32_t eventIdSend = 0;
    OS_STATUS stats = 0;

    service = (ThreadParameters *)pdata;

    DBG((CVR_MJR, MOD_SRV, "BlitterTask: started serverTlHandle is %d", service->ipcTlHandle));

    for(;;)
    {   
        eventIdReceive = 0;
        clientNumber = 0;
        messageRecieve = NULL;
        messageRecieve_size = 0;
        
        tlstatus = IPC_TL_SERVER_Receive(service->ipcTlHandle, IPC_TL_WAIT_FOREVER , &clientNumber, &messageRecieve, &messageRecieve_size, &eventIdReceive);

        if (tlstatus != IPC_TL_STATUS_OK)
        {
            DBG((CVR_ERR, MOD_SRV, "BlitterTask:IPC_TL_SERVER_Receive Failed %d ipcTlHandle is %d messageRecieve is %p", tlstatus, service->ipcTlHandle, messageRecieve));
            continue;
        }
        if (eventIdReceive == GFX_IPC_TL_EVENT_ID_THREAD_EXIT)
        {
            stats = OSThreadExit(service->threadID, NULL);
            DBG((CVR_ERR, MOD_SRV, "OSThreadExit:stats is %d\n", stats));
        }
        else if(eventIdReceive == IPC_TL_DISCONNECTION_EVENT || eventIdReceive == IPC_TL_CONNECTION_EVENT)
        {
            DBG((CVR_MJR, MOD_SRV,"perClientThreadMain :Connection/Disconnection eventIdReceived is %d", eventIdReceive));
        }
        else
        {

            ServeEvent(eventIdReceive, messageRecieve, messageRecieve_size, messageSend, &eventIdSend);

            tlstatus = IPC_TL_SERVER_Send(service->ipcTlHandle, clientNumber, eventIdSend, messageSend, (strlen(messageSend) + 1));

            if (tlstatus != IPC_TL_STATUS_OK)
            {
                DBG((CVR_ERR, MOD_SRV, "BlitterTask:IPC_TL_SERVER_Send: Failed - %d",tlstatus));
            }
            if (messageRecieve != NULL)
            {
                IPC_TL_getContext()->freeFn(messageRecieve);
            }
        }
    }
}    

