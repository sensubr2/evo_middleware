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
*  Project Name            :  Cisco Middleware Process
*  Task/Module Name    : Middleware server for verifier
*  File Name                  :   main.c
*  Author                       :
*  Originated                  :
*
*  Description                 :
*
*                                   :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Sivakumar Arumugam     $$Date:   Jan 07 2014 12:03:00  $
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
#include "diag_log.h"
#include "mwverifier_common.h"
#include "process.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */
#include "mwserver_verifier.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"





/****************************************Globals***********************/
MW_COMM_SERVER_INFO_HANDLE    gMWServerHandle[MW_MAX_IPC_SERVER_SUPPORTED];
uint16_t                                           gmw_server_count = 0;
SYSTEMUTIL_CTX_Context               gmw_server_context;

static IPCUTIL_SERVER_HANDLE    f_mwc_verifier_server_info;


/****************************************Defines***********************/
#ifdef MW_PROCESS_DEBUG
#define MWS_DBG(params)         printf("[MWS ] Line:%d",__LINE__); printf params; printf("\n")
#define MWS_ERROR_DBG(params)   printf("[MWS ERROR] Line:%d",__LINE__); printf params; printf("\n")
#else
#define MWS_DBG(params)
#define MWS_ERROR_DBG(params)
#endif/*MW_PROCESS_DEBUG*/


/****************************************Function Prototypes***********************/
/* For fixing Warning Type - [-Wmissing-prototypes] */
//#ifndef ENABLE_LP64_SUPPORT
extern SYSTEM_STATUS Interface_Listener_callback (uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);
//#endif

SYSTEM_STATUS MWIPC_CreateServerForVerifier( SYSTEMCONFIG_HANDLE cfg_file,char *proc_name,IPC_ComponentVersion version );
void MWIPCServerRegisterVerifierInterfaces(MW_COMM_SERVER_INFO_HANDLE  *mwserverHandle);
 MW_COMM_IPC_CONNECTED_CLIENT* MWUpdateClientInfo(uint8_t *interface_name,IPC_ClientVersion version, IPC_ConnectionHandle conn_handle);
 SYSTEM_STATUS MWStartClientThread(MW_COMM_IPC_CONNECTED_CLIENT    *client_info,uint8_t *conntThreadInfoName );
 void *MWIPCServer_Malloc(uint32_t size);

 SYSTEM_STATUS MW_IPC_SERVER_ControlListener_For_Verifier(IPC_SERVER_ControlEvent event,
                                                         IPC_CONNECTED_CLIENT *client_info);

SYSTEM_STATUS MWIPCServer_Free(void *ptr);

int MWIPCServer_PrintMsg(char *msg);

static int MWIPCServer_PrintErr(char *msg);
void* MWServerClientThread(void* arg);

SYSTEM_STATUS MWS_Verifier_EventListener(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);


/*******************************************************************************
 *
 *  Function Name : MWIPC_CreateServerForVerifier
 *  Description   :	Creating MW server dedicated for	verifier process and registering all the interfaces
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS 	MWIPC_CreateServerForVerifier( SYSTEMCONFIG_HANDLE cfg_file,char *proc_name,IPC_ComponentVersion version )
{
   SYSTEM_STATUS     status = SYSTEMCONFIG_STATUS_OK;
   uint8_t           comp_name[MW_MAX_COMP_NAME_LENGTH];
   uint8_t           key[4*MW_MAX_COMP_NAME_LENGTH];
   uint32_t          server_comp_name_index = 0;
   uint32_t          bufferlen=0;
   IPC_SERVER_INFO   ipc_svr_info;

      if (proc_name != NULL )
      {

/* For fixing Warning Type -[-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
           snprintf((char *)key, 4*MW_MAX_IPC_NAME_LENGTH, "%s_SERVER_VERIFIER_COMP_NAME", proc_name);
#else
           snprintf(key, 4*MW_MAX_IPC_NAME_LENGTH, "%s_SERVER_VERIFIER_COMP_NAME", proc_name);
#endif
           bufferlen = MW_MAX_COMP_NAME_LENGTH;

           status = SYSTEMCONFIG_GetStringValue( cfg_file, MW_PROCESS_CONFIG_SECTION_ID,
                   key, &bufferlen, comp_name );

           if( SYSTEMCONFIG_STATUS_OK != status)
           {
                MWS_ERROR_DBG(("Can't Read %s interface name \n", key));
/* For fixing Warning Type - [-Wreturn-type] */
#ifdef ENABLE_LP64_SUPPORT
                return SYSTEMCONFIG_STATUS_NOT_OK;
#else
                return;
