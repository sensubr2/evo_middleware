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
*  Project Name        :                                                      *
*  Task/Module Name    :                                                      *
*  File Name           :  onsimclient.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "onsim.h"

#include "appengrpc.h"
#include "appengrpcclient.h"

#if(defined _DEBUG  || defined WIN32)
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

STATUS ENGAPIOnSimRegisterOtherNetworkNIT(_in_ DELIVERY_INFO_PARAM *del_info_param)
{
    SYSTEM_STATUS stat   = SERIALIZE_FAILURE;
    IPCUtil_Message msg  = {0};
    uint32_t msg_len     = 0u;
    STATUS status        = ERROR;
    USHORT del_info_list = 0;

    EPGE_ENTRY_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT"));

    if (NULL != del_info_param)
    {
        del_info_list = del_info_param->delivery_info_count;

        msg_len += IPCUtil_SizeofUint16();
        msg_len += del_info_list * sizeof(DELIVERY_INFO);

        IPCUtil_AllocateMessage(&msg, msg_len, 0);

        stat = IPCUtil_SerializeUint16(&msg, del_info_param->delivery_info_count);

        stat |= IPCUtil_SerializeData(&msg, (uint8_t *) del_info_param->delivery_info,
                                      (del_info_list * sizeof(DELIVERY_INFO)));

        if (SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_REG_OTHER_NW_NIT;

            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);

            EPGE_DBG(("Called Client_SendMsg function and returned status %d", status));
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT"));
    return status;
}

