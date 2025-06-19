/*******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
******************************************************************************/
/*! \file appvodserver.c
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
#include "client_cfg.h"

#include "appengrpc.h"
#include "appvod.h"
#include "appvodserver.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)    
    #define EPGE_ERROR_DBG(params)  
#else
    #define EPGE_DBG(params)    
    #define EPGE_ERROR_DBG(params) 
#endif

SYSTEM_STATUS ENGAPIGetVODGroupIDInfo_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg)
{
    SYSTEM_STATUS       status = IPCUTIL_STATUS_OK;
    STATUS              api_status = ERROR;
    const uint8_t       *arg = pl;
    uint32_t            msg_len = 0u;
    GROUP_ID_ACQ_SOURCE source = 0;
    BOOLEAN             forced_acquire = FALSE;
    GROUP_ID_REF        group_id_ref = {0};

    EPGE_DBG((" ENGAPIGetVODGroupIDInfo_Stub : START"));

    arg  = IPCUtil_DeserializeUint32(arg, (uint32_t *)&source);
    arg  = IPCUtil_DeserializeUint8(arg, (uint8_t *)&forced_acquire);
    EPGE_DBG((" source [%d] forced_acquire:[%d]", source, forced_acquire));
    
    api_status = ENGAPIGetVODGroupIDInfo(source, forced_acquire, &group_id_ref);

    msg_len += IPCUtil_SizeofUint32();
    msg_len += sizeof(GROUP_ID_REF);
    IPCUtil_AllocateMessage(msg, msg_len, 0);
    
    status  = IPCUtil_SerializeUint32(msg, api_status);
    status |= IPCUtil_SerializeData(msg, (uint8_t *)&group_id_ref, sizeof(GROUP_ID_REF));

    EPGE_DBG(("Called ENGAPIGetVODGroupIDInfo_Stub function and status %d", api_status));
    return status;
}

#endif /*#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))*/

