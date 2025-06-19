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
*  File Name           :  NS_Client.c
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
#include "process.h"

#include "tms_msg_target_ids.h"
#include "ns.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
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
#define NS_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(f_nsc_logging_id,x);} while (0)   /**<  Macro for Param logging */
#define NS_DBG_INFO(x)      do {DIAG_LOG_INFO(f_nsc_logging_id,x);} while (0)     /**<  Macro for Info logging */
#define NS_DBG_WARN(x)      do {DIAG_LOG_WARN(f_nsc_logging_id,x);} while (0)     /**<  Macro for warning logging */
#define NS_DBG_ERROR(x)     do {DIAG_LOG_ERROR(f_nsc_logging_id,x);} while (0)    /**<  Macro for error logging */
#define NS_DBG_FATAL(x)     do {DIAG_LOG_FATAL(f_nsc_logging_id,x);} while (0)    /**<  Macro for fatal error logging */
#define NS_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(f_nsc_logging_id) /**< Macro for function entry logging */
#define NS_DBG_RETURN(x)    do {DIAG_LOG_RETURN(f_nsc_logging_id,x);} while (0)   /**<  Macro for return value logging */
#define NS_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(f_nsc_logging_id,x);} while (0)  /**< Macro for function exit logging */
#define NS_DBG_RESULTS(x)   do {DIAG_LOG_INFO(f_nsc_logging_id,x);} while (0)     /**<  Macro for Info logging */


/*****************************************************************************
 Global statci varaibles
 ****************************************************************************/
static IPCUTIL_CLIENT_HANDLE f_ns_client_handle = IPCUTIL_INVALID_CLIENT_HANDLE;
static uint32_t intf_version;
static uint32_t f_nsc_logging_id;

/*****************************************************************************
 Local Function prototype
 ****************************************************************************/
static SYSTEM_STATUS NSIPCClientRequestHandler( uint32_t req_id, uint8_t *pl,
                        uint32_t pl_sz, IPCUtil_Message *msg);
static SYSTEM_STATUS NSIPCClientEventHandler(uint32_t event_id, uint8_t *pl,
                        uint32_t pl_sz);
static void NIPCClientEventListenerCB(const uint8_t* message,
                        uint16_t message_size);

/*****************************************************************************
 Function definition
 ****************************************************************************/

