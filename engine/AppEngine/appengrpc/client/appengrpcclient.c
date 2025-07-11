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
*  Project Name        :  AppEngine
*  Task/Module Name    :  AppEngine RPC Client
*  File Name           :  appengrpcclient.c
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Client(Applications(EPG/ITV/BROWSER/NF)) APIs to communicate
*                         with Server through IPC and engine.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "systemutil_common.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "process.h"
#include "systemconfig.h"
#include "apiipc.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

/******************** Static declaration ****************/
static IPCUTIL_CLIENT_HANDLE f_client_handle = IPCUTIL_INVALID_CLIENT_HANDLE;

static IPC_CLIENT_INFO     ipc_client_info = {{0}};

static SYSTEM_STATUS ClientRequestHandler(uint32_t req_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

static SYSTEM_STATUS ClientEventHandler(uint32_t event_id, uint8_t *pl, uint32_t pl_sz);

/******************** Global declaration ****************/

extern int getpid(void);

/************************ Init Client *******************/
STATUS APPENGRPCCLIENT_Init(UBYTE *proc_name)
{
    SYSTEM_STATUS       status          = 0;
    SYSTEMCONFIG_HANDLE cfg_file        = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            bufferlen       = MAX_IPC_NAME_LENGTH;;
    STATUS              api_status      = ERROR;
    UBYTE  key[4*MAX_IPC_NAME_LENGTH] = {0};
    UBYTE  section[4*MAX_IPC_NAME_LENGTH] = {0};

    EPGE_DBG((" %s - %d Enter", __func__, __LINE__));

    if(NULL == proc_name)
    {
        EPGE_ERROR_DBG((" proc_name is NULL \n"));
        return ERROR;
    }

    EPGE_DBG(("proc_name is [%s] !!!!!\n", proc_name));

    do
    {
        status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            EPGE_ERROR_DBG(("Can't Open %s process configuration file \n", PROCESS_CONFIG_FILE_NAME));
            break;
        }

        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_NAME", proc_name);
        snprintf(section, 4*MAX_IPC_NAME_LENGTH, "%s_PROCESS_CONFIG", proc_name);

        EPGE_DBG(("procName[%s] processConfig[%s] \n", key, section));
        status = SYSTEMCONFIG_GetStringValue(cfg_file, section, key, &bufferlen, ipc_client_info.process_name );
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            EPGE_ERROR_DBG(("Can't Read process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_client_info.server_process_name);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            EPGE_ERROR_DBG(("Can't Read MW_PROCESS_NAME process name \n"));
            break;
        }

        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_APP_ENG_INTF_KEY_ID, &bufferlen, (char *)ipc_client_info.interface_name);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            EPGE_ERROR_DBG(("Can't Read STARTUP_SERVER_INTERFACE interface name \n"));
            break;
        }

         /* Read server index configured in process.cfg */
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              MW_PROCESS_CONFIG_SECTION_ID,
                                              "MW_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
        if (SYSTEMCONFIG_STATUS_OK != status)
        {
            EPGE_ERROR_DBG(("Can't Read MW_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
            break;
        }


        EPGE_DBG(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
        EPGE_DBG(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
        EPGE_DBG(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
        EPGE_DBG(("ipc_client_info.server_comp_name_index = %d \n", ipc_client_info.server_comp_name_index));

        ipc_client_info.version      = getpid() + 2013; /* Need to modify */
        ipc_client_info.req_handler  = ClientRequestHandler;
        ipc_client_info.event_handle = ClientEventHandler;

        f_client_handle = IPCClient_Create(&ipc_client_info);
        EPGE_DBG((" %s - %d Handle[0x%x]", __func__, __LINE__, f_client_handle));

        if (f_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
        {
            api_status = OK;
            EPGE_DBG(("APIMWStartUpClientCreate: IPCClient_Create: Initialized"));
        }
        else
        {
            EPGE_ERROR_DBG(("APIMWStartUpClientCreate: IPCClient_Create: Failed"));
        }
    }while(FALSE);

    if (cfg_file != SYSTEMCONFIG_HANDLE_INVALID)
    {
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }
    EPGE_DBG(("exit status:%d ",api_status));
    return api_status;
}

STATUS APPENGRPCCLIENT_Exit(void)
{
    STATUS status = ERROR;

    if (IPC_CLIENT_STATUS_OK == IPCClient_Term(f_client_handle))
    {
        status = OK;
    }

    return status;
}

STATUS APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE msg_type, IPCUtil_Message *msg)
{
    STATUS status = ERROR;

    if (msg)
    {
        if ((IPC_MSG_TYPE_SYNC == msg_type) && (f_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE))
        {
            status = IPCClient_SendSyncMsg(f_client_handle, msg);
        }
    }

    EPGE_DBG((" %s - %d status[%d]", __func__, __LINE__, status));

    return status;
}


IPC_Client_Version  APPENGRPCCLIENT_GetIPCClientVersion(void)
{
    EPGE_DBG((" %s - %d ipc_client_info.version[%d]", __func__, __LINE__, ipc_client_info.version));
    return ipc_client_info.version;
}

/******************* Static Functions *********************/
static SYSTEM_STATUS ClientRequestHandler(uint32_t req_id,
                                          uint8_t *pl,
                                          uint32_t pl_sz,
                                          IPCUtil_Message *msg)
{
    EPGE_DBG((" %s - %d req_id[%d]", __func__, __LINE__, req_id));

    APPENGRPC_FillReturnStatus(msg, ERROR);
    return SYSTEMUTIL_STATUS_OK;
}

/* Async call. Client should notify internally and handle it */
static SYSTEM_STATUS ClientEventHandler(uint32_t event_id, uint8_t *pl, uint32_t pl_sz)
{
    EPGE_DBG((" %s - %d event_id[%d]", __func__, __LINE__, event_id));

    switch(event_id)
    {
        case EPGE_RPC_FUNC_ID_NOTIFY_EVENT:
            APPLISTENER_HandleNotifyEvent(event_id, pl, pl_sz);
            break;
    }

    return SYSTEMUTIL_STATUS_OK;
}

