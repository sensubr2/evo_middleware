/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  System setting Module
*  File Name           :
*  Author              :  ArunPrasad R
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with System Module                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:   mitritiusj  $$Date:   May 9 2012 18:49:02  $ *
*                                                                             *
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "apitype.h"
#include "apinvram.h"
#include "apievent.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiipc.h"
#include "locator.h"

#include "appbase.h"
#include "memcfg.h"
#include "appbase.h"
#include "applog.h"
#include "ofs.h"

#include "appengrpc.h"
#include "appengrpcclient.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

STATUS ENGAPIOfsObjectOpenSync(const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};
    const uint8_t *args;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectOpenSync"));
    if (object_name != NULL && open_mode != NULL && file_base != NULL && object_tag != NULL)
    {

        /* Data packed as,
         *      object_name - UBYTE *(uint8_t *)
         *      open_mode - UBYTE *(uint8_t *)
         */
        msg_in_len += strlen((char*)object_name) + 1;
        msg_in_len += strlen((char*)open_mode) + 1;

        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();
        msg_out_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_OPEN_SYNC;

        IPCUtil_SerializeString(&msg, (uint8_t*)object_name);
        IPCUtil_SerializeString(&msg, (uint8_t*)open_mode);

        EPGE_DBG(("ENGAPIOfsObjectOpenSync: APPENGRPCCLIENT_SendMsgToServer object_name [%s] open_mode [%s]",object_name, open_mode));;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (status == OK)
        {
            /* Data packed as,
             *      status - STATUS(uint32_t)
             *      file_size - ULONG(uint32_t)
             *      object_tag - OBJ_TAG(uint32_t)
             */
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)size);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)object_tag);
            OFS_CREATE_SHARED_MEMORY_KEY(shm_key, *object_tag);
            *file_base = (UBYTE*)APPENGRPC_MapSharedMemory(shm_key, *size);
            /* Close Server side mapped memory */
            if (*file_base == NULL)
            {
                ENGAPIOfsObjectClose(*object_tag);
                status = ERR_OFS_INSUFFICIENT_MEMORY;
                EPGE_ERROR_DBG(("ENGAPIOfsObjectOpenSync: Unable to map shared memory. size [%d]", *size));
            }

            /* Control of freeing the message is given to the caller, it will be done
             * when calling ENGAPIOfsObjectClose().
             */
            EPGE_DBG(("ENGAPIOfsObjectOpenSync: file_size [%lu] file_base [%p] object_tag [%lu] shm_key [%s]", *size, *file_base, *object_tag, shm_key));
        }
        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsObjectOpenSync: Invalid Args object_name [%p] open_mode [%p] file_base [%p] object_tag [%p]", object_name, open_mode, file_base, object_tag));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectOpenSync"));
    return status;
}

STATUS ENGAPIOfsObjectOpen(const UBYTE *object_name, UBYTE *open_mode, ULONG size, OBJ_TAG *object_tag)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};
    const uint8_t *args;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectOpen"));
    if (object_name != NULL && open_mode != NULL && object_tag != NULL)
    {

        /* Data packed as,
         *      object_name - UBYTE *(uint8_t *)
         *      open_mode - UBYTE *(uint8_t *)
         */
        msg_in_len += strlen((char*)object_name) + 1;
        msg_in_len += strlen((char*)open_mode) + 1;
        msg_in_len += IPCUtil_SizeofUint32();

        msg_out_len += IPCUtil_SizeofUint32(); /* status */
        msg_out_len += IPCUtil_SizeofUint32(); /* obj_tag */

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_OPEN;

        IPCUtil_SerializeString(&msg, (uint8_t*)object_name);
        IPCUtil_SerializeString(&msg, (uint8_t*)open_mode);
        IPCUtil_SerializeUint32(&msg, size);

        EPGE_DBG(("ENGAPIOfsObjectOpen: APPENGRPCCLIENT_SendMsgToServer object_name [%s] open_mode [%s] size [%lu]",object_name, open_mode, size));;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if ((status == OK) || (status == STATUS_ASYNCHRONOUS))
        {
            /* Data packed as,
             *      status - STATUS(uint32_t)
             *      file_size - ULONG(uint32_t)
             *      object_tag - OBJ_TAG(uint32_t)
             */
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)object_tag);
            EPGE_DBG(("ENGAPIOfsObjectOpen: object_tag [%lu]", *object_tag));
        }
        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsObjectOpen: Invalid Args object_name [%p] open_mode [%p] object_tag [%p]", object_name, open_mode, object_tag));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectOpen"));
    return status;
}

