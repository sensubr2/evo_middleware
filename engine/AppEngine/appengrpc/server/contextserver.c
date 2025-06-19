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
*  File Name           :  contextserver.c                                     *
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
#include "contextserver.h"

#if(defined _DEBUG  || defined WIN32)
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
static void ContextServerCallback(CONTEXT_NOTIFY_PAYLOAD *payload);

SYSTEM_STATUS ENGAPIContextGetPrimaryContextID_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg)
{
    uint32_t msg_len         = 0u;
    SYSTEM_STATUS status     = SERIALIZE_FAILURE;
    STATUS api_status        = ERROR;
    CONTEXT_ID context_id    = CONTEXT_ID_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIContextGetPrimaryContextID_Stub"));

    api_status = ENGAPIContextGetPrimaryContextID(&context_id);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(CONTEXT_ID);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *) &context_id,
                                        sizeof(CONTEXT_ID));

    EPGE_EXIT_DBG(("ENGAPIContextGetPrimaryContextID_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIContextEnableVideoPlane_Stub(uint32_t msg_id,
                                                           uint8_t *pl,
                                                           uint32_t pl_sz,
                                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status  = SERIALIZE_FAILURE;
    STATUS api_status     = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    BOOLEAN enable        = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIContextEnableVideoPlane_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&context_id,
                                            sizeof(CONTEXT_ID));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&enable,
                                            sizeof(BOOLEAN));
    api_status = ENGAPIContextEnableVideoPlane(context_id, enable);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIContextEnableVideoPlane_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIContextSwapContextEx_Stub(uint32_t msg_id,
                                                       uint8_t *pl,
                                                       uint32_t pl_sz,
                                                       IPCUtil_Message *msg)
{
    SYSTEM_STATUS status  = SERIALIZE_FAILURE;
    STATUS api_status     = ERROR;
    CONTEXT_ID context_id1 = CONTEXT_ID_INVALID;
    CONTEXT_ID context_id2 = CONTEXT_ID_INVALID;
    CONTEXT_SWAP_TYPE swap_type = CONTEXT_SWAP_TYPE_NONE;

    EPGE_DBG(("ENGAPIContextSwapContextEx_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&context_id1,
                                            sizeof(CONTEXT_ID));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&context_id2,
                                            sizeof(CONTEXT_ID));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&swap_type,
                                            sizeof(CONTEXT_SWAP_TYPE));

    api_status = ENGAPIContextSwapContextEx(context_id1, context_id2, swap_type);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIContextSwapContextEx_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIContextSetVideoOutputWindow_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status  = SERIALIZE_FAILURE;
    STATUS api_status     = ERROR;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    WINDOW window         = {0};

    EPGE_ENTRY_DBG(("ENGAPIContextSetVideoOutputWindow_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&context_id,
                                            sizeof(CONTEXT_ID));
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&window,
                                            sizeof(WINDOW));
    api_status = ENGAPIContextSetVideoOutputWindow(context_id, &window);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIContextSetVideoOutputWindow_Stub"));
    return status;
}

static void ContextServerCallback(CONTEXT_NOTIFY_PAYLOAD *payload)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    uint32_t msg_len = 0u;

    EPGE_ENTRY_DBG(("ContextServerCallback"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(CONTEXT_NOTIFY_PAYLOAD);

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_CONTEXT_REGISTER_CLIENT_NOTIFY);
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)payload, sizeof(CONTEXT_NOTIFY_PAYLOAD));

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ContextServerCallback"));
}


SYSTEM_STATUS ENGAPIContextRegisterClient_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    EPGE_ENTRY_DBG(("ENGAPIContextRegisterClient_Stub"));

    if (reg == TRUE)
    {
        EPGE_DBG(("ENGAPIContextRegisterClient_Stub: Register context Client"));
        ENGAPIContextRegisterClient(ContextServerCallback);
    }
    else
    {
        EPGE_DBG(("ENGAPIContextRegisterClient_Stub: Remove context Client"));
        ENGAPIContextRegisterClient(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_EXIT_DBG(("ENGAPIContextRegisterClient_Stub"));
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIContextOverrideViewingRestrictions_Stub(uint32_t msg_id,
                                                                uint8_t *pl,
                                                                uint32_t pl_sz,
                                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    CONTEXT_ID context_id   = CONTEXT_ID_INVALID;
    ULONG user_restrictions = 0;

    EPGE_DBG(("ENGAPIContextOverrideViewingRestrictions_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&context_id,
                                            sizeof(CONTEXT_ID));
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&user_restrictions);

    api_status = ENGAPIContextOverrideViewingRestrictions(context_id, user_restrictions);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIContextOverrideViewingRestrictions_Stub"));
    return status;
}