#endif
           }

           status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                      MW_PROCESS_CONFIG_SECTION_ID,
                                      "MW_SERVER_VERIFIER_COMP_NAME_INDEX",
                                      &server_comp_name_index);
           if( SYSTEMCONFIG_STATUS_OK != status)
           {
                MWS_ERROR_DBG(("Can't Read MW_SERVER_VERIFIER_COMP_NAME_INDEX \n"));
/* For fixing Warning Type - [-Wreturn-type] */
#ifdef ENABLE_LP64_SUPPORT
                return SYSTEMCONFIG_STATUS_NOT_OK;
#else
                return;
#endif
           }
           MWS_DBG(("MWIPC_CreateServerForVerifier: server_comp_name_index:0x%x ",server_comp_name_index));
           strcpy((char *)ipc_svr_info.comp_name,(char *)comp_name);
           ipc_svr_info.version = version;
           ipc_svr_info.server_comp_name_index = server_comp_name_index;
           ipc_svr_info.listener = MW_IPC_SERVER_ControlListener_For_Verifier;

           status = IPCServer_Init(&ipc_svr_info, &f_mwc_verifier_server_info);

           if(IPC_SERVER_STATUS_OK == status)
           {
                MWS_DBG(("VerifierIPC_CreateServerForMW: IPCServer_Init success with ipcserver_handle :0x%x ",f_mwc_verifier_server_info));

                /*assign the handle recieved after server creation to gMWServerHandle*/
                gMWServerHandle[gmw_server_count].serverHandle = f_mwc_verifier_server_info;

                gMWServerHandle[gmw_server_count].intf_count = 0;
                memset(gMWServerHandle[gmw_server_count].intf_list , 0, sizeof(gMWServerHandle[gmw_server_count].intf_list));

                MWS_DBG(("MWIPC_CreateServerForVerifier: IPC_SERVER_Create success  ipcserver_handle : 0x%x", gMWServerHandle[gmw_server_count].serverHandle));

                /* MW server creation  dedicated for  verifier process is done and now registering all the interfaces */
                MWIPCServerRegisterVerifierInterfaces(&gMWServerHandle[gmw_server_count]);

                ++gmw_server_count;

                status = SYSTEMCONFIG_STATUS_OK;

           }
           else
           {
                MWS_DBG(("VerifierIPC_CreateServerForMW: IPCServer_Init FAILED"));
           }

      }
      else
      {
         MWS_ERROR_DBG(("MWIPC_CreateServerForVerifier: proc_name is null"));
         status = SYSTEMCONFIG_STATUS_NOT_OK;
      }

      MWS_DBG(("MWIPC_CreateServerForVerifier: Exited "));

      return status;
}


void *MWIPCServer_Malloc(uint32_t size)
{
    MWIPCServer_Malloc(("MWIPCServer_Malloc:%d\n", size));
    return (void *)malloc(size);
}

SYSTEM_STATUS MWIPCServer_Free(void *ptr)
{
    if (ptr)
        free(ptr);

    return 0;
}

int MWIPCServer_PrintMsg(char *msg)
{
    msg = msg;
    return 0;
}

static int MWIPCServer_PrintErr(char *msg)
{
    MWS_DBG(("IPCServer_PrintErr"));

    msg = msg;
    MWS_ERROR_DBG(("IPCServer_PrintErr %s", msg));
    return 0;
}



