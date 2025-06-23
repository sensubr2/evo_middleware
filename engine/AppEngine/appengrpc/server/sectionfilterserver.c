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
*  Task/Module Name    :  Section Filtering Stubs                             *
*  File Name           :  sectionfilterserver.c                               *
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
#include "applog.h"
#include "sectionfilter.h"

/* RPC includes */
#include "appengrpc.h"
#include "appengrpcserver.h"
#include "sectionfilterserver.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static STATUS NotifySectionFilterEventToClient(_in_ FILTER_HANDLE handle,
                                               _in_ FILTER_STATUS status,
                                               _in_ USHORT slot_number,
                                               _in_ USHORT size);

/*************************** External Functions *******************************/

SYSTEM_STATUS ENGAPISectionFilterStart_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    const uint8_t *arg   = (const uint8_t *)pl;
    uint32_t in_len      = 0;
    FILTER_PARAMS filter_params = {{0},{0},{0},0};
    FILTER_HANDLE handle;
    FILTER_TYPE type;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterStart_Stub"));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&type, sizeof(FILTER_TYPE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&filter_params, sizeof(FILTER_PARAMS));

    api_status = ENGAPISectionFilterStart(&handle, type, &filter_params);

    in_len += IPCUtil_SizeofUint32();
    in_len += sizeof(FILTER_HANDLE);
    IPCUtil_AllocateMessage(msg, in_len, 0);

    status = IPCUtil_SerializeUint32(msg, api_status);
    if(SF_STATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeData(msg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterStart_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISectionFilterStop_Stub(uint32_t msg_id,
                                           uint8_t *pl,
                                           uint32_t pl_sz,
                                           IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    const uint8_t *arg = (const uint8_t *)pl;
    FILTER_HANDLE handle;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterStop_Stub"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    api_status = ENGAPISectionFilterStop(handle);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPISectionFilterStop_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISectionFilterGetLength_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    const uint8_t *arg   = (const uint8_t *)pl;
    uint32_t msg_len     = 0;
    USHORT length        = 0;
    USHORT section_number= 0;
    FILTER_HANDLE handle;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetLength_Stub"));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    arg = IPCUtil_DeserializeUint16(arg, &section_number);

    api_status = ENGAPISectionFilterGetLength(handle, section_number, &length);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint16();
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);
    if (SF_STATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeUint16(msg, length);
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetLength_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISectionFilterGetData_Stub(uint32_t msg_id,
                                              uint8_t *pl,
                                              uint32_t pl_sz,
                                              IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    uint32_t msg_len = IPCUtil_SizeofUint32();
    const uint8_t *arg = (const uint8_t *)pl;
    UBYTE *shm_data = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;
    FILTER_HANDLE handle;
    USHORT section_number;
    USHORT size = 0;
    ULONG  shm_size = 0;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetData_Stub"));
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&unique_key);
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    arg = IPCUtil_DeserializeUint16(arg, &section_number);
    arg = IPCUtil_DeserializeUint16(arg, &size);
    shm_size = size;

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_SF_GET_DATA, (unsigned int)unique_key);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory((const UBYTE *)shm_key, (ULONG)size);

    if (shm_data != NULL)
    {
        api_status = ENGAPISectionFilterGetData(handle, section_number, shm_data, &size);
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint16();

        IPCUtil_AllocateMessage(msg, msg_len, 0);
        status = IPCUtil_SerializeUint32(msg, api_status);

        if ((SF_STATUS_OK == api_status) && (SERIALIZE_OK == status))
        {
            status = IPCUtil_SerializeUint16(msg, size);
        }
        APPENGRPC_FlushSharedMemory(shm_data, shm_size);
        APPENGRPC_UnmapSharedMemory((const UBYTE*)shm_key);
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetData_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISectionFilterFreeSection_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    const uint8_t *arg = (const uint8_t *)pl;
    FILTER_HANDLE handle;
    USHORT slot_number;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterFreeSection_Stub"));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    arg = IPCUtil_DeserializeUint16(arg, &slot_number);

    api_status = ENGAPISectionFilterFreeSection(handle, slot_number);
    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPISectionFilterFreeSection_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISectionFilterDisposeAll_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_OK;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterDisposeAll_Stub"));
    ENGAPISectionFilterDisposeAll(); /*void*/

    EPGE_EXIT_DBG(("ENGAPISectionFilterDisposeAll_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPISectionFilterGetTableSize_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    const uint8_t *arg   = (const uint8_t *)pl;
    uint32_t msg_len     = 0;
    TABLE_TYPE table_type;
    TID_EXTENSIONS tid_extensions;
    XCONNECTION xconn = XCONNECTION_INVALID;
    ULONG table_size = 0;

    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&table_type, sizeof(FILTER_HANDLE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&tid_extensions, sizeof(TABLE_TYPE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&xconn, sizeof(TID_EXTENSIONS));

    api_status = ENGAPISectionFilterGetTableSize(table_type, tid_extensions, xconn, &table_size);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_len, 0);
    status = IPCUtil_SerializeUint32(msg, api_status);

    if (SF_STATUS_OK == api_status)
    {
        status |= IPCUtil_SerializeUint32(msg, table_size);
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableSize"));
    return api_status;
}

SYSTEM_STATUS ENGAPISectionFilterGetTableData_Stub(uint32_t msg_id,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    SF_STATUS api_status = SF_STATUS_ERROR;
    const uint8_t *arg   = (const uint8_t *)pl;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG unique_key = 0;
    UBYTE *shm_data  = NULL;
    ULONG size       = 0;
    ULONG shm_size   = 0;
    uint32_t msg_len = 0;
    TABLE_TYPE table;
    TID_EXTENSIONS tid_extensions;
    XCONNECTION xconn = XCONNECTION_INVALID;

    EPGE_ENTRY_DBG(("ENGAPISectionFilterGetTableData_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&unique_key);
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&table, sizeof(TABLE_TYPE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&tid_extensions, sizeof(TID_EXTENSIONS));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t*)&xconn, sizeof(XCONNECTION));
    arg = IPCUtil_DeserializeUint32(arg,(uint32_t *)&size);
    shm_size = size;

    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_SF_GET_TABLE_DATA, (unsigned int)unique_key);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory((const UBYTE *)shm_key, (ULONG)size);

    if (shm_data != NULL)
    {
        api_status = ENGAPISectionFilterGetTableData(table, tid_extensions, shm_data, xconn, &size);
        msg_len += IPCUtil_SizeofUint32();
        msg_len += IPCUtil_SizeofUint32();

        IPCUtil_AllocateMessage(msg, msg_len, 0);
        status = IPCUtil_SerializeUint32(msg, api_status);

        if ((SF_STATUS_OK == api_status) && (SERIALIZE_OK == status))
        {
            status |= IPCUtil_SerializeUint32(msg, size);
            APPENGRPC_FlushSharedMemory(shm_data, shm_size);
        }
        APPENGRPC_UnmapSharedMemory((const UBYTE*)shm_key);
    }

    EPGE_EXIT_DBG(("ENGAPISectionFilterGetTableData_Stub"));
    return status;
}


SYSTEM_STATUS ENGAPISectionFilterRegisterHandler_Stub(BOOLEAN reg,
                                                      uint8_t *pl,
                                                      uint32_t pl_sz,
                                                      IPCUtil_Message *msg)
{
    EPGE_ENTRY_DBG(("ENGAPISectionFilterRegisterHandler_Stub Entry"));

    if(reg == TRUE)
    {
        EPGE_DBG(("ENGAPISectionFilterRegisterHandler_Stub Register SectionFilter Handler"));
        ENGAPISectionFilterRegisterHandler(NotifySectionFilterEventToClient);
    }
    else
    {
        EPGE_DBG(("ENGAPISectionFilterRegisterHandler_Stub Remove SectionFilter Handler"));
        ENGAPISectionFilterRegisterHandler(NULL);
    }
    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_EXIT_DBG(("ENGAPISectionFilterRegisterHandler_Stub Exit"));
    return SYSTEM_STATUS_OK;
}

static STATUS NotifySectionFilterEventToClient(_in_ FILTER_HANDLE handle,
                                               _in_ FILTER_STATUS filter_status,
                                               _in_ USHORT slot_number,
                                               _in_ USHORT size)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat = IPCUTIL_STATUS_OK;
    uint32_t msg_len = 0;

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(FILTER_HANDLE);
    msg_len += sizeof(FILTER_STATUS);
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_SECTION_FILTER_STATUS);
    stat |= IPCUtil_SerializeData(&msg, (uint8_t*)&handle, sizeof(FILTER_HANDLE));
    stat |= IPCUtil_SerializeData(&msg, (uint8_t*)&filter_status, sizeof(FILTER_STATUS));
    stat |= IPCUtil_SerializeUint16(&msg, slot_number);
    stat |= IPCUtil_SerializeUint16(&msg, size);

    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    return OK;
}

