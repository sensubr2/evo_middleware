/*******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file sdbm_favdb.c
 *  \brief Favourite Database module.
 *
 *  Favourite database is maintained here.
 *
 *  \author Franklin Suvi J
 *  \see sdbm_favdb.h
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
#include "sdbm_favdb.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "sdbm_skchdb.h"
#endif /* FEATURE_SKIPPED_SERVICE */

/*******************************************************************************
 *                        Local definitions                                    *
 ******************************************************************************/

/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static BOOLEAN IsFavouriteServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pcn);
static STATUS GetAutoList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    NVRAM_FAVORITE_CHANNEL *favourite_list, USHORT user_id, USHORT size);
static STATUS GetUniqueList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    NVRAM_FAVORITE_CHANNEL *favourite_list, USHORT user_id, USHORT size);
static STATUS GetManualList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    NVRAM_FAVORITE_CHANNEL *favourite_list, USHORT user_id, USHORT size);
static USHORT GetPseudoChannelNumber(SDBM_CLIENT_HANDLE handle, USHORT nv_fav_ch_num);
static STATUS RebuildONSFavListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *fav_list, BOOLEAN *is_rebuilt);


/*******************************************************************************
 *                          Public Function Definitions                        *
 ******************************************************************************/

STATUS SDBMFAVDB_ResetDb (void)
{
    STATUS status = ERROR;
    USHORT fav_index = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES ]= {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_ResetDb", "Entry"));

    for(fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
        favourite_list[fav_index].user_id   = (UBYTE)ILLEGAL_USER_ID;
    }

    status = STORAGE_API_PutFavoriteList(favourite_list);
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_ResetDb", " status is %u", status));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_ResetDb", "Exit"));

    return status;
}

STATUS SDBMFAVDB_GetServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter, USHORT size)
{
    STATUS status = ERROR;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_GetServiceList", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "user_id: %u, fav_service_array: %p,",
        " filter: %u size %u", user_id, fav_service_array, filter, size));

    if ((user_id < EPGE_NV_MAX_NUM_USERS) || (user_id == ALL_USER_ID))
    {
            status = STORAGE_API_GetFavoriteList(favourite_list);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_GetFavoriteList", " Status = %u", status));

        if (OK != status)
            {
            SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "SDBMFAVDB_GetServiceList", "Exit"));

            return status;
                    }

        switch (filter)
                        {
        case EPG_SERVICE_LIST_TYPE_AUTO: /* Auto */
            status = GetAutoList (handle, fav_service_array, favourite_list, user_id, size);
                            break;

         /* Auto - returns the favourite list without any duplicate elements and any empty slots. */
        case EPG_SERVICE_LIST_TYPE_UNIQUE:
            status = GetUniqueList (handle, fav_service_array, favourite_list, user_id, size);
            break;

        case EPG_SERVICE_LIST_TYPE_MANUAL: /* Manual */
            status = GetManualList (handle, fav_service_array, favourite_list, user_id, size);
            break;

        default:
            SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                "SDBMFAVDB_GetServiceList", "Illegal filter received from EPG, Filter = %d", filter));

            status = ERROR;
            break;

        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMFAVDB_GetServiceList", "invalid user id"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetServiceList", "Return status: %u", status));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_GetServiceList", "Exit"));

    return status;
}