/*******************************************************************************
 *  Function Name : MW_IPC_SERVER_ControlListener_For_Verifier
 *  Description   : This is a server control listener for Middleware server dedicated to verifier. Verifier client calls to connect and disconnect will land in this server listener.
 *
 *  Parameters    : none
 *  Changes       :Modified by Saurabh
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS MW_IPC_SERVER_ControlListener_For_Verifier(IPC_SERVER_ControlEvent event,
                                                         IPC_CONNECTED_CLIENT *client_info)

{
   SYSTEM_STATUS  status = SYSTEMCONFIG_STATUS_OK;

   switch (event)
   {
      case IPC_SERVER_ControlEventConnectionCreated:
      {
           MW_COMM_IPC_CONNECTED_CLIENT    *m_client_info;
           m_client_info = MWUpdateClientInfo(client_info->interface_name, client_info->version, client_info->client_handle);
      }
         break;
      case IPC_SERVER_ControlEventConnectionDestroyed:
      {
            MWS_DBG(("MW_IPC_SERVER_ControlListener_For_Verifier: Destroyed "));
      }
         break;
       default:
       {
            MWS_DBG(("MW_IPC_SERVER_ControlListener_For_Verifier: Invalid event passed"));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
       }
   }

    return status;

}


/*******************************************************************************
 *  Function Name : MWStartClientThread
 *  Description   : This api is used to start the client thread for every client connected with the server interface
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS MWStartClientThread(MW_COMM_IPC_CONNECTED_CLIENT    *client_info,uint8_t *conntThreadInfoName )
{
   SYSTEMUTIL_THR_Thread_t thread;
   char                key[4*MW_MAX_IPC_NAME_LENGTH];
   SYSTEM_STATUS                status;
   void* arg;
   SYSTEMCONFIG_HANDLE cfg_file;
   uint8_t        thread_count;
   uint32_t            count,stacksize,prio;

/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t		*thread_args;
#else
    uint32_t            *thread_args;
#endif

    /* Read the No of thread to be created for this interface connection */
    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        MWS_ERROR_DBG(("Can't Open %s process configuration file ", PROCESS_CONFIG_FILE_NAME));
        return status;
    }

    /* Get stacksize from config file */
    snprintf(key, 4*MW_MAX_IPC_NAME_LENGTH, "%s_COUNT", conntThreadInfoName);
    status = SYSTEMCONFIG_GetIntegerValue( cfg_file, "CLIENT_THREAD_CONFIG",
        key, &thread_count);

    if (SYSTEMCONFIG_STATUS_OK != status)
    {
        MWS_ERROR_DBG(("Can't Read the No of threads to be created for this client connection"));
        thread_count = 0;
    }

    if(thread_count > MW_MAX_IPC_CLIENT_ENTITIES )
    {
        MWS_ERROR_DBG(("MWStartClientThread: No of threads configured is greater than allocated size"));
        thread_count = MW_MAX_IPC_CLIENT_ENTITIES;
    }

    count = 0;

     while(count < thread_count)
     {
        if (SYSTEMITC_API_CreateEventQueue(&client_info->threads[count].itc_queue) != SYSTEMITC_OK)
        {
            MWS_ERROR_DBG(("MWStartClientThread: SYSTEMITC_API_CreateEventQueue() Failed"));

            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        /* Get stacksize from config file */
        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_%d_STACKSIZE", conntThreadInfoName, count);

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, "CLIENT_THREAD_CONFIG",
            key, &stacksize);

        if ((SYSTEMCONFIG_STATUS_OK == status) &&
            (stacksize >= SYSTEMUTIL_THR_STACK_SIZE_DEFAULT))
        {
            client_info->threads[count].thread.stacksize = stacksize;
        }
        else
        {
            /* Failed to read from config file or Given stack size is Invalid.
             * Set default stack size */
            client_info->threads[count].thread.stacksize = SYSTEMUTIL_THR_STACK_SIZE_DEFAULT;
        }

        /* Get priority from config file */
        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_%d_PRIO", conntThreadInfoName, count);

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, "IPCUTIL_CLIENT_THREAD_CONFIG",
            key, &prio);
        if ((SYSTEMCONFIG_STATUS_OK == status) && (prio <= SYSTEMUTIL_THR_PRIORITY_MAX))
        {
            /* If user's priority is valid */
            client_info->threads[count].thread.prio = prio;
        }
        else
        {
            MWS_ERROR_DBG(("MWStartClientThread: Priority read Failed"));
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        MWS_DBG(("MWStartClientThread: Task:%s, Priority:%d, StackSize:%d",
            conntThreadInfoName, client_info->threads[count].thread.prio,
            client_info->threads[count].thread.stacksize));


        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&client_info->threads[count].thread,
            SYSTEMUTIL_THR_STATE_JOINABLE)))
        {
            MWS_ERROR_DBG(("MWStartClientThread: SYSTEMUTIL_THR_SetDetachState: Failed"));
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        ++client_info->thread_count;

        /* Arguments for client thread, used to differentiate */
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
        thread_args = (uintptr_t*)malloc(2*sizeof(uintptr_t));
#else
        thread_args = (uint32_t*)malloc(2*sizeof(uint32_t));
#endif

        if (thread_args)
         {
            /* Argument 1 indicate in which index queue to be referred by this client thread */
            /* Argument 2 indicates the client handler */
            thread_args[0] = count;
/* For fixing Warning Type - [-Wpointer-to-int-cast] */
#ifdef ENABLE_LP64_SUPPORT
            thread_args[1] = (uintptr_t)client_info;
#else
	     thread_args[1] = (uint32_t)client_info;
#endif

             if ( !SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create ( &client_info->threads[count].thread,

/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT			 	
                                                   (const char*)conntThreadInfoName,
#else
                                                   conntThreadInfoName,
#endif                                                   
                                                   MWServerClientThread,
                                                   (void*)thread_args,
                                                   gmw_server_context )) )
            {
                MWIPCServer_Free(thread_args);
                MWS_ERROR_DBG(("MWStartClientThread: SYSTEMUTIL_THR_Create: Failed"));
                status = SYSTEMUTIL_STATUS_FAILED;
                break;
            }
            else
            {
                MWS_DBG(("MWStartClientThread: Task:%s Created", conntThreadInfoName));
            }
        }
        count++;
     }

