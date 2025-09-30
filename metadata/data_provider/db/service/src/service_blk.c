/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : service_blk.c
*  Author               : Pravallika Choudhary T & D.G.Patel
*  Originated           : 11-Sep-2013
*
*  Description          : Handles updation of blocked database
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"

/* XTV includes */
#include "x37_ctlg.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "locator.h"

/* NVRAM Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CMCF Includes */
#include "system_common.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "service_log.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "service_db.h"

SYSTEM_STATUS DBS_BLK_UpdateDB(void)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    STATUS                  status = ERROR;
    NVRAM_BLOCKED_CHANNEL   blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    uint8_t                 blk_index = 0;

    DBS_DECLARE_FUNCTION("DBS_BLK_UpdateDB");
    DBS_LOG_FN_ENTRY();

    /* Retreieve the list of blocked channels from NVRAM */
    if (OK != (status = STORAGE_API_GetBlockedChannelList(blocked_channels)))
    {
        DBS_LOG_ERROR(("STORAGE_API_GetBlockedChannelList() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_BLKDelete())))
    {
        DBS_LOG_ERROR(("DBS_DB_BLKDelete( ) failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        for (blk_index = 0; blk_index < EPGE_NV_MAX_BLOCKED_SERVICES; blk_index++)
        {

            if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_BLKInsert(
                                            blocked_channels[blk_index].pseudo_channel))))
            {
                DBS_LOG_ERROR(("blk_index: %d DBS_DB_BLKInsert(pseudo_ch: %d) failed with 0x%08X",
                        blk_index, blocked_channels[blk_index].pseudo_channel, return_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }
        DBS_DB_CommitTransaction(TRUE);
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_BLK_CommitList(
                    DBC_CLIENT_HANDLE       client_handle,
                    NVRAM_BLOCKED_CHANNEL * blk_list)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    STATUS                  status = ERROR;

    DBS_DECLARE_FUNCTION("DBS_BLK_CommitList");
    DBS_LOG_FN_ENTRY();

    if (OK != (status = STORAGE_API_PutBlockedChannelList(blk_list)))
    {
        DBS_LOG_ERROR(("STORAGE_API_PutBlockedChannelList() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DBS_BLK_UpdateDB())))
    {
        DBS_LOG_ERROR(("DBS_BLK_UpdateDB() failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}
#ifdef __cplusplus

}

#endif
