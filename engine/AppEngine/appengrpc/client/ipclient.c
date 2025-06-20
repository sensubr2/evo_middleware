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
*  Project Name        :  SARFTEngine                                         *
*  Task/Module Name    :  ip setting Module
*  File Name           :
*  Author              :
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with IP Module                *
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

#ifdef FEATURE_IP_SUPPORT
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "apitype.h"
#include "apigui.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apinvram.h"
#include "apievent.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "apidld.h"
#include "apioig.h"
#include "apievent.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apierror.h"
#include "apimodem.h"
#include "apicontext.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "appip.h"
#include "ip.h"
#include "transportstream.h"
#include "networksearch.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"
#include "ipserver.h"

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


static OCT_SERVER_INFORMATION_EX  f_oct_server_info_array[EPGE_IP_NUMBER_OF_SERVER_INFO_URL];


void IPCLIENT_PingStatusStub(void *payload, void *clbk_fp);


STATUS ENGAPIIPGetServerInfoList( _in_ PROV_INFO_TYPE prov_info_type ,
                                _in_out_ PROVISION_INFORMATION * ip_provision_info,
                                _out_ OCT_SERVER_INFORMATION_LIST* oct_server_list)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = NOT_OK;
    SYSTEM_STATUS       stat = SERIALIZE_FAILURE;
    uint32_t            msg_in_len = 0u;
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;
    UBYTE               i = 0;
    UBYTE*              shm_data = NULL;
    UBYTE               shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG               shm_size = (sizeof(OCT_SERVER_INFORMATION_EX)*(EPGE_IP_NUMBER_OF_SERVER_INFO_URL));

    EPGE_DBG(("ENGAPIIPGetServerInfoList Enter"));
    if((NULL != ip_provision_info) && (NULL != oct_server_list) && (UNKNOWN_PROV_INFO != prov_info_type))
    {
        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_IP_GET_SERVER_INFO_LIST,0);
        shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key, (ULONG)shm_size);
        if (shm_data != NULL)
        {
            msg_in_len  += sizeof(PROV_INFO_TYPE);/*prov_info_type*/
            msg_in_len  += sizeof(ULONG);/*shm_size*/
            msg_out_len += sizeof(UBYTE);/* ip_provision_info->server_name_list_ex.index*/
            msg_out_len += sizeof(UBYTE);/* ip_provision_info->server_name_list_ex.size*/
            msg_out_len += sizeof(USHORT);/* oct_server_list->size*/

            IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

            stat  = IPCUtil_SerializeUint32(&msg, prov_info_type);
            stat |= IPCUtil_SerializeUint32(&msg, shm_size);
            if(SERIALIZE_OK == stat)
            {
                *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_GET_SERVER_INFO_LIST;

                status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

                if (OK == status)
                {
                    args = IPCUtil_GetOutBuffer(&msg);
                    args = IPCUtil_DeserializeUint8(args, &ip_provision_info->server_name_list_ex.index);
                    args = IPCUtil_DeserializeUint8(args, &ip_provision_info->server_name_list_ex.size);
                    args = IPCUtil_DeserializeUint16(args, &oct_server_list->size);
                    for(i = 0; i < (oct_server_list->size); i++)
                    {
                        memcpy(&(f_oct_server_info_array[i]) ,(shm_data+i*sizeof(OCT_SERVER_INFORMATION_EX)), sizeof(OCT_SERVER_INFORMATION_EX));
                    }
                    oct_server_list->oct_server_list_ex = f_oct_server_info_array;
                    ip_provision_info->server_name_list_ex.oct_server_info_ex = f_oct_server_info_array;
                }
            }

            IPCUtil_FreeMessage(&msg);
            APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("ENGAPIIPGetServerInfoList: Shared Memory Allocation Failed. size [%lu]", shm_size));
        }
    }

    EPGE_DBG(("ENGAPIIPGetServerInfoList:EXIT "));
    return status;
}