STATUS SDBMFAVDB_SetServiceList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    USHORT user_id, USHORT length)
{
    STATUS status = ERROR;
    USHORT fav_index = 0;
    USHORT temp = 0;
    USHORT fav_ch_num = ILLEGAL_CHANNEL_NUMBER;
    USHORT ons_slot = INVALID_ONS_SERVICE_INDEX;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};
    BOOLEAN belongs_to_ons = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_SetServiceList", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_SetServiceList", " user_id: %u, fav_service_array: %p",
        user_id, fav_service_array));

    if ((user_id < EPGE_NV_MAX_NUM_USERS) || (user_id == ALL_USER_ID))
    {
        if (user_id == ALL_USER_ID)
        {
            for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
            {
                if (fav_index < length)
                {
                    fav_ch_num = fav_service_array[fav_index].chanNum;

                    SDBMONSDB_GetStatusOfPCNBelongsToONS(handle,
                        (SERVICE_CHANNEL_NUM)fav_ch_num, &belongs_to_ons);

                    SDBMONSDB_GetSlotIndexFromChannelNumber(handle, fav_ch_num,
                        FALSE, &ons_slot);

                    favourite_list[fav_index].pseudo_ch =
                        (TRUE == belongs_to_ons) ? ons_slot+BASE_ONS_FAV_INDEX :
                        fav_ch_num;
                    favourite_list[fav_index].user_id = fav_service_array[fav_index].userID;
                }
                else
                {
                    favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    favourite_list[fav_index].user_id = (UBYTE)ILLEGAL_USER_ID;
                }
            }

            status = OK;
        }
        else
        {
            status = STORAGE_API_GetFavoriteList(favourite_list);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_GetFavoriteList", " Status = %d", status));

            if (status == OK)
            {
                for (fav_index = 0, temp = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
                {
                    /*if it is not a super user, overwrite array content into NVRAM which
                        contains that userID or illegal reference*/
                    if ((temp < length)
                        && ((favourite_list[fav_index].user_id == (UBYTE)user_id)
                        || (favourite_list[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)))
                    {
                        fav_ch_num = fav_service_array[temp].chanNum;

                        SDBMONSDB_GetStatusOfPCNBelongsToONS(handle,
                            (SERVICE_CHANNEL_NUM)fav_ch_num, &belongs_to_ons);

                        SDBMONSDB_GetSlotIndexFromChannelNumber(handle, fav_ch_num,
                            FALSE, &ons_slot);

                        favourite_list[fav_index].pseudo_ch =
                            (TRUE == belongs_to_ons) ? ons_slot+BASE_ONS_FAV_INDEX :
                             fav_ch_num;

                        favourite_list[fav_index].user_id = fav_service_array[temp].userID;
                        temp++;
                    }
                    else if(favourite_list[fav_index].user_id == (UBYTE)user_id)
                    {
                        favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                        favourite_list[fav_index].user_id = (UBYTE)ILLEGAL_USER_ID;
                    }
                }
            }
        }

        if (status == OK)
        {
            status  = STORAGE_API_PutFavoriteList(favourite_list);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_PutFavoriteList", " Status = %d", status));

            if (status == OK)
            {
                SDBMBATDB_InitialiseFavouriteInfoInDb(TRUE);
            }
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMFAVDB_SetServiceList:",  "invalid user id"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_SetServiceList", " Return status: %u", status));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_SetServiceList", "Exit"));

    return status;
}

BOOLEAN SDBMFAVDB_IsFavService (SDBM_CLIENT_HANDLE handle, USHORT pseudo_ch, USHORT user_id)
{
    STATUS status = ERROR;
    USHORT fav_index = 0;
    USHORT fav_channel = 0;
    USHORT nv_fav_channel = 0;
    BOOLEAN is_favourite = FALSE;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_IsFavService", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_IsFavService:", " pseudo_ch: %u, userID: %u", pseudo_ch, user_id));

    if ((user_id < EPGE_NV_MAX_NUM_USERS) || (user_id == ALL_USER_ID))
    {
        if (pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
    {
            status = STORAGE_API_GetFavoriteList(favourite_list);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_GetFavoriteList", " Status = %d", status));

    /*  Determine whether the channel is in favourite's list    */
    if (status == OK)
    {
                for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            nv_fav_channel = favourite_list[fav_index].pseudo_ch;

                    if (nv_fav_channel != ILLEGAL_CHANNEL_NUMBER)
            {
                        fav_channel = GetPseudoChannelNumber(handle, nv_fav_channel);

                        if ((fav_channel == pseudo_ch)
                            && (favourite_list[fav_index].user_id == (UBYTE)user_id))
                {
                    is_favourite =   TRUE;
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
            "SDBMFAVDB_IsFavService", "invalid user id"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_IsFavService", " ::: pseudo_ch = %d , is_favourite = %d",
        pseudo_ch, is_favourite));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "SDBMFAVDB_IsFavService", "Exit"));

    return is_favourite;
}

STATUS SDBMFAVDB_GetUserIdByPcn (SDBM_CLIENT_HANDLE handle, USHORT *user_id, USHORT pseudo_ch)
{
	USHORT fav_index = 0;
	STATUS status = ERROR;
	USHORT fav_channel = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    *user_id = (UBYTE)ILLEGAL_USER_ID;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_GetUserIdByPcn", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetUserIdByPcn:", " pseudo_ch: %u", pseudo_ch));

    if (pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
    {
        status = STORAGE_API_GetFavoriteList(favourite_list);

	/*  Determine whether the channel is in favourite's list */
        if (status == OK)
	{
            for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
		{
                fav_channel = GetPseudoChannelNumber(handle, favourite_list[fav_index].pseudo_ch);

                if (pseudo_ch == fav_channel)
			{
                    *user_id =  (USHORT)favourite_list[fav_index].user_id;
				break;
			}
		}
	}
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMFAVDB_GetUserIdByPcn", "invalid pseudo channel"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetUserIdByPcn:", " pseudo_ch: %u, user_id: %u", pseudo_ch, *user_id));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT,  INS_FILE_LINE,
        "SDBMFAVDB_GetUserIdByPcn", "Exit"));

    return ((*user_id == ILLEGAL_USER_ID) ? ERROR : OK);
}

