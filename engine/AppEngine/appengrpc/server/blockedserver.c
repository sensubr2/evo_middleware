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
*  File Name           :  blockedserver.c                                     *
*  Author              :  Sathiyapriya                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Blocked channel server module                       *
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
#include "blockedserver.h"
#include "appengrpc.h"
#include "appengrpcclient.h"
#include "applistener.h"


/* generalizing the debug macro for this file */
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_BMAIL_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


SYSTEM_STATUS ENGAPIBlockedOverrideBlocking_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg)
{
    STATUS api_status   = OK;
    uint32_t event;

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &event);

    api_status = ENGAPIBlockedOverrideBlocking(event);

    return APPENGRPC_FillReturnStatus(msg, api_status);
}