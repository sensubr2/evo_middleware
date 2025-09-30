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
*  Project Name            :  Cisco Verifier Process
*  Task/Module Name    :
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
#include "verifier_common.h"
#include "process.h"
#ifdef FEATURE_PROCESS_PRIVILEGE
#include "xprivs.h"
#endif /* FEATURE_PROCESS_PRIVILEGE */
#include "verifier_server.h"
#include "verifier_client.h"
#include "memman_api.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#ifdef VR_PROCESS_DEBUG
#define VERIFIER_PROC_DBG(params)         printf("[VERIFIERPROC ] "); printf params; printf("\n");
#define VERIFIER_PROC_ERROR_DBG(params)   printf("[VERIFIERPROC ERROR] "); printf params; printf("\n")
#else
#define VERIFIER_PROC_DBG(params)
#define VERIFIER_PROC_ERROR_DBG(params)
#endif/*VR_PROCESS_DEBUG*/

#ifdef FEATURE_VGC_SESSION_SUPPORT
typedef struct _VR_CONTROL_SERVER_INFO
{
    IPCUTIL_SERVER_HANDLE       ipc_srv_handle;
    IPC_CONNECTED_CLIENT        ipc_conn_client_handle;
} VR_CONTROL_SERVER_INFO;

static VR_CONTROL_SERVER_INFO f_vr_control_serv_info;
#endif /*FEATURE_VGC_SESSION_SUPPORT*/

static IPCUTIL_SERVER_HANDLE    f_server_info;

/*****************************************************************************
 Global Variables
 ****************************************************************************/
   int gVerifierClientCount = 0;
   UBYTE** f_cmd_line_arguments;
   ULONG f_cmd_line_arg_count;
   SYSTEMUTIL_CTX_Context               gverifier_server_context;

   VERIFIER_COMM_SERVER_INFO_HANDLE    gVerifierServerHandle[VERIFIER_MAX_IPC_SERVER_SUPPORTED] = { 0 };
   uint16_t                                           gVerifier_server_count = 0;

/*****************************************************************************
 Externals
 ****************************************************************************/
SYSTEM_STATUS VerifierProc_StartupClientListener(uint32_t msgId,
                                              uint8_t *message,
                                              uint32_t messageLen,
                                              IPCUtil_Message *msg);



IPCUTIL_CLIENT_HANDLE ver_startup_handle;

/*****************************************************************************
 Function Prototypes
 ****************************************************************************/

void VerifierIPCServerRegisterVerifierInterfaces(VERIFIER_COMM_SERVER_INFO_HANDLE  *verifierserverHandle);
void *VerifierIPCServer_Malloc(uint32_t size);
SYSTEM_STATUS VerifierIPC_CreateServerForMW(void );
SYSTEM_STATUS VerifierIPCServer_Free(void *ptr);
int VerifierIPCServer_PrintMsg(char *msg);
static int VerifierIPCServer_PrintErr(char *msg);
void APIVerifierStartUpClientCreate (void);

//#ifndef ENABLE_LP64_SUPPORT
extern SYSTEM_STATUS Interface_Listener_callback (uint32_t msgId,  uint8_t *message,  uint32_t messageLen, IPCUtil_Message *msg);
//#endif /* ENABLE_LP64_SUPPORT */
SYSTEM_STATUS Verifier_IPC_SERVER_ControlListener_For_MW(IPC_SERVER_ControlEvent event, IPC_CONNECTED_CLIENT *client_info);


void VerifierSetCommandLineArguments(ULONG argc, UBYTE** argv);
VERIFIER_COMM_IPC_CONNECTED_CLIENT* VerifierUpdateClientInfo(uint8_t *interface_name,IPC_ClientVersion version, IPC_ConnectionHandle conn_handle);

SYSTEM_STATUS VS_EventListener();

#ifdef FEATURE_VGC_SESSION_SUPPORT
static SYSTEM_STATUS VRControlServerControlListener(IPC_SERVER_ControlEvent event,
                             IPC_CONNECTED_CLIENT *client_hndl);

static SYSTEM_STATUS VRControlServerEventListener(uint32_t event_id, uint8_t *message,
                            uint32_t messageLen);

static SYSTEM_STATUS VRControlServerRequestHandler(uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg);
#endif /*FEATURE_VGC_SESSION_SUPPORT*/
/*****************************************************************************
 Function definition
 ****************************************************************************/
#ifdef VERIFIER_AS_SEPARATE_PROCESS
/*******************************************************************************
 *  Function Name : APIVerifierStartUpClientCreate
 *  Description   :  This api is used to create a verifier client for startup process(Startup_Intf)
 *
 *
 *  Parameters    : Params passed arc and argc
 *  Changes       :
 *  Returns       : Will run till the execution terminate
 ******************************************************************************/
