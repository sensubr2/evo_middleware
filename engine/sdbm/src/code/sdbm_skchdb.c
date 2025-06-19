/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_skdb.c
 *  \brief skipped channel Database module.
 *
 *  skipped channel database is maintained here.
 *
 *  \author Basavaraj Natikar
 *  \see sdbm_skchdb.h
 *
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apidbm.h"
#include "apievent.h"
#include "apigui.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "locator.h"

#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "sdbm_batdb.h"
#include "sdbm_onsdb.h"
#include "sdbm_debug.h"
#include "sdbm_config.h"
#include "sdbm_skchdb.h"


/*******************************************************************************
 *                        Local definitions                                    *
 ******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static USHORT GetPseudoChannelNumber(SDBM_CLIENT_HANDLE handle, USHORT nv_sk_ch_num);


/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

STATUS SDBMSKCHDB_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle,
    SKIPPED_CHANNEL *skipped_list, BOOLEAN *is_refreshed)
{
    STATUS status = ERROR;
    USHORT nv_skipped_ch_num = ILLEGAL_CHANNEL_NUMBER;
    USHORT skipped_index = 0;
    USHORT pseudo_chanel_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMSKCHDB_RefreshListOnFtaUpdate", "Entry"));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMSKCHDB_RefreshListOnFtaUpdate :::", " skipped_list: %p, is_refreshed: %p",
        skipped_list, is_refreshed));

    *is_refreshed = FALSE;

    status = STORAGE_API_GetSkippedChannelList(skipped_list);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_GetSkippedChannelList()", " returned, status: %u", status));

    if (status == OK)
    {
        for (skipped_index = 0; skipped_index < max_skipped_services; skipped_index++)
        {
            nv_skipped_ch_num = skipped_list[skipped_index].pseudo_ch;

            if (nv_skipped_ch_num != ILLEGAL_CHANNEL_NUMBER)
            {
                /* Skipped cahnnel is FTA channel if stored value is greater than or equal to ONS_SKCH_BASE_OFFSET */
                if (nv_skipped_ch_num >= ONS_SKCH_BASE_OFFSET)
                {
                    SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
                        (nv_skipped_ch_num - ONS_SKCH_BASE_OFFSET), &pseudo_chanel_num);

                    if (pseudo_chanel_num == INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
                    {
                        skipped_list[skipped_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                        skipped_list[skipped_index].user_id   = ILLEGAL_USER_ID;
                        *is_refreshed = TRUE;
                    }
                }
                else
                {
                    SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "SDBMSKCHDB_RefreshListOnFtaUpdate:", " skipped channel: %u is not FTA", nv_skipped_ch_num));
                }
            }
        }

    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMSKCHDB_RefreshListOnFtaUpdate", "Exit"));

    return status;
}


STATUS SDBMSKCHDB_RefreshOnFtaUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    BOOLEAN is_skipped_list_refreshed = FALSE;
    SKIPPED_CHANNEL skipped_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)]= {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnFtaUpdate", "Entry"));

    status = SDBMSKCHDB_RefreshListOnFtaUpdate (handle, skipped_list, &is_skipped_list_refreshed);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMSKCHDB_RefreshOnFtaUpdate()", " returned, status: %u %d", status, is_skipped_list_refreshed));

    if (status == OK && is_skipped_list_refreshed == TRUE)
    {
        status = STORAGE_API_PutSkippedChannelList(skipped_list);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "STORAGE_API_PutSkippedList:", " return status: %u", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMSKCHDB_RefreshOnFtaUpdate", "Exit"));

    return status;
}

BOOLEAN SDBMSKCHDB_IsSkippedChannel (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id) 
{
    STATUS status = ERROR;
    USHORT sk_index = 0;
    USHORT skipped_channel = 0;
    USHORT nv_skipped_channel = 0;
    BOOLEAN is_skippedchannel = FALSE;
    SKIPPED_CHANNEL skippedchannel_list[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)] = {{0}}; 
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMSKCHDB_IsSkippedChannel", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMSKCHDB_IsSkippedChannel:", " pseudo_ch: %u, userID: %u", pseudo_ch, user_id));

    if ((user_id < EPGE_NV_MAX_NUM_USERS) || (user_id == ALL_USER_ID))
    {
        if (pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
        {
            status = STORAGE_API_GetSkippedChannelList(skippedchannel_list); 

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_GetFavoriteList", " Status = %d", status));

            /*  Determine whether the channel is skipped list  */
            if (status == OK)
            {
                for (sk_index = 0; sk_index < max_skipped_services; sk_index++)
                {
                    nv_skipped_channel = skippedchannel_list[sk_index].pseudo_ch;

                    if (nv_skipped_channel != ILLEGAL_CHANNEL_NUMBER)
                    {
                        skipped_channel = GetPseudoChannelNumber(handle, nv_skipped_channel);
                        if ((skipped_channel == pseudo_ch)
                           && ((skippedchannel_list[sk_index].user_id == (UBYTE)user_id) || ((UBYTE)user_id == ALL_USER_ID)))
                        {
                            is_skippedchannel =   TRUE;
                            break;
                        }
                    }
                }
            }
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMSKCHDB_IsSkippedChannel", "invalid user id"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMSKCHDB_IsSkippedChannel", " ::: pseudo_ch = %d , is_favourite = %d",
        pseudo_ch, is_skippedchannel));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "SDBMSKCHDB_IsSkippedChannel", "Exit"));

    return is_skippedchannel;
}

