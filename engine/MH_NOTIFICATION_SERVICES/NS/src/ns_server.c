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
*  Project Name        :  NDS Notification Service
*  Task/Module Name    :
*  File Name           :  NS_Stub.c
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
*  $Revision:   1.0  $$Author:     $$Date:   Nov 27 2013 16:26:10  $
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

#include "tms_msg_target_ids.h"
#include "ns.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED      5
#define NS_MSGBOX_MAX_CLIENTS                       (128)
#define NS_INVALID_SLOT                             0xFFFFFFFF

/**Enable following macro
 * ENABLE_NS_LOGS_WITHOUT_DIAG to enable debugs in NS with printf
 */
#ifdef ENABLE_NS_LOGS_WITHOUT_DIAG
#undef DIAG_LOG_FN_ENTRY
#undef DIAG_LOG_FN_EXIT
#undef DIAG_LOG_INFO
#undef DIAG_LOG_MIL
#undef DIAG_LOG_WARN
#undef DIAG_LOG_ERROR
#undef DIAG_LOG_FATAL
#undef DIAG_LOG_PARAMS
#define DIAG_LOG_FN_ENTRY(DIAG_ID)  printf("[ENTRY]F:%s L:%ld\n", __FUNCTION__, __LINE__)
#define DIAG_LOG_FN_EXIT(DIAG_ID, STATUS)   printf("[EXIT]F:%s L:%ld exited with status = 0x%X\n", __FUNCTION__, __LINE__, STATUS)
#define DIAG_LOG_INFO(DIAG_ID, MSG) printf("[INFO]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_MIL(DIAG_ID, MSG) printf("[MIL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_WARN(DIAG_ID, MSG) printf("[WARN]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_ERROR(DIAG_ID, MSG) printf("[ERROR]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_FATAL(DIAG_ID, MSG) printf("[FATAL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_PARAMS(DIAG_ID, MSG) printf("[PARAMS]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#endif

#define NS_DBG_DECLARE(x)   DIAG_DECLARE_FUNCTION(x)                               /**<  Macro for diagnostics declaration */
#define NS_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(f_ns_logging_id,x);} while (0)   /**<  Macro for Param logging */
#define NS_DBG_INFO(x)      do {DIAG_LOG_INFO(f_ns_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define NS_DBG_WARN(x)      do {DIAG_LOG_WARN(f_ns_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define NS_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_ns_logging_id,x);} while (0)    /**<  Macro for error logging */
#define NS_DBG_FATAL(x)     do {DIAG_LOG_FATAL(f_ns_logging_id,x);} while (0)    /**<  Macro for fatal error logging */
#define NS_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(f_ns_logging_id) /**< Macro for function entry logging */
#define NS_DBG_RETURN(x)    do {DIAG_LOG_RETURN(f_ns_logging_id,x);} while (0)   /**<  Macro for return value logging */
#define NS_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(f_ns_logging_id,x);} while (0)  /**< Macro for function exit logging */
#define NS_DBG_RESULTS(x)   do {DIAG_LOG_INFO(f_ns_logging_id,x);} while (0)     /**<  Macro for Info logging */


/*****************************************************************************
 Structure and Enums
 ****************************************************************************/
typedef struct
{
    IPC_CONNECTED_CLIENT        *conn_handle;
    NS_MSG_EVENT_LISTENER_CB    cb;
    uint32_t                    prv_data;
    NS_MSG_EVENT_LISTENER_H     listener_h;
}NS_IPC_SERVER_CLIENT_INFO;

typedef struct
{
    IPC_CONNECTED_CLIENT        *conn_handle[MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED];
    NS_IPC_SERVER_CLIENT_INFO    client_info[NS_MSGBOX_MAX_CLIENTS];
}NS_IPC_CLIENT_LIST;


extern uint8_t f_ns_logging_id;

/*****************************************************************************
 Global static variables
 ****************************************************************************/
static NS_IPC_CLIENT_LIST *this;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static STATUS NSIPCServerControlListener(IPC_CLIENT_STATUS msg,
                            IPC_CONNECTED_CLIENT *client_info);
