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
*  Task/Module Name    :  Appurcmclient
*  File Name           :
*  Author              :  Ashwin N
*  Originated          :
*
*  Description         :  Interface between the Client(EPG/ITV/BROWSER/NF)
*                         and Server for URCM conflict support.
*
******************************************************************************/

#include "type.h"
#include <nds/xstd.h>
#include "hditype.h"
#include "device.h"
#include "system_common.h"
#include "memman.h"
#include "ipcutil_msg.h"
#include "ipcutil_memman.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiipc.h"
#include "locator.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"
#include "urcm.h"
#include "appurcm.h"

void APPURCMCLIENT_URCMConflictHandlerStub(void *payload, void *clbk_fp);
static void FreeConflictItems(URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items);

STATUS ENGAPIURCMGetConflictItems(_in_ URCM_CONFLICT_INITIATOR *initiator,
                                  _in_ URCM_CONFLICT_MASK conflict_mask,
                                  _in_ APPURCMGetConflictItemsCb callback)
{
    uint32_t in_msg     = 0;
    uint16_t content_id_len = 0;
    uint16_t target_identifier_len = 0;
    URCM_TARGET_TYPE target_type = URCM_TARGET_TYPE_START;
    uint8_t *target_identifier = NULL;
    IPCUtil_Message msg = {0};
    STATUS status     = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    static APPURCMGetConflictItemsCb f_handler = NULL;

    if ((NULL != initiator) && (NULL != callback) && (NULL != initiator->content_identifier))
    {
        if (f_handler != callback)
        {
            /* Call register only in case of new callback because a message
               will be sent to server for every registration call */
            APPLISTENER_RegisterCallback(EPGE_EVENT_ID_URCM_LIVE_TUNE_CONFLICT_ITEMS, (void *)callback);
            f_handler = callback;
        }
        if (NULL != initiator->target)
        {
            target_type = initiator->target->target_type;
            target_identifier_len = initiator->target->target_identifier_len;
            target_identifier = initiator->target->target_identifier;
        }

        content_id_len = strnlen((const char *)initiator->content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        in_msg += IPCUtil_SizeofUint32(); /* URCM_REQUEST_TYPE */
        in_msg += IPCUtil_SizeofUint16(); /* length of content id */
        in_msg += content_id_len;         /* content id */
        in_msg += IPCUtil_SizeofUint32(); /* URCM_TARGET_TYPE */
        in_msg += IPCUtil_SizeofUint16(); /* target identifier length */
        in_msg += target_identifier_len;  /* target identifier */
        in_msg += IPCUtil_SizeofUint16(); /* context_id */
        in_msg += IPCUtil_SizeofUint32(); /* URCM_CONFLICT_MASK */

        IPCUtil_AllocateMessage(&msg, in_msg, 0);
        stat = IPCUtil_SerializeUint32(&msg, initiator->request_type);
        stat |= IPCUtil_SerializeUint16(&msg, content_id_len);
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)initiator->content_identifier, content_id_len);
        stat |= IPCUtil_SerializeUint32(&msg, target_type);
        stat |= IPCUtil_SerializeUint16(&msg, target_identifier_len);
        if (target_identifier_len > 0)
        {
            stat |= IPCUtil_SerializeData(&msg, target_identifier, target_identifier_len);
        }
        stat |= IPCUtil_SerializeUint16(&msg, (uint16_t)initiator->request_info.context_id);
        stat |= IPCUtil_SerializeUint32(&msg, conflict_mask);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_URCM_GET_CONFLICT_ITEMS;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }
        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

void APPURCMCLIENT_URCMConflictHandlerStub(void *payload, void *clbk_fp)
{
    URCM_CONFLICTED_ITEM *conflict_items = NULL;
    uint16_t no_of_items = 0;
    const uint8_t *arg = payload;
    uint16_t idx = 0;

    arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&no_of_items);

    if (0 != no_of_items)
    {
        conflict_items =
            (URCM_CONFLICTED_ITEM *)IPCUtil_MEMMAN_AllocStaticP(no_of_items * sizeof(URCM_CONFLICTED_ITEM));

        if (NULL != conflict_items)
        {
            memset(conflict_items, 0, no_of_items * sizeof(URCM_CONFLICTED_ITEM));
            for (idx = 0; idx < no_of_items; idx++)
            {
                arg = IPCUtil_DeserializeUint16(arg, (uint16_t *)&conflict_items[idx].content_identifier_len);
                conflict_items[idx].content_identifier =
                    (UBYTE *)IPCUtil_MEMMAN_AllocStaticP(conflict_items[idx].content_identifier_len + 1);

                if (NULL == conflict_items[idx].content_identifier)
                {
                    FreeConflictItems(conflict_items, no_of_items);
                    conflict_items = NULL;
                    no_of_items = 0; /* In case of failure, notify app with 0 items */
                    break;
                }

                memset(conflict_items[idx].content_identifier, 0, conflict_items[idx].content_identifier_len + 1);
                arg = IPCUtil_DeSerializeData(arg, (uint8_t *)conflict_items[idx].content_identifier,
                                        (uint16_t)conflict_items[idx].content_identifier_len);
                arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&conflict_items[idx].item_type);
                arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&conflict_items[idx].conflicting_type);
            }
        }
    }

    ((APPURCMGetConflictItemsCb)clbk_fp)(conflict_items, no_of_items);

    FreeConflictItems(conflict_items, no_of_items);
}

static void FreeConflictItems(URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items)
{
    USHORT idx = 0;

    if (NULL != conflict_items)
    {
        for (idx = 0; idx < no_of_items; idx++)
        {
            if (conflict_items[idx].content_identifier)
            {
                IPCUtil_MEMMAN_FreeStaticP(conflict_items[idx].content_identifier);
                conflict_items[idx].content_identifier = NULL;
            }
        }
        IPCUtil_MEMMAN_FreeStaticP(conflict_items);
    }
}

