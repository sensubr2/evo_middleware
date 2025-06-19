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
*  Project Name        :  AppEngine
*  Task/Module Name    :  OIG,IPDiagnostics and IP provision Information
*  File Name           :  ipclient.c
*  Author              :  Daniel Qin
*  Originated          :
*
*  Description		   :  This File contains all the core call for IPDiagnostics
*                         OIG request/response and IP Provision Info at Engine
*                      :                                                      *
*******************************************************************************
*
******************************************************************************/
#include "type.h"

#ifdef FEATURE_IP_SUPPORT
#include "nds/xstd.h"

#include "hditype.h"
#include "device.h"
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
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiipc.h"
#include "apioig.h"
#include "apierror.h"
#include "appip.h"
#include "locator.h"

/* AppEngine Specefic */
#include "appbase.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "storage.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "ipserver.h"
#include "ip.h"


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

static void NotifyPingStatusToClient(PING_HANDLE handle,ULONG round_trip_time, PING_STATUS ping_status, PING_ERROR_CODE error_code);


SYSTEM_STATUS ENGAPIIPGetServerInfoList_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS               status= IPCUTIL_STATUS_ERROR;
    STATUS                      api_status   = ERROR;
    const uint8_t               *arg = pl;
    uint32_t                    msg_in_len    = 0u;
    PROV_INFO_TYPE              prov_info_type = EPG_DISPATCH_INFO;
    PROVISION_INFORMATION       ip_provision_info = {{0}};
    OCT_SERVER_INFORMATION_LIST   oct_server_list = {0};
    UBYTE                       i = 0u;
    UBYTE*                      shm_data = NULL;
    UBYTE                       shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE]= {0};
    ULONG                       shm_size = 0;

    EPGE_DBG((" ENGAPIIPGetServerInfoList_Stub Enter"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&prov_info_type);
    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&shm_size);
    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_IP_GET_SERVER_INFO_LIST,0);
    shm_data = (UBYTE*)APPENGRPC_MapSharedMemory((const UBYTE *)shm_key, (ULONG)shm_size);
    if (shm_data != NULL)
    {
        api_status = ENGAPIIPGetServerInfoList(prov_info_type, &ip_provision_info, &oct_server_list);
        if (api_status == OK)
        {
            msg_in_len += IPCUtil_SizeofUint32();

            msg_in_len += sizeof(UBYTE);/* ip_provision_info.server_name_list_ex.index*/
            msg_in_len += sizeof(UBYTE);/* ip_provision_info.server_name_list_ex.size*/
            msg_in_len += sizeof(USHORT);/* oct_server_list.size*/

            IPCUtil_AllocateMessage(msg, msg_in_len, 0);

            /* serialize the parameters into the serialized message object */
            status   = IPCUtil_SerializeUint32(msg, api_status);
            status  |= IPCUtil_SerializeUint8(msg, ip_provision_info.server_name_list_ex.index);
            status  |= IPCUtil_SerializeUint8(msg, ip_provision_info.server_name_list_ex.size);
            status  |= IPCUtil_SerializeUint16(msg, oct_server_list.size);
            for(i = 0; i < oct_server_list.size; i++)
            {
                memcpy((uint8_t *)(shm_data+i*sizeof(OCT_SERVER_INFORMATION_EX)), (uint8_t *)&(oct_server_list.oct_server_list_ex[i]), sizeof(OCT_SERVER_INFORMATION_EX));
            }

            /* Flush shared memory, so that reader don't find any coherance */
            APPENGRPC_FlushSharedMemory(shm_data, sizeof(OCT_SERVER_INFORMATION_EX)*(oct_server_list.size));
        }

       /* Unmap, don't delete shared memory link */
        APPENGRPC_UnmapSharedMemory((const UBYTE *)shm_key);
    }
    else
    {
        api_status = ERROR;
        EPGE_DBG(("ENGAPIIPGetServerInfoList_Stub: Shared Memory Mapping Failed. size [%lu]", shm_size));
    }

    if (api_status != OK )
    {
        status = APPENGRPC_FillReturnStatus(msg, api_status);
        EPGE_ERROR_DBG(("ENGAPIIPGetServerInfoList_Stub: Error while calling ENGAPIIPGetServerInfoList [%#x]", api_status));
    }

    EPGE_DBG((" ENGAPIIPGetServerInfoList_Stub: EXIT"));
    return status;
}

SYSTEM_STATUS ENGAPIIPDestoryServerInfoList_Stub(uint32_t msg_id,
                                               uint8_t *pl,
                                               uint32_t pl_sz,
                                               IPCUtil_Message *msg)
{
    SYSTEM_STATUS       status= IPCUTIL_STATUS_ERROR;
    STATUS              api_status = ERROR;
    const uint8_t       *arg = pl;
    uint32_t            msg_in_len = 0u;
    PROV_INFO_TYPE      prov_info_type = 0;

    EPGE_DBG((" ENGAPIIPDestoryServerInfoList_Stub Enter"));

    arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&prov_info_type);

    api_status =  ENGAPIIPDestoryServerInfoList(prov_info_type);

    msg_in_len += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(msg, msg_in_len, 0);

    /* serialize the parameters into the serialized message object */
    status = IPCUtil_SerializeUint32(msg, api_status);

    EPGE_DBG((" ENGAPIIPDestoryServerInfoList_Stub: EXIT"));
    return status;
}

