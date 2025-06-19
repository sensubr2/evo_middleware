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
*  File Name           : nsm_client.c
*  Author              : Abhay/Surendra
*  Originated          :
*
*  Description         :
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
#include "process.h"
#include "tms.h"
#include "nsm.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 Global static varaibles
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE f_nsm_ipc_client_handle = IPCUTIL_INVALID_CLIENT_HANDLE;
static uint32_t intf_version;
uint8_t f_nsm_logging_id;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS NSMIPCClientRequestHandler( uint32_t req_id, uint8_t *pl,
                        uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS NSMIPCClientEventHandler(uint32_t event_id, uint8_t *pl,
                        uint32_t pl_sz);
static STATUS NSMIPCClientSendSyncMsgToServer(IPCUtil_Message *msg);

/*****************************************************************************
 Function definition
 ****************************************************************************/
SYSTEM_STATUS NSM_CLIENT_IPCInit(void)
{
    IPC_CLIENT_INFO     ipc_client_info = {{0}};
    SYSTEM_STATUS       status          = 0;
    SYSTEMCONFIG_HANDLE cfg_file        = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            bufferlen       = MAX_IPC_NAME_LENGTH;;
    SYSTEM_STATUS       ret_status       = SYSTEM_STATUS_OK;

    NSM_DBG_FN_ENTRY("NSM_CLIENT_IPCInit");
    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if (SYSTEMCONFIG_STATUS_OK != status)
    {
        NSM_DBG_ERROR(("Can't Open %s process configuration file \n",PROCESS_CONFIG_FILE_NAME));
        ret_status = SYSTEM_STATUS_NOT_OK;
    }
    else
    {
        /* Process Name */
        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMUTIL_THR_GetProcessName( (char *)ipc_client_info.process_name, &bufferlen );
        if( status != SYSTEMUTIL_STATUS_OK )
        {
            NSM_DBG_ERROR(("Can't Get process Name from SYSTEMUTIL : Errno %d \n", status ));
            ret_status = SYSTEM_STATUS_NOT_OK;
        }
        else
        {
            bufferlen = MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file,
                    (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
                    (const char *)NSM_PROCESS_NAME_KEY_ID, &bufferlen,
                    (char *)ipc_client_info.server_process_name);
            if (SYSTEMCONFIG_STATUS_OK != status)
            {
                NSM_DBG_ERROR(("Can't Read NSM_PROCESS_NAME process name : Errno %d \n", status));
                ret_status = SYSTEM_STATUS_NOT_OK;
            }
            else
            {
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file,
                            (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
                            (const char *)NSM_PROCESS_INTF_KEY_ID, &bufferlen,
                            (char *)ipc_client_info.interface_name);
                if (SYSTEMCONFIG_STATUS_OK != status)
                {
                    NSM_DBG_ERROR(("Can't Read MW_SERVER_NS_INTERFACE interface name : Errno %d \n", status));
                    ret_status = SYSTEM_STATUS_NOT_OK;
                }
                else
                {
                    status = SYSTEMCONFIG_GetIntegerValue( cfg_file,
                        (const char *)NSM_PROCESS_CONFIG_SECTION_ID,
                        (const char *)NSM_PROCESS_SERVER_VERSION_KEY_ID, &intf_version );
                    if (SYSTEMCONFIG_STATUS_OK != status)
                    {
                        NSM_DBG_ERROR(("Can't Read NSM_PROCESS_INTF_VER_KEY_ID version : Errno %d \n", status));
                        ret_status = SYSTEM_STATUS_NOT_OK;
                    }
                    else
                    {
                      /* Read server index configured in process.cfg */
                       status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              NSM_PROCESS_CONFIG_SECTION_ID,
                                              "NSM_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
                        if (SYSTEMCONFIG_STATUS_OK != status)
                        {
                           NSM_DBG_ERROR(("Can't Read NSM_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
                           ret_status = SYSTEM_STATUS_NOT_OK;
                        }
                    }
                }
            }
        }

        if( ret_status == SYSTEM_STATUS_OK )
        {
            ipc_client_info.version      = getpid()+ intf_version;
            ipc_client_info.req_handler  = NSMIPCClientRequestHandler;
            ipc_client_info.event_handle = NSMIPCClientEventHandler;

            NSM_DBG_INFO(("ipc_client_info.process_name = %s", ipc_client_info.process_name));
            NSM_DBG_INFO(("ipc_client_info.server_process_name = %s", ipc_client_info.server_process_name));
            NSM_DBG_INFO(("ipc_client_info.interface_name = %s", ipc_client_info.interface_name));
            NSM_DBG_INFO(("ipc_client_info.version = 0x%x", ipc_client_info.version));
            NSM_DBG_INFO(("ipc_client_info.server_comp_name_index = %d", ipc_client_info.server_comp_name_index));

            f_nsm_ipc_client_handle = IPCClient_Create(&ipc_client_info);
            NSM_DBG_INFO(("NSM_CLIENT_IPCInit: Handle[0x%x]", f_nsm_ipc_client_handle));

            if (f_nsm_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
            {
                NSM_DBG_INFO(("NSM_CLIENT_IPCInit: IPCClient_Create: Initialized"));
            }
            else
            {
                ret_status = SYSTEM_STATUS_NOT_OK;
                NSM_DBG_ERROR(("NSM_CLIENT_IPCInit: IPCClient_Create: Failed"));
            }
        }
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }

    NSM_DBG_FN_EXIT("NSM_CLIENT_IPCInit");
    return ret_status;
}

SYSTEM_STATUS NSM_IPCCLIENTTerm(void)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;

    NSM_DBG_FN_ENTRY("NSM_IPCCLIENTTerm");
    if((f_nsm_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE) &&
    (IPC_CLIENT_STATUS_OK == IPCClient_Term(f_nsm_ipc_client_handle)))
    {
        status = SYSTEM_STATUS_OK;
    }
    f_nsm_ipc_client_handle = IPCUTIL_INVALID_CLIENT_HANDLE;

    NSM_DBG_FN_EXIT("NSM_IPCCLIENTTerm");
    return status;
}

SYSTEM_STATUS NSM_CreateXMPPAccount (XMPP_ACCOUNT_INFO *account_info, TMS_CLIENT_DEVICE_TYPE device_type)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint32_t msg_in_len     = 0u;
    uint32_t str_len        = 0u;
    uint32_t msg_out_len    = 4u;
    IPCUtil_Message msg     = {0};

    NSM_DBG_FN_ENTRY("NSM_CreateXMPPAccount");
    if(account_info!= NULL)
    {
        NSM_DBG_INFO(("NSM_CreateXMPPAccount::jabber_id[%s],password[%s]",account_info->jabber_id, account_info->password));
        APIStrLen(account_info->jabber_id, &str_len);
        NSM_DBG_INFO(("NSM_CreateXMPPAccount::jabber_id length[%d]",str_len));
        msg_in_len += str_len;

        APIStrLen(account_info->password, &str_len);
        NSM_DBG_INFO(("NSM_CreateXMPPAccount::password length[%d]",str_len));
        msg_in_len += str_len;

        msg_in_len += sizeof(TMS_CLIENT_DEVICE_TYPE); /* for Device type*/

        NSM_DBG_INFO(("NSM_CreateXMPPAccount::msg_in_len[%d]",msg_in_len));
        status = IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        if(status == MEMMAN_API_STATUS_OK)
        {
            status = IPCUtil_SerializeString(&msg, account_info->jabber_id);
            status |= IPCUtil_SerializeString(&msg, account_info->password);
            status |= IPCUtil_SerializeUint32(&msg, device_type);

            if(status == SERIALIZE_OK)
            {
               *(msg.msg_id) = NSM_IPC_FUNC_ID_CREATE_ACCOUNT;
               status = NSMIPCClientSendSyncMsgToServer(&msg);
            }
            else
            {
               NSM_DBG_ERROR(("NSM_CreateXMPPAccount:IPCUtil_SerializeString: failed ::status[%d]",status));
               status    = SYSTEM_STATUS_NOT_OK;
            }
        }
    }
    NSM_DBG_INFO(("NSM_CreateXMPPAccount:status[%d]",status));
    NSM_DBG_FN_EXIT("NSM_CreateXMPPAccount");
    return status;
}


SYSTEM_STATUS NSM_DeleteXMPPAccount (XMPP_ACCOUNT_INFO *account_info)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint32_t msg_in_len     = 0u;
    uint32_t str_len        = 0u;
    uint32_t msg_out_len    = 0u;
    IPCUtil_Message msg     = {0};

    NSM_DBG_FN_ENTRY("NSM_DeleteXMPPAccount");
    if(account_info!= NULL)
    {
        NSM_DBG_INFO(("NSM_DeleteXMPPAccount::jabber_id[%s]",account_info->jabber_id));
        APIStrLen(account_info->jabber_id, &str_len);
        NSM_DBG_INFO(("NSM_DeleteXMPPAccount::jabber_id length[%d]",str_len));
        msg_in_len += str_len;

        NSM_DBG_INFO(("NSM_DeleteXMPPAccount::msg_in_len[%d]",msg_in_len));
        status = IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        if(status == MEMMAN_API_STATUS_OK)
        {
            status = IPCUtil_SerializeString(&msg, account_info->jabber_id);

            if(status == SERIALIZE_OK)
            {
               *(msg.msg_id) = NSM_IPC_FUNC_ID_DELETE_ACCOUNT;
               status = NSMIPCClientSendSyncMsgToServer(&msg);
            }
            else
            {
               NSM_DBG_ERROR(("NSM_DeleteXMPPAccount:IPCUtil_SerializeString: failed ::status[%d]",status));
               status    = SYSTEM_STATUS_NOT_OK;
            }
        }
    }
    NSM_DBG_INFO(("NSM_DeleteXMPPAccount:status[%d]",status));
    NSM_DBG_FN_EXIT("NSM_DeleteXMPPAccount");
    return status;
}

SYSTEM_STATUS NSM_UpdateXMPPDomainInfo(uint8_t *ip_str)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    uint32_t msg_in_len     = 0u;
    uint32_t str_len        = 0u;
    uint32_t msg_out_len    = 0u;
    IPCUtil_Message msg     = {0};

    NSM_DBG_FN_ENTRY("NSM_UpdateXMPPDomainInfo");
    if(ip_str!= NULL)
    {
        NSM_DBG_INFO(("NSM_UpdateXMPPDomainInfo IP [%s]",ip_str));
        APIStrLen(ip_str, &str_len);
        NSM_DBG_INFO(("NSM_UpdateXMPPDomainInfo::ip_str length[%d]",str_len));
        msg_in_len += str_len;

        NSM_DBG_INFO(("NSM_UpdateXMPPDomainInfo::msg_in_len[%d]",msg_in_len));
        status = IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        if(status == MEMMAN_API_STATUS_OK)
        {
            status = IPCUtil_SerializeString(&msg, ip_str);

            if(status == SERIALIZE_OK)
            {
               *(msg.msg_id) = NSM_IPC_FUNC_ID_UPDATE_DOMAIN_INFO;
               status = NSMIPCClientSendSyncMsgToServer(&msg);
            }
            else
            {
               NSM_DBG_ERROR(("NSM_UpdateXMPPDomainInfo:IPCUtil_SerializeString: failed ::status[%d]",status));
               status    = SYSTEM_STATUS_NOT_OK;
            }
        }
    }
    NSM_DBG_INFO(("NSM_UpdateXMPPDomainInfo:status[%d]",status));
    NSM_DBG_FN_EXIT("NSM_UpdateXMPPDomainInfo");
    return status;
}


