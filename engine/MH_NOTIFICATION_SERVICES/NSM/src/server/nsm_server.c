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
*  Project Name        : Cisco NSM(Notification server Manager)
*  Task/Module Name    : NSM Component
*  File Name           : nsm_server.c
*  Author              : Abhay/Surendra
*  Originated          :
*
*  Description         :
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:Surendra/Abhay     $$Date:   aug 03 2015 $
*
******************************************************************************/


/*****************************************************************************
 Includes
 ****************************************************************************/
#include "type.h"
#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "process.h"
#include "tms.h"
#include "nsm.h"
#include "nsm_xmpp_server.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
typedef SYSTEM_STATUS (*NSMIPC_ClientFunc)(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg);

/*****************************************************************************
 Global statci varaibles
 ****************************************************************************/
uint8_t f_nsm_logging_id;


/*****************************************************************************
 Structure and Enums
 ****************************************************************************/
typedef struct
{
    IPCUTIL_SERVER_HANDLE       ipc_srv_handle;
    IPC_CONNECTED_CLIENT        *ipc_conn_client_handle;
} NSM_PROCESS_INFO;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS NSMIPCServerRequestHandler(uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS NSMIPCServerEventListener(uint32_t event_id, uint8_t *message,
                            uint32_t messageLen);
static SYSTEM_STATUS NSMIPCServerControlListener( IPC_SERVER_ControlEvent event,
    IPC_CONNECTED_CLIENT *client_hndl);
static SYSTEM_STATUS NSMFillReturnStatus(IPCUtil_Message *msg,
                                         STATUS api_status);
static SYSTEM_STATUS NSM_CreateXMPPAccount_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg);
static SYSTEM_STATUS NSM_DeleteXMPPAccount_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg);
static SYSTEM_STATUS NSM_UpdateXMPPDomainInfo_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg);

/*****************************************************************************
 Global static variables
 ****************************************************************************/
static NSM_PROCESS_INFO f_nsm_proc_info;
static NSMIPC_ClientFunc f_nsm_func_map[] =
{
    NSM_CreateXMPPAccount_Stub,                     /* NSM_IPC_FUNC_ID_CREATE_ACCOUNT */
    NSM_DeleteXMPPAccount_Stub,                     /* NSM_IPC_FUNC_ID_DELETE_ACCOUNT */
    NSM_UpdateXMPPDomainInfo_Stub,                  /* NSM_IPC_FUNC_ID_UPDATE_DOMAIN_INFO */
    NULL                                            /* NSM_IPC_FUNC_ID_END */
};

/*****************************************************************************
 Function Defintion
 ****************************************************************************/