static SYSTEM_STATUS NSIPCServerRequestHandler(uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS NSIPCServerInterfaceListener(uint32_t event_id, uint8_t *message,
                            uint32_t messageLen);
static void NSIPCServerRegsiterEventListener( const uint8_t *ipc_msg_buff_p,
                                  IPCUtil_Message *ipc_out_msg_buf, int  connhndl_Index );
static void NSIPCServerUnRegsiterEventListener( const uint8_t *ipc_msg_buff_p,
                                  IPCUtil_Message *ipc_out_msg_buf, int  connhndl_Index );
static void NSIPCServerEventListenerCB(uint8_t  *event_payload, uint32_t  payload_size, uint32_t  prv_data );
static bool NSIPCServerClientGetEmptySlot(int *pIndex);
static bool NSIPCServerClientGetSlot(NS_MSG_EVENT_LISTENER_H listener_h,int *pIndex);
static uint32_t NSIPCGetFreeClientHandleSlot(void);
static uint32_t NSIPCGetClientHandleSlot(uint32_t version);
static void NSIPCFreeClientHandleSlot(IPC_CONNECTED_CLIENT *client_hndl);

/*****************************************************************************
 Function Defintion
 ****************************************************************************/
SYSTEM_STATUS NS_IPCInit(void)
{
    MW_INTERFACE_INFO   intf_info = { 0 };
    SYSTEMCONFIG_HANDLE cfg_file;
    STATUS              status = ERROR;
    SYSTEM_STATUS       sys_status = SYSTEMUTIL_STATUS_FAILED;
    uint32_t            bufferlen = 0;
    SYSTEM_STATUS       retStatus = NS_STATUS_OK;
    static NS_IPC_CLIENT_LIST   ipc_server; /*The TMC IPC server object*/

    NS_DBG_FN_ENTRY("NS_IPCInit");

    this = (NS_IPC_CLIENT_LIST *) &ipc_server;
    memset( this, 0, sizeof(NS_IPC_CLIENT_LIST));

    sys_status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != sys_status)
    {
        NS_DBG_ERROR(("Can't Open %s process configuration file ",
            PROCESS_CONFIG_FILE_NAME));
        retStatus  = NS_STATUS_FAILURE;
    }
    else
    {
        bufferlen = MAX_IPC_NAME_LENGTH;

        sys_status = SYSTEMCONFIG_GetStringValue( cfg_file, (const char *)MW_PROCESS_CONFIG_SECTION_ID,
            (const char *)MW_PROCESS_NS_INTF_KEY_ID, &bufferlen, (char *)intf_info.intf_name );
        if( SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            NS_DBG_ERROR(("Can't Read MW_SERVER_NS_INTERFACE name"));
            retStatus  = NS_STATUS_FAILURE;
        }
        else
        {
            intf_info.client_handler    = NSIPCServerControlListener;
            intf_info.req_handler       = NSIPCServerRequestHandler;
            intf_info.event_listener    = NSIPCServerInterfaceListener;

            status = APIRegisterInterfaceWithIPCServer(&intf_info);
            if(status != OK)
            {
                NS_DBG_ERROR(("NS Interface register getting failed"));
                retStatus  = NS_STATUS_FAILURE;
            }
            else
            {
                NS_DBG_INFO(("NS Interface register SUCCESS"));
                retStatus = NS_STATUS_OK;
            }
        }
    }

    return retStatus;
}

static STATUS NSIPCServerControlListener(IPC_CLIENT_STATUS msg,
                            IPC_CONNECTED_CLIENT *client_hndl)
{
    STATUS ret_status = OK;
    SYSTEM_STATUS status;
    uint32_t    Index;

    NS_DBG_FN_ENTRY("NSIPCServerControlListener");

    switch(msg)
    {
        case IPC_CLIENT_CREATED:
        {
            Index = NSIPCGetFreeClientHandleSlot( );

            if(Index != NS_INVALID_SLOT )
                this->conn_handle[Index] = client_hndl;
        }
        break;

        case IPC_CLIENT_DESTROYED:
        {
            NSIPCFreeClientHandleSlot(client_hndl);
        }
        break;
    }

    return ret_status;
}