/* Get the num of the favourite channels set by the user    */
STATUS SDBMFAVDB_GetNumOfServicesByUser (SDBM_CLIENT_HANDLE handle, USHORT* num_fav_ch,
    USHORT user_id, EPG_SERVICE_LIST_TYPE filter_type)
{
    USHORT fav_index =   0;
    USHORT num      =   0;
    STATUS status   =   ERROR;
    SHORT channel_index = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    NVRAM_FAVORITE_CHANNEL  *favourite_ch_ptr = NULL;
    NVRAM_FAVORITE_CHANNEL *fav_ch = NULL;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_GetNumOfServicesByUser", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetNumOfServicesByUser:" , " input paramsL userID: %u, filterType: %u, "
        "num_fav_ch: %p", user_id, filter_type, num_fav_ch));

    if ((user_id < EPGE_NV_MAX_NUM_USERS) || (user_id == ALL_USER_ID))
    {
        status = STORAGE_API_GetFavoriteList(favourite_list);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "STORAGE_API_GetFavoriteList()", " returned: status: %u", status));

    if (status == OK)
    {
            switch (filter_type)
        {
        case EPG_SERVICE_LIST_TYPE_AUTO:
                for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
            {
                fav_ch = &favourite_list[fav_index];

                    if (((user_id == ALL_USER_ID)
                        || (user_id == (USHORT)fav_ch->user_id))
                    && (fav_ch->pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
                    && IsFavouriteServiceAvailable(handle, fav_ch->pseudo_ch) == TRUE)
                {
                    num++;
                }
            }
            break;

        case EPG_SERVICE_LIST_TYPE_UNIQUE:

            favourite_ch_ptr = favourite_list;

                for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
            {
                fav_ch = &favourite_list[fav_index];
                for (channel_index = (SHORT)(fav_index-1); channel_index >= 0; channel_index--)
                {
                    if (favourite_ch_ptr[channel_index].pseudo_ch == fav_ch->pseudo_ch)
                    {
                        break;
                    }
                }

                    if(((user_id == ALL_USER_ID)
                        || (user_id == (USHORT)fav_ch->user_id))
                    && (fav_ch->pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
                    && (-1  == channel_index )
                    && IsFavouriteServiceAvailable(handle, fav_ch->pseudo_ch) == TRUE)
                {
                    num++;
                }
            }
            break;

        default:
                SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "SDBMFAVDB_GetNumOfServicesByUser:", " invalid filter type"));

                status = ERROR;

            break;
        }
    }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMFAVDB_GetNumOfServicesByUser:", " invalid user id"));
    }

    *num_fav_ch = num;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetNumOfServicesByUser", " ::: Num_fav_channel = %d, return status", num, status));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_GetNumOfServicesByUser", "Exit"));

    return status;
}

STATUS SDBMFAVDB_RefreshListOnFtaUpdate (SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *favourite_list, BOOLEAN *is_refreshed)
{
    STATUS status = ERROR;
    USHORT nv_fav_ch_num = 0;
    USHORT fav_index = 0;
    USHORT pseudo_chanel_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_RefreshListOnFtaUpdate", "Entry"));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_RefreshListOnFtaUpdate :::", " favourite_list: %p, is_refreshed: %p",
        favourite_list, is_refreshed));

    *is_refreshed = FALSE;

    status = STORAGE_API_GetFavoriteList(favourite_list);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_GetFavoriteList()", " returned, status: %u", status));

    if (status == OK)
    {
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            nv_fav_ch_num = favourite_list[fav_index].pseudo_ch;

            if (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER)
            {
                /* Favourite cahnnel is FTA channel if stored value is greater than or equal to BASE_ONS_FAV_INDEX */
                if (nv_fav_ch_num >= BASE_ONS_FAV_INDEX)
                {
                    SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
                        (nv_fav_ch_num - BASE_ONS_FAV_INDEX), &pseudo_chanel_num);

                    if (pseudo_chanel_num == INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
                    {
                        favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                        favourite_list[fav_index].user_id   = ILLEGAL_USER_ID;
                        *is_refreshed = TRUE;
                    }
                }
                else
                {
                    SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "SDBMFAVDB_RefreshListOnFtaUpdate:", " fav channel: %u is not FTA", nv_fav_ch_num));
                }
            }
        }

    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_RefreshListOnFtaUpdate", "Exit"));

    return status;
}

