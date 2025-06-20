/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :                                                      *
*  File Name           :  contextclient.c                                     *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "context.h"

#include "appengrpc.h"
#include "appengrpcclient.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif

void CONTEXTCLIENT_CallbackHandlerStub(_in_ void *payload, _in_ void *clbk_fp);

void ENGAPIContextRegisterClient(_in_ ContextCallBackFunc         handler)
{
    EPGE_ENTRY_DBG(("ENGAPIContextRegisterClient"));

    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_CONTEXT_REGISTER_CLIENT_NOTIFY, (void *)handler);

    EPGE_EXIT_DBG(("ENGAPIContextRegisterClient"));
}

void CONTEXTCLIENT_CallbackHandlerStub(_in_ void *payload, _in_ void *clbk_fp)
{
    CONTEXT_NOTIFY_PAYLOAD context_notify_pl = {0};
    const uint8_t *arg = payload;

    EPGE_ENTRY_DBG(("CONTEXTCLIENT_CallbackHandlerStub"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&context_notify_pl, sizeof(CONTEXT_NOTIFY_PAYLOAD));
    ((ContextCallBackFunc)clbk_fp)(&context_notify_pl);

    EPGE_EXIT_DBG(("CONTEXTCLIENT_CallbackHandlerStub"));
}

STATUS ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id)
{
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    const uint8_t *args  = NULL;
    STATUS status      = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIContextGetPrimaryContextID"));

    if (NULL != context_id)
    {
        msg_out_len += sizeof(CONTEXT_ID);

        IPCUtil_AllocateMessage(&msg, 0, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_PRIMARY_CONTEXT_ID;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)context_id,
                                           sizeof(CONTEXT_ID));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIContextGetPrimaryContextID"));
    return status;
}

STATUS ENGAPIContextEnableVideoPlane(_in_ CONTEXT_ID context_id, _in_ BOOLEAN enable)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIContextEnableVideoPlane"));
    EPGE_DBG(("ENGAPIContextEnableVideoPlane context_id %d enable %d", context_id, enable));

    msg_len += sizeof(CONTEXT_ID);
    msg_len += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&context_id,
                                 sizeof(CONTEXT_ID));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&enable,
                                  sizeof(BOOLEAN));
    if (SERIALIZE_OK == stat)
    {
        *msg.msg_id = EPGE_RPC_FUNC_ID_CONTEXT_ENABLE_VIDEO_PLANE;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIContextEnableVideoPlane"));
    return status;

}

STATUS ENGAPIContextSetVideoOutputWindow(_in_ CONTEXT_ID context_id, _in_ WINDOW *window)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIContextSetVideoOutputWindow"));
    EPGE_DBG(("ENGAPIContextSetVideoOutputWindow context_id %d", context_id));

    if (window != NULL)
    {
        msg_len += sizeof(CONTEXT_ID);
        msg_len += sizeof(WINDOW);

        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&context_id,
                                     sizeof(CONTEXT_ID));
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)window,
                                      sizeof(WINDOW));
        if (SERIALIZE_OK == stat)
        {
            *msg.msg_id = EPGE_RPC_FUNC_ID_CONTEXT_SET_VIDEO_OUTPUT_WINDOW;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIContextSetVideoOutputWindow"));
    return status;

}

STATUS
    ENGAPIContextSwapContextEx(_in_ CONTEXT_ID context_id_1,
                                      _in_ CONTEXT_ID context_id_2,
                                      _in_ CONTEXT_SWAP_TYPE swap_type)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIContextSwapContextEx"));
    EPGE_DBG(("ENGAPIContextSwapContextEx context_id_1: %d context_id_2: %d swap_type: %d",
              context_id_1, context_id_2, swap_type));

    msg_len += sizeof(CONTEXT_ID);
    msg_len += sizeof(CONTEXT_ID);
    msg_len += sizeof(CONTEXT_SWAP_TYPE);

    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&context_id_1,
                                 sizeof(CONTEXT_ID));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&context_id_2,
                                  sizeof(CONTEXT_ID));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&swap_type,
                                  sizeof(CONTEXT_SWAP_TYPE));
    if (SERIALIZE_OK == stat)
    {
        *msg.msg_id = EPGE_RPC_FUNC_ID_CONTEXT_SWAP;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIContextSwapContextEx"));
    return status;

}

STATUS ENGAPIContextOverrideViewingRestrictions(_in_ CONTEXT_ID context_id, _in_ ULONG user_restrictions)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_out_len = 0;
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIContextOverrideViewingRestrictions"));
    EPGE_DBG(("ENGAPIContextOverrideViewingRestrictions context_id:%d user_restrictions:%d",
              context_id, user_restrictions));

    msg_len += sizeof(CONTEXT_ID);
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);
    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&context_id,
                                 sizeof(CONTEXT_ID));
    stat |= IPCUtil_SerializeUint32(&msg, user_restrictions);

    if (SERIALIZE_OK == stat)
    {
        *msg.msg_id = EPGE_RPC_FUNC_ID_CONTEXT_OVERRIDE_VIEWING_RESTRICTIONS;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
    }
    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIContextOverrideViewingRestrictions"));
    return status;
}