STATUS SDBMSKCHDB_RefreshOnBatUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    BOOLEAN is_refreshed = FALSE;
    BOOLEAN is_ch_present = FALSE;
    USHORT skipped_index = 0;
    USHORT bat_index = 0;
    USHORT nv_skipped_ch_num = 0;
    USHORT ons_slot_index = INVALID_ONS_SERVICE_INDEX;
    SKIPPED_CHANNEL skipped_channel[SAFE_ARRAY_SIZE(EPGE_NV_MAX_SKIPPED_SERVICES)] = {{0}};
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnBatUpdate", "Entry"));

    status  = STORAGE_API_GetSkippedChannelList(skipped_channel); 

    if (status == OK)
    {
        for (skipped_index = 0; skipped_index < max_skipped_services; skipped_index++)
        {
            nv_skipped_ch_num = skipped_channel[skipped_index].pseudo_ch;

            if (nv_skipped_ch_num != ILLEGAL_CHANNEL_NUMBER && nv_skipped_ch_num < ONS_SKCH_BASE_OFFSET)
            {
                /* Check if the pseudo channel number represents own network service (BAT Service) */
                status = SDBMBATDB_CheckIfPseudoChIsInDb (nv_skipped_ch_num,
                    &is_ch_present, &bat_index, FALSE);

                /* If skipped channel is not in the BAT table invalidate the skipped channel number in NVRAM skipped service list */
                if ((status == OK) && (is_ch_present == FALSE) &&
                    CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE)
                {
                    SDBMONSDB_GetSlotIndexFromChannelNumber(handle,
                        nv_skipped_ch_num, FALSE, &ons_slot_index);

                    if(ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                    {
                        is_ch_present = TRUE;
                    }
                }
                if ((status == OK) && (is_ch_present == FALSE))
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Skipped channel", "[No = %3d] deleted !!!",nv_skipped_ch_num));
                    skipped_channel[skipped_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    skipped_channel[skipped_index].user_id   = ILLEGAL_USER_ID;
                    is_refreshed = TRUE;
                }
                else
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "SDBMBATDB_CheckIfPseudoChIsInDb", "status[%d] is_ch_present[%d] ",
                        status, is_ch_present));
                }
            }
        }
        if (is_refreshed == TRUE)
        {
            status  = STORAGE_API_PutSkippedChannelList(skipped_channel);  
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMSKCHDB_RefreshOnBatUpdate:", "is_refreshed [%d]",is_refreshed));
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMSKCHDB_RefreshOnBatUpdate", "failed status [%d]", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMSKCHDB_RefreshOnBatUpdate", "Exit"));

    return status;
}

static USHORT GetPseudoChannelNumber (SDBM_CLIENT_HANDLE handle, USHORT nv_sk_ch_num)
{
    USHORT pseudo_ch_num = ILLEGAL_CHANNEL_NUMBER;

    if (nv_sk_ch_num < ONS_SKCH_BASE_OFFSET)
    {
        pseudo_ch_num = nv_sk_ch_num;
    }
    else
    {
        SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
            (nv_sk_ch_num)-ONS_SKCH_BASE_OFFSET, &pseudo_ch_num);
    }

    return pseudo_ch_num;
}

STATUS SDBMSKCHDB_CommitList (SDBM_CLIENT_HANDLE handle, SKIPPED_CHANNEL *skipped_list)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMSKCHDB_CommitList", "Entry"));

    status = STORAGE_API_PutSkippedChannelList(skipped_list);

    if (OK == status)
    {
        SDBMBATDB_InitialiseSkippedInfoInDb (TRUE);
        SDBMONSDB_InitialiseSkippedInfoInOnsChannelInfo(handle, TRUE);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMSKCHDB_CommitList", "Exit"));

    return status;
}

STATUS SDBMSKCHDB_RetrieveList (SKIPPED_CHANNEL *skipped_list)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMSKCHDB_RetrieveList", "Entry"));

    status = STORAGE_API_GetSkippedChannelList(skipped_list);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMSKCHDB_RetrieveList", "Exit"));

    return status;
}

