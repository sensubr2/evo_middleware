/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_blkdb.c
 *  \brief Favourite module.
 *
 *  Blocked database is maintained here.
 *
 *  \author Franklin Suvi J
 *  \see sdbm_blkdb.h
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
#include "apidbm.h"
#include "apievent.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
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
#include "sdbm_blkdb.h"
#include "sdbm_skchdb.h"

/*******************************************************************************
 *                        Local definitions                                    *
 ******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static BOOLEAN IsBlockedServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pcn);
static STATUS GetAutoList (SDBM_CLIENT_HANDLE handle, LONG *channel_list_ptr, NVRAM_BLOCKED_CHANNEL *blocked_channels, USHORT size);
static STATUS GetManualList (SDBM_CLIENT_HANDLE handle, LONG *channel_list_ptr, NVRAM_BLOCKED_CHANNEL *blocked_channels, USHORT size);
static USHORT GetPseudoChannelNumber(SDBM_CLIENT_HANDLE handle, USHORT nv_blkd_ch_num);
static STATUS RebuildONSBlockedListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *blocked_list, BOOLEAN *is_rebuilt);


/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

/* Set all the elements of blocked channel array of NVRAM    */
STATUS SDBMBLKDB_ResetDb(void)
{
    STATUS status = ERROR;
    USHORT blocked_index = 0;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_ResetDb", "Entry"));

    /*
        Set the NVRAM -  blocked channel's pseudo channel array to
        ILLEGAL_CHANNEL_NUMBER, indicating that NVRAM is in use, but list
        is empty.
    */
    for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
    {
        blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    }

    /* Commit changes made to local variable, into NVRAM */
    status = STORAGE_API_PutBlockedChannelList(blocked_channel);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_PutBlockedChannelList()", "status[%d]", status));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_ResetDb", "Exit status = %u",status ));

    return status;
}

STATUS SDBMBLKDB_GetServiceList (SDBM_CLIENT_HANDLE handle, LONG *channel_list_ptr, EPG_SERVICE_LIST_TYPE filter, USHORT size)
{
    STATUS status = ERROR;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_GetServiceList", "Entry"));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBLKDB_GetServiceList",  "Filter:%d  size:%d", filter, size));

    if (channel_list_ptr == NULL || size > EPGE_NV_MAX_BLOCKED_SERVICES)
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_GetServiceList:", "Invalid Parameters"));

        goto Exit;
    }

    /* Retreieve the list of blocked channels from NVRAM */
    status = STORAGE_API_GetBlockedChannelList (blocked_channels);

    if (status != OK)
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "STORAGE_API_GetBlockedChannelList", "Failed status = %d", status));

        goto Exit;
    }

    /* Populate the channel list array on the basis of the filter passed from EPG*/
    switch (filter)
    {
    /* Get only those services that are saved as blocked */
    case EPG_SERVICE_LIST_TYPE_AUTO:
        status = GetAutoList (handle, channel_list_ptr, blocked_channels, size);
        break;

    /* Get the entire list as is */
    case EPG_SERVICE_LIST_TYPE_MANUAL:
        status = GetManualList (handle, channel_list_ptr, blocked_channels, size);
        break;

    default:
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_GetServiceList", "Unknown BlockedServiceList Filter = %d", filter));

        status = ERROR;

        break;
    }

Exit:
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBLKDB_GetServiceList", "status[%d]", status));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_GetServiceList", "Exit"));

    return status;
}