void APIVerifierStartUpClientCreate (void)
{
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE     cfg_file;
    uint32_t                bufferlen=0;
    uint8_t                 process_name[VERIFIER_MAX_IPC_NAME_LENGTH];           /*!<@brief IPC Client Process Name. */
    uint8_t                 server_process_name[VERIFIER_MAX_IPC_NAME_LENGTH]= {0};
    uint8_t                 interface_name[VERIFIER_MAX_IPC_NAME_LENGTH];
    uint32_t                startup_server_comp_index=0;

    VERIFIER_PROC_DBG(("APIVerifierStartUpClientCreate: Enter"));

#ifdef SYSTEMD_SUPPORT
#ifdef VERIFIER_AS_SEPARATE_PROCESS
    /*Create Verifier Server and register all interfaces*/
    VerifierIPC_CreateServerForMW();
#ifdef FEATURE_VGC_SESSION_SUPPORT
    VerifierIPC_CreateVerifierControlServer();
#endif
#endif
#endif

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierStartUpClientCreate Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierStartUpClientCreate Can't Read VERIFIER_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierStartUpClientCreate Can't Read Verifier_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierStartUpClientCreate Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &startup_server_comp_index);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX interface name \n"));
            break;
        }

        /*Close the configuration file */
        (void)SYSTEMCONFIG_CloseFile(cfg_file);

        #ifndef SYSTEMD_SUPPORT

        if ( IPC_CLIENT_STATUS_OK != VerifierProc_CreateClient( process_name,server_process_name,interface_name ,startup_server_comp_index,VerifierProc_StartupClientListener,VERIFIER_STARTUP_COMPONENT, &ver_startup_handle) )
        {
            VERIFIER_PROC_ERROR_DBG(("APIVerifierStartUpClientCreate VerifierProc_CreateClient FAILED \n"));
            status = IPC_CLIENT_STATUS_ERROR;
            break;
        }

        #endif

    }while(FALSE);

    VERIFIER_PROC_DBG(("APIVerifierStartUpClientCreate: Exit"));

    return;
}





/*******************************************************************************
 *
 *  Function Name : VerifierIPC_CreateServerForMW
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
SYSTEM_STATUS VerifierIPC_CreateServerForMW(void )
{
   SYSTEM_STATUS                status = SYSTEMCONFIG_STATUS_OK;
   uint8_t                      comp_name[VERIFIER_MAX_COMP_NAME_LENGTH];
   uint8_t                      key[4*VERIFIER_MAX_COMP_NAME_LENGTH];
   uint32_t                     server_comp_name_index = 0;
   SYSTEMCONFIG_HANDLE          cfg_file;
   uint32_t                     bufferlen;
   uint8_t                      process_name[VERIFIER_MAX_IPC_NAME_LENGTH];    /*!<@brief IPC Client Process Name. */
   IPC_SERVER_INFO              ipc_svr_info;
   uint32_t                     max_interface_per_process=0;
   int i;

    VERIFIER_PROC_DBG(("VerifierIPC_CreateServerForMW: Entered"));
    status = SYSTEMCONFIG_OpenFile(IPCUTIL_CONFIG_FILENAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW Can't Open [%s] file\n", IPCUTIL_CONFIG_FILENAME));
            return SYSTEMCONFIG_STATUS_NOT_OK;
        }
    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                         (const char *)PROCESS_IPC_WRAPPER_CONFIG_SECTION_ID,
                                         "MAX_INTERFACE_COUNT_PER_SERVER",
                                         &max_interface_per_process);
    VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW max_interface_per_process is [%d]\n", max_interface_per_process));
    if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW Can't Read MAX_INTERFACE_COUNT_PER_SERVER \n"));
#ifdef ENABLE_LP64_SUPPORT
            return SYSTEMCONFIG_STATUS_READ_FAILED; // to fix [-Wreturn-type] warnings
#else
            return;
