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
*  Project Name        :  AppEngine
*  Task/Module Name    :  Register Listeners to AppEngine
*  File Name           :
*  Author              :  ArunPrasad R
*  Originated          :
*
*  Description         :  Register Listeners to AppEngine. When listener gets
*                         triggered will send message to Client.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include "nds/xstd.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apicontext.h"
#include "apiipc.h"
#include "locator.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "apiipc.h"
#include "locator.h"
#include "applog.h"
#include "ofs.h"

/* AppEngine */
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "ofsserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static void NotifyFileAcquiredStatusToClient(OFS_FILE_ACQUIRED_STATUS file_status);

SYSTEM_STATUS ENGAPIOfsObjectOpenSync_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    const UBYTE *object_name;
    UBYTE *open_mode;
    UBYTE *file_base;
    ULONG size;
    UBYTE *out_file_base;
    const uint8_t *arg = pl;
    OBJ_TAG object_tag;
    uint32_t msg_len = 0u;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectOpenSync_Stub"));
    /* DeSerialize manually to avoid copying. */
    object_name = (UBYTE *)arg;
    arg = arg + strlen((char *)object_name) + 1; /* Include null terminator */
    open_mode = (UBYTE *)arg;

    eng_status = ENGAPIOfsObjectOpenSync(object_name, open_mode, &file_base, &size, &object_tag);
    if (eng_status == OK)
    {
        EPGE_DBG(("ENGAPIOfsObjectOpenSync_Stub: ENGAPIOfsObjectOpenSync file_base [%p] size [%u] obj_tag [%#x]", file_base, size, object_tag));
        msg_len += IPCUtil_SizeofUint32(); /* STATUS  */
        msg_len += IPCUtil_SizeofUint32(); /* size  */
        msg_len += IPCUtil_SizeofUint32(); /* object_tag */

        status |= IPCUtil_AllocateMessage(msg, msg_len, 0);

        status |= IPCUtil_SerializeUint32(msg, eng_status);
        status |= IPCUtil_SerializeUint32(msg, size);
        status |= IPCUtil_SerializeUint32(msg, object_tag);

        OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);

        out_file_base = (UBYTE*)APPENGRPC_AllocSharedMemory(shm_key, size);
        if (out_file_base != NULL)
        {
            EPGE_DBG(("ENGAPIOfsObjectOpenSync_Stub: Shm Alloc Success key [%s] size [%u]", shm_key, size));
            memcpy(out_file_base, file_base, size);
            APPENGRPC_FlushSharedMemory(out_file_base, msg_len);
        }
        else
        {
            eng_status = ERR_OFS_INSUFFICIENT_MEMORY;
            EPGE_ERROR_DBG(("ENGAPIOfsObjectOpenSync_Stub: Shm Alloc Failed key [%s] size [%lu]", shm_key, size));
        }
    }

    if (eng_status != OK)
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
        EPGE_ERROR_DBG(("ENGAPIOfsObjectOpenSync_Stub: Error while calling ENGAPIOfsObjectOpenSync [%#x]", eng_status));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectOpenSync_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIOfsObjectOpen_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    const UBYTE *object_name;
    UBYTE *open_mode;
    ULONG size;
    const uint8_t *arg = pl;
    OBJ_TAG object_tag;
    uint32_t msg_len = 0u;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectOpen_Stub"));

    /* DeSerialize manually to avoid copying. */
    object_name = (UBYTE *)arg;
    arg = arg + strlen((char *)object_name) + 1; /* Include null terminator */
    open_mode = (UBYTE *)arg;
    arg = arg + strlen((char *)open_mode) + 1; /* Include null terminator */

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&size);

    eng_status = ENGAPIOfsObjectOpen(object_name, open_mode, size, &object_tag);
    if ((eng_status == OK)  || (eng_status == STATUS_ASYNCHRONOUS))
    {
        EPGE_DBG(("ENGAPIOfsObjectOpen_Stub: ENGAPIOfsObjectOpenSync obj_tag [%#x]", object_tag));
        msg_len += IPCUtil_SizeofUint32(); /* STATUS  */
        msg_len += IPCUtil_SizeofUint32(); /* object_tag */

        status |= IPCUtil_AllocateMessage(msg, msg_len, 0);

        status |= IPCUtil_SerializeUint32(msg, eng_status);
        status |= IPCUtil_SerializeUint32(msg, object_tag);

    }
    else
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
        EPGE_ERROR_DBG(("ENGAPIOfsObjectOpen_Stub: Error while calling ENGAPIOfsObjectOpenSync [%#x]", eng_status));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectOpen_Stub"));
    return status;
}