static SYSTEM_STATUS NSMIPCClientRequestHandler( uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg)
{
    NSM_DBG_FN_ENTRY("NSMIPCClientRequestHandler");
    NSM_DBG_FN_EXIT("NSMIPCClientRequestHandler");
    return SYSTEM_STATUS_OK;
}

static SYSTEM_STATUS NSMIPCClientEventHandler(uint32_t event_id, uint8_t *pl,
                            uint32_t pl_sz)
{
    NSM_DBG_FN_ENTRY("NSMIPCClientEventHandler");
    NSM_DBG_FN_EXIT("NSMIPCClientEventHandler");
    return SYSTEM_STATUS_OK;
}

static STATUS NSMIPCClientSendSyncMsgToServer(IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS ret_ipc_status = IPC_CLIENT_STATUS_ERROR;

    NSM_DBG_FN_ENTRY("NSMIPCClientSendSyncMsgToServer");
    if ((msg != NULL) && (f_nsm_ipc_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE))
    {
        ret_ipc_status = IPCClient_SendSyncMsg(f_nsm_ipc_client_handle, msg);
        if(ret_ipc_status != -1 && ret_ipc_status == NSM_STATUS_OK)
        {
          status = SYSTEM_STATUS_OK;
        }
        NSM_DBG_ERROR(("NSMIPCClientSendSyncMsgToServer: IPCClient_SendSyncMsg 0x%x",ret_ipc_status));
    }
    else
    {
        NSM_DBG_ERROR(("NSMIPCClientSendSyncMsgToServer: failed"));
    }
    NSM_DBG_FN_EXIT("NSMIPCClientSendSyncMsgToServer");
    return status;
}
