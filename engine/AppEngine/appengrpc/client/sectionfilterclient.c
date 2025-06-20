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
*  Task/Module Name    :  Section Filtering RPC client                        *
*  File Name           :  sectionfilterclient.c                               *
*  Author              :  Jason Cui                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Section Filtering request    *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#include <time.h>
#include <string.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "locator.h"
#include "apisectn.h"

/* AppEngine includes */
#include "sectionfilter.h"

/* RPC includes */
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ENTRY_DBG(params)
    #define EPGE_EXIT_DBG(params)
#endif

extern void SECTIONFILTERCLIENT_HandlerStub(void *payload, void *clbk_fp);

/**************************** External Functions *****************************/
SF_STATUS ENGAPISectionFilterStart(_out_ FILTER_HANDLE *handle,
                                   _in_ FILTER_TYPE type,
                                   _in_ FILTER_PARAMS *filter_params)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    SF_STATUS api_status    = SF_STATUS_ERROR;
    IPCUtil_Message msg     = {0};
    uint32_t in_len         = 0;
    const uint8_t *args     = NULL;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterStart"));

    if (handle && filter_params)
    {
        in_len += sizeof(FILTER_TYPE);
        in_len += sizeof(FILTER_PARAMS);

        IPCUtil_AllocateMessage(&msg, in_len, sizeof(FILTER_HANDLE));

        status = IPCUtil_SerializeData(&msg, (uint8_t*)&type, sizeof(FILTER_TYPE));
        status |= IPCUtil_SerializeData(&msg, (uint8_t*)filter_params, sizeof(FILTER_PARAMS));

        if (SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_START;
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (SF_STATUS_OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t*)handle, sizeof(FILTER_HANDLE));
            }
        }
        IPCUtil_FreeMessage(&msg);
    }
    EPGE_EXIT_DBG(("ENGAPISectionFilterStart"));
    return api_status;
}

SF_STATUS ENGAPISectionFilterStop(_in_ FILTER_HANDLE handle)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    SF_STATUS api_status    = SF_STATUS_ERROR;
    IPCUtil_Message msg     = {0};

    EPGE_ENTRY_DBG(("ENGAPISectionFilterStop"));

    IPCUtil_AllocateMessage(&msg, sizeof(FILTER_HANDLE), 0);
    status = IPCUtil_SerializeData(&msg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));

    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_STOP;
        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPISectionFilterStop"));
    return api_status;
}

SF_STATUS ENGAPISectionFilterGetLength(_in_ FILTER_HANDLE handle,
                                       _in_ USHORT section_number,
                                       _out_ USHORT *length)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    IPCUtil_Message msg  = {0};
    uint32_t in_len      = 0;
    const uint8_t *args  = NULL;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetLength"));

    if (length)
    {
        in_len += sizeof(FILTER_HANDLE);
        in_len += IPCUtil_SizeofUint16();

        IPCUtil_AllocateMessage(&msg, in_len, IPCUtil_SizeofUint16());

        status = IPCUtil_SerializeData(&msg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
        status |= IPCUtil_SerializeUint16(&msg, section_number);

        if (SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_GET_LENGTH;
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (SF_STATUS_OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint16(args, length);
            }
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetLength"));
    return api_status;
}


SF_STATUS ENGAPISectionFilterGetData(_in_ FILTER_HANDLE handle,
                                     _in_ USHORT section_number,
                                     _out_ UBYTE *section,
                                     _in_out_ USHORT *size)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    IPCUtil_Message msg  = {0};
    uint32_t in_len      = 0;
    uint32_t out_len     = 0;
    const uint8_t *args  = NULL;
    UBYTE* shm_data      = NULL;
    ULONG unique_key     = 0;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetData"));

    if (section && size)
    {
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_SF_GET_DATA, (unsigned int)unique_key);
        shm_data = (UBYTE *)APPENGRPC_AllocSharedMemory((const UBYTE*)shm_key, *size);

        if (shm_data != NULL)
        {
            in_len += IPCUtil_SizeofUint32();
            in_len += sizeof(FILTER_HANDLE);
            in_len += IPCUtil_SizeofUint16();
            in_len += IPCUtil_SizeofUint16();
            out_len += IPCUtil_SizeofUint16(); /*OUT size*/

            IPCUtil_AllocateMessage(&msg, in_len, out_len);

            status = IPCUtil_SerializeUint32(&msg, unique_key);
            status |= IPCUtil_SerializeData(&msg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
            status |= IPCUtil_SerializeUint16(&msg, section_number);
            status |= IPCUtil_SerializeUint16(&msg, *size);

            if (SERIALIZE_OK == status)
            {
                *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_GET_DATA;
                api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                if (SF_STATUS_OK == api_status)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeserializeUint16(args, size);
                    /*Copy the data from shared memory*/
                    memcpy(section, shm_data, *size);
                }
            }
            APPENGRPC_FreeSharedMemory((const UBYTE*)shm_key);
            IPCUtil_FreeMessage(&msg);
        }
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetData exit."));
    return api_status;
}

SF_STATUS ENGAPISectionFilterFreeSection(_in_ FILTER_HANDLE handle,_in_ USHORT slot_number)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    IPCUtil_Message msg  = {0};
    uint32_t in_len      = 0;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterFreeSection"));

    in_len += sizeof(FILTER_HANDLE);
    in_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, in_len, 0);
    status = IPCUtil_SerializeData(&msg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    status |= IPCUtil_SerializeUint16(&msg, slot_number);

    if (SERIALIZE_OK == status)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_FREE_SECTION;
        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPISectionFilterFreeSection"));
    return api_status;
}