/* Refresh the Favorite Service List in the NVRAM on BAT Table update */
STATUS SDBMFAVDB_RefreshOnBatUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    BOOLEAN is_refreshed = FALSE;
    BOOLEAN is_ch_present = FALSE;
    USHORT fav_index = 0;
    USHORT ch_index_number = 0;
    USHORT nv_fav_ch_num = 0;
    USHORT ons_slot = INVALID_ONS_SERVICE_INDEX;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnBatUpdate", "Entry"));

    status = STORAGE_API_GetFavoriteList(favourite_list);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_GetFavoriteList()", " returned, status: %u", status));

    if (status == OK)
    {
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            nv_fav_ch_num = favourite_list[fav_index].pseudo_ch;

            if (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER && nv_fav_ch_num < BASE_ONS_FAV_INDEX)
            {
                /* Check if the pseudo channel number represents own network service (BAT Service) */
                /* favourite cahnnel is BAT channel if stored value is lesser than BASE_ONS_FAV_INDEX */
                SDBMBATDB_CheckIfPseudoChIsInDb (nv_fav_ch_num, &is_ch_present, &ch_index_number, FALSE);
                /* If favorite channel is not in the BAT table invalidate the
                   channel number and user ID in NVRAM favorite service list */
                if ((is_ch_present == FALSE) && CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE)
                {
                    SDBMONSDB_GetSlotIndexFromChannelNumber(handle, nv_fav_ch_num,
                        FALSE, &ons_slot);

                    if (ons_slot != INVALID_ONS_SERVICE_INDEX)
                    {
                        is_ch_present = TRUE;
                    }
                }

                if (is_ch_present == FALSE)
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "STORAGE_API_GetFavoriteList()", "Favourite channel [No = %d] deleted !!!",nv_fav_ch_num));

                    is_refreshed = TRUE;
                    favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    favourite_list[fav_index].user_id   = ILLEGAL_USER_ID;
                }
            }
        }
        if (is_refreshed == TRUE)
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMFAVDB_RefreshOnBatUpdate:", " is_refreshed = TRUE, updating NVRAM"));

            status = STORAGE_API_PutFavoriteList(favourite_list);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_PutFavoriteList()", " returned, status: %u", status));
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMFAVDB_RefreshOnBatUpdate:", " is_refreshed = FALSE, not updating NVRAM"));
        }
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnBatUpdate", "Exit"));

    return status;
}

/* This function refreshes the favourite list and commits it to the NVRAM unlike
 * SDBMFAVDB_RefreshListOnFtaUpdate() */

STATUS SDBMFAVDB_RefreshOnFtaUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    BOOLEAN is_fav_list_refreshed = FALSE;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnFtaUpdate", "Entry"));

    status = SDBMFAVDB_RefreshListOnFtaUpdate (handle, favourite_list, &is_fav_list_refreshed);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnFtaUpdate()", " returned, status: %u %d", status, is_fav_list_refreshed));

    if (status == OK && is_fav_list_refreshed == TRUE)
    {
        status = STORAGE_API_PutFavoriteList(favourite_list);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "STORAGE_API_PutFavoriteList:", " return status: %u", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnFtaUpdate", "Exit"));

    return status;
}

#ifdef FEATURE_SKIPPED_SERVICE
/* Refresh the Favorite Service List in the NVRAM on BAT Table update */
STATUS SDBMFAVDB_RefreshOnSkippedServiceUpdate (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    BOOLEAN is_refreshed = FALSE;
    BOOLEAN is_ch_present = FALSE;
    USHORT fav_index = 0;
    USHORT ch_index_number = 0;
    USHORT nv_fav_ch_num = 0;
    USHORT ons_slot = INVALID_ONS_SERVICE_INDEX;
    USHORT is_sk_service = FALSE;	
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnSkippedChannelUpdate", "Entry"));

    status = STORAGE_API_GetFavoriteList(favourite_list);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_GetFavoriteList()", " returned, status: %u", status));

    if (status == OK)
    {
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            nv_fav_ch_num = favourite_list[fav_index].pseudo_ch;

            if (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER && nv_fav_ch_num < BASE_ONS_FAV_INDEX)
            {
                /* Check if the pseudo channel number represents own network service (BAT Service) */
                /* favourite cahnnel is BAT channel if stored value is lesser than BASE_ONS_FAV_INDEX */
                SDBMBATDB_CheckIfPseudoChIsInDb (nv_fav_ch_num, &is_ch_present, &ch_index_number, FALSE);
                /* If favorite channel is not in the BAT table invalidate the
                   channel number and user ID in NVRAM favorite service list */
                if (is_ch_present == FALSE)
                {
                    SDBMONSDB_GetSlotIndexFromChannelNumber(handle, nv_fav_ch_num,
                        FALSE, &ons_slot);

                    if (ons_slot != INVALID_ONS_SERVICE_INDEX)
                    {
                        is_ch_present = TRUE;
                    }
                }
                
                if(TRUE == is_ch_present)
                {
                    is_sk_service = SDBMSKCHDB_IsSkippedChannel (handle, nv_fav_ch_num,favourite_list[fav_index].user_id);
                    if(TRUE == is_sk_service)                
                    {
                        is_ch_present = FALSE;
                    }
                }

                if (is_ch_present == FALSE)
                {
                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "STORAGE_API_GetFavoriteList()", "Favourite channel [No = %d] deleted !!!",nv_fav_ch_num));

                    is_refreshed = TRUE;
                    favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    favourite_list[fav_index].user_id   = ILLEGAL_USER_ID;
                }
            }
        }
        if (is_refreshed == TRUE)
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMFAVDB_RefreshOnBatUpdate:", " is_refreshed = TRUE, updating NVRAM"));

            status = STORAGE_API_PutFavoriteList(favourite_list);

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "STORAGE_API_PutFavoriteList()", " returned, status: %u", status));
        }
        else
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMFAVDB_RefreshOnBatUpdate:", " is_refreshed = FALSE, not updating NVRAM"));
        }
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_RefreshOnBatUpdate", "Exit"));

    return status;
}
#endif /* FEATURE_SKIPPED_SERVICE */