STATUS ENGAPIIPDestoryServerInfoList(_in_ PROV_INFO_TYPE prov_info_type)
{
    IPCUtil_Message     msg = {0};
    STATUS            status = NOT_OK;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;
    uint32_t            msg_in_len = 0u;


    EPGE_DBG(("ENGAPIIPDestoryServerInfoList Enter"));

    msg_in_len  += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_in_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, prov_info_type);

    if(SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_DESTORY_SERVER_INFO_LIST;
        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    if (OK != status)
    {
        EPGE_ERROR_DBG(("status[%d]\n", status));
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_DBG(("ENGAPIIPDestoryServerInfoList:EXIT "));
    return status;
}


STATUS ENGAPIGetIPConnectionStatus(_out_ ULONG *ip_connection_status)
{
    STATUS status     = NOT_OK;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t outLen    = 0u;


    EPGE_DBG(("ENGAPIGetIPConnectionStatus"));
    if (NULL != ip_connection_status)
    {
        outLen += sizeof(ULONG);

        IPCUtil_AllocateMessage(&msg, 0, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_GET_IPCONNECTION_STATUS;

        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        if (OK == status)
        {
            args = IPCUtil_GetOutBuffer(&msg);
            args = IPCUtil_DeSerializeData(args, (uint8_t *)ip_connection_status, sizeof(ULONG));
        }


        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIGetIPConnectionStatus exit status=%d",status));
    return status;
}

STATUS ENGAPIIPPingRemoteHost(_in_ const BYTE* remote_address,_in_ USHORT timeout,_in_ USHORT max_retries,_in_ PINGFNCLBK ping_callback_fn,_out_ PING_HANDLE * ping_handle)
{
    STATUS status     = NOT_OK;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;
    const uint8_t *args = NULL;
    uint32_t outLen    = 0u;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;


    EPGE_DBG(("ENGAPIIPPingRemoteHost client enter.\n"));
    if((NULL !=  ping_handle))
    {
        inLen += strlen((char *)remote_address) +1;
        inLen += sizeof(USHORT);
        inLen += sizeof(USHORT);
        outLen += sizeof(PING_HANDLE);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_PING_REMOTEHOST;
        stat = IPCUtil_SerializeString(&msg, (uint8_t *)remote_address);
        stat|= IPCUtil_SerializeData(&msg, (uint8_t *)&timeout, sizeof(USHORT));
        stat|= IPCUtil_SerializeData(&msg, (uint8_t *)&max_retries, sizeof(USHORT));

        if (stat == SERIALIZE_OK)
        {

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args,  (uint8_t *)ping_handle, sizeof(PING_HANDLE));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d.",stat));
        }

        IPCUtil_FreeMessage(&msg);
    }
    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_PINGSTAUTS_UPDATE, (void *)ping_callback_fn);

    EPGE_DBG(("ENGAPIIPPingRemoteHost client exit status=%d.\n",status));
    return status;
}

STATUS ENGAPIIPGetIPDiagnostics( _in_ DIAGNOSTIC_TYPE diag_info_type,_out_ DIAGNOSTIC_PARAMETER *ipdiagnostics_info,_in_ NW_DEV_TYPE nw_dev_type )
{
    STATUS status     = NOT_OK;
    IPCUtil_Message msg = {0};
    uint32_t inLen    = 0u;
    const uint8_t *args = NULL;
    uint32_t outLen    = 0u;
    SYSTEM_STATUS stat = SERIALIZE_FAILURE;

    EPGE_DBG(("ENGAPIIPGetIPDiagnostics client enter.\n"));

    if((NULL != ipdiagnostics_info))
    {
        inLen += sizeof(DIAGNOSTIC_TYPE);
        /* Application process sets number of dns_address in DIAGNOSTIC_PARAMETER so using it as _in_out_ member*/
        inLen += sizeof(DIAGNOSTIC_PARAMETER);
        outLen += sizeof(DIAGNOSTIC_PARAMETER);

        IPCUtil_AllocateMessage(&msg, inLen, outLen);
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_GET_IP_DIAGNOSTICS;
        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&diag_info_type, sizeof(DIAGNOSTIC_TYPE));
        stat |= IPCUtil_SerializeData(&msg, (uint8_t *)ipdiagnostics_info, sizeof(DIAGNOSTIC_PARAMETER));

        if (stat == SERIALIZE_OK)
        {
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)ipdiagnostics_info, sizeof(DIAGNOSTIC_PARAMETER));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d.",stat));
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("ENGAPIIPGetIPDiagnostics client exit status=%d.\n",status));
    return status;
}