/* For fixing Warning Type - [-Wreturn-type] */
#ifdef ENABLE_LP64_SUPPORT
        return status;
#endif

}


void* MWServerClientThread(void* arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t pl_sz;
#else
    uint32_t event;
    uint32_t pl_sz;
#endif /*ENABLE_LP64_SUPPORT*/
    uint32_t *args_list = (uint32_t *)arg;
    uint32_t ret_val = 0;
    MWIPC_Conn_Message    *msg;

    uint32_t threadidx = *(args_list);
    MW_COMM_IPC_CONNECTED_CLIENT *client_info = (MW_COMM_IPC_CONNECTED_CLIENT *)*(++args_list);

    MWIPCServer_Free(arg);

    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        MWS_DBG(("MWServerClientThread : Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&client_info->threads[threadidx].itc_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&client_info->threads[threadidx].itc_queue, &event, &pl[0], &pl_sz);

            if (status == SYSTEMITC_OK)
            {

                msg = (MWIPC_Conn_Message*)pl;
                switch (event)
                {
                   case MW_CLIENT_REQUEST:
                        gMWServerHandle[client_info->server_idx].intf_list[client_info ->intf_idx].mw_intf_info.interfacelistener(client_info->conn_handle,
                                                                               msg ->msgId,
                                                                               msg ->msg_buff,
                                                                               msg ->msg_length,
                                                                               msg ->context);
                       break;

                  case MW_CLIENT_EXIT:
                          if (SYSTEMITC_API_DeleteEventQueue(&(client_info->threads[threadidx].itc_queue)) != SYSTEMITC_OK)
                          {
                              MWS_ERROR_DBG(("IPCClient_Term SYSTEMITC_API_DeleteEventQueue() Failed"));
                          }
                          status = SYSTEMITC_NOT_OK;
                    break;
                }

                if(msg->msg_buff)
                {
                    msg->context->freeFn(msg->msg_buff);
                }
            }
            else
            {
                MWS_ERROR_DBG(("MWServerClientThread: Failed to read the event queue"));
            }
        }
        else
        {
            MWS_ERROR_DBG(("MWServerClientThread: Failed to pend on event queue"));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);

    return 0;
}

/*******************************************************************************
 *
 *  Function Name : MWUpdateClientInfo
 *  Description   : When Client is connected to the Server this api is called to upadate the connectec client.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
 MW_COMM_IPC_CONNECTED_CLIENT* MWUpdateClientInfo(uint8_t *interface_name,
    IPC_ClientVersion version, IPC_ConnectionHandle conn_handle)
{
    uint8_t srv_idx = 0, intf_idx = 0, client_idx = 0;
    MW_COMM_IPC_CONNECTED_CLIENT *client_info = 0;

    for (srv_idx = 0; srv_idx < gmw_server_count; srv_idx++)
    {
        for (intf_idx = 0; intf_idx < gMWServerHandle[srv_idx] .intf_count; intf_idx++)
        {
            if (strcmp((char *)interface_name,
                (char *)gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.intf_name) == 0)
            {
                  for (client_idx = 0;client_idx < MW_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; ++client_idx)
                  {
                        if (gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].conn_handle == 0)
                        {

                             gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].conn_handle = conn_handle;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                             strcpy((char*)gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].interface_name,(char*)interface_name);
#else
				 strcpy(gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].interface_name,interface_name);
#endif

                             gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].version = version;
                             gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].client_idx = client_idx;

                             gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].server_idx = srv_idx;
                             gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx].intf_idx = intf_idx;

                             ++gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_count;
                            break;
                        }
                  }
            }
         }
     }

    return &gMWServerHandle[srv_idx].intf_list[intf_idx].mw_intf_info.client_list[client_idx];
}


/*******************************************************************************
 *
 *  Function Name : MWIPCServerRegisterVerifierInterfaces
 *  Description   : Registering Interface name and common  Server listener which will handle the corresponding Interface Listener,
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
    void MWIPCServerRegisterVerifierInterfaces(MW_COMM_SERVER_INFO_HANDLE  *mwserverHandle)
    {
        SYSTEMCONFIG_HANDLE cfg_file;
        SYSTEM_STATUS       status;
        uint8_t             process_name[MW_MAX_IPC_NAME_LENGTH];           /*!<@brief IPC Client Process Name. */
        uint8_t             server_process_name[MW_MAX_IPC_NAME_LENGTH];
        uint8_t             interface_name[MW_MAX_IPC_NAME_LENGTH];
        uint8_t             section[4*MW_MAX_IPC_NAME_LENGTH];
        uint8_t             key[4*MW_MAX_IPC_NAME_LENGTH];
        uint8_t             strbuf[MW_MAX_IPC_NAME_LENGTH];
        uint32_t            bufferlen=0;
        IPC_INTERFACE_INFO  intf;

        MWS_DBG(("****************** MWIPCServerRegisterVerifierInterfaces: Entered*********************"));

        do
        {
            status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Open %s file",
                    PROCESS_CONFIG_FILE_NAME));
                return;
            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char *)process_name );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces Can't Read VERIFIER_PROCESS_NAME process name \n"));
                break;
            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_CASM_T002_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_CASM_INF_KEY_ID name"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface MW CASM T002 Interface name:%s",strbuf));
            }


            intf.name          = strbuf;
            intf.event_handle  = MWS_Verifier_EventListener;
            intf.req_handler   = Interface_Listener_callback;

            status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW CASM T002 Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW CASM T002 Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_CASM_T002_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;
            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_CASM_T008_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_CASM_INF_KEY_ID name"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface MW CASM T008 Interface name:%s",strbuf));
            }


           intf.name          = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

           if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW CASM T008 Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW CASM T008 Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_CASM_T008_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;
            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_CASM_T009_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_CASM_INF_KEY_ID name"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface MW CASM T009 Interface name:%s",strbuf));
            }


           intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW CASM T009 Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW CASM T009 Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_CASM_T009_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;

            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_CASM_T044_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_CASM_INF_KEY_ID name"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface MW CASM T0044 Interface name:%s",strbuf));
            }


           intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW CASM T044 Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW CASM T044 Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_CASM_T044_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;
            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_CASM_T060_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_CASM_INF_KEY_ID name"));
                return;
            }

           intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW CASM T060 Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW CASM T060 Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_CASM_T060_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;
            }

