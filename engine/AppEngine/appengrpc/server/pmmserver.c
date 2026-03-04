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
 *  Task/Module Name      : PMM Stub
 *  File Name             : pmmserver.c
 *  Author                : Copilot
 *  Originated            :
 *
 *  Description           : Generic interface between the Client(EPG/ITV/BROWSER/NF/QT)
 *                          and server for PMM stub.
 *
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  ---------------------------------------------------------------------------
 *
 ******************************************************************************/
#include "type.h"
#include "nds/xstd.h"
#include "hditype.h"
#include "device.h"

/* XTV includes    */
#include "xtv1_037.h"
#include "system_common.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"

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
#include "pmmserver.h"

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
SYSTEM_STATUS ENGAPIPMMControlCEScheduleReboot_Stub(uint32_t msg_id,
                                                    uint8_t *pl,
                                                    uint32_t pl_sz,
                                                    IPCUtil_Message *msg)
{
    CE_SCHEDULE_REBOOT reboot_action = CE_SCHEDULE_REBOOT_INVALID;
    STATUS api_status                = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIPMMControlCEScheduleReboot_Stub"));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, (uint32_t *)&reboot_action);
    api_status = ENGAPIPMMControlCEScheduleReboot(reboot_action);
    APPENGRPC_FillReturnStatus(msg, api_status);

    EPGE_EXIT_DBG(("ENGAPIPMMControlCEScheduleReboot_Stub"));
    return IPCUTIL_STATUS_OK;
}
#endif /* FEATURE_AUTO_STANDBY_REBOOT */
