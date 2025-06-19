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
*  Task/Module Name    :  Network search
*  File Name           :
*  Author              :  Rajendrak
*  Originated          :
*
*  Description         :  Generic interface between the Client(EPG/ITV/BROWSER/NF)
*                         and server for NW search.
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
#include "appengrpcclient.h"
#include "applistener.h"

#if (defined _DEBUG  || defined WIN32)
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#else
#define EPGE_DBG(params)
#define EPGE_ERROR_DBG(params)
#endif

/******************************** Declarations ****************************/

extern void NETWORKSEARCHCLIENT_HandlerStub(void *payload, void *clbk_fp);

/******************************** Definitions ******************************/

/* Register the Network search */
void ENGAPINetworkSearchRegisterSearchHandler(_in_ NetworkSearchClBk clbk)
{
    EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler"));

    APPLISTENER_RegisterCallback(EPGE_EVENT_ID_NW_SEARCH, clbk);

    EPGE_DBG(("ENGAPINetworkSearchRegisterSearchHandler Exit"));
}

STATUS ENGAPINetworkSearchStopSearch(void)
{
    IPCUtil_Message msg = {0};
    STATUS status       = ERROR;

    EPGE_DBG(("NetworkSearchStopSearch"));

    IPCUtil_AllocateMessage(&msg, 0, IPCUtil_SizeofUint32());

    *(msg.msg_id) = EPGE_RPC_FUNC_ID_STOP_NW_SEARCH;

    status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

    EPGE_DBG(("NetworkSearchStopSearch Exit"));
    IPCUtil_FreeMessage(&msg);
    return status;
}

STATUS ENGAPINetworkSearchStartSearch(_in_ NETWORK_SEARCH_PARAM *search_param,
                                      _in_ NETWORK_INFO *network_info,
                                      _in_ UBYTE start_index,
                                      _in_ BOOLEAN flush)
{
    IPCUtil_Message msg = {0};
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;
    STATUS status       = ERROR;
    USHORT msg_in_len   = 0;
    USHORT ind          = 0;

    EPGE_DBG(("NetworkSearchStartSearch"));
    if ((NULL != search_param) && (NULL != network_info))
    {
        msg_in_len += sizeof(NETWORK_SEARCH_PARAM);
        msg_in_len += (sizeof(DELIVERY_DESC) * search_param->delivery_desc_num);
        msg_in_len += sizeof(NETWORK_INFO);
        msg_in_len += IPCUtil_SizeofUint8();
        msg_in_len += IPCUtil_SizeofUint8();

        IPCUtil_AllocateMessage(&msg, msg_in_len, IPCUtil_SizeofUint32());

        /*Serialize NETWORK_SEARCH_PARAM*/
        stat = IPCUtil_SerializeUint32(&msg, search_param->search_type);
        stat |= IPCUtil_SerializeUint32(&msg, search_param->scan_type);
        stat |= IPCUtil_SerializeUint32(&msg, search_param->scan_mode);
        stat |= IPCUtil_SerializeUint32(&msg, search_param->network_info_type);
        stat |= IPCUtil_SerializeUint32(&msg, search_param->search_source);
        for(ind = 0; ind < TS_SOURCE_MAX; ind++)
        {
            stat |= IPCUtil_SerializeUint16(&msg, search_param->ts_sources[ind]);
        }
        stat |= IPCUtil_SerializeUint16(&msg, search_param->delivery_desc_num);
        for(ind = 0; ind < search_param->delivery_desc_num; ind++)
        {
            /*Serialize DELIVERY_DESC/CABLE_DELIVERY*/
            stat |= IPCUtil_SerializeUint8(&msg, search_param->delivery_descriptor_list[ind].tag);
            stat |= IPCUtil_SerializeUint32(&msg, search_param->delivery_descriptor_list[ind].network.cable.frequency);
            stat |= IPCUtil_SerializeUint32(&msg, search_param->delivery_descriptor_list[ind].network.cable.symbol_rate);
            stat |= IPCUtil_SerializeUint8(&msg, search_param->delivery_descriptor_list[ind].network.cable.modulation);
            stat |= IPCUtil_SerializeUint8(&msg, search_param->delivery_descriptor_list[ind].network.cable.FEC_inner);
            stat |= IPCUtil_SerializeUint8(&msg, search_param->delivery_descriptor_list[ind].network.cable.FEC_outer);
        }
        stat |= IPCUtil_SerializeUint16(&msg, search_param->start_ts_index);
        stat |= IPCUtil_SerializeUint16(&msg, search_param->home_network_index);
        stat |= IPCUtil_SerializeUint32(&msg, network_info->network_info_type);
        stat |= IPCUtil_SerializeUint8(&msg, start_index);
        stat |= IPCUtil_SerializeUint8(&msg, flush);
        if (SERIALIZE_OK == status)
        {
            *msg.msg_id = EPGE_RPC_FUNC_ID_START_NW_SEARCH;
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
        }

        IPCUtil_FreeMessage(&msg);
    }
    EPGE_DBG(("NetworkSearchStartSearch Exit"));
    return status;
}

void NETWORKSEARCHCLIENT_HandlerStub(_in_ void *payload, _in_ void *clbk_fp)
{
    NETWORK_SEARCH_APP_RESULT search_result;
    LOCATOR jObjServiceLocator;
    const uint8_t *arg = payload;

    memset(&search_result, 0, sizeof(NETWORK_SEARCH_APP_RESULT));

    EPGE_DBG(("NETWORKSEARCHCLIENT_HandlerStub"));
    arg = IPCUtil_DeserializeUint32(arg, &(search_result.search_status));
    arg = IPCUtil_DeserializeUint32(arg, &(search_result.search_type));
    arg = IPCUtil_DeserializeUint16(arg, &jObjServiceLocator.loc.srv_ref.service_id);
    arg = IPCUtil_DeserializeUint16(arg, &jObjServiceLocator.loc.srv_ref.transport_stream_id);
    arg = IPCUtil_DeserializeUint16(arg, &jObjServiceLocator.loc.srv_ref.original_network_id);
    arg = IPCUtil_DeserializeUint16(arg, &(search_result.max_ts));
    arg = IPCUtil_DeserializeUint16(arg, &(search_result.cur_ts));

    search_result.loc = &jObjServiceLocator;

    ((NetworkSearchClBk)clbk_fp)(&search_result);

    EPGE_DBG(("NETWORKSEARCHCLIENT_HandlerStub: Exit"));
}

