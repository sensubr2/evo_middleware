/*******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file appvodclient.c
*   \brief  API file for get vod info.
*
*   \module name APPENG
*   \author Daniel Qin
*
*******************************************************************************/
#include "type.h"

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "apitype.h"
#include "apigui.h"
#include "device.h"
/* XTV includes */
#include "xtv1_037.h"
#include "xtvtypes.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "appmgr.h"
#include "apiplay.h"
#include "api_cmm.h"
#include "api_vod.h"
#include "apierror.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include "appengrpc.h"
#include "appengrpcclient.h"
#include "appvod.h"
#include "appvodserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)    
    #define EPGE_ERROR_DBG(params)  
#else
    #define EPGE_DBG(params)    
    #define EPGE_ERROR_DBG(params) 
#endif

STATUS ENGAPIGetVODGroupIDInfo( _in_ GROUP_ID_ACQ_SOURCE source, _in_ BOOLEAN forced_acquire , _out_ GROUP_ID_REF *group_id_ref)
{
    IPCUtil_Message     msg = {0};
    STATUS              status = ERROR;
    SYSTEM_STATUS       stat  = SERIALIZE_FAILURE;
    uint32_t            msg_in_len = 0u;    
    uint32_t            msg_out_len = 0u;
    const uint8_t       *args = NULL;

    EPGE_DBG(("ENGAPIGetVODGroupIDInfo Enter"));

    if (NULL != group_id_ref)
    {
        msg_in_len += IPCUtil_SizeofUint32();
        msg_in_len += IPCUtil_SizeofUint8();;
        msg_out_len += sizeof(GROUP_ID_REF);

        IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

        stat  = IPCUtil_SerializeUint32(&msg, source);
        stat |= IPCUtil_SerializeUint8(&msg, forced_acquire);
        if(SERIALIZE_OK == stat)
        {
            *(msg.msg_id) = EPGE_RPC_FUNC_ID_APPVOD_GET_VOD_GROUP_ID_INFO;
            
            status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
            
            if (OK == status)
            {
                args = IPCUtil_GetOutBuffer(&msg);
                args = IPCUtil_DeSerializeData(args, (uint8_t *)group_id_ref, sizeof(GROUP_ID_REF));
                EPGE_DBG(("status[%d] group_id[%d]\n", status, group_id_ref->group_id));
            }
        }

        IPCUtil_FreeMessage(&msg);
    }

    EPGE_DBG(("ENGAPIGetVODGroupIDInfo:EXIT "));
    return status;
}

#endif /*#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))*/

