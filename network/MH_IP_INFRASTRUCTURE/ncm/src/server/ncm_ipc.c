/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#include <string.h>

#include <ssm_api_componentrecord.h>

#include <ncm.h>
#include <ncm_ipc.h>
#include <ncm_server_util.h>



struct ncm_ipc_st {
    ncm_server_thread_t             *thr;
    IPC_SERVER_Handle               srv_hdl;
    SSM_API_ComponentRecord_Hdl     cr_hdl;
};

ncm_server_thread_t       *my_thr=NULL;

static SYSTEM_STATUS ncm_ipc_ctrl_evt_received(
            IPC_SERVER_ControlEvent oControlEvent,
            const uint8_t                 *puiInterfaceName,
            IPC_ClientVersion       oClientVersion,
            IPC_ConnectionHandle    oConnectionHandle)
{
    DIAG_DECLARE_FUNCTION("ncm_ipc_ctrl_evt_received");
  switch(oControlEvent)
    {
    case IPC_SERVER_ControlEventConnectionCreated:
      NCM_LOG_INFO(("Connection created\n"));
      break;
      
    case IPC_SERVER_ControlEventConnectionDestroyed:
      NCM_LOG_INFO(("Connection destroyed\n"));
      break;

    default:
      NCM_LOG_INFO(("Unknown control event\n"));
      return IPC_SERVER_STATUS_ERROR;      
    }

  return IPC_SERVER_STATUS_OK;
}

static SYSTEM_STATUS ncm_ipc_msg_received(
            IPC_ConnectionHandle oConnectionHandle,
            IPC_MessageId oMsgId,
            const uint8_t * puiMessage,
            uint16_t uiMessageLen)
{
    SYSTEM_STATUS   l_st;
    ncm_itc_msg_t   l_msg;
    ncm_itc_msg_ipc_mrcv_t  *l_ipc_mrcv;
    
    NCM_LOG_FN_ENTRY("ncm_ipc_msg_received");

    if ( uiMessageLen != ncm_common_get_msg_real_size((ncm_ipc_msg_t *)puiMessage) )
    {
        NCM_LOG_ERROR(("ipc received bad size=%d",uiMessageLen)); 
        return IPC_SERVER_STATUS_ERROR;     
    }
    NCM_LOG_INFO(("type =%d, conn=%d, sess=%#x",
        ((ncm_ipc_msg_t *)puiMessage)->type,
        oConnectionHandle,oMsgId));
    l_ipc_mrcv =
        (ncm_itc_msg_ipc_mrcv_t *)NCM_SERVER_ALLOC(sizeof(*l_ipc_mrcv));
    if (!l_ipc_mrcv)
    {
        NCM_LOG_ERROR(("Failed to allocate message, size=%d",
                sizeof(*l_ipc_mrcv)));
        return IPC_SERVER_STATUS_ERROR;
    }
#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("Allocated ITC/IPC message (sizeof(ncm_itc_msg_ipc_mrcv_t)=%u) at address %#x.",
            sizeof(ncm_itc_msg_ipc_mrcv_t),
            l_ipc_mrcv));
#endif

    l_msg.type = ITC_IPC_MSG_RECEIVED;
    l_msg.data.msg_ipc = l_ipc_mrcv;
    l_ipc_mrcv->conn = oConnectionHandle;
    memcpy( &l_ipc_mrcv->msg,
            puiMessage,
            uiMessageLen );
    l_ipc_mrcv->session_id = (uint32_t)oMsgId;
    l_st = ncm_server_thread_send( my_thr, &l_msg );
    if ( SYSTEM_STATUS_IS_OK(l_st) )
    {
        return IPC_SERVER_STATUS_OK;
    }
    return IPC_SERVER_STATUS_ERROR;
}