/*  Used to dectect duplicate channels - Whether the channel represented by psuedo_ch
    already exists in the structure NVRAM_BLOCKED_CHANNEL.
    returns true is the channel psuedo_ch exits in  blocked channel
*/
BOOLEAN SDBMBLKDB_IsServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pseudo_channel)
{
    STATUS status = ERROR;
    USHORT channel_index = 0;
    BOOLEAN retValue = FALSE;
    USHORT client_max_blocked_services = EPGE_NV_MAX_BLOCKED_SERVICES;
    USHORT nv_blocked_ch_num = 0;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT  pseudo_chanel_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_IsServiceAvailable", "Entry"));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBLKDB_IsServiceAvailable", "pseudo_channel[%d]", pseudo_channel));

    status = STORAGE_API_GetBlockedChannelList (blocked_channel);

    if( status == OK)
    {
        for(channel_index = 0; channel_index < client_max_blocked_services;
            channel_index++)
        {
            nv_blocked_ch_num = blocked_channel[channel_index].pseudo_channel;

            if(nv_blocked_ch_num != ILLEGAL_CHANNEL_NUMBER)
            {

                if(nv_blocked_ch_num < ONS_BLOCKED_BASE_OFFSET)
                {
                    if( nv_blocked_ch_num == pseudo_channel)
                    {
                        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "SDBMBLKDB_IsServiceAvailable:",
                            "is avail in the home channel"));

                        retValue = TRUE;

                        break;
                    }
                }
                else
                {
                    SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
                        (nv_blocked_ch_num-ONS_BLOCKED_BASE_OFFSET),
                        &pseudo_chanel_num);

                    if(pseudo_chanel_num == pseudo_channel)
                    {
                        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "SDBMBLKDB_IsServiceAvailable:",
                            "is avail in the ONS channel"));

                        retValue = TRUE;

                        break;
                    }
                }
            }
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_IsServiceAvailable ", "STORAGE_API_GetBlockedChannelList Failed!"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBLKDB_IsServiceAvailable", "with return value [%d]",retValue));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_IsServiceAvailable", "Exit"));

    return retValue;
}

USHORT SDBMBLKDB_GetNumOfServices (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    USHORT blocked_index = 0;
    USHORT pseudo_channel;
    USHORT count = 0;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT max_blocked_services = EPGE_NV_MAX_BLOCKED_SERVICES;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_GetNumOfServices", "Entry"));

    status = STORAGE_API_GetBlockedChannelList(blocked_channel);

    if (status != OK)
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "STORAGE_API_GetBlockedChannelList", "Failed!"));

        return count;
    }

    for (blocked_index = 0; blocked_index < max_blocked_services; blocked_index++)
    {
        pseudo_channel = blocked_channel[blocked_index].pseudo_channel;

        if (pseudo_channel != ILLEGAL_CHANNEL_NUMBER &&
            IsBlockedServiceAvailable(handle, pseudo_channel) == TRUE)
        {
            count++;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBLKDB_GetNumOfServices", "status[%d] size:%d", status, count));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_GetNumOfServices", "Exit"));

    return count;
}