SYSTEM_STATUS ENGAPIOfsObjectReadData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status = ERROR;
    const uint8_t *arg = pl;
    uint32_t msg_len = 0;
    OBJ_TAG object_tag;
    ULONG bytes_to_read;
    ULONG sync_flag;
    ULONG bytes_read;
    UBYTE *shm_data;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectReadData_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&object_tag);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&bytes_to_read);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&sync_flag);

    OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, bytes_to_read);
    if (shm_data != NULL)
    {
        eng_status = ENGAPIOfsObjectReadData(object_tag, shm_data, bytes_to_read, sync_flag, &bytes_read);
        if (eng_status == OK)
        {
            msg_len += IPCUtil_SizeofUint32(); /* eng_status  */
            msg_len += IPCUtil_SizeofUint32(); /* bytes_read  */

            status |= IPCUtil_AllocateMessage(msg, msg_len, 0);

            status |= IPCUtil_SerializeUint32(msg, eng_status);
            status |= IPCUtil_SerializeUint32(msg, bytes_read);

            /* Flush shared memory, so that reader don't find any coherance */
            APPENGRPC_FlushSharedMemory(shm_data, bytes_read);
        }

       /* Unmap, don't delete shared memory link */
        APPENGRPC_UnmapSharedMemory(shm_key);
    }
    else
    {
        eng_status = ERR_OFS_INSUFFICIENT_MEMORY;
        EPGE_DBG(("ENGAPIOfsObjectReadData_Stub: Shared Memory Allocation Failed. size [%lu]", bytes_to_read));
    }

    if (eng_status != OK )
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
        EPGE_ERROR_DBG(("ENGAPIOfsObjectReadData_Stub: Error while calling ENGAPIOfsObjectReadData [%#x]", eng_status));
    }


    EPGE_EXIT_DBG(("ENGAPIOfsObjectReadData_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIOfsObjectWriteData_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status = ERROR;
    const uint8_t *arg = pl;
    uint32_t msg_len = 0;
    OBJ_TAG object_tag;
    ULONG bytes_to_write;
    ULONG sync_flag;
    ULONG bytes_written;
    UBYTE *shm_data;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectWriteData_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&object_tag);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&bytes_to_write);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&sync_flag);

    OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, bytes_to_write);
    if (shm_data != NULL)
    {
        eng_status = ENGAPIOfsObjectWriteData(object_tag, shm_data, bytes_to_write, sync_flag, &bytes_written);
        if (eng_status == OK)
        {
            msg_len += IPCUtil_SizeofUint32(); /* eng_status  */
            msg_len += IPCUtil_SizeofUint32(); /* bytes_written  */

            status |= IPCUtil_AllocateMessage(msg, msg_len, 0);

            status |= IPCUtil_SerializeUint32(msg, eng_status);
            status |= IPCUtil_SerializeUint32(msg, bytes_written);
        }

       /* Unmap, don't delete shared memory link */
        APPENGRPC_UnmapSharedMemory(shm_key);
    }
    else
    {
        eng_status = ERR_OFS_INSUFFICIENT_MEMORY;
        EPGE_DBG(("ENGAPIOfsObjectWriteData_Stub: Shared Memory Allocation Failed. size [%lu]", bytes_to_write));
    }

    if (eng_status != OK )
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
        EPGE_ERROR_DBG(("ENGAPIOfsObjectWriteData_Stub: Error while calling ENGAPIOfsObjectReadData [%#x]", eng_status));
    }


    EPGE_EXIT_DBG(("ENGAPIOfsObjectWriteData_Stub"));
    return status;

}