NS_STATUS NS_IPCCLIENTInit(void)
{
    IPC_CLIENT_INFO     ipc_client_info = {{0}};
    SYSTEM_STATUS       status          = 0;
    SYSTEMCONFIG_HANDLE cfg_file        = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t            bufferlen       = MAX_IPC_NAME_LENGTH;;
    NS_STATUS           retStatus       = NS_STATUS_OK;

	NS_DBG_FN_ENTRY("NS_IPCCLIENTInit");
    NS_DBG_INFO(("NS_IPCCLIENTInit Enter"));

    status = SYSTEMCONFIG_OpenFile(PROCESS_CONFIG_FILE_NAME, &cfg_file);
    if (SYSTEMCONFIG_STATUS_OK != status)
    {
        NS_DBG_ERROR(("Can't Open %s process configuration file \n",
            PROCESS_CONFIG_FILE_NAME));
        retStatus = NS_STATUS_FAILURE;
    }
    else
    {
        /* Process Name */
        bufferlen = MAX_IPC_NAME_LENGTH;
        status = SYSTEMUTIL_THR_GetProcessName( ipc_client_info.process_name,
                &bufferlen );
        if( status != SYSTEMUTIL_STATUS_OK )
        {
            NS_DBG_ERROR(("Can't Get process Name from SYSTEMUTIL : Errno %d \n",
                status ));
            retStatus = NS_STATUS_FAILURE;
        }
        else
        {
            bufferlen = MAX_IPC_NAME_LENGTH;
            status = SYSTEMCONFIG_GetStringValue( cfg_file,
                    (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                    (const char *)MW_PROCESS_NAME_KEY_ID, &bufferlen,
                    (char *)ipc_client_info.server_process_name);
            if (SYSTEMCONFIG_STATUS_OK != status)
            {
                NS_DBG_ERROR(("Can't Read MW_PROCESS_NAME process name : Errno %d \n",
                    status));
                retStatus = NS_STATUS_FAILURE;
            }
            else
            {
                bufferlen = MAX_IPC_NAME_LENGTH;
                status = SYSTEMCONFIG_GetStringValue( cfg_file,
                            (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                            (const char *)MW_PROCESS_NS_INTF_KEY_ID, &bufferlen,
                            (char *)ipc_client_info.interface_name);
                if (SYSTEMCONFIG_STATUS_OK != status)
                {
                    NS_DBG_ERROR(("Can't Read MW_SERVER_NS_INTERFACE interface \
                        name : Errno %d \n", status));
                    retStatus = NS_STATUS_FAILURE;
                }
                else
                {
                    status = SYSTEMCONFIG_GetIntegerValue( cfg_file,
                        (const char *)MW_PROCESS_CONFIG_SECTION_ID,
                        (const char *)MW_PROCESS_NS_INTF_VER_KEY_ID, &intf_version );
                    if (SYSTEMCONFIG_STATUS_OK != status)
                    {
                        NS_DBG_ERROR(("Can't Read MW_SERVER_NS_INTF_VERSION \
                            version : Errno %d \n", status));
                        retStatus = NS_STATUS_FAILURE;
                    }
                    /* Read server index configured in process.cfg */
                    status = SYSTEMCONFIG_GetIntegerValue(cfg_file,
                                              MW_PROCESS_CONFIG_SECTION_ID,
                                              "MW_SERVER_COMP_NAME_INDEX",
                                              &ipc_client_info.server_comp_name_index);
                     if (SYSTEMCONFIG_STATUS_OK != status)
                     {
                         NS_DBG_ERROR(("Can't Read MW_SERVER_COMP_NAME_INDEX configured in process.cfg file \n"));
                         retStatus = NS_STATUS_FAILURE;
                     }
                }
            }
        }

        if( retStatus == NS_STATUS_OK )
        {
            ipc_client_info.version      = getpid()+ intf_version;
            ipc_client_info.req_handler  = NSIPCClientRequestHandler;
            ipc_client_info.event_handle = NSIPCClientEventHandler;

            NS_DBG_INFO(("ipc_client_info.process_name = %s \n", ipc_client_info.process_name));
            NS_DBG_INFO(("ipc_client_info.server_process_name = %s \n", ipc_client_info.server_process_name));
            NS_DBG_INFO(("ipc_client_info.interface_name = %s \n", ipc_client_info.interface_name));
            NS_DBG_INFO(("ipc_client_info.version = 0x%x \n", ipc_client_info.version));

            f_ns_client_handle = IPCClient_Create(&ipc_client_info);
            NS_DBG_INFO(("NS_IPCCLIENTInit: Handle[0x%x]", f_ns_client_handle));

            if (f_ns_client_handle != IPCUTIL_INVALID_CLIENT_HANDLE)
            {
                NS_DBG_INFO(("NS_IPCCLIENTInit: IPCClient_Create: Initialized"));
            }
            else
            {
                retStatus = NS_STATUS_FAILURE;
                NS_DBG_ERROR(("NS_IPCCLIENTInit: IPCClient_Create: Failed"));
            }
        }
        (void)SYSTEMCONFIG_CloseFile(cfg_file);
    }

	NS_DBG_FN_EXIT(retStatus);
    return retStatus;
}

NS_STATUS NS_IPCCLIENTTerm(void)
{
    NS_STATUS status = NS_STATUS_FAILURE;

    if (IPC_CLIENT_STATUS_OK == IPCClient_Term(f_ns_client_handle))
    {
        status = NS_STATUS_OK;
    }
    f_ns_client_handle = IPCUTIL_INVALID_CLIENT_HANDLE;

    return status;

}

static SYSTEM_STATUS NSIPCClientRequestHandler( uint32_t req_id, uint8_t *pl,
                            uint32_t pl_sz, IPCUtil_Message *msg)
{
    /* For fixing Warning Type -[-Wreturn-type] */
     #ifdef  ENABLE_LP64_SUPPORT
       SYSTEM_STATUS   retStatus = OK;
       return retStatus;
    #endif /* ENABLE_LP64_SUPPORT */

}

static SYSTEM_STATUS NSIPCClientEventHandler(uint32_t event_id, uint8_t *pl,
                            uint32_t pl_sz)
{
    uint32_t function_call;
    SYSTEM_STATUS   retStatus = OK;
    const uint8_t *ipc_msg_buff_p;
    const uint8_t *ipc_out_msg_buff_p;
    uint16_t        len;
    const size_t    FOUR = 4u;

	NS_DBG_FN_ENTRY("NSIPCClientEventHandler");

    switch(event_id)
    {
        case NS_IPC_MSG_IF_ID:
        {
            ipc_msg_buff_p = pl;
            /*Parse the message and call the API*/
            ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p,
                                            &function_call);
            len = (uint16_t)(pl_sz - FOUR);

            switch(function_call)
            {
                case NS_IPC_GET_PROCEDURE_OUT_ID(NS_MSG_EVENT_LISTENER_CB):
                    NIPCClientEventListenerCB( ipc_msg_buff_p, len );
                break;

                default:
                    NS_DBG_ERROR(("NSIPCClientEventHandler: Unsupported function call"));
                    retStatus = ERROR;
                break;

            }
        }
        break;

        default:
        {
            NS_DBG_ERROR(("NS_IPC_SERVER_RequestHandler: Unsupported Event"));
        }
    }

	NS_DBG_FN_EXIT(0);

    /* For fixing Warning Type [-Wreturn-type] */
    #ifdef  ENABLE_LP64_SUPPORT
       return retStatus;
	#else
       return;
	#endif /* ENABLE_LP64_SUPPORT */
}

NS_STATUS APINSRegsiterEventListener ( TMS_MSG_TARGET_ID function_id,
            NS_MSG_EVENT_LISTENER_CB cb, uint32_t prv_data,
            NS_MSG_EVENT_LISTENER_H *listener_h )
{

    IPCUtil_Message ipc_msg_buff;
    const uint8_t   *ipc_msg_out_buff;
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    NS_STATUS    retStatus = NS_STATUS_FAILURE;
    SYSTEM_STATUS   status;

	NS_DBG_FN_ENTRY("APINSRegsiterEventListener");


    if( listener_h != NULL && cb != NULL )
    {
        /* Initalize the IPC client once, at first event registration */
        if(f_ns_client_handle == IPCUTIL_INVALID_CLIENT_HANDLE)
        {
			if(DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
			{
				if(DIAG_LOG_RegisterTraceSegment((const char*)"NSClient", 0U, NULL, &f_nsc_logging_id ) == DIAG_LOG_STATUS_SUCCESS )
				{
					(void)DIAG_LOG_FormatTraceSegment(f_nsc_logging_id,"","","%p %t %f@%l");
				}
			}

            NS_IPCCLIENTInit( );
        }

        /* Serialize the message and send it MW server NS interface */
        msg_len += sizeof(uint32_t);/* Client ID client version */
        msg_len += sizeof(uint32_t);/* event ID */
        msg_len += sizeof(uint32_t);/* target id */
#ifdef  ENABLE_LP64_SUPPORT
        msg_len += sizeof(uintptr_t); /*cb*/
#else
        msg_len += sizeof(uint32_t); /*cb*/
#endif /* ENABLE_LP64_SUPPORT */
        msg_len += sizeof(uint32_t);/* prv_data */

        out_len += sizeof(uint32_t);/* listner */
        out_len += sizeof(uint32_t);/* ret value */

        NS_DBG_INFO(("Message Input Length: %d output Length: %d", msg_len, out_len));

        status = IPCUtil_AllocateMessage(&ipc_msg_buff, msg_len, out_len);

        if ( status == MEMMAN_API_STATUS_OK )
        {
            *ipc_msg_buff.msg_id = NS_IPC_MSG_IF_ID;
            IPCUtil_SerializeUint32(&ipc_msg_buff, (getpid()+ intf_version));
            IPCUtil_SerializeUint32(&ipc_msg_buff,
                        (NS_IPC_GET_PROCEDURE_IN_ID(APINSRegsiterEventListener)));
            IPCUtil_SerializeUint32(&ipc_msg_buff, (uint32_t)function_id);
#ifdef  ENABLE_LP64_SUPPORT
            IPCUtil_SerializeUintptr_t(&ipc_msg_buff, (uintptr_t)cb);
#else
            IPCUtil_SerializeUint32(&ipc_msg_buff, (uint32_t)cb);
#endif /* ENABLE_LP64_SUPPORT */
            IPCUtil_SerializeUint32(&ipc_msg_buff, (uint32_t)prv_data);

            status = IPCClient_SendSyncMsg(f_ns_client_handle, &ipc_msg_buff);
            if(status == 0)
            {
                /* Parse the results from output message buffer  */
                ipc_msg_out_buff = IPCUtil_GetOutBuffer(&ipc_msg_buff);
                ipc_msg_out_buff = IPCUtil_DeserializeUint32(ipc_msg_out_buff,
                                                        listener_h);
                ipc_msg_out_buff = IPCUtil_DeserializeUint32(ipc_msg_out_buff,
                                                        &retStatus);
            }
            else
            {
                NS_DBG_ERROR(("[NS CLIENT] APINSRegsiterEventListener:  message \
                    posting failed"));
            }

            IPCUtil_FreeMessage(&ipc_msg_buff);
        }
        else
        {
            NS_DBG_ERROR(("[NS CLIENT] APINSRegsiterEventListener: \
                IPC message buffer memory allocation failed"));
        }
    }
    else
    {
        NS_DBG_ERROR(("APINSRegsiterEventListener: Failed Invalid params"));
        retStatus = NS_STATUS_INVALID_INPUT;
    }

	NS_DBG_FN_EXIT(retStatus);
    return retStatus;
}

NS_STATUS APINSUnRegsiterEventListener( NS_MSG_EVENT_LISTENER_H listener_h)
{
    IPCUtil_Message ipc_msg_buff;
    const uint8_t   *ipc_msg_out_buff;
    uint16_t msg_len = 0;
    uint16_t out_len = 0;
    NS_STATUS       retStatus = NS_STATUS_FAILURE;
    SYSTEM_STATUS   status;

	NS_DBG_FN_ENTRY("APINSUnRegsiterEventListener");
    if(listener_h)
    {
        msg_len += sizeof(uint32_t);/* client vesion */
        msg_len += sizeof(uint32_t);/*procedure ID */
        msg_len += sizeof(uint32_t);/*listener*/

        out_len += sizeof(uint32_t);/*ret value*/

        status = IPCUtil_AllocateMessage(&ipc_msg_buff, msg_len, out_len);

        if ( status == MEMMAN_API_STATUS_OK )
        {
            *ipc_msg_buff.msg_id = NS_IPC_MSG_IF_ID;
            IPCUtil_SerializeUint32(&ipc_msg_buff, (getpid()+ intf_version));
            IPCUtil_SerializeUint32(&ipc_msg_buff,
                (NS_IPC_GET_PROCEDURE_IN_ID(APINSUnRegsiterEventListener)));
            IPCUtil_SerializeUint32(&ipc_msg_buff, (uint32_t)listener_h );
            status = IPCClient_SendSyncMsg(f_ns_client_handle, &ipc_msg_buff);
            if(status == 0)
            {
                /* Parse the results from output message buffer  */
                ipc_msg_out_buff = IPCUtil_GetOutBuffer(&ipc_msg_buff);
                ipc_msg_out_buff = IPCUtil_DeserializeUint32(ipc_msg_out_buff, &retStatus);
            }
            else
            {
                NS_DBG_ERROR(("[NS CLIENT]APINSUnRegsiterEventListener message posting failed"));
            }
            IPCUtil_FreeMessage(&ipc_msg_buff);
        }
        else
        {
            NS_DBG_ERROR(("[NS CLIENT]APINSUnRegsiterEventListener memory allocation failed"));
        }
    }
    else
    {
        NS_DBG_ERROR(("APINSUnRegsiterEventListener: Failed Invalid input param"));
        retStatus = NS_STATUS_INVALID_HANDLE;
    }

	NS_DBG_FN_EXIT(retStatus);
    return retStatus;
}

static void NIPCClientEventListenerCB(const uint8_t* message, uint16_t message_size)
{
    SYSTEM_STATUS   status = IPC_SERVER_STATUS_OK;
    const uint8_t   *ipc_msg_buff_p = message;
    NS_MSG_EVENT_LISTENER_CB    cb;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                       value;
#else
    uint32_t                    value;
#endif
    uint32_t                    function_id;
    uint32_t                    prv_data;
    uint32_t                    buffer_size = 0;
    uint32_t                    payload_size = 0;
    NS_EVENT_NOTIFY_PAYLOAD     payload = {0};

    NS_DBG_FN_ENTRY("NIPCClientEventListenerCB");

    NS_DBG_INFO(("NIPCClientEventListenerCB Enter"));

    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &function_id);
#ifdef ENABLE_LP64_SUPPORT
    ipc_msg_buff_p = IPCUtil_DeserializeUintptr_t(ipc_msg_buff_p, &value);
#else
    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &value);
#endif /* ENABLE_LP64_SUPPORT */
    cb = (NS_MSG_EVENT_LISTENER_CB)value;
    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &buffer_size);

    memcpy(&(payload.buffer), ipc_msg_buff_p, buffer_size);
    ipc_msg_buff_p += buffer_size;

    ipc_msg_buff_p = IPCUtil_DeserializeUint32(ipc_msg_buff_p, &prv_data);

    payload.function_id = function_id;
    payload.buffer_size = (uint16_t)buffer_size;

    payload_size += sizeof(payload.function_id);
    payload_size += sizeof(payload.buffer_size);
    payload_size += (buffer_size + 1);  /* 1 for NULL */

    cb(&payload, payload_size, prv_data);
	NS_DBG_FN_EXIT(0);
    return;
}


