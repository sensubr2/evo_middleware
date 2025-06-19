/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Application Utility information module              *
*  File Name           :  bmaiserver.c                                 *
*  Author              :  Stephen Dan                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  BMail IPC server module                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  ---------------------------------------------------------------------------*
*  $Revision:   1.00  $$Author:     $$Date:                                   *
*                                                                             *
*******************************************************************************/

#include "type.h"

#ifdef FEATURE_BMAIL
#include "string.h"
#include "device.h"

#include "xtv1_037.h"
#include "system_common.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "apimodem.h"
#include "apiofs.h"
#include "apiprov.h"
#include "appmgr.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "dvbsim.h"
#include "bmail.h"
#include "transportstream.h"
#include "networksearch.h"
#include "stream.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"
#ifdef FEATURE_PROMO_EX_SUPPORT
#include "promoinfo.h"
#endif

/* For Logger */
#include "applog.h"

#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcserver.h"

#include "bmailserver.h"


/* generalizing the debug macro for this file */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_BMAIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static void NotifyBMailStatusToClient(_in_ UBYTE bmail_status);

SYSTEM_STATUS ENGAPIBmailGetCurrentBmailStatus_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = ERROR;

    BMAIL_STATUS_IMPL bmail_status;


    api_status = ENGAPIBmailGetCurrentBmailStatus(&bmail_status);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BMAIL_STATUS_IMPL);
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    if(OK == api_status)
    {
        status |= IPCUtil_SerializeData(msg, (uint8_t *)&bmail_status, sizeof(BMAIL_STATUS_IMPL));
    }

    return status;
}

SYSTEM_STATUS ENGAPIBmailGetMsg_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_OK;
    STATUS api_status       = OK;
    USHORT BmailID;
    UBYTE  tag;
    UBYTE* pMsg             = NULL;
    UBYTE* shm_data         = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &BmailID);
    pl = (uint8_t *)IPCUtil_DeserializeUint8(pl, &tag);

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_BMAIL_GET_MSG, 0);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, (ULONG)BMAIL_MAX_MSG_LEN);
    if (shm_data != NULL)
    {
        pMsg = ENGAPIBmailGetMsg(BmailID, tag);

        if(NULL != pMsg)
        {
            memcpy((uint8_t *)shm_data, (uint8_t *)pMsg, BMAIL_MAX_MSG_LEN);

            /* Flush shared memory, so that reader don't find any coherance */
            APPENGRPC_FlushSharedMemory(shm_data, BMAIL_MAX_MSG_LEN);
        }
        else
        {
            api_status = ERROR;
            EPGE_DBG(("ENGAPIBmailGetMsg_Stub, NULL msg returned."));
        }

        /* Unmap, don't delete shared memory link */
         APPENGRPC_UnmapSharedMemory(shm_key);
    }
    else
    {
        api_status = ERROR;
        EPGE_DBG(("ENGAPIBmailGetMsg_Stub: Shared Memory Mapping Failed. size [%lu]", BMAIL_MAX_MSG_LEN));

    }

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    return status;
}

SYSTEM_STATUS ENGAPIBmailDeleteBmail_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    STATUS api_status   = OK;

    USHORT BmailID;
    BOOLEAN is_lock_required;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &BmailID);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&is_lock_required, sizeof(BOOLEAN));

    api_status = ENGAPIBmailDeleteBmail(BmailID, is_lock_required);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

SYSTEM_STATUS ENGAPIBmailCreateBmailList_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = OK;

    USHORT filter;
    USHORT* destArray = NULL;
    USHORT slotMask;
    USHORT destArrayLen;
    USHORT bmail_list_len;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &filter);
    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &destArrayLen);
    destArray = APIMalloc(destArrayLen * sizeof(USHORT) );
    if((NULL != destArray) || (0 == destArrayLen))
    {
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)destArray, destArrayLen*sizeof(USHORT) );
        pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &slotMask);

        api_status = ENGAPIBmailCreateBmailList(filter, destArray, slotMask, destArrayLen, &bmail_list_len);

        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint16();
        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status = IPCUtil_SerializeUint32( msg, api_status );
        if(OK == api_status)
        {
            status = IPCUtil_SerializeUint16( msg, bmail_list_len );
        }
    }

    if(destArray != NULL) APIFree(destArray);

    return status;
}

SYSTEM_STATUS ENGAPIBmailGetBmailIdList_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = OK;

    USHORT* bmail_id_list;

    api_status = ENGAPIBmailGetBmailIdList(&bmail_id_list);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += NUMBER_OF_BMAIL_SLOTS * IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32( msg, api_status );
    if(OK == api_status)
    {
        status = IPCUtil_SerializeData( msg, (uint8_t *)bmail_id_list, NUMBER_OF_BMAIL_SLOTS * IPCUtil_SizeofUint16());
    }

    return status;
}

SYSTEM_STATUS ENGAPIBmailMarkBmailAsRead_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    STATUS api_status   = OK;

    USHORT BmailID;
    BOOLEAN is_lock_required;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &BmailID);
    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&is_lock_required, sizeof(BOOLEAN));

    api_status = ENGAPIBmailMarkBmailAsRead(BmailID, is_lock_required);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}

SYSTEM_STATUS ENGAPIBmailGetBmail_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    uint32_t msg_len    = 0u;
    STATUS api_status   = OK;

    BMAIL bmail;

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, &bmail.bmail_id);

    api_status = ENGAPIBmailGetBmail(&bmail);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(BMAIL);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32( msg, api_status );
    if(OK == api_status)
    {
        status |= IPCUtil_SerializeData( msg, (uint8_t *)&bmail, sizeof(BMAIL) );
    }

    return status;
}

SYSTEM_STATUS ENGAPIBmailRegisterBmailStatusHandler_Stub(BOOLEAN reg,
                                                        uint8_t *pl,
                                                        uint32_t pl_sz,
                                                        IPCUtil_Message *msg)
{
    if(TRUE == reg)
    {
        ENGAPIBmailRegisterBmailStatusHandler(NotifyBMailStatusToClient);
    }
    else
    {
        ENGAPIBmailRegisterBmailStatusHandler(NULL);
    }

    return SYSTEM_STATUS_OK;
}

static void NotifyBMailStatusToClient(_in_ UBYTE bmail_status)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint8();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_BMAIL_STATUS);
    stat |= IPCUtil_SerializeUint8(&msg, bmail_status);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }
    IPCUtil_FreeMessage(&msg);
}

#endif /* FEATURE_BMAIL */