#endif /* ENABLE_LP64_SUPPORT */
        }
    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    for (i = 0; i < VERIFIER_MAX_IPC_SERVER_SUPPORTED; i++)
    {
        gVerifierServerHandle[i].intf_list = VerifierIPCServer_Malloc(sizeof(VERIFIER_COMM_INTERFACE_NODE) * max_interface_per_process);
        if(gVerifierServerHandle[i].intf_list == NULL)
        {
            VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW malloc failed gVerifierServerHandle[i].intf_list \n"));
            while(i >= 1)
            {
                VerifierIPCServer_Free(gVerifierServerHandle[i - 1].intf_list);
                i--;
            }
#ifdef ENABLE_LP64_SUPPORT
            return SYSTEMCONFIG_STATUS_NOT_OK; // to fix [-Wreturn-type] warnings
#else
            return;
#endif /* ENABLE_LP64_SUPPORT */
        }
    }
         //VerTaskMainFunction( );

           status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
           if( SYSTEMCONFIG_STATUS_OK != status)
           {
               VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
               return SYSTEMCONFIG_STATUS_NOT_OK;
           }

           bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
           status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
               (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_svr_info.process_name );
           if( SYSTEMCONFIG_STATUS_OK != status)
           {
               (void)SYSTEMCONFIG_CloseFile(cfg_file);

               VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW Can't Read VERIFIER_PROCESS_NAME process name \n"));
               return SYSTEMCONFIG_STATUS_NOT_OK;
           }

           snprintf(key, 4*VERIFIER_MAX_COMP_NAME_LENGTH, "%s_SERVER_COMP_NAME", (char *)ipc_svr_info.process_name);

           bufferlen = VERIFIER_MAX_COMP_NAME_LENGTH;

           status = SYSTEMCONFIG_GetStringValue( cfg_file, VERIFIER_PROCESS_CONFIG_SECTION_ID,
           key, &bufferlen, (char *)ipc_svr_info.comp_name );

           if( SYSTEMCONFIG_STATUS_OK != status)
           {
                VERIFIER_PROC_DBG(("Can't Read %s interface name \n", key));
                (void)SYSTEMCONFIG_CloseFile(cfg_file);

                return SYSTEMCONFIG_STATUS_NOT_OK;
           }
           status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                      (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
                                      "VERIFIER_SERVER_COMP_NAME_INDEX",
                                      &server_comp_name_index);
           if( SYSTEMCONFIG_STATUS_OK != status)
           {
                VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW Can't Read VERIFIER_SERVER_COMP_NAME_INDEX \n"));
                (void)SYSTEMCONFIG_CloseFile(cfg_file);
#ifdef ENABLE_LP64_SUPPORT
                return SYSTEMCONFIG_STATUS_READ_FAILED; // to fix [-Wreturn-type] warnings
#else
                return;
#endif /* ENABLE_LP64_SUPPORT */
           }
           VERIFIER_PROC_DBG(("VerifierIPC_CreateServerForMW: server_comp_name_index:0x%x ",server_comp_name_index));

           /*Creating SysytemUtil context*/
           if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&gverifier_server_context, VerifierIPCServer_Malloc,
           VerifierIPCServer_Free, VerifierIPCServer_PrintMsg, VerifierIPCServer_PrintErr)))
           {
               VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateServerForMW: SYSTEMUTIL_CTX_ContextCreate: Failed"));
               return SYSTEMCONFIG_STATUS_NOT_OK;
           }

          ipc_svr_info.version = (IPC_ComponentVersion)getpid();
          ipc_svr_info.server_comp_name_index = server_comp_name_index;
          ipc_svr_info.listener = Verifier_IPC_SERVER_ControlListener_For_MW;

          status = IPCServer_Init(&ipc_svr_info, &f_server_info);
          if(IPC_SERVER_STATUS_OK == status)
          {
               #ifdef SYSTEMD_SUPPORT
               sd_notify(0, "READY=1");
               #endif
               status = SYSTEMCONFIG_STATUS_OK;
               VERIFIER_PROC_DBG(("VerifierIPC_CreateServerForMW: IPCServer_Init success with ipc_serverhandle :%d",f_server_info));

               /*assign the handle recieved after server creation to gVerifierServerHandle*/
               gVerifierServerHandle[gVerifier_server_count].serverHandle = f_server_info;

               gVerifierServerHandle[gVerifier_server_count].intf_count = 0;
               memset(gVerifierServerHandle[gVerifier_server_count].intf_list,0,sizeof(VERIFIER_COMM_INTERFACE_NODE) * max_interface_per_process);

               VERIFIER_PROC_DBG(("VerifierIPC_CreateServerForMW: IPC_SERVER_Create success  ipcserver_handle : 0x%x", gVerifierServerHandle[gVerifier_server_count].serverHandle));

               /*Creating MW server dedicated for  verifier process and registering all the interfaces    */
               VerifierIPCServerRegisterVerifierInterfaces(&gVerifierServerHandle[gVerifier_server_count]);

               ++gVerifier_server_count;

#ifdef FEATURE_VGC_SESSION_SUPPORT
                status = Verifier_Client_ThreadCreateForVGV();
                VERIFIER_PROC_DBG(("APIVerifierStartUpClientCreate::Verifier_Client_ThreadCreateForVGV::called::status[%d]",status));
#endif /*FEATURE_VGC_SESSION_SUPPORT*/
          }
          else
          {
               VERIFIER_PROC_DBG(("VerifierIPC_CreateServerForMW: IPCServer_Init FAILED"));
          }

          (void)SYSTEMCONFIG_CloseFile(cfg_file);

          VERIFIER_PROC_DBG(("VerifierIPC_CreateServerForMW: Exited status:%d",status));

      return status;
}

