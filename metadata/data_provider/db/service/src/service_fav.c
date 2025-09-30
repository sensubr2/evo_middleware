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
*  File Name            : service_fav.c
*  Author               : Pravallika Choudhary T & D.G. Patel
*  Originated           : 11-Sep-2013
*
*  Description          : Handles updation of favourite database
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
#include "locator.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"

/* NVRAM Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* CMCF Includes */
#include "system_common.h"

#include "appbase.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "service_log.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "service_db.h"

SYSTEM_STATUS DBS_FAV_UpdateDB(void)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    STATUS                  status = ERROR;
    NVRAM_FAVORITE_CHANNEL  favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    uint16_t                fav_index = 0;
    uint8_t                 user_id = (uint8_t)ILLEGAL_USER_ID;
    uint16_t                sequence_number = 0;

    DBS_DECLARE_FUNCTION("DBS_FAV_UpdateDB");
    DBS_LOG_FN_ENTRY();

    if (OK != (status = STORAGE_API_GetFavoriteList(favourite_list)))
    {
        DBS_LOG_ERROR(("STORAGE_API_GetFavoriteList() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_FAVDelete())))
    {
        DBS_LOG_ERROR(("DBS_DB_FAVDelete( ) failed with 0x%08X", return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            if (ILLEGAL_CHANNEL_NUMBER == favourite_list[fav_index].pseudo_ch)
            {
                user_id = DBS_FAV_GetDefaultUserId(fav_index);
            }
            else
            {
                user_id = favourite_list[fav_index].user_id;
            }
            sequence_number = fav_index;

            if (!SYSTEM_STATUS_IS_OK((return_status = DBS_DB_FAVInsert(
                                            favourite_list[fav_index].pseudo_ch,
                                            user_id,
                                            sequence_number))))
            {
                DBS_LOG_ERROR(("fav_index: %d DBS_DB_FAVInsert(pseudo_ch: %d, user_id: %d, sequence_number: %d) "\
                    "failed with 0x%08X", fav_index, favourite_list[fav_index].pseudo_ch, user_id, sequence_number,
                        return_status));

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

SYSTEM_STATUS DBS_FAV_CommitList(
                    DBC_CLIENT_HANDLE           client_handle,
                    NVRAM_FAVORITE_CHANNEL *    fav_list)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    NVRAM_FAVORITE_CHANNEL  fav_old[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    STATUS                  status = ERROR;
    uint16_t                fav_index = 0;

    DBS_DECLARE_FUNCTION("DBS_FAV_CommitList");
    DBS_LOG_FN_ENTRY();

    if (OK != (status = STORAGE_API_GetFavoriteList(fav_old)))
    {
        DBS_LOG_ERROR(("STORAGE_API_GetFavoriteList() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != (status = STORAGE_API_PutFavoriteList(fav_list)))
    {
        DBS_LOG_ERROR(("STORAGE_API_PutFavoriteList() failed with 0x%08X", status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        for (; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index ++)
        {
            if ((fav_old[fav_index].pseudo_ch != fav_list[fav_index].pseudo_ch) ||
                (fav_old[fav_index].user_id != fav_list[fav_index].user_id))
            {
                return_status = DBS_DB_FAVUpdate(fav_list[fav_index].pseudo_ch,
                                                 fav_list[fav_index].user_id,
                                                 fav_index);
                if (DP_API_STATUS_OK != return_status)
                {
                    DBS_LOG_ERROR(("DBS_DB_FAVUpdate() failed with 0x%08X at %d",
                                return_status, fav_index));
                    break;
                }
            }
        }
        DBS_DB_CommitTransaction(TRUE);
    }
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

uint8_t DBS_FAV_GetDefaultUserId(uint16_t fav_index)
{
    uint8_t     user_id = (uint8_t)ILLEGAL_USER_ID;
    uint16_t    max_user_fav_svcs = 0;

    /* Manual mode */
    if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
    {
        max_user_fav_svcs = EPGE_NV_MAX_FAV_SERVICES/EPGE_NV_MAX_NUM_USERS;

        if (max_user_fav_svcs)
        {
            user_id = (uint8_t)(fav_index / max_user_fav_svcs);
        }
        if (user_id > EPGE_NV_MAX_NUM_USERS)
        {
            user_id = ALL_USER_ID;
        }
    }
    /* Auto mode */
    else
    {
        user_id = (uint8_t)ILLEGAL_USER_ID;
    }
    return user_id;
}

#ifdef __cplusplus

}

#endif