STATUS ENGAPIOfsObjectClose(OBJ_TAG object_tag)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len, msg_out_len;
    IPCUtil_Message msg = {0};
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectClose"));

    msg_in_len = IPCUtil_SizeofUint32();
    msg_out_len = IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
    IPCUtil_SerializeUint32(&msg, object_tag);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_CLOSE;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    if (status == OK)
    {
        OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);
        APPENGRPC_UnmapSharedMemory(shm_key);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPIOfsObjectClose"));
    return status;
}

STATUS ENGAPIOfsObjectReadData(OBJ_TAG object_tag, UBYTE *buffer, ULONG bytes_to_read, BOOLEAN sync_flag, ULONG *bytes_read)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};
    const uint8_t *args;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];
    UBYTE* shm_data;
    ULONG no_of_byte_read;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectReadData"));

    if (bytes_to_read != 0 && buffer != NULL)
    {
        OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);
        shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory(shm_key, bytes_to_read);
        if (shm_data != NULL)
        {
            msg_in_len += IPCUtil_SizeofUint32(); /* object_tag */
            msg_in_len += IPCUtil_SizeofUint32(); /* bytes_to_read */
            msg_in_len += IPCUtil_SizeofUint32(); /* sync_flag */


            msg_out_len += IPCUtil_SizeofUint32(); /* status */
            msg_out_len += IPCUtil_SizeofUint32(); /* bytes_read */

            IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_READ_DATA;

            IPCUtil_SerializeUint32(&msg, object_tag);
            IPCUtil_SerializeUint32(&msg, bytes_to_read);
            IPCUtil_SerializeUint32(&msg, sync_flag);

            EPGE_DBG(("ENGAPIOfsObjectReadData: file_id [%#x] buffer [%p]  bytes_to_read [%lu] sync_flag[%d]", object_tag, buffer, bytes_to_read, sync_flag));
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (status == OK)
            {
                /* Data packed as,
                 *      status - STATUS(uint32_t)
                 */

                args = IPCUtil_GetOutBuffer(&msg);
                /* Get number of bytes actually read */
                args = IPCUtil_DeserializeUint32(args, (uint32_t*)&no_of_byte_read);
                /* Copy from shared memory to user memory */
                memcpy(buffer, shm_data, no_of_byte_read);

                if (bytes_read != NULL)
                {
                    *bytes_read = no_of_byte_read;
                }
            }

            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory(shm_key);
        }
        else
        {
            status = ERR_OFS_INSUFFICIENT_MEMORY;
            EPGE_ERROR_DBG(("ENGAPIOfsObjectReadData: Shared Memory Allocation Failed. size [%lu]", bytes_to_read));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsObjectReadData: Invalid Args buffer [%p] bytes_to_read [%lu]",buffer, bytes_to_read));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectReadData"));
    return status;
}