#ifdef FEATURE_VGC_SESSION_SUPPORT
int32_t Verifier_Server_GetDeviceModelIdentifier(uint32_t *p_model_id)
{
    IPCUtil_Message msg  = {0};
    const uint8_t *args  = NULL;
    uint32_t msg_out_len = 0;
    int32_t status    = SYSTEM_STATUS_NOT_OK;

    if (NULL != p_model_id)
    {
        msg_out_len = IPCUtil_SizeofUint32();
        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);
        *msg.msg_id = VR_CONTROL_SERVER_IPC_EVENT_DEVICE_MODEL_IDENTIFIER;
        status = IPCServer_SendSyncMsg(&f_vr_control_serv_info.ipc_conn_client_handle,&msg);
        if (SYSTEM_STATUS_OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)p_model_id);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

SYSTEM_STATUS Verifier_Server_IPCSendVGInitComplete(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint32_t msgId          = 0;
    IPCUtil_Message ipc_msg = {0};

    msgId = VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT_COMPLETE;
    IPCUtil_AllocateMessage (&ipc_msg, 0,0);
    *(ipc_msg.msg_id) = msgId; /*assign message ID*/

    VERIFIER_PROC_DBG(("Verifier_Server_IPCSendVGInitComplete:: VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT_COMPLETE::sending::"));

    status = IPCServer_SendSyncMsg(&f_vr_control_serv_info.ipc_conn_client_handle,&ipc_msg);

    IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/

    VERIFIER_PROC_DBG(("Verifier_Server_IPCSendVGInitComplete:: Exit:status[%d]",status));
    return status;
}

SYSTEM_STATUS Verifier_Server_IPCSendVGStandByComplete(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint32_t msgId          = 0;
    IPCUtil_Message ipc_msg = {0};

    msgId = VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY_COMPLETE;
    IPCUtil_AllocateMessage (&ipc_msg, 0,0);
    *(ipc_msg.msg_id) = msgId; /*assign message ID*/

    VERIFIER_PROC_DBG(("Verifier_Server_IPCSendVGStandByComplete:: VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY_COMPLETE::sending::"));

    status = IPCServer_SendSyncMsg(&f_vr_control_serv_info.ipc_conn_client_handle,&ipc_msg);

    IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/

    VERIFIER_PROC_DBG(("Verifier_Server_IPCSendVGStandByComplete:: Exit:status[%d]",status));
    return status;
}

SYSTEM_STATUS Verifier_Server_IPCSendVGTermComplete(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint32_t msgId          = 0;
    IPCUtil_Message ipc_msg = {0};

    msgId = VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT_COMPLETE;
    IPCUtil_AllocateMessage (&ipc_msg, 0,0);
    *(ipc_msg.msg_id) = msgId; /*assign message ID*/

    VERIFIER_PROC_DBG(("Verifier_Server_IPCSendVGTermComplete:: VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT_COMPLETE::sending::"));

    status = IPCServer_SendSyncMsg(&f_vr_control_serv_info.ipc_conn_client_handle,&ipc_msg);

    IPCUtil_FreeMessage(&ipc_msg); /* free IPC message*/

    VERIFIER_PROC_DBG(("Verifier_Server_IPCSendVGTermComplete:: Exit:status[%d]",status));
    return status;
}

