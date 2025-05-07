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
/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>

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
#include "process.h"
#include "apiipc.h"
#include "mwipc.h"


/*****************************************************************************
 Defines
 ****************************************************************************/
#define MWC_DBG(params)         printf("[MWC ] "); printf params; printf("\n")
#define MWC_ERROR_DBG(params)   printf("[MWC ERROR] "); printf params; printf("\n")

#define MWC_DBG(params)
#define MWC_ERROR_DBG(params)

typedef struct _MW_COMPONENT_INTERFACES_
{
    IPCUTIL_RequestHandler  req_handler;
    IPCUTIL_EventListener   event_listener;
} MW_COMPONENT_INTERFACES;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE    f_st_handle;
static MW_COMPONENT_INTERFACES  f_comp_intfs[MAX_MW_COMPONENTS + 1];   /* + 1 for MW */

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS MWC_RequestHandler(uint32_t req_id, uint8_t *pl,
    uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS MWC_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz);

#ifdef VERIFIER_AS_SEPARATE_PROCESS
static SYSTEM_STATUS MWC_HandleRun(void);
#endif

/*****************************************************************************
 extern Function prototype
 ****************************************************************************/
extern int MW_Initialize(void);
extern void LowerProcessPrivilege(void);
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
extern SYSTEM_STATUS NSM_CLIENT_IPCInit(void);
#endif

/*****************************************************************************
 Function definition
 ****************************************************************************/
/*******************************************************************************
 *
 *  Function Name : APIMWStartUpClientCreate
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS APIMWStartUpClientCreate(void)
{
    static IPC_CLIENT_INFO ipc_client_info;

    SYSTEM_STATUS       status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_file;
    uint32_t            bufferlen;

    MWC_DBG(("APIMWStartUpClientCreate: Enter"));

#ifndef VERIFIER_AS_SEPARATE_PROCESS
		MW_Initialize();
#else/*VERIFIER_AS_SEPARATE_PROCESS*/
#ifdef ENABLE_LOWERING_PRIVILEGES
		LowerProcessPrivilege();
#endif /* ENABLE_LOWERING_PRIVILEGES */
#endif


    /* The client creation is happening in Main thread. But its connection
    * done in startup process handler thread. */
    OSEnterCritical();
	
#ifdef SYSTEMD_SUPPORT
    MWIPCServerInit();
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
    NSM_CLIENT_IPCInit();