STATUS SDBMFAVDB_CopyList (SDBM_CLIENT_HANDLE handle, USHORT from_user_id, USHORT to_user_id)
{
    STATUS status = ERROR;
    USHORT service_index = 0;
    USHORT temp = 0;
    USHORT size = 0;
    FAV_SERVICE *fav_service_array  = NULL;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_CopyList", "Entry"));
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_CopyList:", " userIDFrom: %u, userIDTo: %u", from_user_id, to_user_id));

    if ((from_user_id < EPGE_NV_MAX_NUM_USERS)
        && ((to_user_id < EPGE_NV_MAX_NUM_USERS)
        || (from_user_id != ALL_USER_ID)))
    {
        status = SDBMFAVDB_GetNumOfServicesByUser (handle, &size, from_user_id,
            EPG_SERVICE_LIST_TYPE_AUTO);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMFAVDB_GetNumOfServicesByUser", " size = %d ", size));

        if (status == OK && size > 0)
        {
            fav_service_array = (FAV_SERVICE*)APIMalloc(size * sizeof(FAV_SERVICE));

            if (fav_service_array != NULL)
            {
                status = STORAGE_API_GetFavoriteList(favourite_list);

                SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                    "STORAGE_API_GetFavoriteList :::", " status = %d", status));

                if (status == OK)
                {
                    for (service_index = 0, temp = 0; service_index < EPGE_NV_MAX_FAV_SERVICES; service_index++)
                    {
                        if ((favourite_list[service_index].user_id == from_user_id)
                            && (favourite_list[service_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER))
                        {
                            fav_service_array[temp].chanNum = favourite_list[service_index].pseudo_ch;
                            fav_service_array[temp].userID  = favourite_list[service_index].user_id;
                            temp++;
                        }
                    }

                    status = SDBMFAVDB_SetServiceList (handle, fav_service_array, to_user_id, temp);

                    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                        "SDBMFAVDB_SetServiceList :::", "status = %d ", status));
                }

                APIFree(fav_service_array);
            }
            else
            {
                SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "SDBMFAVDB_CopyList", " Memory Allocation Failed"));
            }
        }
        else
        {
            status = OK;
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMFAVDB_CopyList:"," invalid user id"));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_CopyList:", " Return status: %u", status));
    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_CopyList", "Exit"));

    return status;
}

STATUS SDBMFAVDB_ConvertBatToOnsService (SDBM_CLIENT_HANDLE handle)
{
    STATUS status = ERROR;
    USHORT fav_index = 0;
    USHORT slot = 0;
    USHORT pcn = 0;
    USHORT ons_slot = INVALID_ONS_SERVICE_INDEX;
    BOOLEAN is_updated = FALSE;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_ConvertBatToOnsService", "Entry"));

    status = STORAGE_API_GetFavoriteList(favourite_list);

    if (status != OK)
        return status;

    for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        pcn = favourite_list[fav_index].pseudo_ch;

        if (pcn < BASE_ONS_FAV_INDEX)
        {
            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMFAVDB_ConvertBatToOnsService", "Favorite: PCN[%d]:%d", fav_index, pcn));

            SDBMONSDB_GetSlotIndexFromChannelNumber(handle, pcn, FALSE, &ons_slot);

            if (slot != INVALID_ONS_SERVICE_INDEX)
            {
                pcn = slot + BASE_ONS_FAV_INDEX;
            }
            else
            {
                pcn = ILLEGAL_CHANNEL_NUMBER;
                favourite_list[fav_index].user_id   = ILLEGAL_USER_ID;
            }

            favourite_list[fav_index].pseudo_ch = pcn;
            is_updated = TRUE;

            SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "SDBMFAVDB_ConvertBatToOnsService", "Favorite: Updated PCN:%d", pcn));
        }
    }

    if (is_updated == TRUE)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMFAVDB_ConvertBatToOnsService:", " is_refreshed = TRUE, updating NVRAM"));

        status  = STORAGE_API_PutFavoriteList(favourite_list);


        if (OK == status)
        {
            SDBMONSDB_InitialiseFavouriteInfoInOnsChannelInfo(handle, TRUE);
        }

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMFAVDB_ConvertBatToOnsService:", " returned, status: %u", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_ConvertBatToOnsService", "Exit"));

    return status;
}