SYSTEM_STATUS VerifierIPC_CreateVerifierControlServer(void )
{
    SYSTEM_STATUS status = SYSTEMCONFIG_STATUS_OK;
    uint32_t bufferlen = 0;
    SYSTEMCONFIG_HANDLE cfg_file;
    IPC_SERVER_INFO ipc_svr_info = {0};
    IPC_INTERFACE_INFO  ipc_intf_info= {0};
    uint8_t comp_name[VERIFIER_MAX_COMP_NAME_LENGTH] = {0};
    uint8_t process_name[VERIFIER_MAX_IPC_NAME_LENGTH] = {0};
    uint8_t intf_name[VERIFIER_MAX_IPC_NAME_LENGTH] = {0};
    uint8_t key[4*VERIFIER_MAX_COMP_NAME_LENGTH] ={0};
    uint32_t                server_comp_name_index = 0;

    VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer: Entered"));

    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateVerifierControlServer::Not able to Open configuration file[%s]", PROCESS_CONFIG_FILE_NAME));
        return SYSTEMCONFIG_STATUS_NOT_OK;
    }

    bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
    status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
                (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_svr_info.process_name );

    VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer::process_name[%s],status[d]\n",ipc_svr_info.process_name,status));
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
       (void)SYSTEMCONFIG_CloseFile(cfg_file);

       VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateVerifierControlServer:: Not able to read VERIFIER_PROCESS_NAME"));
       return SYSTEMCONFIG_STATUS_NOT_OK;
    }

    snprintf(key, 4*VERIFIER_MAX_COMP_NAME_LENGTH, "%s_CONTROL_SERVER_COMP_NAME", (char *)ipc_svr_info.process_name);

    bufferlen = VERIFIER_MAX_COMP_NAME_LENGTH;

    status = SYSTEMCONFIG_GetStringValue( cfg_file, VERIFIER_PROCESS_CONFIG_SECTION_ID,
                                            key, &bufferlen, (char *)ipc_svr_info.comp_name );

     if( SYSTEMCONFIG_STATUS_OK != status)
     {
        VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateVerifierControlServer::Not able to read interface name[%s]", key));
        (void)SYSTEMCONFIG_CloseFile(cfg_file);

        return SYSTEMCONFIG_STATUS_NOT_OK;
     }
     status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
                                "VERIFIER_CONTROL_SERVER_COMP_NAME_INDEX",
                                &server_comp_name_index);
     if( SYSTEMCONFIG_STATUS_OK != status)
     {
          VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateVerifierControlServer:: Not able to read VERIFIER_CONTROL_SERVER_COMP_NAME_INDEX \n"));
          (void)SYSTEMCONFIG_CloseFile(cfg_file);
#ifdef ENABLE_LP64_SUPPORT
          return SYSTEMCONFIG_STATUS_READ_FAILED; // to fix [-Wreturn-type] warnings
#else
          return;
#endif /* ENABLE_LP64_SUPPORT */
     }
     VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer: server_comp_name_index:0x%x ",server_comp_name_index));

    ipc_svr_info.version = (IPC_ComponentVersion)getpid();
    ipc_svr_info.server_comp_name_index = server_comp_name_index;
    ipc_svr_info.listener = VRControlServerControlListener;

    VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer::process_name[%s]",ipc_svr_info.process_name));
    VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer::comp_name[%s]",ipc_svr_info.comp_name));
    VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer::version[%d]",ipc_svr_info.version));

    status = IPCServer_Init(&ipc_svr_info, &f_vr_control_serv_info.ipc_srv_handle);
    if(IPC_SERVER_STATUS_OK == status)
    {
        status = SYSTEMCONFIG_STATUS_OK;
        VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer::IPCServer_Init::handle[%d]",f_vr_control_serv_info.ipc_srv_handle));

        bufferlen = MAX_IPC_NAME_LENGTH;

        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_VR_CONTROL_SERVER_INTF_KEY_ID, &bufferlen, (char *)intf_name);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("Can't Read VERIFIER_PROCESS_VR_CONTROL_SERVER_INTF_KEY_ID name"));
            (void)SYSTEMCONFIG_CloseFile(cfg_file);

            return SYSTEMCONFIG_STATUS_NOT_OK;
        }

        VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer::intf_name[%s]",intf_name));
        ipc_intf_info.name = intf_name;
        ipc_intf_info.req_handler = VRControlServerRequestHandler;
        ipc_intf_info.event_handle = VRControlServerEventListener;

        status = IPCServer_RegisterInterface(f_vr_control_serv_info.ipc_srv_handle,&ipc_intf_info);
        if(status == IPC_SERVER_STATUS_OK)
        {
            status = SYSTEM_STATUS_OK;
        }
        else
        {
            VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateVerifierControlServer::IPCServer_RegisterInterface::failed"));
            status = SYSTEM_STATUS_NOT_OK;
        }
    }
    else
    {
        VERIFIER_PROC_ERROR_DBG(("VerifierIPC_CreateVerifierControlServer:: IPCServer_Init FAILED"));
    }

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    VERIFIER_PROC_DBG(("VerifierIPC_CreateVerifierControlServer:: Exit:: status:%d",status));

    return status;
}

static SYSTEM_STATUS VRControlServerFillReturnStatus(IPCUtil_Message *msg, SYSTEM_STATUS api_status)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    VERIFIER_PROC_DBG(("VRControlServerFillReturnStatus:: Entry:: api_status:%d",api_status));

    status = IPCUtil_AllocateMessage(msg, IPCUtil_SizeofUint32(), 0);
    if(status == MEMMAN_API_STATUS_OK)
    {
        status = IPCUtil_SerializeUint32(msg, api_status);
    }
    VERIFIER_PROC_DBG(("VRControlServerFillReturnStatus::api_status[%0x],status[%0x]",api_status,status));
    return status;
}

static SYSTEM_STATUS VRControlServerRequestHandler(uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *ipc_msg)
{
    VR_CLIENT_THREAD_HANDLE_MSG_Q  msg;

    VERIFIER_PROC_DBG(("VRControlServerRequestHandler::Entry::req_id[%d]",req_id));

    switch (req_id)
    {
        case VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT:
            VERIFIER_PROC_DBG(("VRControlServerRequestHandler::VR_CONTROL_SERVER_IPC_EVENT_VGV_INIT"));
            msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_INIT;
            Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
            VRControlServerFillReturnStatus(ipc_msg,SYSTEM_STATUS_OK);
            break;

        case VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY:
            VERIFIER_PROC_DBG(("VRControlServerRequestHandler::VR_CONTROL_SERVER_IPC_EVENT_VGV_STANDBY"));
            msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_STANDBY;
            pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &msg.data);
            Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
            VRControlServerFillReturnStatus(ipc_msg,SYSTEM_STATUS_OK);
            break;

        case VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT:
            VERIFIER_PROC_DBG(("VRControlServerRequestHandler::VR_CONTROL_SERVER_IPC_EVENT_VGV_SHUT"));
            msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_VG_SHUT;
            Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
            VRControlServerFillReturnStatus(ipc_msg,SYSTEM_STATUS_OK);
            break;

        case VR_CONTROL_SERVER_IPC_EVENT_NW_STATUS:
            msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_SERVER_NW_STATUS;
            pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &msg.data);
            Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
            VRControlServerFillReturnStatus(ipc_msg,SYSTEM_STATUS_OK);
            break;