static SYSTEM_STATUS NSIPCServerRequestHandler(uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t function_call;
    SYSTEM_STATUS   retStatus = OK;
    const uint8_t *ipc_msg_buff_p;
    IPCUtil_Message *ipc_out_msg_buff_p;
    int              connhndl_Index;
    uint32_t         client_version;

    NS_DBG_FN_ENTRY("NSIPCServerRequestHandler");

    switch(req_id)
    {
        case NS_IPC_MSG_IF_ID:
        {
            ipc_msg_buff_p = (const uint8_t *)pl;
            ipc_out_msg_buff_p = msg;

            /* Parse the message, get client version and caller ID */
            ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &client_version);
            NS_DBG_INFO(("Client Version:%d ", client_version));

            /* Get connection handle by version */
            connhndl_Index = NSIPCGetClientHandleSlot(client_version);
            ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &function_call);

            switch(function_call)
            {
                case NS_IPC_GET_PROCEDURE_IN_ID(APINSRegsiterEventListener):
                    NSIPCServerRegsiterEventListener(ipc_msg_buff_p, ipc_out_msg_buff_p,
                                                    connhndl_Index );
                break;

                case NS_IPC_GET_PROCEDURE_IN_ID(APINSUnRegsiterEventListener):
                    NSIPCServerUnRegsiterEventListener(ipc_msg_buff_p, ipc_out_msg_buff_p,
                                                    connhndl_Index );
                break;

                default:
                    NS_DBG_ERROR(("NS_IPC_MSG_IF_ID: Unsupported function call"));
                    retStatus = ERROR;
                break;

            }
        }
        break;

        default:
        {
            NS_DBG_ERROR(("NSIPCServerRequestHandler: Unsupported "));
        }
    }
    /* For fixing Warning Type - [[-Wreturn-type]] */
     #ifdef  ENABLE_LP64_SUPPORT
        return retStatus;
     #else
        return;
	#endif /* ENABLE_LP64_SUPPORT */
}

static SYSTEM_STATUS NSIPCServerInterfaceListener(uint32_t event_id, uint8_t *message,
                            uint32_t messageLen)
{
    /* For fixing Warning Type - [[-Wpointer-sign]] */
    #ifdef  ENABLE_LP64_SUPPORT
    SYSTEM_STATUS       sys_status = SYSTEMUTIL_STATUS_OK;
    return sys_status;
    #endif /* ENABLE_LP64_SUPPORT */
}

static void NSIPCServerRegsiterEventListener( const uint8_t *ipc_msg_buff_p,
                                  IPCUtil_Message *ipc_out_msg_buf, int  connhndl_Index )
{
    NS_STATUS                   retStatus = NS_STATUS_FAILURE;
    uint32_t                    target_id;
    uint32_t                    prv_data;
    NS_MSG_EVENT_LISTENER_H     listener_h = 0;
    uint32_t                    value = 0u;
    uint32_t                    ipc_msg_out_size = 0u;
    int                         Index;
    NS_MSG_EVENT_LISTENER_CB    cb;

    NS_DBG_FN_ENTRY("NSIPCServerRegsiterEventListener");

    /* Get the connection handle */
    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &target_id);
    NS_DBG_INFO(("Function ID:%d ", target_id));

    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &value);
    cb = (NS_MSG_EVENT_LISTENER_CB)value;

    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &prv_data);
    NS_DBG_INFO(("Private data : 0x%X ", prv_data));


    if(connhndl_Index != NS_INVALID_SLOT )
    {
        if(NSIPCServerClientGetEmptySlot(&Index))
        {
            this->client_info[Index].cb = cb;
            this->client_info[Index].conn_handle = this->conn_handle[connhndl_Index];
            this->client_info[Index].prv_data = prv_data;

            retStatus = APINSRegsiterEventListener( target_id, NSIPCServerEventListenerCB,
                                                Index, &listener_h );

            if(retStatus != NS_STATUS_OK)
            {
                this->client_info[Index].cb = NS_MSG_EVENT_LISTENER_CB_NULL;
                this->client_info[Index].conn_handle = 0u;
                this->client_info[Index].prv_data = 0u;
                this->client_info[Index].listener_h = NS_MSG_EVENT_LISTENER_H_ILLEGAL;
            }
            else
            {
                this->client_info[Index].listener_h = listener_h;
            }
        }
    }

    /*Package the return message*/
    if(ipc_out_msg_buf)
    {
        ipc_msg_out_size = 0;
        ipc_msg_out_size += sizeof(uint32_t);/* IPC return value */
        ipc_msg_out_size += sizeof(uint32_t);/* local linstner handle */
        ipc_msg_out_size += sizeof(uint32_t);/* Server Return value */

        /*Pack the out values*/
        IPCUtil_AllocateMessage(ipc_out_msg_buf, ipc_msg_out_size, 0);
        *(ipc_out_msg_buf->msg_id) = NS_IPC_MSG_IF_ID;\
        IPCUtil_SerializeUint32(ipc_out_msg_buf, 0);
        IPCUtil_SerializeUint32(ipc_out_msg_buf, listener_h);
        IPCUtil_SerializeUint32(ipc_out_msg_buf, retStatus);
    }

    return;
}

