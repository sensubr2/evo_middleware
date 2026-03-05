/******************************************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2025                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : PMM
 *  File Name             : pmmclient.c
 *  Author                : Copilot
 *  Originated            :
 *
 *  Description           : Interface between the Client(EPG/ITV/BROWSER/NF/QT)
 *                          and server for PMM.
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  ---------------------------------------------------------------------------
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
#include "apisvm.h"
#include "api_ffs.h"
#include "apiipc.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apidld.h"
#include "apicontext.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Specific */
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "appengrpc.h"
#include "system.h"
#include "pmm.h"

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

#ifdef FEATURE_AUTO_STANDBY_REBOOT
STATUS ENGAPIPMMControlCEScheduleReboot(_in_ CE_SCHEDULE_REBOOT reboot_action)
{
    IPCUtil_Message msg = {0};
    STATUS rpc_status   = ERROR;
    SYSTEM_STATUS stat  = SERIALIZE_FAILURE;

    EPGE_ENTRY_DBG(("ENGAPIPMMControlCEScheduleReboot"));

    IPCUtil_AllocateMessage(&msg, IPCUtil_SizeofUint32(), IPCUtil_SizeofUint32());

    stat = IPCUtil_SerializeUint32(&msg, reboot_action);
    *(msg.msg_id) = EPGE_RPC_FUNC_ID_PMM_CONTROL_CE_SCHEDULE_REBOOT;

    if (stat == SERIALIZE_OK)
    {
        rpc_status = APPENGRPCCLIENT_SendMsgToServer(IPC_MSG_TYPE_SYNC, &msg);
    }

    IPCUtil_FreeMessage(&msg);
    EPGE_EXIT_DBG(("ENGAPIPMMControlCEScheduleReboot"));
    return rpc_status;
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