SYSTEM_STATUS NSM_SERVER_IPCInit(void)
{
    IPC_SERVER_INFO     ipc_svr_info = {{0},{0},0,0};
    IPC_INTERFACE_INFO  ipc_intf_info= {0};
    uint8_t             intf_name[MAX_IPC_NAME_LENGTH];
    SYSTEMCONFIG_HANDLE cfg_file;
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS       sys_status = SYSTEMUTIL_STATUS_FAILED;
    uint32_t            bufferlen = 0;
    SYSTEM_STATUS       ret_status = SYSTEM_STATUS_NOT_OK;

    NSM_DBG_FN_ENTRY("NSM_SERVER_IPCInit");

    memset(&f_nsm_proc_info, 0, sizeof(NSM_PROCESS_INFO));
    sys_status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != sys_status)
    {
        NSM_DBG_ERROR(("Can't Open %s process configuration file ", PROCESS_CONFIG_FILE_NAME));
        return SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        bufferlen = MAX_IPC_NAME_LENGTH;
        sys_status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
            (const char *)NSM_PROCESS_NAME_KEY_ID, &bufferlen, (char *)ipc_svr_info.process_name);
        if( SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            NSM_DBG_ERROR(("Can't Read NSM_PROCESS_NAME_KEY_ID "));
            ret_status  = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            bufferlen = MAX_IPC_NAME_LENGTH;
            sys_status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
                (const char *)NSM_PROCESS_COMP_NAME_KEY_ID, &bufferlen, (char *)ipc_svr_info.comp_name);

            sys_status |= SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                       NSM_PROCESS_CONFIG_SECTION_ID,
                                       "NSM_SERVER_COMP_NAME_INDEX",
                                       &ipc_svr_info.server_comp_name_index);
            NSM_DBG_INFO(("MWIPCServerInit: server_comp_name_index:0x%x ",ipc_svr_info.server_comp_name_index));

            sys_status |= SYSTEMCONFIG_GetIntegerValue( cfg_file,(const char *)NSM_PROCESS_CONFIG_SECTION_ID,
                (const char *)NSM_PROCESS_SERVER_VERSION_KEY_ID, &ipc_svr_info.version);
            if( SYSTEMCONFIG_STATUS_OK != sys_status)
            {
                NSM_DBG_ERROR(("Failure in reading cfg values for NSM process !!!"));
                ret_status  = SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                ipc_svr_info.listener = NSMIPCServerControlListener;
                ret_status = SYSTEM_STATUS_OK;
            }
        }
    }

    if(ret_status == SYSTEM_STATUS_OK)
    {
        NSM_DBG_INFO(("NSM_SERVER_IPCInit::process_name[%s]",ipc_svr_info.process_name));
        NSM_DBG_INFO(("NSM_SERVER_IPCInit::comp_name[%s]",ipc_svr_info.comp_name));
        NSM_DBG_INFO(("NSM_SERVER_IPCInit::version[%d]",ipc_svr_info.version));

        status = IPCServer_Init(&ipc_svr_info, &f_nsm_proc_info.ipc_srv_handle);
        NSM_DBG_INFO(("NSM_SERVER_IPCInit::IPCServer_Init::status[%0x],IPC_SERVER_STATUS_OK[%0x]",status,IPC_SERVER_STATUS_OK));

        if(status == IPC_SERVER_STATUS_OK)
        {
            bufferlen = MAX_IPC_NAME_LENGTH;
            sys_status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
                (const char *)NSM_PROCESS_INTF_KEY_ID, &bufferlen, (char *)intf_name);
            if( SYSTEMCONFIG_STATUS_OK != sys_status)
            {
                NSM_DBG_ERROR(("Can't Read NSM_PROCESS_INTF_KEY_ID name"));
                ret_status  = SYSTEM_STATUS_NOT_OK;
            }

            NSM_DBG_INFO(("NSM_SERVER_IPCInit::intf_name[%s]",intf_name));
            ipc_intf_info.name = intf_name;
            ipc_intf_info.req_handler = NSMIPCServerRequestHandler;
            ipc_intf_info.event_handle = NSMIPCServerEventListener;

            sys_status = IPCServer_RegisterInterface(f_nsm_proc_info.ipc_srv_handle,&ipc_intf_info);
            if(sys_status == IPC_SERVER_STATUS_OK)
            {
                ret_status = SYSTEM_STATUS_OK;
            }
            else
            {
                NSM_DBG_ERROR(("NSM_SERVER_IPCInit::IPCServer_RegisterInterface::failed"));
                ret_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            NSM_DBG_ERROR(("NSM_SERVER_IPCInit::NSM_SERVER_IPCInit::failed"));
            ret_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    NSM_DBG_INFO(("NSM_SERVER_IPCInit::return ::ret_status[%d]",ret_status));
    NSM_DBG_FN_EXIT("NSM_SERVER_IPCInit");
    return ret_status;
}

/************************ Functions definition for NSM Server ******************************/
static SYSTEM_STATUS NSM_CreateXMPPAccount_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg)
{
    SYSTEM_STATUS ret_status        = IPCUTIL_STATUS_ERROR;
    NSM_STATUS api_status           = NSM_STATUS_ERROR;
    XMPP_ACCOUNT_INFO account_info  = {{0}, {0}};
    uint32_t device_type            = 0;

    NSM_DBG_FN_ENTRY("NSM_CreateXMPPAccount_Stub");

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, account_info.jabber_id);
    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, account_info.password);
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &device_type);

    NSM_DBG_INFO(("NSM_CreateXMPPAccount_Stub::jabber_id[%s],password[%s], device_type[%d]", account_info.jabber_id,account_info.password,device_type));
    api_status = NSM_XMPP_SERVER_CreateXMPPAccount(&account_info,device_type);
    NSM_DBG_INFO(("NSM_CreateXMPPAccount_Stub::NSM_XMPP_SERVER_CreateXMPPAccount::api_status[%d]",api_status));

    ret_status = NSMFillReturnStatus(msg, api_status);

    NSM_DBG_INFO(("NSM_CreateXMPPAccount_Stub::return ::ret_status[%d]",ret_status));
    NSM_DBG_FN_EXIT("NSM_CreateXMPPAccount_Stub");
    return ret_status;
}


static SYSTEM_STATUS NSM_DeleteXMPPAccount_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg)
{
    SYSTEM_STATUS ret_status        = IPCUTIL_STATUS_ERROR;
    NSM_STATUS api_status           = NSM_STATUS_ERROR;
    XMPP_ACCOUNT_INFO account_info  = {{0}, {0}};

    NSM_DBG_FN_ENTRY("NSM_DeleteXMPPAccount_Stub");

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, account_info.jabber_id);

    NSM_DBG_INFO(("NSM_DeleteXMPPAccount_Stub::jabber_id[%s]", account_info.jabber_id));
    api_status = NSM_XMPP_SERVER_DeleteXMPPAccount(&account_info);
    NSM_DBG_INFO(("NSM_DeleteXMPPAccount_Stub::NSM_XMPP_SERVER_CreateXMPPAccount::api_status[%d]",api_status));

    ret_status = NSMFillReturnStatus(msg, api_status);

    NSM_DBG_INFO(("NSM_DeleteXMPPAccount_Stub::return ::ret_status[%d]",ret_status));
    NSM_DBG_FN_EXIT("NSM_DeleteXMPPAccount_Stub");
    return ret_status;
}