#ifdef NSK2_NEXUS /*This code will be removed once VGV approach to pass parser band is finalized*/
        case VR_CONTROL_SERVER_IPC_EVENT_VGV_NEXUS_PARSER_BAND:
            VERIFIER_PROC_DBG(("VRControlServerRequestHandler::VR_CONTROL_SERVER_IPC_EVENT_VGV_NEXUS_PARSER_BAND"));
            msg.event = VERIFIER_CLIENT_TREAD_EVENT_VR_CONTROL_NEXUS_PARSER_BAND;
            pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &msg.data);
            Verifier_Client_PostMsgToThread(&msg, sizeof(msg));
            VRControlServerFillReturnStatus(ipc_msg,SYSTEM_STATUS_OK);
            break;
#endif

        default:
            VERIFIER_PROC_DBG(("VRControlServerRequestHandler::Request Not Handled"));
            break;
    }

   VERIFIER_PROC_DBG(("VRControlServerRequestHandler::Exit"));
   return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS VRControlServerEventListener(uint32_t event_id, uint8_t *message,
                            uint32_t messageLen)
{
    VERIFIER_PROC_DBG(("VRControlServerRequestHandler"));

    return SYSTEM_STATUS_OK;
}
static SYSTEM_STATUS VRControlServerControlListener(IPC_SERVER_ControlEvent event,
                             IPC_CONNECTED_CLIENT *client_hndl)
{
    VERIFIER_PROC_DBG(("VRControlServerControlListener::Entry"));

    switch (event)
    {
        case IPC_SERVER_ControlEventUNDEF:
            VERIFIER_PROC_DBG(("VRControlServerControlListener: IPC_SERVER_ControlEventUNDEF"));
            break;

        case IPC_SERVER_ControlEventConnectionCreated:
            VERIFIER_PROC_DBG(("VRControlServerControlListener: IPC_SERVER_ControlEventConnectionCreated"));

            f_vr_control_serv_info.ipc_conn_client_handle = *client_hndl;
            VERIFIER_PROC_DBG(("VRControlServerControlListener: client created::handle[%d]",f_vr_control_serv_info.ipc_conn_client_handle));
            break;

        case IPC_SERVER_ControlEventConnectionDestroyed:
            VERIFIER_PROC_DBG(("VRControlServerControlListener: IPC_SERVER_ControlEventConnectionDestroyed"));

            memset(&f_vr_control_serv_info.ipc_conn_client_handle,0,sizeof(IPC_CONNECTED_CLIENT));
            break;

        default:
            VERIFIER_PROC_DBG(("VRControlServerControlListener: default"));
            break;
    }
    VERIFIER_PROC_DBG(("VRControlServerControlListener::exit"));
    return SYSTEM_STATUS_OK;
}
#endif /*FEATURE_VGC_SESSION_SUPPORT*/


/*******************************************************************************
 *
 *  Function Name : VerifierIPCServerRegisterVerifierInterfaces
 *  Description   : Registering Interface name and common  Server listener which will handle the corresponding Interface Listener,
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void VerifierIPCServerRegisterVerifierInterfaces(VERIFIER_COMM_SERVER_INFO_HANDLE  *verifierserverHandle)
{
    SYSTEMCONFIG_HANDLE cfg_file;
    SYSTEM_STATUS       status;
    uint8_t             process_name[VERIFIER_MAX_IPC_NAME_LENGTH];           /*!<@brief IPC Client Process Name. */
    uint8_t             server_process_name[VERIFIER_MAX_IPC_NAME_LENGTH];
    uint8_t             interface_name[VERIFIER_MAX_IPC_NAME_LENGTH];
    uint8_t             section[4*VERIFIER_MAX_IPC_NAME_LENGTH];
    uint8_t             key[4*VERIFIER_MAX_IPC_NAME_LENGTH];
    uint8_t             strbuf[VERIFIER_MAX_IPC_NAME_LENGTH];
    uint32_t            bufferlen=0;
	IPC_INTERFACE_INFO  intf;


    VERIFIER_PROC_DBG(("****************** VerifierIPCServerRegisterVerifierInterfaces: Entered*********************"));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Open %s file",
                PROCESS_CONFIG_FILE_NAME));
            return;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_NAME_KEY_ID, &bufferlen, (char *)process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces Can't Read VERIFIER_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T008_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_INF_KEY_ID name"));
            return;
        }

        intf.name          = strbuf;
        intf.event_handle  = VS_EventListener;
        intf.req_handler   = Interface_Listener_callback;

        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER CASM Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER CASM T008 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_CASM_T008_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T009_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_INF_KEY_ID name"));
            return;
        }

        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER CASM Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER CASM T009 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_CASM_T009_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;

        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T002_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_INF_KEY_ID name"));
            return;
        }

        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER CASM Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER CASM T009 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_CASM_T002_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T044_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_INF_KEY_ID name"));
            return;
        }


        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);

        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER CASM Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER CASM T009 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_CASM_T044_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_CASM_T060_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_INF_KEY_ID name"));
            return;
        }

        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER CASM Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIERCASM T009 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_CASM_T060_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;
        }