STATUS ENGAPIOfsObjectWriteData(OBJ_TAG object_tag, const UBYTE *buffer, ULONG bytes_to_write, BOOLEAN sync_flag, ULONG *bytes_written)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};
    const uint8_t *args;
    UBYTE shm_key [OFS_SHARED_MEM_KEY_SIZE];
    UBYTE* shm_data;
    ULONG no_of_bytes_written;

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectWriteData"));

    if (bytes_to_write != 0 && buffer != NULL)
    {
        OFS_CREATE_SHARED_MEMORY_KEY(shm_key, object_tag);
        shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory(shm_key, bytes_to_write);
        if (shm_data != NULL)
        {
            msg_in_len += IPCUtil_SizeofUint32(); /* object_tag */
            msg_in_len += IPCUtil_SizeofUint32(); /* bytes_to_write */
            msg_in_len += IPCUtil_SizeofUint32(); /* sync_flag */


            msg_out_len += IPCUtil_SizeofUint32(); /* status */
            msg_out_len += IPCUtil_SizeofUint32(); /* bytes_written */

            IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_WRITE_DATA;

            IPCUtil_SerializeUint32(&msg, object_tag);
            IPCUtil_SerializeUint32(&msg, bytes_to_write);
            IPCUtil_SerializeUint32(&msg, sync_flag);

            /* Copy from user memory to shared memory */
            memcpy(shm_data, buffer, bytes_to_write);
            /* Flush shared memory, so that reader don't find any coherance */
            APPENGRPC_FlushSharedMemory(shm_data, bytes_to_write);

            EPGE_DBG(("ENGAPIOfsObjectWriteData: file_id [%#x] buffer [%p]  bytes_to_write [%lu] sync_flag[%d]", object_tag, buffer, bytes_to_write, sync_flag));
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (status == OK)
            {
                /* Data packed as,
                 *      status - STATUS(uint32_t)
                 */

                args = IPCUtil_GetOutBuffer(&msg);
                /* Get number of bytes actually read */
                args = IPCUtil_DeserializeUint32(args, (uint32_t*)&no_of_bytes_written);
                if (bytes_written != NULL)
                {
                    *bytes_written = no_of_bytes_written;
                }
            }
            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory(shm_key);
        }
        else
        {
            status = ERR_OFS_INSUFFICIENT_MEMORY;
            EPGE_ERROR_DBG(("ENGAPIOfsObjectWriteData: Shared Memory Allocation Failed. size [%lu]", bytes_to_write));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsObjectWriteData: Invalid Args size [%p] data [%p]",bytes_to_write, buffer));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectWriteData"));
    return status;
}

STATUS ENGAPIOfsObjectSeek(OBJ_TAG object_tag, OFS_SEEK_MODE whence, MW_LONG64 *poffset)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    const uint8_t *args;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectSeek"));

    if (poffset != NULL)
    {

        msg_in_len += IPCUtil_SizeofUint32(); /* object_tag */
        msg_in_len += IPCUtil_SizeofUint32(); /* whence */
        msg_in_len += sizeof(MW_LONG64); /* offset */

        msg_out_len += IPCUtil_SizeofUint32(); /* status */
        msg_out_len += sizeof(MW_LONG64); /* offset */

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        IPCUtil_SerializeUint32(&msg, object_tag);
        IPCUtil_SerializeUint32(&msg, whence);
        /* To avoid byte order issues, marshall low & high words separately */
        IPCUtil_SerializeUint32(&msg, poffset->data[0]);
        IPCUtil_SerializeUint32(&msg, poffset->data[1]);

        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_SEEK;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (status == OK)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&poffset->data[0]);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&poffset->data[1]);
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectSeek"));
    return status;

}

STATUS ENGAPIOfsObjectRemove (const UBYTE *object_name)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};

    EPGE_ENTRY_DBG(("ENGAPIOfsObjectRemove"));

    if (object_name != NULL)
    {
        msg_in_len += strlen((char*)object_name) + 1; /* file_name */
        msg_out_len += IPCUtil_SizeofUint32(); /* status */

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_OBJECT_REMOVE;

        IPCUtil_SerializeString(&msg, (uint8_t*)object_name);

        EPGE_DBG(("ENGAPIOfsObjectRemove: object_name [%s]", object_name));

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsObjectRemove: Invalid Args object_name is NULL"));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsObjectRemove"));

    return status;
}


STATUS ENGAPIOfsGetObjectAttributes (UBYTE *file_path, OFS_OBJECT_ATTRIBUTES *object_attr)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    uint32_t msg_in_len = 0u, msg_out_len = 0u;
    IPCUtil_Message msg = {0};
    const uint8_t *args;

    EPGE_ENTRY_DBG(("ENGAPIOfsGetObjectAttributes"));

    if (file_path != NULL && object_attr != NULL)
    {
        msg_in_len += strlen((char*)file_path) + 1; /* file_name */

        msg_out_len += IPCUtil_SizeofUint32(); /* status */
        msg_out_len += sizeof(OFS_OBJECT_ATTRIBUTES); /* OFS_OBJECT_ATTRIBUTES */

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_GET_OBJECT_ATTRIBUTES;

        IPCUtil_SerializeString(&msg, (uint8_t*)file_path);
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (status == OK)
        {
            /* Data packed as,
             *      status - STATUS(uint32_t)
             */

            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&object_attr->object_size.data[0]);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&object_attr->object_size.data[1]);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&object_attr->objformat);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&object_attr->mode);
            args = IPCUtil_DeserializeUint32(args, (uint32_t*)&object_attr->last_modified.mutc);
            args = IPCUtil_DeserializeUint16(args, (uint16_t*)&object_attr->last_modified.mjd);
            EPGE_DBG(("ENGAPIOfsGetObjectAttributes: file_path [%s] file_size low[%ld] high[%ld]", file_path,object_attr->object_size.data[0], object_attr->object_size.data[1]));
        }
        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsGetObjectAttributes: Invalid Args file_path [%p] object_attr [%p]",file_path,object_attr));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsGetObjectAttributes"));
    return status;
}