#ifdef FEATURE_MASTER_SLAVE
            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_DRV_T582_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_DRV_T582_INF_KEY_ID name"));
                return;
            }

            intf.name         = strbuf;
            status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW DRV 582 Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW DRV 582 Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_DRV_T582_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;
            }
#endif
            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_RECTL_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_CASM_INF_KEY_ID name"));
                return;
            }

            intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW CASM MW_RECTL_COMPONENT Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW_RECTL_COMPONENT Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_RECTL_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;
            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_OFS_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_OFS_INF_KEY_ID name"));
                return;
            }


            intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW OFS Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW OFS Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_OFS_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;

            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_MDI_XT058_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_MDI_INF_KEY_ID name"));
                return;
            }


           intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW MDI Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW MDI Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_MDI_XT058_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;

            }


            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_AMS_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_AMS_INF_KEY_ID name"));
                return;
            }

           intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW AMS Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW AMS Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_AMS_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;

            }

            bufferlen = MW_MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                (const char *)MW_PROCESS_IENGINE_T309_INF_KEY_ID, &bufferlen, (char *)strbuf );
            if( SYSTEMCONFIG_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: Can't Read MW_PROCESS_IENGINE_INF_KEY_ID name"));
                return;
            }

           intf.name         = strbuf;
           status = IPCServer_RegisterInterface(mwserverHandle ->serverHandle,&intf);

            if( IPC_SERVER_STATUS_OK != status)
            {
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
                MWS_ERROR_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for MW IENGINE Interface"));
                return;
            }
            else
            {
                MWS_DBG(("MWIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for MW AMS Interface"));
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.mw_comp_id = MW_IENGINE_T309_COMPONENT;
                mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.interfacelistener = Interface_Listener_callback;
/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
                strcpy((char*)mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,(char*)strbuf);
#else
                strcpy(mwserverHandle ->intf_list[mwserverHandle ->intf_count].mw_intf_info.intf_name,strbuf);
#endif
                ++mwserverHandle ->intf_count;

            }

            /*Close the configuration file */
            (void)SYSTEMCONFIG_CloseFile(cfg_file);


        }while(FALSE);

        MWS_DBG(("MWIPCServerRegisterVerifierInterfaces() Exited"));

       return;
    }


/*Dummy callback */
SYSTEM_STATUS MWS_Verifier_EventListener(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
        MWS_DBG(("MWS_Verifier_EventListener dummy callback registration "));

        return SYSTEMUTIL_STATUS_OK;
}


