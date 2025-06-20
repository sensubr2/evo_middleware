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
*  Task/Module Name    :  SI Service Module                                   *
*  File Name           :  onsimserver.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.28  $$Author:   raghug  $$Date:   Jul 18 2007 18:49:02  $   *
*                                                                             *
******************************************************************************/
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
#include "onsimserver.h"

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

SYSTEM_STATUS ENGAPIOnSimRegisterOtherNetworkNIT_Stub(uint32_t msg_id,
                                                      uint8_t *pl,
                                                      uint32_t pl_sz,
                                                      IPCUtil_Message *msg)
{
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    STATUS api_status       = ERROR;
    DELIVERY_INFO_PARAM del_info_param = {0};

    EPGE_ENTRY_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint16(pl, (uint16_t *)&del_info_param.delivery_info_count);

    del_info_param.delivery_info = APIMalloc(sizeof(DELIVERY_INFO) * del_info_param.delivery_info_count);

    if (del_info_param.delivery_info != NULL)
    {
        pl = (uint8_t *)IPCUtil_DeSerializeData(pl, (uint8_t *)del_info_param.delivery_info,
                    (del_info_param.delivery_info_count * sizeof(DELIVERY_INFO)));

        api_status = ENGAPIOnSimRegisterOtherNetworkNIT(&del_info_param);

        status = APPENGRPC_FillReturnStatus(msg, api_status);

        APIFree(del_info_param.delivery_info);
    }
    else
    {
        EPGE_ERROR_DBG(("Memory Allocation failed !!!"));
        status = APPENGRPC_FillReturnStatus(msg, ERROR);
    }

    EPGE_EXIT_DBG(("ENGAPIOnSimRegisterOtherNetworkNIT_Stub"));

    return status;
}

