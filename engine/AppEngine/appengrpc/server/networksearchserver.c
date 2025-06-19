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
*  Task/Module Name    :  Network search stub
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF)
*                         and server for Network search stub.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:     $$Date:   May 06 2013 16:26:10  $
*
******************************************************************************/

#include "type.h"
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
#include "apiofs.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "apiprov.h"
#include "apiinit.h"
#include "locator.h"

/* AppEngine */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"

#include "appengrpc.h"
#include "appengrpcserver.h"
#include "networksearchserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#else
    #define EPGE_DBG(params)
    #define EPGE_ERROR_DBG(params)
#endif

static void NotifySearchEventToClient(_in_ ULONG status,
                                      _in_ ULONG network_type,
                                      _in_ LOCATOR *jObjServiceLocator,
                                      _in_ USHORT num_of_ts,
                                      _in_ USHORT cur_ts);


SYSTEM_STATUS ENGAPINetworkSearchStopSearch_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg)
{
    STATUS api_status = ERROR;

    EPGE_DBG(("ENGAPINetworkSearchStopSearch_Stub"));

    api_status = ENGAPINetworkSearchStopSearch();

    *(msg->msg_id) = msg_id;
    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_DBG(("ENGAPINetworkSearchStopSearch_Stub Exit status[%d]", api_status));
    return IPCUTIL_STATUS_OK;
}

SYSTEM_STATUS ENGAPINetworkSearchStartSearch_Stub(uint32_t msg_id,
                                                  uint8_t *pl,
                                                  uint32_t pl_sz,
                                                  IPCUtil_Message *msg)
{
    NETWORK_INFO network_info           = {0};
    NETWORK_SEARCH_PARAM search_param   = {0};
    ULONG ind                           = 0;
    STATUS api_status                   = ERROR;
    UBYTE start_index                   = 0;
    BOOLEAN flush                       = 0;
    const uint8_t *arg                  = pl;

    EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub"));

    arg = IPCUtil_DeserializeUint32(arg, &search_param.search_type);
    arg = IPCUtil_DeserializeUint32(arg, &search_param.scan_type);
    arg = IPCUtil_DeserializeUint32(arg, &search_param.scan_mode);
    arg = IPCUtil_DeserializeUint32(arg, &search_param.network_info_type);
    arg = IPCUtil_DeserializeUint32(arg, &search_param.search_source);

    EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub:"
        "search_type[%lu]scan_type[%lu]scan_mode[%lu]network_info_type[%lu]search_source[%d]",
         search_param.search_type, search_param.scan_type,search_param.scan_mode,
        search_param.network_info_type,search_param.search_source));

    for (ind = 0; ind < TS_SOURCE_MAX; ind++)
    {
        arg = IPCUtil_DeserializeUint16(arg, &search_param.ts_sources[ind]);
        EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub:ts_sources[%d]= [%d]",ind, search_param.ts_sources[ind]));
    }

    arg = IPCUtil_DeserializeUint16(arg, &search_param.delivery_desc_num);

    EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub:delivery_desc_num[%d]",search_param.delivery_desc_num));

    search_param.delivery_descriptor_list = (DELIVERY_DESC *)APIMalloc(search_param.delivery_desc_num * sizeof(DELIVERY_DESC));

    if (NULL != search_param.delivery_descriptor_list)
    {
        for(ind = 0; ind < search_param.delivery_desc_num; ind++)
        {
            /*DeSerialize DELIVERY_DESC/CABLE_DELIVERY*/
            arg = IPCUtil_DeserializeUint8(arg, &search_param.delivery_descriptor_list[ind].tag);
            arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&search_param.delivery_descriptor_list[ind].network.cable.frequency);
            arg = IPCUtil_DeserializeUint32(arg, (uint32_t *)&search_param.delivery_descriptor_list[ind].network.cable.symbol_rate);
            arg = IPCUtil_DeserializeUint8(arg, &search_param.delivery_descriptor_list[ind].network.cable.modulation);
            arg = IPCUtil_DeserializeUint8(arg, &search_param.delivery_descriptor_list[ind].network.cable.FEC_inner);
            arg = IPCUtil_DeserializeUint8(arg, &search_param.delivery_descriptor_list[ind].network.cable.FEC_outer);

            EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub:"
                "tag[%d]frequency[0x%x] symbol_rate[0x%x]modulation[%d]FEC_inner[%d]FEC_outer[%d]",
                            search_param.delivery_descriptor_list[ind].tag,
                            search_param.delivery_descriptor_list[ind].network.cable.frequency,
                            search_param.delivery_descriptor_list[ind].network.cable.symbol_rate,
                            search_param.delivery_descriptor_list[ind].network.cable.modulation,
                            search_param.delivery_descriptor_list[ind].network.cable.FEC_inner,
                            search_param.delivery_descriptor_list[ind].network.cable.FEC_outer));
        }
        arg = IPCUtil_DeserializeUint16(arg, &search_param.start_ts_index);
        arg = IPCUtil_DeserializeUint16(arg, &search_param.home_network_index);
        arg = IPCUtil_DeserializeUint32(arg, &network_info.network_info_type);
        arg = IPCUtil_DeserializeUint8(arg, &start_index);
        arg = IPCUtil_DeserializeUint8(arg, (uint8_t *)&flush);

        EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub:"
            "start_ts_index[%d]home_network_index[%d]network_info_type[%d]",
            search_param.start_ts_index, search_param.home_network_index, network_info.network_info_type));

        EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub:start_index[%d]flush[%d]",
            start_index, flush));

        api_status = ENGAPINetworkSearchStartSearch(&search_param, &network_info, start_index, flush);

        APIFree(search_param.delivery_descriptor_list);
    }

    *(msg->msg_id) = msg_id;
    APPENGRPC_FillReturnStatus(msg, api_status);
    EPGE_DBG(("ENGAPINetworkSearchStartSearch_Stub Exit"));
    return SERIALIZE_OK;
}