STATUS SDBMBLKDB_SetServiceList (SDBM_CLIENT_HANDLE handle, LONG *list, USHORT size)
{
    STATUS status = ERROR;
    USHORT blocked_index = 0;
    USHORT ons_slot_index = INVALID_ONS_SERVICE_INDEX;
    USHORT temp = 0;
    USHORT pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    BOOLEAN belongs_to_ons = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_SetServiceList", "Entry"));

    if (size > EPGE_NV_MAX_BLOCKED_SERVICES)
    {

        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_SetServiceList", "Invalid Input Arguments list = %p size = %d!",
            list, size));

        SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
            "SDBMBLKDB_SetServiceList", "Exit"));

        return status;
    }

    for(blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
    {
        if(blocked_index < size)
        {
            /*   If the pseudo_channel is greater than ONS_BLOCKED_BASE_OFFSET value ,
            SlotIndex will be be retrieved from PCN (Pseudo channel number) map table,
            that index will be mapped with local map value (ONS_BLOCKED_BASE_OFFSET = 10000).
            Finally result value will be considered as Pseudo channel number
            that will be stored in NVRAM.otherwise pseudo_channel no will not be changed */

            pseudo_channel = (USHORT) list[temp++];

            SDBMONSDB_GetStatusOfPCNBelongsToONS(handle,
                (SERVICE_CHANNEL_NUM)pseudo_channel, &belongs_to_ons);

            SDBMONSDB_GetSlotIndexFromChannelNumber(handle, pseudo_channel,
                FALSE, &ons_slot_index);

            blocked_channels[blocked_index].pseudo_channel  =
                (TRUE == belongs_to_ons) ?
                (ons_slot_index+ONS_BLOCKED_BASE_OFFSET):pseudo_channel;
        }
        else
        {
            /* else make rest of the entries as illegal channel num */
            blocked_channels[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
        }
    }/* end of for loop */

    /* Put the blocked channels set in the NVRAM */
    status = STORAGE_API_PutBlockedChannelList(blocked_channels);

    if (status == OK)
    {
        SDBMBATDB_InitialiseBlockedInfoInDb(TRUE);
        SDBMONSDB_InitialiseBlockedInfoInOnsChannelInfo(handle, TRUE);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_SetServiceList", "Exit"));

    return status;
}

STATUS SDBMBLKDB_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *list, BOOLEAN *is_refreshed)
{
    STATUS  status                  = ERROR;
    USHORT  blocked_index           = 0;
    USHORT  max_blocked             = EPGE_NV_MAX_BLOCKED_SERVICES;
    USHORT  temp                    = 0;
    USHORT  pseudo_chanel_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;
    USHORT  pseudo_channel          = ILLEGAL_CHANNEL_NUMBER;
    USHORT  ONS_BlockedMappingIndex = ONS_BLOCKED_BASE_OFFSET;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_RefreshListOnFtaUpdate", "Entry"));

    *is_refreshed = FALSE;

    status = STORAGE_API_GetBlockedChannelList(list);

    if(status == OK)
    {
        for (blocked_index = 0,temp=0; blocked_index < max_blocked; blocked_index++,temp++)
        {
            list[temp]._inuse_and_checksum = 0;
            pseudo_channel = list[temp].pseudo_channel;

            if (pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
            {
                /* Blocked channel is FTA channel if stored value is greater than or equal to ONS_BlockedMappingIndex */
                if (pseudo_channel >= ONS_BlockedMappingIndex)
                {
                    SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
                        (pseudo_channel - ONS_BlockedMappingIndex),
                        &pseudo_chanel_num);

                    if(pseudo_chanel_num == INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
                    {
                        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                            "Blocked channel", "[No = %3d] deleted !!!",list[temp].pseudo_channel));

                        list[temp].pseudo_channel= ILLEGAL_CHANNEL_NUMBER;
                        *is_refreshed = TRUE;
                    }
                }
                else
                {
                    SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "SDBMBLKDB_RefreshListOnFtaUpdate", "pseudo_channel= %x and ONS_BlockedMappingIndex:%d",pseudo_channel, ONS_BlockedMappingIndex));
                }
            }
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_RefreshListOnFtaUpdate", "Error in Reading blocked list from NVRAM status= %d",status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_RefreshListOnFtaUpdate", "Exit"));

    return status;
}