static void NotifyPingStatusToClient(PING_HANDLE handle,ULONG round_trip_time, PING_STATUS ping_status, PING_ERROR_CODE error_code)
{
    uint32_t msg_len = 0u;
    IPCUtil_Message msg = {0};

    EPGE_DBG(("NotifyPingStatusToClient enter"));

    msg_len += sizeof(EPGE_EVENT_ID_PINGSTAUTS_UPDATE);
    msg_len += sizeof(PING_HANDLE);
    msg_len += sizeof(ULONG);
    msg_len += sizeof(PING_STATUS);
    msg_len += sizeof(PING_ERROR_CODE);

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_PINGSTAUTS_UPDATE);
    IPCUtil_SerializeData(&msg,(uint8_t *)&handle, sizeof(PING_HANDLE));
    IPCUtil_SerializeData(&msg,(uint8_t *)&round_trip_time, sizeof(ULONG));
    IPCUtil_SerializeData(&msg,(uint8_t *)&ping_status, sizeof(PING_STATUS));
    IPCUtil_SerializeData(&msg,(uint8_t *)&error_code, sizeof(PING_ERROR_CODE));


    *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;

    APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);

    IPCUtil_FreeMessage(&msg);
}

SYSTEM_STATUS ENGAPIGetIPConnectionStatus_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    ULONG ip_connection_status;

    EPGE_DBG(("ENGAPIGetIPConnectionStatus_Stub enter"));
    apiStatus = ENGAPIGetIPConnectionStatus(&ip_connection_status);

    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(ULONG);
    IPCUtil_AllocateMessage(msg, msgLen, 0);
    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&ip_connection_status, sizeof(ULONG));
    }
    EPGE_DBG(("ENGAPIGetIPConnectionStatus_Stub apiStatus=%d",apiStatus));
    return status;
}

SYSTEM_STATUS ENGAPIIPPingRemoteHost_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    const uint8_t *arg = (const uint8_t *)pl;
    BYTE remote_address[25];
    USHORT timeout;
    USHORT max_retries;
    PING_HANDLE  ping_handle;

    EPGE_DBG(("ENGAPIIPPingRemoteHost_Stub"));
    arg = IPCUtil_DeSerializeString(arg, (uint8_t *)remote_address);
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&timeout, sizeof(USHORT));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&max_retries, sizeof(USHORT));
    apiStatus = ENGAPIIPPingRemoteHost((BYTE *)remote_address, timeout, max_retries, (PINGFNCLBK)NotifyPingStatusToClient , & ping_handle);

    EPGE_DBG(("ENGAPIIPPingRemoteHost_Stub remote_address =%s timeout=%d max_retries=%d apiStatus=%d",
                remote_address,timeout,max_retries,apiStatus));

    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(PING_HANDLE);
    IPCUtil_AllocateMessage(msg, msgLen, 0);
    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg,(uint8_t *)&ping_handle, sizeof(PING_HANDLE));
    }

    return status;
}

SYSTEM_STATUS ENGAPIIPGetIPDiagnostics_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    NW_DEV_TYPE nw_dev_type = INVALID_DEV;

    const uint8_t *arg = (const uint8_t *)pl;

    DIAGNOSTIC_TYPE diag_info_type;
    DIAGNOSTIC_PARAMETER ipdiagnostics_info = {{0}};

    EPGE_DBG(("ENGAPIIPGetIPDiagnostics_Stub enter"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&diag_info_type, sizeof(DIAGNOSTIC_TYPE));
    /* Application process sets number of dns_address in DIAGNOSTIC_PARAMETER so using it as _in_out_ member*/
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&ipdiagnostics_info, sizeof(DIAGNOSTIC_PARAMETER));

    apiStatus = ENGAPIIPGetIPDiagnostics(diag_info_type, &ipdiagnostics_info, nw_dev_type);

    msgLen += IPCUtil_SizeofUint32();
    msgLen += sizeof(DIAGNOSTIC_PARAMETER);
    IPCUtil_AllocateMessage(msg, msgLen, 0);
    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        IPCUtil_SerializeData(msg, (uint8_t *)&ipdiagnostics_info, sizeof(DIAGNOSTIC_PARAMETER));
    }
    EPGE_DBG(("ENGAPIIPGetIPDiagnostics_Stub apiStatus =%d",apiStatus));

    return status;
}