static void NSIPCServerUnRegsiterEventListener( const uint8_t *ipc_msg_buff_p,
                                  IPCUtil_Message *ipc_out_msg_buf, int  connhndl_Index )
{
    NS_MSG_EVENT_LISTENER_H     listener_h;
    NS_STATUS                   retStatus = NS_STATUS_FAILURE;
    int                         Index;
    uint32_t                    ipc_msg_out_size = 0u;

    NS_DBG_FN_ENTRY("NSIPCServerUnRegsiterEventListener");

    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &listener_h);

    /*Call to TMS interface.*/
    NS_DBG_INFO(("Unregister Listener :%d", listener_h));
    retStatus = APINSUnRegsiterEventListener(listener_h);

    if(NSIPCServerClientGetSlot(listener_h,&Index))
    {
        NS_DBG_INFO(("Free Client Info Index:%d", Index));

        this->client_info[Index].cb          = NS_MSG_EVENT_LISTENER_CB_NULL;
        this->client_info[Index].conn_handle = 0u;
        this->client_info[Index].prv_data    = 0u;
        this->client_info[Index].listener_h  = NS_MSG_EVENT_LISTENER_H_ILLEGAL;
    }

    if(ipc_out_msg_buf)
    {
        /*Package the retrun message*/
        ipc_msg_out_size = 0;
        ipc_msg_out_size += sizeof(uint32_t);/* IPC return value */
        ipc_msg_out_size += sizeof(uint32_t);/* Server Return value */

        /*Pack the out values*/
        IPCUtil_AllocateMessage(ipc_out_msg_buf, ipc_msg_out_size, 0);
        *(ipc_out_msg_buf->msg_id) = NS_IPC_MSG_IF_ID;
        IPCUtil_SerializeUint32(ipc_out_msg_buf, 0);
        IPCUtil_SerializeUint32(ipc_out_msg_buf, retStatus);
    }

    return;
}