STATUS ENGAPIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len)
{
    STATUS status = ERR_OFS_INVALID_PARAMETER;
    const uint8_t *args;
    uint32_t msg_in_len, msg_out_len;
    IPCUtil_Message msg = {0};

    EPGE_ENTRY_DBG(("ENGAPIOfsReadStartUrlTriggerPayload"));

    if (ptr != NULL && ptr_len > 0)
    {
        msg_in_len = IPCUtil_SizeofUint32(); /* tag */
        msg_in_len += IPCUtil_SizeofUint32(); /* ptr_len */

        msg_out_len = IPCUtil_SizeofUint32(); /* status */
        msg_out_len += ptr_len; /* url as uint8_t [ptr_len] */

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);
#ifdef ENABLE_LP64_SUPPORT
        IPCUtil_SerializeUintptr_t(&msg, (uintptr_t)tag);
#else
        IPCUtil_SerializeUint32(&msg, (uint32_t)tag);
#endif
        IPCUtil_SerializeUint32(&msg, ptr_len);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_READ_START_URL_TRIGGER_PAYLOAD;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (status == OK)
        {
          /* Data packed as,
             *      status - STATUS(uint32_t)
             *      ptr - uint8_t[]
             */
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeString(args, ptr);
            EPGE_DBG(("ENGAPIOfsReadStartUrlTriggerPayload: tag [%#x] url [%s]",tag, ptr));
        }
        else
        {
            EPGE_DBG(("ENGAPIOfsReadStartUrlTriggerPayload: IPC Send Sync Message Failed"));
        }

        IPCUtil_FreeMessage(&msg);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIOfsReadStartUrlTriggerPayload: Invalid Args ptr [%p] ptr_len [%p]",ptr,ptr_len));
    }

    EPGE_EXIT_DBG(("ENGAPIOfsReadStartUrlTriggerPayload"));

    return status;
}

STATUS ENGAPIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                                UBYTE if_device_no,
                                COMM_LINK_STATE* comm_link_state)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0u;
    const uint8_t *args  = NULL;
    STATUS status        = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIOfsGetCommLinkState"));

    if (comm_link_state != NULL)
    {
        msg_len += sizeof(COMM_LINK_IF_TYPE);
        msg_len += IPCUtil_SizeofUint32();
        msg_out_len += sizeof(COMM_LINK_STATE) ;

        IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

        stat = IPCUtil_SerializeData(&msg, (uint8_t*)&comm_link_type,
                                     sizeof(COMM_LINK_IF_TYPE));
        stat |= IPCUtil_SerializeUint32(&msg, if_device_no);

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_OFS_GET_COMM_LINK_STATE;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (status == OK)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)comm_link_state,
                            sizeof(COMM_LINK_STATE));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d.",stat));
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIOfsGetCommLinkState"));
    return status;
}
void ENGAPIOfsRegisterClient (FileAcquiredStatusClbk clbk)
{
	
    EPGE_ENTRY_DBG(("ENGAPIOfsRegisterClient"));

    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_OBJECT_ACQUIRED_STATUS, clbk);

    EPGE_EXIT_DBG(("ENGAPIOfsRegisterClient"));
}

void OFSCLIENT_RegisterClientHandlerStub(_in_ void *payload, _in_ void *clbk_fp)
{
    OFS_FILE_ACQUIRED_STATUS file_status;
    const uint8_t *args = payload;

    EPGE_ENTRY_DBG(("OFSCLIENT_RegisterClientHandlerStub"));
    args = IPCUtil_DeSerializeData(args, (uint8_t *)&file_status, sizeof(OFS_FILE_ACQUIRED_STATUS));

	((FileAcquiredStatusClbk)clbk_fp)(file_status);

    EPGE_EXIT_DBG(("OFSCLIENT_RegisterClientHandlerStub"));
}