SYSTEM_STATUS ENGAPINetworkSearchRegisterSearchHandler_Stub(BOOLEAN reg,
                                                            uint8_t *pl,
                                                            uint32_t pl_sz,
                                                            IPCUtil_Message *msg)
{
    EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler_Stub"));

    if (reg == TRUE)
    {
        EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler_Stub:"
            "Register NetworkSearch Handler"));
        ENGAPINetworkSearchRegisterSearchHandler(NotifySearchEventToClient);
    }
    else
    {
        EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler_Stub:"
            "Remove Registered NetworkSearch Handler"));
        ENGAPINetworkSearchRegisterSearchHandler(NULL);
    }

    APPENGRPC_FillReturnStatus(msg, OK);

    EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler_Stub Exit"));
    return SYSTEM_STATUS_OK;
}


static void NotifySearchEventToClient(_in_ ULONG status,
                                      _in_ ULONG network_type,
                                      _in_ LOCATOR *jObjServiceLocator,
                                      _in_ USHORT num_of_ts,
                                      _in_ USHORT cur_ts)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    uint32_t msg_len    = 0u;

    EPGE_DBG(("EPGE_Notify_network_search_event"));

    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(SERVICE_REF);
    msg_len += IPCUtil_SizeofUint16();
    msg_len += IPCUtil_SizeofUint16();

    IPCUtil_AllocateMessage(&msg, msg_len, 0);

    stat = IPCUtil_SerializeUint32(&msg, EPGE_EVENT_ID_NW_SEARCH);
    stat |= IPCUtil_SerializeUint32(&msg, status);
    stat |= IPCUtil_SerializeUint32(&msg, network_type);
    stat |= IPCUtil_SerializeUint16(&msg, jObjServiceLocator->loc.srv_ref.service_id);
    stat |= IPCUtil_SerializeUint16(&msg, jObjServiceLocator->loc.srv_ref.transport_stream_id);
    stat |= IPCUtil_SerializeUint16(&msg, jObjServiceLocator->loc.srv_ref.original_network_id);
    stat |= IPCUtil_SerializeUint16(&msg, num_of_ts);
    stat |= IPCUtil_SerializeUint16(&msg, cur_ts);
    if (SERIALIZE_OK == stat)
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_NOTIFY_EVENT;
        APPENGRPCSERVER_SendMsgToClient(IPC_MSG_TYPE_ASYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
}