STATUS SDBMFAVDB_GetBatEntries (USHORT *fav_list, USHORT *size, USHORT user_id)
{
    STATUS  status      = ERROR;
    USHORT  fav_index   = 0;
    NVRAM_FAVORITE_CHANNEL  nv_fav_channel[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_GetBatEntries", "Entry"));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetBatEntries:", " user_id[%d]", user_id));

    *size = 0;

    status = STORAGE_API_GetFavoriteList(nv_fav_channel);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_GetFavoriteList:", " status[%d] max_fav[%d]", status, EPGE_NV_MAX_FAV_SERVICES));

    if (status == OK)
    {
        for (fav_index = 0;fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            if ((nv_fav_channel[fav_index].user_id == user_id) &&
                (nv_fav_channel[fav_index].pseudo_ch < BASE_ONS_FAV_INDEX) &&
                (nv_fav_channel[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER))
            {
                fav_list[(*size)++] = nv_fav_channel[fav_index].pseudo_ch;
            }
        }
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetBatEntries:", " size[%d]", *size));

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_GetBatEntries", "Exit"));

    return status;
}

STATUS SDBMFAVDB_RemoveUser (USHORT user_id)
{
    STATUS                  status                                   = ERROR;
    USHORT                  idx                                      =   0;
    NVRAM_FAVORITE_CHANNEL  favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    /* clear the associated service list */
    status = STORAGE_API_GetFavoriteList (favourite_list);

    if (status == OK)
    {
        for (idx = 0; idx < EPGE_NV_MAX_FAV_SERVICES; idx++)
        {
            if (favourite_list[idx].user_id == (UBYTE)user_id)
            {
                favourite_list[idx].pseudo_ch   = ILLEGAL_CHANNEL_NUMBER;
                favourite_list[idx].user_id     = ILLEGAL_USER_ID;
            }
        }

        status = STORAGE_API_PutFavoriteList(favourite_list);
    }

    return status;
}

#ifdef FEATURE_FFS
STATUS SDBMFAVDB_MapperRetainOldServiceList (void)
{
    STATUS status           = ERROR;
    USHORT fav_index        = 0;
    USHORT ons_cache_slot   = 0;
    USHORT *nv_fav_ch_num   = NULL;
    USHORT fta_base_ch_num  = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_MapperRetainOldServiceList", "Entry"));

    fta_base_ch_num = CLIENT_GetFTABaseChannelNumber();

    status = STORAGE_API_GetFavoriteList(favourite_list);

    if (status == OK)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMFAVDB_MapperRetainOldServiceList:", " max favorite services = [%d]", EPGE_NV_MAX_FAV_SERVICES));

        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            nv_fav_ch_num = &(favourite_list[fav_index].pseudo_ch);
            if ((*nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER) &&
                (*nv_fav_ch_num >= fta_base_ch_num) &&
                (*nv_fav_ch_num < BASE_ONS_FAV_INDEX))
            {
                ons_cache_slot = *nv_fav_ch_num - fta_base_ch_num;
                *nv_fav_ch_num =  ons_cache_slot + BASE_ONS_FAV_INDEX;
            }
        }
    }
    else
    {
        SDBM_ERR((CORE_SEVERITY_WARNING, INS_FILE_LINE,
            "SDBMFAVDB_MapperRetainOldServiceList:", " Unable to retrieve favorite"
            " list from the NVRAM"));
    }

    if(status == OK)
    {
        status = STORAGE_API_PutFavoriteList(favourite_list);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SDBMFAVDB_MapperRetainOldServiceList:", " STORAGE_API_PutFavoriteList: status = [%d]", status));
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_MapperRetainOldServiceList", "Exit"));

    return status;
}
#endif

