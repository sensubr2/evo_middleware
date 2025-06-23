/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  AppEngine
*  Task/Module Name    :  Appurcm Server
*  File Name           :
*  Author              :  Ashwin N
*  Originated          :
*
*  Description         :  Interface between the Client(EPG/ITV/BROWSER/NF)
*                         and Server for URCM conflict support.
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "xtv1_037.h"
#include "systemutil_common.h"
#include "system_common.h"
#include "systemconfig.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiipc.h"
#include "apiinit.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "locator.h"
#include "process.h"

/* AppEngine Specific Header*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "urcm.h"
#include "appurcm.h"
#include "appurcmserver.h"

#if (defined _DEBUG || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

static void ConflictItemsCallBack(URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items);

SYSTEM_STATUS ENGAPIURCMRegisterLiveTunerConflictHandler_Stub(BOOLEAN reg,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    /* Nothing to register as registration is done during
         ENGAPIURCMGetConflictItems_Stub call */
    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIURCMGetConflictItems_Stub(uint32_t msg_id,
                                              uint8_t *pl,
                                              uint32_t pl_sz,
                                              IPCUtil_Message *msg)
{
    const uint8_t *args = pl;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN + 1] = {0};
    URCM_TARGET urcm_target = {0};
    URCM_CONFLICT_INITIATOR initiator = {0};
    UBYTE target_identifier[URCM_TARGET_IDENTIFIER_MAX_LEN] = {0};
    URCM_CONFLICT_MASK conflict_mask = 0;
    STATUS api_status = ERROR;

    initiator.content_identifier = content_identifier;
    urcm_target.target_identifier = target_identifier;
    initiator.target = &urcm_target;
    args = IPCUtil_DeserializeUint32(args, &(initiator.request_type));
    args = IPCUtil_DeserializeUint16(args, &(initiator.content_identifier_len));
    args = IPCUtil_DeSerializeData(args, (uint8_t *)content_identifier,
                                        initiator.content_identifier_len);
    args = IPCUtil_DeserializeUint32(args, &(urcm_target.target_type));
    args = IPCUtil_DeserializeUint16(args, (uint16_t *)&(urcm_target.target_identifier_len));
    if (urcm_target.target_identifier_len > 0)
    {
        args = IPCUtil_DeSerializeData(args, (uint8_t *)urcm_target.target_identifier,
                                                (uint16_t)urcm_target.target_identifier_len);
    }
    args = IPCUtil_DeserializeUint16(args, &(initiator.request_info.context_id));
    args = IPCUtil_DeserializeUint32(args, (uint32_t *)&conflict_mask);

    api_status = ENGAPIURCMGetConflictItems(&initiator, conflict_mask, ConflictItemsCallBack);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

static void ConflictItemsCallBack(URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items)
{
    uint16_t idx = 0;
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32(); /* EPGE_EVENT_ID_URCM_LIVE_TUNE_CONFLICT_ITEMS */
    msg_len += IPCUtil_SizeofUint16(); /* no_of_items */
    for (idx = 0; idx < no_of_items; idx++)
    {
        msg_len += IPCUtil_SizeofUint16(); /* content id length */
        msg_len += conflict_items[idx].content_identifier_len;
        msg_len += IPCUtil_SizeofUint32(); /*URCM_REQUEST_TYPE */
        msg_len += IPCUtil_SizeofUint32(); /* URCM_CONFLICT_ITEM_TYPE */
    }

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_URCM_LIVE_TUNE_CONFLICT_ITEMS);
    stat |= IPCUtil_SerializeUint16(&msg, no_of_items);
    for (idx = 0; idx < no_of_items; idx++)
    {
        stat |= IPCUtil_SerializeUint16(&msg, conflict_items[idx].content_identifier_len);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)conflict_items[idx].content_identifier,
                                (uint16_t)conflict_items[idx].content_identifier_len);
        stat |= IPCUtil_SerializeUint32(&msg, conflict_items[idx].item_type);
        stat |= IPCUtil_SerializeUint32(&msg, conflict_items[idx].conflicting_type);
    }

    if(stat == SERIALIZE_OK)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToAllClients(IPC_MSG_TYPE_ASYNC, &msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ConflictItemsCallBack: Serialize failure"));
    }

    IPCUtil_FreeMessage(&msg);
}