SYSTEM_STATUS ENGAPIIPSetIPProvisionInfo_Stub(uint32_t msg_id,
                                              uint8_t *pl,
                                              uint32_t pl_sz,
                                              IPCUtil_Message *msg)
{
    SYSTEM_STATUS status = SERIALIZE_FAILURE;
    STATUS api_status = ERROR;
    PROV_INFO_TYPE prov_info_type;
    PROVISION_INFORMATION  prov_info = {{0}};
    UBYTE* shm_data = NULL;
    UBYTE  shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG  shm_size = 0;
    ULONG unique_key = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPSetIPProvisionInfo_Stub"));

    pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&prov_info_type,
                                            sizeof(PROV_INFO_TYPE));

    switch (prov_info_type)
    {
/* Application process as of now uses only SRM_INFO in case application
   starts using other PROV_INFO_TYPE they should be added in switch case suitably */
        case SRM_INFO:
        {
            pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&unique_key, sizeof(ULONG));
            APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_IP_SET_PROVISION_INFO, unique_key);
            pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&shm_size, sizeof(ULONG));

            shm_data = (UBYTE*)APPENGRPC_MapSharedMemory((const UBYTE *)shm_key,
                                                         (ULONG)shm_size);

            if (shm_data != NULL)
            {
                pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)&prov_info.server_name_list_ex.size, sizeof(ULONG));

                prov_info.server_name_list_ex.oct_server_info_ex =
                    (OCT_SERVER_INFORMATION_EX *)APIMalloc((prov_info.server_name_list_ex.size) * (sizeof(OCT_SERVER_INFORMATION_EX)));

                if (prov_info.server_name_list_ex.oct_server_info_ex)
                {
                    memcpy(prov_info.server_name_list_ex.oct_server_info_ex,
                           shm_data, sizeof(OCT_SERVER_INFORMATION_EX));
                    pl = IPCUtil_DeserializeUint8(pl, (uint8_t *)&prov_info.server_name_list_ex.index);

                    api_status = ENGAPIIPSetIPProvisionInfo(prov_info_type, &prov_info);

                    APIFree(prov_info.server_name_list_ex.oct_server_info_ex);
                    APPENGRPC_FlushSharedMemory(shm_data, shm_size);
                    APPENGRPC_UnmapSharedMemory((const UBYTE *)shm_key);
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIIPSetIPProvisionInfo_Stub Memory allocation failed for size : [%d]", sizeof(OCT_SERVER_INFORMATION_EX)));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIIPSetIPProvisionInfo_Stub: Shared Memory Mapping Failed. size [%lu]", shm_size));
            }
            break;
        }
        default:
            break;
    }

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIIPSetIPProvisionInfo_Stub"));
    return status;
}

SYSTEM_STATUS ENGAPIIPGetPingStatus_Dummy(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPIIPGetPingStatus_Dummy "));

    return SYSTEM_STATUS_OK;
}

SYSTEM_STATUS ENGAPIIPGetDiagErrorInfoList_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS apiStatus   = ERROR;
    uint32_t msgLen    = 0u;
    const uint8_t *arg = (const uint8_t *)pl;
    DIAG_ERROR_TYPE error_type;
    DIAG_ERROR_INFO_LIST error_info_list = {0};

    EPGE_DBG(("ENGAPIIPGetDiagErrorInfoList_Stub"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&error_type, sizeof(DIAG_ERROR_TYPE));
    arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&error_info_list.size);

    apiStatus = ENGAPIIPGetDiagErrorInfoList(error_type, &error_info_list);

    msgLen += IPCUtil_SizeofUint32();
    msgLen += IPCUtil_SizeofUint8();

    if (error_info_list.error_info_list)
        msgLen += sizeof(DIAG_ERROR_INFO) * error_info_list.size;

    IPCUtil_AllocateMessage(msg, msgLen, 0);
    status = IPCUtil_SerializeUint32(msg, apiStatus);
    if (OK == apiStatus)
    {
        status |= IPCUtil_SerializeUint8(msg, error_info_list.size);

        if (error_info_list.error_info_list)
        {
            status |= IPCUtil_SerializeData(msg,
                                            (uint8_t *)error_info_list.error_info_list,
                                            sizeof(DIAG_ERROR_INFO) * error_info_list.size);
        }
    }
    EPGE_DBG(("ENGAPIIPGetDiagErrorInfoList_Stub apiStatus =%d",apiStatus));

    return status;
}

SYSTEM_STATUS ENGAPIIPDestoryDiagErrorInfoList_Stub(uint32_t msg_id, uint8_t *pl, uint32_t pl_sz, IPCUtil_Message *msg)
{
    SYSTEM_STATUS status= SERIALIZE_FAILURE;
    STATUS api_status   = ERROR;
    const uint8_t *arg  = (const uint8_t *)pl;
    DIAG_ERROR_TYPE error_type;
    DIAG_ERROR_INFO_LIST error_info_list = {0};

    EPGE_DBG(("ENGAPIIPGetDiagErrorInfoList_Stub"));

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&error_type, sizeof(DIAG_ERROR_TYPE));
    arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&error_info_list.size);
    error_info_list.error_info_list = arg;

    api_status = ENGAPIIPDestoryDiagErrorInfoList(error_type, &error_info_list);

    status = APPENGRPC_FillReturnStatus(msg, api_status);

    return status;
}


#endif /* FEATURE_IP_SUPPORT */