STATUS ENGAPIIPSetIPProvisionInfo(_in_ PROV_INFO_TYPE prov_info_type , _in_ PROVISION_INFORMATION* ip_provision_info)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    uint32_t msg_out_len = 0u;
    STATUS status        = ERROR;
    UBYTE* shm_data      = NULL;
    UBYTE  shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    ULONG shm_size       = 0;
    ULONG unique_key = 0;

    EPGE_ENTRY_DBG(("ENGAPIIPSetIPProvisionInfo"));

    if (ip_provision_info != NULL)
    {
        switch (prov_info_type)
        {
/* Application process as of now uses only SRM_INFO, in case application
   starts using other PROV_INFO_TYPE they should be added in switch case suitably */
            case SRM_INFO:
            {
                APPENGRPC_GetUniqueSharedMemoryKey(&unique_key);
                APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_IP_SET_PROVISION_INFO, unique_key);
                
                shm_size = sizeof(OCT_SERVER_INFORMATION_EX);
                shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key,
                                                               (ULONG)shm_size);
                if (shm_data != NULL)
                {
                    msg_len += sizeof(PROV_INFO_TYPE);
                    msg_len += sizeof(ULONG); /* shm_key */
                    msg_len += sizeof(ULONG); /*shm_size*/
                    msg_len += sizeof(ULONG);
                    msg_len += sizeof(ULONG);

                    IPCUtil_AllocateMessage(&msg, msg_len, msg_out_len);

                    stat = IPCUtil_SerializeData(&msg, (uint8_t *)&prov_info_type,
                                                 sizeof(PROV_INFO_TYPE));
                    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&unique_key, sizeof(ULONG));
                    stat |= IPCUtil_SerializeData(&msg, (uint8_t *)&shm_size, sizeof(ULONG));
                    stat |= IPCUtil_SerializeUint8(&msg, ip_provision_info->server_name_list_ex.size);
                    stat |= IPCUtil_SerializeUint8(&msg, ip_provision_info->server_name_list_ex.index);

                    /* Copy from user memory to shared memory */
                    memcpy(shm_data, ip_provision_info->server_name_list_ex.oct_server_info_ex,
                        (ip_provision_info->server_name_list_ex.size) * (sizeof(OCT_SERVER_INFORMATION_EX)));
                    /* Flush shared memory, so that reader don't find any coherance */
                    APPENGRPC_FlushSharedMemory(shm_data, sizeof(OCT_SERVER_INFORMATION_EX));

                    if (SERIALIZE_OK == stat)
                    {
                        *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_SET_PROVISION_INFO;
                        status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("IPCUtil_SerializeData() failed with stat= %d", stat));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIIPSetIPProvisionInfo: Shared Memory "
                                   "Allocation Failed. size [%lu]", shm_size));
                }
                APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);
                IPCUtil_FreeMessage(&msg);
                break;
            }
            default :
                break;
        }
    }

    EPGE_EXIT_DBG(("ENGAPIIPSetIPProvisionInfo"));
    return status;
}

/* Order of calling should as below
 * 1. call ENGAPIIPGetDiagErrorInfoList() returns size
 * 2. call ENGAPIIPGetDiagErrorInfoList() returns allocated data
 * 3. call ENGAPIIPDestoryDiagErrorInfoList() frees allocated memory
 */