STATUS SDBMBLKDB_RefreshOnBatUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    BOOLEAN is_refreshed = FALSE;
    BOOLEAN is_ch_present = FALSE;
    USHORT blocked_index = 0;
    USHORT bat_index = 0;
    USHORT nv_blocked_ch_num = 0;
    USHORT ons_slot_index = INVALID_ONS_SERVICE_INDEX;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnBatUpdate", "Entry"));

    status  = STORAGE_API_GetBlockedChannelList(blocked_channel);

    if (status == OK)
    {
        for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
        {
            nv_blocked_ch_num = blocked_channel[blocked_index].pseudo_channel;

            if (nv_blocked_ch_num != ILLEGAL_CHANNEL_NUMBER && nv_blocked_ch_num < ONS_BLOCKED_BASE_OFFSET)
            {
                /* Check if the pseudo channel number represents own network service (BAT Service) */
                status = SDBMBATDB_CheckIfPseudoChIsInDb (nv_blocked_ch_num,
                    &is_ch_present, &bat_index, FALSE);

                /* If blocked channel is not in the BAT table invalidate the blocked channel number in NVRAM blocked service list */
                if ((status == OK) && (is_ch_present == FALSE) &&
                    CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE)
                {
                    SDBMONSDB_GetSlotIndexFromChannelNumber(handle,
                        nv_blocked_ch_num, FALSE, &ons_slot_index);

                    if(ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                    {
                        is_ch_present = TRUE;
                    }
                }
                if ((status == OK) && (is_ch_present == FALSE))
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Blocked channel", "[No = %3d] deleted !!!",nv_blocked_ch_num));
                    blocked_channel[blocked_index]._inuse_and_checksum = 0;
                    blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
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
            status  = STORAGE_API_PutBlockedChannelList(blocked_channel);
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBLKDB_RefreshOnBatUpdate:", "is_refreshed [%d]",is_refreshed));
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_RefreshOnBatUpdate", "failed status [%d]", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnBatUpdate", "Exit"));

    return status;
}

STATUS SDBMBLKDB_RefreshOnFtaUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS                status                  = ERROR;
    BOOLEAN               is_refreshed            = FALSE;
    NVRAM_BLOCKED_CHANNEL blocked_ch_list[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnFtaUpdate", "Entry"));

    status = SDBMBLKDB_RefreshListOnFtaUpdate (handle, blocked_ch_list, &is_refreshed);

    if(status == OK && is_refreshed == TRUE)
    {
        status = STORAGE_API_PutBlockedChannelList(blocked_ch_list);
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnFtaUpdate:", "return status [%d] is_refreshed[%d] ",
        status, is_refreshed));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnFtaUpdate", "Exit"));

    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
STATUS SDBMBLKDB_RefreshOnSkippedServiceUpdate (SDBM_CLIENT_HANDLE handle) 
{
    STATUS status = ERROR;
    BOOLEAN is_refreshed = FALSE;
    BOOLEAN is_ch_present = FALSE;
    USHORT blocked_index = 0;
    USHORT bat_index = 0;
    USHORT nv_blocked_ch_num = 0;
    USHORT ons_slot_index = INVALID_ONS_SERVICE_INDEX;
    USHORT is_sk_service = FALSE;	
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnSkippedServiceUpdate", "Entry"));

    status  = STORAGE_API_GetBlockedChannelList(blocked_channel);

    if (status == OK)
    {
        for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
        {
            nv_blocked_ch_num = blocked_channel[blocked_index].pseudo_channel;

            if (nv_blocked_ch_num != ILLEGAL_CHANNEL_NUMBER && nv_blocked_ch_num < ONS_BLOCKED_BASE_OFFSET)
            {
                /* Check if the pseudo channel number represents own network service (BAT Service) */
                status = SDBMBATDB_CheckIfPseudoChIsInDb (nv_blocked_ch_num,
                    &is_ch_present, &bat_index, FALSE);

                /* If blocked channel is not in the BAT table invalidate the blocked channel number in NVRAM blocked service list */
                if ((status == OK) && (is_ch_present == FALSE))
                {
                    SDBMONSDB_GetSlotIndexFromChannelNumber(handle,
                        nv_blocked_ch_num, FALSE, &ons_slot_index);

                    if(ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                    {
                        is_ch_present = TRUE;
                    }
                }
                if(TRUE == is_ch_present)
                {
                    is_sk_service = SDBMSKCHDB_IsSkippedChannel (handle, nv_blocked_ch_num,ALL_USER_ID);
                    if(TRUE == is_sk_service)
                    {
                        is_ch_present = FALSE;
                    }
                }
                if ((status == OK) && (is_ch_present == FALSE))
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "Blocked channel", "[No = %3d] deleted !!!",nv_blocked_ch_num));

                    blocked_channel[blocked_index]._inuse_and_checksum = 0;
                    blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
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
            status  = STORAGE_API_PutBlockedChannelList(blocked_channel);
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBLKDB_RefreshOnSkippedServiceUpdate:", "is_refreshed [%d]",is_refreshed));
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMBLKDB_RefreshOnSkippedServiceUpdate", "failed status [%d]", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_RefreshOnSkippedServiceUpdate", "Exit"));

    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS SDBMBLKDB_ConvertBatToOnsService (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    USHORT blocked_index = 0;
    USHORT slot = 0;
    USHORT pcn = 0;
    BOOLEAN is_updated = FALSE;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES]   = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_ConvertBatToOnsService", "Entry"));

    status  = STORAGE_API_GetBlockedChannelList(blocked_channel);

    if (status != OK)
        return status;

    for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
    {
        pcn = blocked_channel[blocked_index].pseudo_channel;

        if (pcn < ONS_BLOCKED_BASE_OFFSET)
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBLKDB_ConvertBatToOnsService", "Blocked: PCN[%d]:%d", blocked_index, blocked_channel[blocked_index].pseudo_channel));

            SDBMONSDB_GetSlotIndexFromChannelNumber(handle,
                blocked_channel[blocked_index].pseudo_channel, FALSE, &slot);

            if (slot != INVALID_ONS_SERVICE_INDEX)
            {
                blocked_channel[blocked_index].pseudo_channel = slot + ONS_BLOCKED_BASE_OFFSET;
            }
            else
            {
                blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
            }

            is_updated = TRUE;

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMBLKDB_ConvertBatToOnsService", "Blocked: Updated PCN:%d", blocked_channel[blocked_index].pseudo_channel));
        }
    }

    if (is_updated == TRUE)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBLKDB_ConvertBatToOnsService:", "is_refreshed = TRUE, updating NVRAM"));

        status  = STORAGE_API_PutBlockedChannelList(blocked_channel);

        if (OK == status)
        {
            SDBMONSDB_InitialiseBlockedInfoInOnsChannelInfo(handle, TRUE);
        }
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMBLKDB_ConvertBatToOnsService()", "returned, status: %u", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_ConvertBatToOnsService", "Exit"));

    return status;
}