static void NSIPCServerEventListenerCB(uint8_t  *event_payload, uint32_t  payload_size, uint32_t  prv_data )
{
    IPCUtil_Message ipc_msg_buff;
    SYSTEM_STATUS   status;
    uint16_t        msg_len = 0;
    uint16_t        out_len = 0;
    NS_EVENT_NOTIFY_PAYLOAD *notify_payload = (NS_EVENT_NOTIFY_PAYLOAD *)event_payload;

    NS_DBG_FN_ENTRY("NSIPCServerEventListenerCB");

    msg_len += sizeof(uint32_t); /*procedure ID */
    msg_len += sizeof(uint32_t); /*functionID*/
    #ifdef  ENABLE_LP64_SUPPORT
    msg_len += sizeof(uintptr_t); /*cb*/
    #else
    msg_len += sizeof(uint32_t); /*cb*/
    #endif /* ENABLE_LP64_SUPPORT */
    msg_len += sizeof(uint32_t); /*payload_size*/
    msg_len += notify_payload->buffer_size;      /*payload*/
    msg_len += sizeof(uint32_t); /*priv data*/

    NS_DBG_INFO(("Received Target ID :%d, prv_data :0x%X", notify_payload->function_id, prv_data));
    NS_DBG_INFO(("this->client_info[prv_data].conn_handle :0x%X", this->client_info[prv_data].conn_handle));

    status = IPCUtil_AllocateMessage(&ipc_msg_buff, msg_len, out_len);
    if ( status == MEMMAN_API_STATUS_OK )
    {
        *ipc_msg_buff.msg_id = NS_IPC_MSG_IF_ID;

        IPCUtil_SerializeUint32(&ipc_msg_buff, (NS_IPC_GET_PROCEDURE_OUT_ID(NS_MSG_EVENT_LISTENER_CB)));
        IPCUtil_SerializeUint32(&ipc_msg_buff, notify_payload->function_id );
        #ifdef  ENABLE_LP64_SUPPORT
        IPCUtil_SerializeUintptr_t(&ipc_msg_buff, (uintptr_t)this->client_info[prv_data].cb);
        #else
        IPCUtil_SerializeUint32(&ipc_msg_buff, (uint32_t)this->client_info[prv_data].cb);
        #endif /* ENABLE_LP64_SUPPORT */
        IPCUtil_SerializeUint32(&ipc_msg_buff, notify_payload->buffer_size);
        IPCUtil_SerializeData(&ipc_msg_buff, notify_payload->buffer, notify_payload->buffer_size);
        IPCUtil_SerializeUint32(&ipc_msg_buff, this->client_info[prv_data].prv_data);

        APISendMsgToClient( this->client_info[prv_data].conn_handle, &ipc_msg_buff, IPC_MSG_TYPE_ASYNC);
        IPCUtil_FreeMessage(&ipc_msg_buff);
    }
    else
    {
        NS_DBG_ERROR(("NSIPCServerEventListenerCB message posting failed"));
    }

    return;
}


static bool NSIPCServerClientGetEmptySlot(int *pIndex)
{
    int i;

    for(i=0;i<NS_MSGBOX_MAX_CLIENTS;i++)
    {
        if(this->client_info[i].cb == NS_MSG_EVENT_LISTENER_CB_NULL)
        {
            *pIndex = i;
            return true;
        }
    }

    return false;
}

static bool NSIPCServerClientGetSlot(NS_MSG_EVENT_LISTENER_H listener_h,int *pIndex)
{
    int i;

    for(i=0;i<NS_MSGBOX_MAX_CLIENTS;i++)
    {
        if(this->client_info[i].listener_h == listener_h)
        {
            *pIndex = i;
            return true;
        }
    }

    return false;
}


static uint32_t NSIPCGetFreeClientHandleSlot(void)
{
    uint32_t Index;

    for( Index = 0; Index < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; Index++ )
    {
        if( this->conn_handle[Index] == 0 )
        {
            break;
        }
    }

    if(Index >= MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED )
    {
        Index = NS_INVALID_SLOT;
    }

    return Index;
}

static uint32_t NSIPCGetClientHandleSlot(uint32_t version)
{
    uint32_t Index;

    for( Index = 0; Index < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; Index++ )
    {
        if(this->conn_handle[Index]->version == version)
        {
            break;
        }
    }

    if(Index >= MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED )
    {
        Index = NS_INVALID_SLOT;
    }

    return Index;
}

static void NSIPCFreeClientHandleSlot(IPC_CONNECTED_CLIENT *client_hndl)
{
    uint32_t Index;

    for( Index = 0; Index < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; Index++ )
    {
        if( this->conn_handle[Index] == client_hndl )
        {
            this->conn_handle[Index] = 0;
            break;
        }
    }

    return;
}