static SYSTEM_STATUS NSM_UpdateXMPPDomainInfo_Stub(uint32_t msg_id,
                                         uint8_t *pl,
                                         uint32_t pl_sz,
                                         IPCUtil_Message *msg)
{
    SYSTEM_STATUS ret_status              = IPCUTIL_STATUS_ERROR;
    NSM_STATUS api_status                 = NSM_STATUS_ERROR;
    uint8_t ip_str[MAX_IPC_NAME_LENGTH]   = {0};

    NSM_DBG_FN_ENTRY("NSM_UpdateXMPPDomain_Stub");

    pl = (uint8_t *)IPCUtil_DeSerializeString(pl, ip_str);

    NSM_DBG_INFO(("NSM_UpdateXMPPDomain_Stub::IP[%s]", ip_str));
    api_status = NSM_XMPP_SERVER_UpdateDomainInfo(ip_str);
    NSM_DBG_INFO(("NSM_UpdateXMPPDomain_Stub::NSM_XMPP_SERVER_CreateXMPPAccount::api_status[%d]",api_status));

    ret_status = NSMFillReturnStatus(msg, api_status);

    NSM_DBG_INFO(("NSM_UpdateXMPPDomain_Stub::return ::ret_status[%d]",ret_status));
    NSM_DBG_FN_EXIT("NSM_UpdateXMPPDomain_Stub");
    return ret_status;
}


/************************************** Static functions ************************************/

static SYSTEM_STATUS NSMIPCServerControlListener( IPC_SERVER_ControlEvent event,
    IPC_CONNECTED_CLIENT *client_hndl)
{
    NSM_DBG_FN_ENTRY("NSMIPCServerControlListener");

    switch (event)
    {
    case IPC_SERVER_ControlEventUNDEF:
        NSM_DBG_INFO(("NSMIPCServerControlListener: IPC_SERVER_ControlEventUNDEF"));
        break;
    case IPC_SERVER_ControlEventConnectionCreated:
        NSM_DBG_INFO(("NSMIPCServerControlListener: IPC_SERVER_ControlEventConnectionCreated"));

        if(f_nsm_proc_info.ipc_conn_client_handle == NULL)
        {
            f_nsm_proc_info.ipc_conn_client_handle = client_hndl;
            NSM_DBG_INFO(("NSMIPCServerControlListener: client created"));
        }else
        {
            NSM_DBG_ERROR(("NSMIPCServerControlListener::Can't add as already one client is added"));
        }
        break;
    case IPC_SERVER_ControlEventConnectionDestroyed:
        NSM_DBG_INFO(("NSMIPCServerControlListener: IPC_SERVER_ControlEventConnectionDestroyed"));

        if(f_nsm_proc_info.ipc_conn_client_handle == client_hndl)
        {
            f_nsm_proc_info.ipc_conn_client_handle = NULL;
            NSM_DBG_INFO(("NSMIPCServerControlListener: client destroyed"));
        }else
        {
            NSM_DBG_ERROR(("NSMIPCServerControlListener::Can't remove as client is not added at all"));
        }
        break;
    default:
        NSM_DBG_INFO(("NSMIPCServerControlListener: default"));
        break;
    }
    NSM_DBG_FN_EXIT("NSMIPCServerControlListener");
    return SYSTEM_STATUS_OK;
}

static SYSTEM_STATUS NSMIPCServerRequestHandler(uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg)
{
   NSM_DBG_FN_ENTRY("NSMIPCServerRequestHandler");
   if ((req_id < NSM_IPC_FUNC_ID_END) && f_nsm_func_map[req_id])
   {
       /* Return should not be catched. Failed case will be hanged */
       f_nsm_func_map[req_id](req_id, pl, pl_sz, msg);
   }
   else
   {
       NSMFillReturnStatus(msg, ERROR);
   }
   NSM_DBG_FN_EXIT("NSMIPCServerRequestHandler");
   return SYSTEMUTIL_STATUS_OK;
}

static SYSTEM_STATUS NSMIPCServerEventListener(uint32_t event_id, uint8_t *message,
                            uint32_t messageLen)
{
    NSM_DBG_FN_ENTRY("NSMIPCServerEventListener");
    NSM_DBG_FN_EXIT("NSMIPCServerEventListener");
    return SYSTEM_STATUS_OK;
}

static SYSTEM_STATUS NSMFillReturnStatus(IPCUtil_Message *msg, STATUS api_status)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;

    NSM_DBG_FN_ENTRY("NSMFillReturnStatus");
    status = IPCUtil_AllocateMessage(msg, IPCUtil_SizeofUint32(), 0);
    if(status == MEMMAN_API_STATUS_OK)
    {
        status = IPCUtil_SerializeUint32(msg, api_status);
    }
    NSM_DBG_INFO(("NSMFillReturnStatus::api_status[%0x],status[%0x]",api_status,status));
    NSM_DBG_FN_EXIT("NSMFillReturnStatus");
    return status;
}