STATUS SDBMBLKDB_RetrieveList (NVRAM_BLOCKED_CHANNEL *blkd_list)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMBLKDB_RetrieveList", "Entry"));

    status = STORAGE_API_GetBlockedChannelList (blkd_list);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMBLKDB_RetrieveList", "Exit"));

    return status;
}

STATUS SDBMBLKDB_CommitList (SDBM_CLIENT_HANDLE handle, NVRAM_BLOCKED_CHANNEL *blkd_list)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMBLKDB_CommitList", "Entry"));

    status = STORAGE_API_PutBlockedChannelList (blkd_list);

    if (OK == status)
    {
        SDBMBATDB_InitialiseBlockedInfoInDb (TRUE);
        SDBMONSDB_InitialiseBlockedInfoInOnsChannelInfo(handle, TRUE);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMBLKDB_CommitList", "Exit"));

    return status;
}

STATUS SDBMBLKDB_RemoveChannelAtIndex (USHORT blocked_index)
{
    STATUS status = ERROR;
    NVRAM_BLOCKED_CHANNEL blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBM_API_RemoveChannelAtIndex", "Entry"));

    if (EPGE_NV_MAX_BLOCKED_SERVICES > blocked_index)
    {
        status = STORAGE_API_GetBlockedChannelList (blocked_channel);

        if (OK == status)
        {
            blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
            status = STORAGE_API_PutBlockedChannelList (blocked_channel);
        }
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBM_API_RemoveChannelAtIndex", "Exit"));

    return status;
}

STATUS SDBMBLKDB_RebuildONSBlockedListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *blocked_list, BOOLEAN *is_rebuilt)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMBLKDB_RebuildONSBlockedListForNVRAM", "Entry"));

    if ((NULL != blocked_list) && (NULL != is_rebuilt))
    {
        status = RebuildONSBlockedListForNVRAM(handle, blocked_list, is_rebuilt);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMBLKDB_RebuildONSBlockedListForNVRAM", "Exit"));
    return status;
}


/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

static BOOLEAN IsBlockedServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pcn)
{
    BOOLEAN available = FALSE;

    if (pcn >= ONS_BLOCKED_BASE_OFFSET)
        SDBMONSDB_GetServiceAvailablityBySlot(handle,
            (pcn - ONS_BLOCKED_BASE_OFFSET), &available);
    else
        available = SDBMBATDB_IsServiceAvailable(pcn);

    return available;
}