SYSTEM_STATUS ncm_ipc_create(
    ncm_server_thread_t     *thr,
    ncm_ipc_t              **ipc)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_OK;
    IPC_SERVER_Address      l_addr;

    NCM_LOG_FN_ENTRY("ncm_ipc_create");
    
    l_status = IPC_SERVER_Init();
    if (l_status != IPC_SERVER_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to initialise IPC: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_alloc(ipc, sizeof(ncm_ipc_t), "ncm_ipc_t");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate IPC structure: %#lx.", l_status));
        goto Error;
    }

    (*ipc)->thr = thr;
    my_thr = thr;
    l_status = IPC_SERVER_Create(
                (unsigned char *)"NCM_RPC_SERVER",
                NCM_VERSION_NUMBER, 
                (IPC_SERVER_ControlListener)ncm_ipc_ctrl_evt_received, 
                &l_addr,
                (IPC_SERVER_Handle*)&((*ipc)->srv_hdl) );

    if (l_status != IPC_SERVER_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not create IPC server: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Register a requests listener which listens for IPC messages */
    l_status = IPC_SERVER_AddInterface(
                (*ipc)->srv_hdl,
                (unsigned char *)"NCM_RPC_CLIENT",
                (SYSTEM_STATUS (*)(
            IPC_ConnectionHandle oConnectionHandle,
            IPC_MessageId oMsgId,
            uint8_t * puiMessage,
            uint16_t uiMessageLen))ncm_ipc_msg_received);
  
    if (l_status != IPC_SERVER_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not add listeners: %#x.",
                    l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = SSM_API_Init();
    if (l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not initialize SSM API: %#x.",
                    l_status ));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Create IPC address to store into SSM database */
    l_status = SSM_API_ComponentRecord_Create(
                &((*ipc)->cr_hdl),
                (const uint8_t *)"NCM_RPC_SERVER",
                &l_addr);
    if (l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not create component record: %#x.",
                    l_status ));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Commit and store IPC address into SSM database */
    l_status = SSM_API_ComponentRecord_Update((*ipc)->cr_hdl);
    if(l_status != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("can not commit component record into SSM database: %#x.",
                    l_status ));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    
    l_status = NCM_STATUS_OK;

Error:
    if (!SYSTEM_STATUS_IS_OK(l_status) && (NULL != (*ipc)))
    {
        ncm_server_free(ipc, "ncm_ipc_t");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_ipc_send(
    const ncm_ipc_t         *ipc,
    IPC_ConnectionHandle    conn_hdl,
    IPC_MessageId           id,
    const ncm_ipc_msg_t     *msg )
{
    size_t size;
    SYSTEM_STATUS l_st = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_ipc_send");

    size = ncm_common_get_msg_real_size(msg);

    l_st = IPC_SERVER_Send(
                conn_hdl,
                id,
                (uint8_t *)msg,
                (uint16_t)size);

    if (l_st != IPC_SERVER_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to send request: %#lx\n",
                    l_st)); 
        l_st = NCM_STATUS_FAILURE;      
    }
    else
    {
        l_st = NCM_STATUS_OK;
    }

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


SYSTEM_STATUS ncm_ipc_destroy(
    ncm_ipc_t      **ipc)
{
   SYSTEM_STATUS           l_st;
    ncm_ipc_t * l_ipc = *ipc;
    
    NCM_LOG_FN_ENTRY("ncm_ipc_destroy");
    
    /* Delete IPC address to store into SSM database */
    l_st = SSM_API_ComponentRecord_Delete(
            l_ipc->cr_hdl);
    if (l_st != SSM_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to delete the component record: %#lx",
                    l_st)); 
        l_st = NCM_STATUS_FAILURE;
    }
    else
    {
        l_st = SSM_API_Term();
        if (l_st != SSM_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to terminate SSM API" )); 
            l_st = NCM_STATUS_FAILURE;
        }
        else
        {
            my_thr = NULL;
            memset(l_ipc, 0, sizeof(*l_ipc));
            l_ipc = NULL;
            ncm_server_free(ipc, "ncm_ipc_t");

            l_st = IPC_SERVER_Term();
            if (l_st != IPC_SERVER_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to terminate IPC API: %#lx.",
                            l_st)); 
                l_st = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_LOG_INFO(("Terminating IPC API has succeeded.")); 
                l_st = NCM_STATUS_OK;
            }
        }
    }

    NCM_LOG_FN_EXIT(l_st);
    return l_st;
}