#endif
#endif

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("Can't Read BROWSER_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)STARTUP_PROCESS_CONFIG_SECTION_ID,
            (const char *)STARTUP_PROCESS_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name );
        if( SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_ERROR_DBG(("Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

        /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, STARTUP_PROCESS_CONFIG_SECTION_ID,
                                              "STARTUP_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            MWC_DBG(("Can't Read STARTUP_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }

        MWC_DBG(("MWC.c ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        MWC_DBG(("MWC.c ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        MWC_DBG(("MWC.c ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        MWC_DBG(("MWC.c ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = (uint32_t)getpid();
        ipc_client_info.req_handler  = MWC_RequestHandler;
        ipc_client_info.event_handle = MWC_EventListener;

        #ifndef SYSTEMD_SUPPORT
        f_st_handle = IPCClient_Create(&ipc_client_info);
        #endif

        if (f_st_handle  != -1)
        {
                MWC_DBG(("APIMWStartUpClientCreate: IPCClient_Create: Initialized"));
        }
        else
        {
                MWC_ERROR_DBG(("APIMWStartUpClientCreate: IPCClient_Create: Failed"));
        }
    }while(FALSE);

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    OSExitCritical();

#ifdef SYSTEMD_SUPPORT
#ifdef VERIFIER_AS_SEPARATE_PROCESS
    MWC_HandleRun();
    MW_Initialize();
#endif
#endif

    return OK;
}

STATUS APIRegisterWithStartUpClient(MW_COMPONENT_ID comp_id, IPCUTIL_RequestHandler req_handler,
    IPCUTIL_EventListener event_listener)
{
    STATUS  status = ERROR;
    uint8_t comp_index = 0;

    comp_index = comp_id >> SHIFT_BITS_TO_GET_COMP_INDEX;
    if (comp_index > MAX_MW_COMPONENTS)
        goto Exit;

    MWC_DBG(("APIRegisterWithStartUpClient: ComponentId:0x%x", comp_id));

    f_comp_intfs[comp_index].req_handler = req_handler;
    f_comp_intfs[comp_index].event_listener = event_listener;
    status = OK;

Exit:
    return status;
}

/*******************************************************************************
 *
 *  Function Name : APISendMsgToStartUpProc
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
STATUS APISendMsgToStartUpProc(IPCUtil_Message *msg, IPC_MSG_TYPE msg_type)
{
    SYSTEM_STATUS   sys_status = 0;
    STATUS status = ERROR;

    switch(msg_type)
    {
#ifndef SYSTEMD_SUPPORT		
    case IPC_MSG_TYPE_SYNC:
        sys_status = IPCClient_SendSyncMsg(f_st_handle, msg);
        break;

    case IPC_MSG_TYPE_ASYNC:
        sys_status = IPCClient_SendMsg(f_st_handle, msg);
        break;
#endif
    default:
        MWC_DBG(("Unknown IPC MESG send type"));
        break;
    }
    MWC_DBG(("APISendMsgToStartUpProc: IPCClient_SendSyncMsg: sys_status:%d", sys_status));
    status = (STATUS)sys_status;

    return status;
}

/*******************************************************************************
 *
 *  Function Name : MWC_RequestHandler
 *  Description   :
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static SYSTEM_STATUS MWC_RequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz,
    IPCUtil_Message *msg)
{
    MWC_DBG(("***** MWC_RequestHandler Req_ID:0x%x******", req_id));

    switch (req_id)
    {
    case IPC_PROC_EVENT_INIT:
        /* Start the Middle ware process Server */
        MWIPCServerInit();
        MWC_DBG(("MWC_RequestHandler: Got IPC_PROC_EVENT_INIT from STARTUP Process"));
        break;

    case IPC_PROC_EVENT_RUN:
        MWC_DBG(("MWC_RequestHandler: Got IPC_PROC_EVENT_RUN from STARTUP Process"));
#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
        /* Create NSM IPC clients */
        NSM_CLIENT_IPCInit();
#endif
#ifdef VERIFIER_AS_SEPARATE_PROCESS
				 /*Moved the verifier process here as part of verifier separte process design change */
			  MWC_HandleRun();
			  MW_Initialize();
#endif/*VERIFIER_AS_SEPARATE_PROCESS*/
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

#ifdef VERIFIER_AS_SEPARATE_PROCESS
static SYSTEM_STATUS MWC_HandleRun(void)
{
 /*Create MW clients for all the verifier interfaces*/
   APIMW_VerifierClientCreate();
#ifdef ENABLE_VGC_SESSION_INTERFACE
    APIMW_VerifierControlServerClientCreate();
#endif/*ENABLE_VGC_SESSION_INTERFACE*/
	return OK;
}

#endif /* VERIFIER_AS_SEPARATE_PROCESS */

static SYSTEM_STATUS MWC_EventListener(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    uint8_t app_mngr_comp_index = 0;

    MWC_DBG(("***** MWC_EventListener Event_ID:0x%x******", event_id));

    switch (event_id)
    {
    case APPMGR_RPC_MSG_ID_ENGINE_STARTED:
    case IPC_PROC_EVENT_APP_KILLED:
    case APPMGR_RPC_MSG_ID_ENGINE_STOPPED:
        /* Above events needs to be sent to App Manager component */
        app_mngr_comp_index = APP_MNGR_COMPONENT >> SHIFT_BITS_TO_GET_COMP_INDEX;
        if (f_comp_intfs[app_mngr_comp_index].event_listener)
            f_comp_intfs[app_mngr_comp_index].event_listener(event_id, pl, pl_sz);
        break;

    case APPMGR_RPC_MSG_ID_ENGINE_DESTROYED:
    case APPMGR_RPC_MSG_ID_ENGINE_HANGED:
        /* Above events needs to be sent to App Manager component */
        app_mngr_comp_index = APP_MNGR_COMPONENT >> SHIFT_BITS_TO_GET_COMP_INDEX;
        if (f_comp_intfs[app_mngr_comp_index].event_listener)
            f_comp_intfs[app_mngr_comp_index].event_listener(event_id, pl, pl_sz);

    break;

    default:
        break;
    }

    MWC_DBG(("MWC_EventListener"));
    return SYSTEMUTIL_STATUS_OK;
}