static STATUS GetAutoList (SDBM_CLIENT_HANDLE handle, LONG *channel_list_ptr, NVRAM_BLOCKED_CHANNEL *blocked_channels, USHORT size)
{
    USHORT temp = 0;
    USHORT blocked_index = 0;
    USHORT pseudo_channel = ILLEGAL_CHANNEL_NUMBER;

    for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES && temp < size; blocked_index++)
    {
        pseudo_channel = blocked_channels[blocked_index].pseudo_channel;
        if (pseudo_channel != ILLEGAL_CHANNEL_NUMBER &&
            IsBlockedServiceAvailable(handle, pseudo_channel) == TRUE)
        {

           /* if the pseudo_channel is greater than ONS_BLOCKED_BASE_OFFSET value ,
            * SlotIndex will be be retrieved from PCN (Pseudo channel number) map table,
            * that index will be mapped with local map value (ONS_BLOCKED_BASE_OFFSET).
            * Finally result value will be considered as Pseudo channel number
            * otherwise pseudo_channel no will not be changed
            */
            channel_list_ptr[temp++] = GetPseudoChannelNumber(handle, pseudo_channel);
        }
    }

    return OK;
}

static STATUS GetManualList (SDBM_CLIENT_HANDLE handle, LONG *channel_list_ptr, NVRAM_BLOCKED_CHANNEL *blocked_channels, USHORT size)
{
    USHORT temp = 0;
    USHORT blocked_index = 0;
    USHORT pseudo_channel = ILLEGAL_CHANNEL_NUMBER;

    for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES && temp < size; blocked_index++)
    {
        /* if the pseudo_channel is greater than ONS_BLOCKED_BASE_OFFSET value ,
         * SlotIndex will be be retrieved from PCN (Pseudo channel number) map table,
         * that index will be mapped with local map value (ONS_BLOCKED_BASE_OFFSET = 10000).
         * Finally result value will be considered as Pseudo channel number.
         * otherwise pseudo_channel no will not be changed
         */
        pseudo_channel = blocked_channels[blocked_index].pseudo_channel;
        if(pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
        {
            channel_list_ptr[temp++] = GetPseudoChannelNumber(handle, pseudo_channel);
        }
        else
        {
            channel_list_ptr[temp++] = pseudo_channel;
        }
    }

    return OK;
}

static USHORT GetPseudoChannelNumber(SDBM_CLIENT_HANDLE handle, USHORT nv_blkd_ch_num)
{
    USHORT pseudo_ch_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

    if (nv_blkd_ch_num < ONS_BLOCKED_BASE_OFFSET)
    {
        pseudo_ch_num = nv_blkd_ch_num;
    }
    else
    {
        SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
            (nv_blkd_ch_num)-ONS_BLOCKED_BASE_OFFSET,
            &pseudo_ch_num);
    }

    return pseudo_ch_num;
}

static STATUS RebuildONSBlockedListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_BLOCKED_CHANNEL *blocked_list, BOOLEAN *is_rebuilt)
{
    USHORT pseudo_channel_no = ILLEGAL_CHANNEL_NUMBER;
    USHORT new_ons_slotindex = INVALID_ONS_SERVICE_INDEX;
    USHORT count = 0;

    STATUS status = ERROR;

    *is_rebuilt = FALSE;
    for(count = 0;count < EPGE_NV_MAX_BLOCKED_SERVICES ;count++)
    {
        pseudo_channel_no = blocked_list[count].pseudo_channel;
        if((pseudo_channel_no != ILLEGAL_CHANNEL_NUMBER)&&(pseudo_channel_no >= ONS_BLOCKED_BASE_OFFSET))
        {
            SDBMONSDB_GetONSListIndexOfSlot(handle,
                (pseudo_channel_no - ONS_BLOCKED_BASE_OFFSET), &new_ons_slotindex);

            if(new_ons_slotindex!=INVALID_ONS_SERVICE_INDEX )
            {
                blocked_list[count].pseudo_channel  = (new_ons_slotindex + ONS_BLOCKED_BASE_OFFSET);
            }
            else
            {
                blocked_list[count].pseudo_channel  = ILLEGAL_CHANNEL_NUMBER;
            }
            *is_rebuilt = TRUE;
            status = OK;
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "RebuildONSBlockedListForNVRAM : ", " status[%d] is_rebuilt[%d]",
        status, *is_rebuilt));

    return status;
}

