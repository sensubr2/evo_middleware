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
*  File Name           :  bmaiclient.c                                 *
*  Author              :  Stephen Dan                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  BMail IPC client module                      *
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
#include "system_common.h"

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


//header file for IPC support
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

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

typedef void (*BMailStatusHandler)(UBYTE BmailStatus);

/*********************** Declaration**********************************/

void BMAILCLIENT_BmailStatusHandlerStub(void *payload, void *clbk_fp);

/*********************** Definition**********************************/

STATUS ENGAPIBmailGetCurrentBmailStatus(_out_ BMAIL_STATUS_IMPL *bmail_status)
{
    IPCUtil_Message msg     = {0};
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBmailGetCurrentBmailStatus Entry"));

    if( NULL != bmail_status )
    {
        msg_out_len += sizeof(BMAIL_STATUS_IMPL);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_GET_CURRENT_BMAIL_STATUS;

        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)bmail_status, sizeof(BMAIL_STATUS_IMPL));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIBmailGetCurrentBmailStatus Exit"));

	return api_status;
}

UBYTE* ENGAPIBmailGetMsg(_in_ USHORT BmailID, _in_ UBYTE tag)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    uint32_t api_status     = ERROR;
	UBYTE *pRetMsg          = NULL;
	UBYTE *shm_data         = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};

    static UBYTE bmail_msg_buffer[BMAIL_MAX_MSG_LEN];

	EPGE_ENTRY_DBG(("ENGAPIBmailGetMsg Entry"));

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_BMAIL_GET_MSG, 0);
    shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory(shm_key, (ULONG)BMAIL_MAX_MSG_LEN);
    if (shm_data != NULL)
    {
        msg_in_len  += sizeof(USHORT);
        msg_in_len  += sizeof(UBYTE);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeUint16(&msg, BmailID);
        status |= IPCUtil_SerializeUint8(&msg, tag);

        if(status != SERIALIZE_OK)
        {
            EPGE_DBG(("Serialize data failed, status %d.", status));
        }
        else
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_BMAIL_GET_MSG;

            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == api_status)
            {
                memcpy(bmail_msg_buffer, shm_data, BMAIL_MAX_MSG_LEN);
                pRetMsg = bmail_msg_buffer;
            }
        }

        IPCUtil_FreeMessage(&msg);
        APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
    }
    else
    {
        status = ERROR;
        EPGE_ERROR_DBG(("ENGAPIBmailGetMsg: Shared Memory Allocation Failed. size [%lu]", BMAIL_MAX_MSG_LEN));

    }

    EPGE_EXIT_DBG(("ENGAPIBmailGetMsg Exit"));

	return pRetMsg;

}

STATUS ENGAPIBmailDeleteBmail(_in_ USHORT BmailID , _in_ BOOLEAN is_lock_required)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBmailDeleteBmail Entry"));

    msg_in_len  += sizeof(USHORT);
    msg_in_len  += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    status = IPCUtil_SerializeUint16(&msg, BmailID);
    status |= IPCUtil_SerializeData(&msg, (uint8_t *)&is_lock_required, sizeof(BOOLEAN));

    if(status != SERIALIZE_OK)
    {
        EPGE_DBG(("Serialize data failed, status %d.", status));
    }
    else
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_BMAIL_DELETE_BMAIL;

        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIBmailDeleteBmail Exit"));

    return api_status;
}

/*Get the table of bmail id's which is filtered based on bmail_filter*/
STATUS ENGAPIBmailCreateBmailList(_in_ USHORT filter, _in_ USHORT* destArray, _in_ USHORT slotMask, _in_ USHORT destArrayLen, _out_ USHORT *bmail_list_len)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBmailCreateBmailList Entry"));

    msg_in_len  += IPCUtil_SizeofUint16();
    msg_in_len  += IPCUtil_SizeofUint16();
    msg_in_len  += destArrayLen * IPCUtil_SizeofUint16();
    msg_out_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    status = IPCUtil_SerializeUint16(&msg, filter);
    status |= IPCUtil_SerializeUint16(&msg, destArrayLen);
    status |= IPCUtil_SerializeData(&msg, (uint8_t *)destArray, destArrayLen * IPCUtil_SizeofUint16());
    status |= IPCUtil_SerializeUint16(&msg, slotMask);

    if(status != SERIALIZE_OK)
    {
        EPGE_DBG(("Serialize data failed, status %d.", status));
    }
    else
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_BMAIL_CREATE_BMAIL_LIST;

        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        if (OK == api_status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint16(args, bmail_list_len);
        }
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIBmailCreateBmailList Exit"));

    return api_status;
}

STATUS ENGAPIBmailGetBmailIdList(_out_ USHORT **ids)
{
    IPCUtil_Message msg     = {0};
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBmailGetBmailIdList Entry"));

    static  USHORT cached_bmail_id_list[NUMBER_OF_BMAIL_SLOTS] ;

    msg_out_len += NUMBER_OF_BMAIL_SLOTS * IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_BMAIL_GET_BMAIL_ID_LIST;

    api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    if (OK == api_status)
    {
        args = IPCUtil_GetOutBuffer(&msg);
        args = IPCUtil_DeSerializeData(args, (uint8_t *)cached_bmail_id_list, NUMBER_OF_BMAIL_SLOTS * IPCUtil_SizeofUint16());
        *ids = cached_bmail_id_list;
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIBmailGetBmailIdList Exit"));

    return api_status;
}

STATUS ENGAPIBmailMarkBmailAsRead(_in_ USHORT BmailID, _in_ BOOLEAN is_lock_required)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBmailMarkBmailAsRead Entry"));

    msg_in_len  += IPCUtil_SizeofUint16();
    msg_in_len  += sizeof(BOOLEAN);

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    status = IPCUtil_SerializeUint16(&msg, BmailID);
    status |= IPCUtil_SerializeData(&msg, (uint8_t *)&is_lock_required, sizeof(BOOLEAN));

    if(status != SERIALIZE_OK)
    {
        EPGE_DBG(("Serialize data failed, status %d.", status));
    }
    else
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_BMAIL_MARK_BMAIL_AS_READ;

        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIBmailMarkBmailAsRead Exit"));

    return api_status;
}

STATUS ENGAPIBmailGetBmail(_in_out_ BMAIL *bmail)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;
    const uint8_t *args     = NULL;
    uint32_t api_status     = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBmailGetBmail Entry"));

    if( NULL != bmail )
    {
        msg_in_len  += IPCUtil_SizeofUint16();
        msg_out_len +=  sizeof(BMAIL);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        status = IPCUtil_SerializeUint16(&msg, bmail->bmail_id);

        if(status != SERIALIZE_OK)
        {
            EPGE_DBG(("Serialize data failed, status %d.", status));
        }
        else
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_BMAIL_GET_BMAIL;

            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)bmail, sizeof(BMAIL));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIBmailGetBmail Exit"));

    return api_status;
}

void ENGAPIBmailRegisterBmailStatusHandler(_in_ void (*clbk)(UBYTE))
{
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_BMAIL_STATUS, clbk);
}

void BMAILCLIENT_BmailStatusHandlerStub(void *payload, void *clbk_fp)
{
    const uint8_t *arg = payload;
    UBYTE bmail_status;

    arg = IPCUtil_DeserializeUint8(arg, &bmail_status);

    ((BMailStatusHandler)clbk_fp)(bmail_status);
}

#endif /* FEATURE_BMAIL */