STATUS SDBMFAVDB_GetUserList (SDBM_CLIENT_HANDLE handle, USHORT *user_list_cache,
    USHORT *list_size, SERVICE_CHANNEL_NUM srv_ch_num)
{
    ULONG service_index = 0;
    USHORT user_index = 0;
    USHORT ons_slot = INVALID_ONS_SERVICE_INDEX;
    STATUS status = ERROR;
    UBYTE temp = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    BOOLEAN belongs_to_ons = FALSE;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_GetUserList", "Entry"));

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMFAVDB_GetUserList:", " srv_ch_num: %u, list_size: %p", srv_ch_num, list_size));

    for (temp = 0; temp < EPGE_NV_MAX_NUM_USERS; temp++)
    {
        user_list_cache[temp] = ILLEGAL_USER_ID;
    }

    status = STORAGE_API_GetFavoriteList(favourite_list);

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "STORAGE_API_GetFavoriteList()", " returned, status: %u", status));

    if (status == OK)
    {

        SDBMONSDB_GetStatusOfPCNBelongsToONS(handle,
            (SERVICE_CHANNEL_NUM)srv_ch_num, &belongs_to_ons);

        SDBMONSDB_GetSlotIndexFromChannelNumber(handle, srv_ch_num, FALSE, &ons_slot);

        srv_ch_num = (TRUE == belongs_to_ons)?
            ons_slot + BASE_ONS_FAV_INDEX : srv_ch_num;

        for (service_index = 0, user_index = 0;( (service_index < EPGE_NV_MAX_FAV_SERVICES)
            && (user_index < EPGE_NV_MAX_NUM_USERS)); service_index++)
        {
            if ( favourite_list[service_index].pseudo_ch == srv_ch_num )
            {
                user_list_cache[user_index] = favourite_list[service_index].user_id;
                user_index++;
            }
        }
    }

    *list_size = user_index;

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_GetUserList", "Exit"));

    return status;
}

STATUS SDBMFAVDB_RetrieveList (NVRAM_FAVORITE_CHANNEL *fav_list)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_RetrieveList", "Entry"));

    status = STORAGE_API_GetFavoriteList(fav_list);

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_RetrieveList", "Exit"));

    return status;
}

STATUS SDBMFAVDB_CommitList (SDBM_CLIENT_HANDLE handle, NVRAM_FAVORITE_CHANNEL *fav_list)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE, "SDBMFAVDB_CommitList", "Entry"));

    status = STORAGE_API_PutFavoriteList(fav_list);

    if (OK == status)
    {
        SDBMBATDB_InitialiseFavouriteInfoInDb (TRUE);
        SDBMONSDB_InitialiseFavouriteInfoInOnsChannelInfo(handle, TRUE);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE, "SDBMFAVDB_CommitList", "Exit"));

    return status;
}

STATUS SDBMFAVDB_RebuildONSFavListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *fav_list, BOOLEAN *is_rebuilt)
{
    STATUS status = ERROR;

    SDBM_FUNC_ENTRY((CORE_SEVERITY_ENTRY,  INS_FILE_LINE,
        "SDBMFAVDB_RebuildONSFavListForNVRAM", "Entry"));

    if ((NULL != fav_list) && (NULL != is_rebuilt))
    {
        status = RebuildONSFavListForNVRAM(handle, fav_list, is_rebuilt);
    }

    SDBM_FUNC_EXIT((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "SDBMFAVDB_RebuildONSFavListForNVRAM", "Exit"));
    return status;
}

/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

static BOOLEAN IsFavouriteServiceAvailable (SDBM_CLIENT_HANDLE handle, USHORT pcn)
{
    BOOLEAN available = FALSE ;

    if (pcn >= BASE_ONS_FAV_INDEX)
        SDBMONSDB_GetServiceAvailablityBySlot(handle, (pcn - BASE_ONS_FAV_INDEX),
            &available);
    else
        available = SDBMBATDB_IsServiceAvailable(pcn);

    return available;
}

static STATUS GetManualList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    NVRAM_FAVORITE_CHANNEL *favourite_list, USHORT user_id, USHORT size)
{
    USHORT fav_index = 0;
    USHORT temp = 0;
    USHORT nv_fav_ch_num = 0;
    NVRAM_FAVORITE_CHANNEL fav_ch = {0};
    USHORT pseudo_chanel_num = INVALID_ONS_PSUEDO_CHANNEL_NUMBER;

    for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES && temp < size; fav_index++)
    {
        fav_ch = favourite_list[fav_index];
        if ((user_id == ALL_USER_ID) || (fav_ch.user_id == (UBYTE)user_id))
        {
            nv_fav_ch_num = fav_ch.pseudo_ch;
            fav_service_array[temp].userID= fav_ch.user_id;

            if ((nv_fav_ch_num < BASE_ONS_FAV_INDEX) ||
                (nv_fav_ch_num == ILLEGAL_CHANNEL_NUMBER))
            {
                fav_service_array[temp].chanNum = nv_fav_ch_num;
            }
            else
            {
                SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
                    (nv_fav_ch_num-BASE_ONS_FAV_INDEX), &pseudo_chanel_num);

                fav_service_array[temp].chanNum = pseudo_chanel_num;
            }
            temp++;
        }
    }

    return OK;
}