#ifdef FEATURE_MASTER_SLAVE
        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
           (const char *)VERIFIER_PROCESS_DRV_T582_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
           VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_T582_INF_KEY_ID name"));
            return;
        }

        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
           VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER DRV T582 Interface"));
            return;
        }
        else
        {
           VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER DRV T582 Interface"));
           verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_DRV_T582_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;
        }
#endif

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_RECTL_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_CASM_INF_KEY_ID name"));
            return;
        }


        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER CASM Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER CASM T009 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_RECTL_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;
        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_OFS_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_OFS_INF_KEY_ID name"));
            return;
        }

        intf.name              = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER OFS Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER OFS Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_OFS_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;

        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_MDI_XT058_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_MDI_INF_KEY_ID name"));
            return;
        }

        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER MDI Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER MDI Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_MDI_XT058_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;

        }

        bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_AMS_INF_KEY_ID, &bufferlen, (char *)strbuf );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_IENGINE_INF_KEY_ID name"));
            return;
        }

        intf.name            = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
        if( IPC_SERVER_STATUS_OK != status)
        {
            (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER AMS Interface"));
            return;
        }
        else
        {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER AMS Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_AMS_COMPONENT;
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
            strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
            ++verifierserverHandle ->intf_count;

        }

         bufferlen = VERIFIER_MAX_IPC_NAME_LENGTH;
         status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)VERIFIER_PROCESS_CONFIG_SECTION_ID,
            (const char *)VERIFIER_PROCESS_IENGINE_T309_INF_KEY_ID, &bufferlen, (char *)strbuf );
         if( SYSTEMCONFIG_STATUS_OK != status)
         {
             (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: Can't Read VERIFIER_PROCESS_IENGINE_T309_INF_KEY_ID name"));
             return;
         }

        intf.name          = strbuf;
        status = IPCServer_RegisterInterface(f_server_info,&intf);
         if( IPC_SERVER_STATUS_OK != status)
         {
             (void)SYSTEMCONFIG_CloseFile(cfg_file);
            VERIFIER_PROC_ERROR_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface failed for VERIFIER IENGINE T309 Interface"));
             return;
         }
         else
         {
            VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces: IPC_SERVER_AddInterface sucess for VERIFIER IENGINE T309 Interface"));
            verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.verifier_comp_id = VERIFIER_IENGINE_T309_COMPONENT;
             verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.interfacelistener = Interface_Listener_callback;
             strcpy(verifierserverHandle ->intf_list[verifierserverHandle ->intf_count].verifier_intf_info.intf_name,strbuf);
             ++verifierserverHandle ->intf_count;

         }

        /*Close the configuration file */
        (void)SYSTEMCONFIG_CloseFile(cfg_file);


    }while(FALSE);

    VERIFIER_PROC_DBG(("VerifierIPCServerRegisterVerifierInterfaces() Exited"));

   return;
}


/*******************************************************************************
 *  Function Name : Verifier_IPC_SERVER_ControlListener_For_MW
 *  Description   : This is a server control listener for Verifier server dedicated to MW. MW client call to connect disconnect will land in this server listener.
 *
 *  Parameters    : none
 *  Changes       : Modified by Saurabh
 *  Returns       : void
 *
 ******************************************************************************/
/*SYSTEM_STATUS Verifier_IPC_SERVER_ControlListener_For_MW(IPC_SERVER_ControlEvent event,
                                                         uint8_t *interfaceName,
                                                         uint8_t *conntThreadInfoName,
                                                         IPC_ClientVersion clientVersion,
                                                         IPC_ConnectionHandle connectionHandle)*/

SYSTEM_STATUS Verifier_IPC_SERVER_ControlListener_For_MW(IPC_SERVER_ControlEvent event, IPC_CONNECTED_CLIENT *client_info)