STATUS ENGAPIIPGetDiagErrorInfoList(_in_ DIAG_ERROR_TYPE error_type ,
                                    _out_ DIAG_ERROR_INFO_LIST* error_info_list)
{
    STATUS status       = ERROR;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen      = 0;
    uint32_t outLen     = 0;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    UBYTE *shm_data     = NULL;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};
    UBYTE size          = 0;

    if (NULL != error_info_list)
    {
        size = error_info_list->size;

        inLen += sizeof(DIAG_ERROR_TYPE);
        inLen += IPCUtil_SizeofUint8();
        outLen += IPCUtil_SizeofUint8();
        outLen += sizeof(DIAG_ERROR_INFO) * size;

        IPCUtil_AllocateMessage(&msg, inLen, outLen);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&error_type, sizeof(DIAG_ERROR_TYPE));
        stat |= IPCUtil_SerializeUint8(&msg, size);

        if (stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_GET_DIAG_ERR_INFO_LIST;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeserializeUint8(args, (uint8_t *)&error_info_list->size);

                if (size)
                {
                    /* This memory will be freed in ENGAPIIPDestoryDiagErrorInfoList */
                    APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_MP_START_PLAY, 0);
                    shm_data = (UBYTE*)APPENGRPC_AllocSharedMemory((const UBYTE *)shm_key, (ULONG)size);
                    args = IPCUtil_DeSerializeData(args, shm_data, sizeof(DIAG_ERROR_INFO) * size);
                    APPENGRPC_FlushSharedMemory(shm_data, sizeof(DIAG_ERROR_INFO) * size);
                    error_info_list->error_info_list = shm_data;
                }
            }
        }

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}

STATUS ENGAPIIPDestoryDiagErrorInfoList(_in_ DIAG_ERROR_TYPE error_type,
                                        _in_out_ DIAG_ERROR_INFO_LIST* error_info_list)
{
    STATUS status       = ERROR;
    IPCUtil_Message msg = {0};
    const uint8_t *args = NULL;
    uint32_t inLen      = 0;
    uint32_t outLen     = 0;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    UBYTE shm_key [APPENGRPC_SHARED_MEM_KEY_SIZE] = {0};

    if (NULL != error_info_list)
    {
        inLen += sizeof(DIAG_ERROR_TYPE);
        inLen += IPCUtil_SizeofUint8();
        inLen += sizeof(DIAG_ERROR_INFO) * error_info_list->size;

        IPCUtil_AllocateMessage(&msg, inLen, outLen);

        stat = IPCUtil_SerializeData(&msg, (uint8_t *)&error_type, sizeof(DIAG_ERROR_TYPE));
        stat |= IPCUtil_SerializeUint8(&msg, error_info_list->size);
        stat |= IPCUtil_SerializeData(&msg,
                                      (uint8_t *)error_info_list->error_info_list,
                                      sizeof(DIAG_ERROR_INFO) * error_info_list->size);

        if (stat == SERIALIZE_OK)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_IP_DESTROY_DIAG_ERR_INFO_LIST;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        APPENGRPC_SHARED_MEM_KEY_CREATE(shm_key, EPGE_RPC_FUNC_ID_MP_START_PLAY, 0);
        APPENGRPC_FreeSharedMemory((const UBYTE *)shm_key);

        IPCUtil_FreeMessage(&msg);
    }
    return status;
}


void IPCLIENT_PingStatusStub(void *payload, void *clbk_fp)
{
    PING_HANDLE handle;  /*!< client handle */
    ULONG round_trip_time;  /*!< in milli seconds */
    PING_STATUS ping_status;  /*!< stauts of the response */
    PING_ERROR_CODE error_code;

    const uint8_t *arg = payload;

    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&handle ,sizeof(PING_HANDLE));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&round_trip_time,sizeof(ULONG));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&ping_status,sizeof(PING_STATUS));
    arg = IPCUtil_DeSerializeData(arg, (uint8_t *)&error_code,sizeof(PING_ERROR_CODE));


    EPGE_DBG(("IPCLIENT_PingStatusStub: handle[%x], round_trip_time[%d],   ping_status[%d], error_code[%d]",
                                handle, round_trip_time, ping_status, error_code));

    if (NULL!= clbk_fp)
        ((PINGFNCLBK)clbk_fp)(handle,round_trip_time,ping_status,error_code);
}

#endif /* FEATURE_IP_SUPPORT */