static STATUS GetUniqueList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    NVRAM_FAVORITE_CHANNEL *favourite_list, USHORT user_id, USHORT size)
{
    USHORT fav_index = 0;
    USHORT temp = 0;
    USHORT nv_fav_ch_num = 0;
    NVRAM_FAVORITE_CHANNEL fav_ch = {0};
    NVRAM_FAVORITE_CHANNEL *favourite_ch_ptr = NULL;
    SHORT  channel_index = 0;

    favourite_ch_ptr = favourite_list;
    for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES && temp < size; fav_index++)
    {
        fav_ch = favourite_list[fav_index];
        nv_fav_ch_num = fav_ch.pseudo_ch;

        for (channel_index = fav_index-1; channel_index >= 0; channel_index--)
        {
            if (favourite_ch_ptr[channel_index].pseudo_ch == fav_ch.pseudo_ch)
            {
                break;
            }
        }

        if(((user_id == ALL_USER_ID)
            || (user_id == (USHORT)fav_ch.user_id))
            && (fav_ch.pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
            && (-1  == channel_index ) &&
            IsFavouriteServiceAvailable(handle, nv_fav_ch_num) == TRUE)
        {
            fav_service_array[temp].chanNum = GetPseudoChannelNumber(handle, nv_fav_ch_num);
            fav_service_array[temp].userID = fav_ch.user_id;
            temp++;
        }
    }

    return OK;
}

static STATUS GetAutoList (SDBM_CLIENT_HANDLE handle, FAV_SERVICE *fav_service_array,
    NVRAM_FAVORITE_CHANNEL *favourite_list, USHORT user_id, USHORT size)
{
    USHORT fav_index = 0;
    USHORT temp = 0;
    USHORT nv_fav_ch_num = 0;
    NVRAM_FAVORITE_CHANNEL fav_ch = {0};

    for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES && temp < size; fav_index++)
    {
        fav_ch = favourite_list[fav_index];
        nv_fav_ch_num = fav_ch.pseudo_ch;

        if ((nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER)
            && ((user_id == ALL_USER_ID)
            || (fav_ch.user_id == (UBYTE)user_id))
            && IsFavouriteServiceAvailable (handle, nv_fav_ch_num) == TRUE)
        {
            fav_service_array[temp].userID= fav_ch.user_id;
            fav_service_array[temp].chanNum = GetPseudoChannelNumber(handle, nv_fav_ch_num);

            temp++;
        }
    }

    return OK;
}

static USHORT GetPseudoChannelNumber (SDBM_CLIENT_HANDLE handle, USHORT nv_fav_ch_num)
{
    USHORT pseudo_ch_num = ILLEGAL_CHANNEL_NUMBER;

    if (nv_fav_ch_num < ONS_BLOCKED_BASE_OFFSET)
    {
        pseudo_ch_num = nv_fav_ch_num;
    }
    else
    {
        SDBMONSDB_GetPseudoChannelNumberAtSlotIndex(handle,
            (nv_fav_ch_num)-BASE_ONS_FAV_INDEX, &pseudo_ch_num);
    }

    return pseudo_ch_num;
}

static STATUS RebuildONSFavListForNVRAM(SDBM_CLIENT_HANDLE handle,
    NVRAM_FAVORITE_CHANNEL *fav_list, BOOLEAN *is_rebuilt)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT nv_fav_ch_num = 0;
    USHORT new_ons_slot_index = 0;

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RebuildONSFavListForNVRAM: ",
        "favourite_list: %p, is_rebuilt: %p", fav_list, is_rebuilt));

    *is_rebuilt = FALSE;

    for (count=0; count < EPGE_NV_MAX_FAV_SERVICES; count++)
    {
        nv_fav_ch_num = fav_list[count].pseudo_ch;

        if (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER &&
            nv_fav_ch_num >= BASE_ONS_FAV_INDEX)
        {
            SDBMONSDB_GetONSListIndexOfSlot(handle,
                (nv_fav_ch_num - BASE_ONS_FAV_INDEX), &new_ons_slot_index);

            if (new_ons_slot_index != INVALID_ONS_SERVICE_INDEX)
            {
                fav_list[count].pseudo_ch = new_ons_slot_index + BASE_ONS_FAV_INDEX;
            }
            else
            {
                fav_list[count].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            }
            *is_rebuilt = TRUE;
        }
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RebuildONSFavListForNVRAM: ",
            "channel num: %u is not other nw service", nv_fav_ch_num));
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "RebuildONSFavListForNVRAM: ",
        "return status: %u", status));

    return status;
}