{
   SYSTEM_STATUS  status = SYSTEMCONFIG_STATUS_OK;

    VERIFIER_PROC_DBG(("****************** Verifier_IPC_SERVER_ControlListener_For_MW: Entered*********************"));

   switch (event)
   {
      case IPC_SERVER_ControlEventConnectionCreated:
      {
           VERIFIER_COMM_IPC_CONNECTED_CLIENT    *v_client_info;

           v_client_info = VerifierUpdateClientInfo(client_info->interface_name, client_info->version, client_info->client_handle);
#ifdef SYSTEMD_SUPPORT
#ifdef VERIFIER_AS_SEPARATE_PROCESS
           static int count = 0;
           if(!count)
           {
               APIVerifierMWClientCreate();
               count++;
           }
#endif
#endif
      }
         break;
      case IPC_SERVER_ControlEventConnectionDestroyed:
      {
            VERIFIER_PROC_DBG(("Verifier_IPC_SERVER_ControlListener_For_MW: Destroyed"));
      }
         break;
       default:
       {
            VERIFIER_PROC_DBG(("***Verifier_IPC_SERVER_ControlListener_For_MW: Invalid event passed ****"));
            status = SYSTEMCONFIG_STATUS_NOT_OK;
       }
   }

    VERIFIER_PROC_DBG(("****************** Verifier_IPC_SERVER_ControlListener_For_MW: Exited status:%d*********************",status));

    return status;

}


/*******************************************************************************
 *
 *  Function Name : VerifierUpdateClientInfo
 *  Description   : When Client is connected to the Server this api is called to upadate the connectec client.
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
 VERIFIER_COMM_IPC_CONNECTED_CLIENT* VerifierUpdateClientInfo(uint8_t *interface_name,
    IPC_ClientVersion version, IPC_ConnectionHandle conn_handle)
{
    uint8_t srv_idx = 0, intf_idx = 0, client_idx = 0;
    VERIFIER_COMM_IPC_CONNECTED_CLIENT *client_info = 0;


    VERIFIER_PROC_DBG(("VerifierUpdateClientInfo Entry"));

    VERIFIER_PROC_DBG(("VerifierUpdateClientInfo: interface_name:%s", interface_name));


    for (srv_idx = 0; srv_idx < gVerifier_server_count; srv_idx++)
    {
        for (intf_idx = 0; intf_idx < gVerifierServerHandle[srv_idx] .intf_count; intf_idx++)
        {
            if (strcmp((char *)interface_name,
                (char *)gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.intf_name) == 0)
            {
                  for (client_idx = 0;client_idx < VERIFIER_MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; ++client_idx)
                  {
                        if (gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].conn_handle == 0)
                        {

                             gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].conn_handle = conn_handle;
                             strcpy(gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].interface_name,interface_name);

                             gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].version = version;
                             gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].client_idx = client_idx;

                             gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].server_idx = srv_idx;
                             gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx].intf_idx = intf_idx;

                             ++gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_count;
                            VERIFIER_PROC_DBG(("VerifierUpdateClientInfo: interface_name:%s client_idx:%d srv_idx:%d intf_idx:%d", interface_name,client_idx,srv_idx,intf_idx));
                            break;
                        }
                  }
            }
         }
     }

    VERIFIER_PROC_DBG(("VerifierUpdateClientInfo Exit"));

    return &gVerifierServerHandle[srv_idx].intf_list[intf_idx].verifier_intf_info.client_list[client_idx];
}

/*******************************************************************************
 *
 *  Function Name : VerifierSetCommandLineArguments
 *  Description   : This API set the command line arguments comes to nds_main function.
 *
 *  Parameters    : ULONG argc  - in - Set the count of command line arguments to global variable f_cmd_line_arg_count
 *                  UBYTE** argv - in - Set the command line arguments to global 2D pointer f_cmd_line_arguments
 *  Returns       : void
 *
 ******************************************************************************/
void VerifierSetCommandLineArguments(ULONG argc, UBYTE** argv)
{
    f_cmd_line_arg_count = argc;
    f_cmd_line_arguments = argv;
}



void *VerifierIPCServer_Malloc(uint32_t size)
{
    VERIFIER_PROC_DBG(("VerifierIPCServer_Malloc Entry:%d",size));

    return (void *)malloc(size);
}

SYSTEM_STATUS VerifierIPCServer_Free(void *ptr)
{
    VERIFIER_PROC_DBG(("VerifierIPCServer_Free"));

    if (ptr)
        free(ptr);

    return 0;
}

int VerifierIPCServer_PrintMsg(char *msg)
{
    VERIFIER_PROC_DBG(("VerifierIPCServer_PrintMsg"));

    msg = msg;
    VERIFIER_PROC_DBG(("VerifierIPCServer_PrintMsg %s", msg));
    return 0;
}

static int VerifierIPCServer_PrintErr(char *msg)
{
    VERIFIER_PROC_DBG(("VerifierIPCServer_PrintErr"));

    msg = msg;
    VERIFIER_PROC_ERROR_DBG(("VerifierIPCServer_PrintErr %s", msg));
    return 0;
}



/*Dummy callback */
SYSTEM_STATUS VS_EventListener()
{
    VERIFIER_PROC_DBG(("VS_EventListener Dummy callback"));
    return SYSTEMUTIL_STATUS_OK;

}


#endif /* VERIFIER_AS_SEPARATE_PROCESS */