SYSTEM_STATUS ENGAPIOfsObjectSeek_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    const uint8_t *arg = pl;
    OBJ_TAG object_tag;
    OFS_SEEK_MODE whence;
    MW_LONG64 offset;
    uint32_t msg_len = 0u;

    memset(&offset,0x00,sizeof(MW_LONG64));

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectSeek_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&object_tag);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&whence);
    /* To avoid byte order issues, unmarshall low & high words separately */
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&offset.data[0]);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&offset.data[1]);

    eng_status = ENGAPIOfsObjectSeek(object_tag, whence, &offset);
    if (eng_status == OK)
    {
        msg_len += IPCUtil_SizeofUint32(); /* STATUS */
        msg_len += sizeof(MW_LONG64); /* offset */

        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status |= IPCUtil_SerializeUint32(msg, eng_status);
        status |= IPCUtil_SerializeUint32(msg, offset.data[0]);
        status |= IPCUtil_SerializeUint32(msg, offset.data[1]);

    }
    else
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectSeek_Stub"));
    return status;

}

SYSTEM_STATUS ENGAPIOfsObjectRemove_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    UBYTE *object_name;
    const uint8_t *arg = pl;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectRemove_Stub"));

    /* DeSerialize manually to avoid copying. */
    object_name = (UBYTE *)arg;

    eng_status = ENGAPIOfsObjectRemove(object_name);

    APPENGRPC_FillReturnStatus(msg, eng_status);

    EPGE_EXIT_DBG(("ENGAPIOfsObjectRemove_Stub"));
    return status;

}