void ENGAPISectionFilterDisposeAll(void)
{
    STATUS api_status   = ERROR;
    IPCUtil_Message msg = {0};

    EPGE_ENTRY_DBG(("ENGAPISectionFilterDisposeAll"));

    IPCUtil_AllocateMessage(&msg, 0, 0);

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_DISPOSE_ALL;
    api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPISectionFilterDisposeAll"));
}

SF_STATUS ENGAPISectionFilterGetTableSize(_in_ TABLE_TYPE table_type,
                                          _in_ TID_EXTENSIONS tid_extensions,
                                          _in_ XCONNECTION xconn,
                                          _out_ ULONG *table_size)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    IPCUtil_Message msg  = {0};
    uint32_t in_len      = 0;
    const uint8_t *args  = NULL;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetTableSize"));

    if (table_size)
    {
        in_len += sizeof(TABLE_TYPE);
        in_len += sizeof(TID_EXTENSIONS);
        in_len += sizeof(XCONNECTION);

        IPCUtil_AllocateMessage(&msg, in_len, IPCUtil_SizeofUint32());

        status = IPCUtil_SerializeData(&msg, (uint8_t*)&table_type, sizeof(TABLE_TYPE));
        status |= IPCUtil_SerializeData(&msg, (uint8_t*)&tid_extensions, sizeof(TID_EXTENSIONS));
        status |= IPCUtil_SerializeData(&msg, (uint8_t*)&xconn, sizeof(XCONNECTION));

        if (SERIALIZE_OK == status)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_GET_TABLE_SIZE;
            api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (SF_STATUS_OK == api_status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint32(args, (uint32_t *)table_size);
            }
        }
        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableSize"));
    return api_status;
}

SF_STATUS ENGAPISectionFilterGetTableData(_in_ TABLE_TYPE table,
                                          _in_ TID_EXTENSIONS tid_extensions,
                                          _out_ UBYTE* data,
                                          _in_  XCONNECTION xconn,
                                          _in_out_ ULONG* length)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    IPCUtil_Message msg  = {0};
    uint32_t in_len      = 0;
    const uint8_t *args  = NULL;
    UBYTE* shm_data      = NULL;
    ULONG unique_key     = 0;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetTableData"));

    if (data && length)
    {
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_SF_GET_TABLE_DATA, (unsigned int)unique_key);
        shm_data = (UBYTE *)APPENGRPC_AllocSharedMemory((const UBYTE*)shm_key, *length);

        if (shm_data != NULL)
        {
            in_len += IPCUtil_SizeofUint32();
            in_len += sizeof(TABLE_TYPE);
            in_len += sizeof(TID_EXTENSIONS);
            in_len += sizeof(XCONNECTION);
            in_len += IPCUtil_SizeofUint32();

            IPCUtil_AllocateMessage(&msg, in_len, IPCUtil_SizeofUint32());

            status = IPCUtil_SerializeUint32(&msg, unique_key);
            status |= IPCUtil_SerializeData(&msg, (uint8_t*)&table, sizeof(TABLE_TYPE));
            status |= IPCUtil_SerializeData(&msg, (uint8_t*)&tid_extensions, sizeof(TID_EXTENSIONS));
            status |= IPCUtil_SerializeData(&msg, (uint8_t*)&xconn, sizeof(XCONNECTION));
            status |= IPCUtil_SerializeUint32(&msg, *length);

            if (SERIALIZE_OK == status)
            {
                *(msg.msg_id) = EPGE_RPC_FUNC_ID_SF_GET_TABLE_DATA;
                api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                if (SF_STATUS_OK == api_status)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeserializeUint32(args, (uint32_t *)length);
                    /*Copy the data from shared memory*/
                    memcpy(data, shm_data, *length);
                }
            }

            APPENGRPC_FreeSharedMemory((const UBYTE*)shm_key);
            IPCUtil_FreeMessage(&msg);
        }
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableSize"));
    return api_status;
}

void ENGAPISectionFilterRegisterHandler(_in_ NotifySectionFilterHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPISectionFilterRegisterHandler"));
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_SECTION_FILTER_STATUS, handler);
    EPGE_EXIT_DBG(("ENGAPISectionFilterRegisterHandler"));
}

void SECTIONFILTERCLIENT_HandlerStub(_in_ void *payload, _in_ void *clbk_fp)
{
    FILTER_STATUS filter_status = FILTER_STATUS_INVALID;
    const uint8_t *arg  = payload;
    USHORT slot_number  = 0;
    USHORT size         = 0;
    FILTER_HANDLE handle;

    EPGE_ENTRY_DBG(("SECTIONFILTERCLIENT_HandlerStub"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&filter_status, sizeof(FILTER_STATUS));
    arg = IPCUtil_DeserializeUint16(arg, &slot_number);
    arg = IPCUtil_DeserializeUint16(arg, &size);

    ((NotifySectionFilterHandler)clbk_fp)(handle, filter_status, slot_number, size);
    EPGE_EXIT_DBG(("SECTIONFILTERCLIENT_HandlerStub"));
}

