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
*  Task/Module Name    :  Application Utility information module              *
*  File Name           :  blockedclient.c                                     *
*  Author              :  Sathiyapriya                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Blocked channel client module                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  ---------------------------------------------------------------------------*
*  $Revision:   1.00  $$Author:     $$Date:                                   *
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
#include "apihdtv.h"
#include "apinvram.h"
#include "apievent.h"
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
#include "appbase.h"
#include "apiipc.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "service_common.h"
#include "blocked.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"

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

/*********************** Declaration**********************************/

/*********************** Definition**********************************/

STATUS ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT event)
{
    IPCUtil_Message msg     = {0};
    SYSTEM_STATUS status    = SERIALIZE_FAILURE;
    uint32_t api_status     = ERROR;
    uint32_t msg_in_len     = 0u;
    uint32_t msg_out_len    = 0u;

    EPGE_ENTRY_DBG(("ENGAPIBlockedOverrideBlocking Entry"));

    msg_in_len  += IPCUtil_SizeofUint32();

    IPCUtil_AllocateMessage(&msg, msg_in_len, msg_out_len);

    status = IPCUtil_SerializeUint32(&msg, event);

    if(status != SERIALIZE_OK)
    {
        EPGE_DBG(("Serialize data failed, status %d.", status));
    }
    else
    {
        *(msg.msg_id) = EPGE_RPC_FUNC_ID_OVERRIDE_BLOCKED_PIN;
        api_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);

    EPGE_EXIT_DBG(("ENGAPIBlockedOverrideBlocking Exit"));

    return api_status;
}