SYSTEM_STATUS ENGAPIOfsObjectClose_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    const uint8_t *arg = pl;
    OBJ_TAG object_tag;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectClose_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&object_tag);

    eng_status = ENGAPIOfsObjectClose(object_tag);
    /* Unmap & Close shared memory, it is applicable only if scheme is file:/ */
    if (eng_status == OK)
    {
        OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);
        APPENGRPC_FreeSharedMemory(shm_key);
    }

    APPENGRPC_FillReturnStatus(msg, eng_status);
    EPGE_EXIT_DBG(("ENGAPIOfsObjectClose_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIOfsGetObjectAttributes_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    const uint8_t *arg = pl;
    uint32_t msg_len = 0u;
    OFS_OBJECT_ATTRIBUTES object_attr;
    UBYTE* file_path;

    EPGE_ENTRY_DBG(("ENGAPIOfsGetObjectAttributes_Stub"));

    /* DeSerialize manually to avoid copying. */
    file_path = (UBYTE *)arg;
    arg = arg + strlen((char *)file_path) + 1; /* Include null terminator */

    memset(&object_attr,0x00, sizeof(OFS_OBJECT_ATTRIBUTES));
    eng_status = ENGAPIOfsGetObjectAttributes(file_path, &object_attr);
    if (eng_status == OK)
    {
        msg_len += IPCUtil_SizeofUint32(); /* STATUS */
        msg_len += sizeof(OFS_OBJECT_ATTRIBUTES);

        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status |= IPCUtil_SerializeUint32(msg, eng_status);
        status |= IPCUtil_SerializeUint32(msg, object_attr.object_size.data[0]);
        status |= IPCUtil_SerializeUint32(msg, object_attr.object_size.data[1]);
        status |= IPCUtil_SerializeUint32(msg, object_attr.objformat);
        status |= IPCUtil_SerializeUint32(msg, object_attr.mode);
        status |= IPCUtil_SerializeUint32(msg, object_attr.last_modified.mutc);
        status |= IPCUtil_SerializeUint16(msg, object_attr.last_modified.mjd);
        EPGE_DBG(("ENGAPIOfsGetObjectAttributes_Stub: file_path [%s] file_size low[%ld] high[%ld]", file_path,object_attr.object_size.data[0], object_attr.object_size.data[1]));
    }
    else
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
        EPGE_ERROR_DBG(("ENGAPIOfsGetObjectAttributes_Stub: Error while calling ENGAPIOfsGetObjectAttributes [%#x]", eng_status));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsGetObjectAttributes_Stub"));
    return status;

}

SYSTEM_STATUS ENGAPIOfsReadStartUrlTriggerPayload_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_OK;
    STATUS eng_status;
    const uint8_t *arg = pl;
    TAG tag;
    UBYTE ptr_len = 0;
    uint32_t msg_len = 0u;
    UBYTE url [256] = {0}; /* since the type of ptr_len(client side) is UBYTE, max size is 256 */

    EPGE_ENTRY_DBG(("ENGAPIOfsReadStartUrlTriggerPayload_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t*)&tag);
    arg = IPCUtil_DeserializeUint8(arg, (uint8_t*)&ptr_len);

    eng_status = APIOfsReadStartUrlTriggerPayload(tag, url, ptr_len);
    if (eng_status == OK)
    {
        msg_len += IPCUtil_SizeofUint32();
        msg_len += ptr_len;

        IPCUtil_AllocateMessage(msg, msg_len, 0);

        status |= IPCUtil_SerializeUint32(msg, eng_status);
        status |= IPCUtil_SerializeString(msg, (uint8_t*)url);
        EPGE_DBG(("ENGAPIOfsReadStartUrlTriggerPayload_Stub: url [%s]", url));
    }
    else
    {
        APPENGRPC_FillReturnStatus(msg, eng_status);
        EPGE_ERROR_DBG(("ENGAPIOfsReadStartUrlTriggerPayload_Stub: Error while calling APIOfsReadStartUrlTriggerPayload [%#x]", eng_status));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsReadStartUrlTriggerPayload_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIOfsGetCommLinkState_Stub(uint32_t msg_id, uint8_t *pl,
                                             uint32_t pl_sz, IPCUtil_Message *msg)
{
    uint32_t msg_len = 0u;
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    COMM_LINK_STATE link_state = COMM_LINK_ERROR;
    COMM_LINK_IF_TYPE comm_link_type = -1;
    UBYTE if_device_no = 0;
    uint32_t device_no = 0;

    EPGE_ENTRY_DBG(("ENGAPIOfsGetCommLinkState_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&comm_link_type,
                                            sizeof(COMM_LINK_IF_TYPE));
    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &device_no);
    if_device_no = (UBYTE)device_no;

    api_status = APIOfsGetCommLinkState(comm_link_type, if_device_no, &link_state);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(COMM_LINK_STATE);

    IPCUtil_AllocateMessage(msg, msg_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t*)&link_state,
                                    sizeof(COMM_LINK_STATE));

    EPGE_EXIT_DBG(("ENGAPIOfsGetCommLinkState_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIOfsRegisterClient_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    EPGE_ENTRY_DBG(("ENGAPIOfsRegisterClient_Stub"));

    if (reg == TRUE)
    {
        EPGE_DBG(("ENGAPIOfsRegisterClient_Stub:"
            "Register Ofs Client"));
        ENGAPIOfsRegisterClient(NotifyFileAcquiredStatusToClient);
    }
    else
    {
        EPGE_DBG(("ENGAPIOfsRegisterClient_Stub:"
            "Remove Registered Ofs Client"));
        ENGAPIOfsRegisterClient(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_EXIT_DBG(("ENGAPIOfsRegisterClient_Stub"));
    return SYSTEM_STATUS_OK;
}

static void NotifyFileAcquiredStatusToClient(OFS_FILE_ACQUIRED_STATUS file_status)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;

    EPGE_ENTRY_DBG(("NotifyFileAcquiredStatusToClient"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(OFS_FILE_ACQUIRED_STATUS);

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_OBJECT_ACQUIRED_STATUS);
    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&file_status, sizeof(OFS_FILE_ACQUIRED_STATUS));
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("NotifyFileAcquiredStatusToClient"));
}
