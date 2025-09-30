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
*  Task/Module Name    :  SI Favourite Module                                 *
*  File Name           :  dp_favourites.C                                         *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Favourite                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.17  $$Author:   baskara  $$Date:   Jul 02 2007 14:54:06  $ *
*                                                                             *
******************************************************************************/
/* standard library */
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

#include "string.h"

/* Core Includes */
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apidld.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "nvcfg.h"
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "blocked.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "states.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#include "sqlite3.h"

#include "system_common.h"
#include "db_client_api.h"
#include "service_api.h"

#include "dbsadapter.h"
#include "favorite_query.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_FAVOURITES_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* static methods */
static STATUS PopulateFavouriteCache(void);

#ifdef FEATURE_AMS
static AMS_DATA_BUCKET f_ams_data;
#endif /* FEATURE_AMS */

/****************External Functions Exposed ******************************/

/* Gets the maximum available favourite size */
USHORT ENGAPIFavouritesUserMaxNumOfFavServices()
{
    USHORT maxFavService = 0;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesUserMaxNumOfFavServices "));
    if (ENGAPIFavouritesMaxNumOfUsers() != 0)
    {
        maxFavService = (USHORT) (ENGAPIFavouritesMaxNumOfFavServices() / ENGAPIFavouritesMaxNumOfUsers());
        EPGE_DBG(("ENGAPIFavouritesUserMaxNumOfFavServices : maxFavService = %d ", maxFavService));
    }
    EPGE_EXIT_DBG(("ENGAPIFavouritesUserMaxNumOfFavServices"));
    return maxFavService;
}


/* Gets the maximum available favourite size that can be added in all user*/
USHORT ENGAPIFavouritesMaxNumOfFavServices()
{
    USHORT max_fav_service = EPGE_NV_MAX_FAV_SERVICES;

    EPGE_DBG(("ENGAPIFavouritesMaxNumOfFavServices: maxFavService = %d ", max_fav_service));

    return max_fav_service;
}

USHORT ENGAPIFavouritesGetListSize(_in_ USHORT userID, _in_ USHORT filter)
{
    USHORT size = 0;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesGetListSize"));
    EPGE_DBG(("ENGAPIFavouritesGetListSize: userID[%u], filter[%u]",
                userID, filter));

    if ((userID < EPGE_NV_MAX_NUM_USERS) || (userID == ALL_USER_ID))
    {
        switch (filter)
        {
        case FAVOURITES_LIST: /* Auto/Unique */
        case FAVOURITES_LIST_UNIQUE:
            FAVOURITES_GetNumOfFavCh(userID, filter, (USHORT*) &size);
            break;

        case FAVOURITES_ALL: /* Manual */
            if (userID == ALL_USER_ID)
            {
                size = EPGE_NV_MAX_FAV_SERVICES;
            }
            else
            {
                size = ENGAPIFavouritesUserMaxNumOfFavServices();
            }
            EPGE_DBG(("ENGAPIFavouritesGetListSize: size[%d] userID[%d]",
                        size, userID));
            break;

        default:
            /*EPGE_ERROR_DBG(("ENGAPIFavouritesGetListSize: "
                "Illegal filter received from EPG"));*/
            break;
        }
    }
    return size;
}

/* copy the list of services from another user */
STATUS ENGAPIFavouritesCopyServiceList (_in_ USHORT userIDFrom, _in_ USHORT userIDTo)
{
    STATUS status = ERROR;

// Need to be implemented
#if 0
    EPGE_ENTRY_DBG(("ENGAPIFavouritesCopyServiceList"));
    EPGE_DBG(("ENGAPIFavouritesCopyServiceList: userIDFrom: %u, userIDTo: %u", userIDFrom, userIDTo));

    if ((userIDFrom < EPGE_NV_MAX_NUM_USERS)
        && ((userIDTo < EPGE_NV_MAX_NUM_USERS)
        || (userIDFrom != ALL_USER_ID)))
    {
        status = SDBM_API_CopyFavList (SDBMAdapter_GetHandle(), userIDFrom ,userIDTo);
    }
    else
    {
        EPGE_DBG(("ENGAPIFavouritesCopyServiceList: invalid user id"));
    }
#endif
    EPGE_DBG(("ENGAPIFavouritesCopyServiceList: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIFavouritesCopyServiceList"));
    return status;
}

/* Get the num of the favourite users   */
USHORT ENGAPIFavouritesMaxNumOfUsers()
{
    USHORT numUsers = 0;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesMaxNumOfUsers"));

    numUsers = EPGE_NV_MAX_NUM_USERS;

    EPGE_DBG(("ENGAPIFavouritesMaxNumOfUsers: max users: %u", numUsers));
    EPGE_EXIT_DBG(("ENGAPIFavouritesMaxNumOfUsers"));

    return numUsers;
}

BOOLEAN ENGAPIFavouritesIsFavourite(_in_ USHORT pseudo_channel,
        _in_ USHORT user_id)
{
    STATUS status = ERROR;
    BOOLEAN is_favourite = FALSE;

    EPGE_DBG(("ENGAPIFavouritesIsFavourite: pseudo_channel[%d] user_id[%d]",
        pseudo_channel, user_id));

    status = FAVORITEQUERY_IsFavourite(pseudo_channel, user_id, &is_favourite);
    EPGE_DBG(("ENGAPIFavouritesIsFavourite: FAVORITEQUERY_IsFavourite: status[%d] "
            "is_favourite[%d]", status, is_favourite));

    return is_favourite;
}

STATUS ENGAPIFavouritesSetFavouriteServiceList(_in_ USHORT user_id,
        _in_ FAV_SERVICE *fav_service_array, _in_ USHORT length)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIFavouritesSetFavouriteServiceList: "));
    status = FAVORITEQUERY_SetFavouriteServiceList(user_id, fav_service_array, length);
    EPGE_DBG(("ENGAPIFavouritesSetFavouriteServiceList: "
        "FAVORITEQUERY_SetFavouriteServiceList: status[%d]", status));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }
    return status;
}

STATUS ENGAPIFavouritesGetFavouriteServiceList(_in_ USHORT user_id,
        _out_ FAV_SERVICE *fav_service_array, _in_ USHORT filter)
{
    STATUS status = ERROR;

    // Need to use filter

    status = FAVORITEQUERY_GetFavouriteServiceList(user_id, fav_service_array);
    EPGE_DBG(("ENGAPIFavouritesGetFavouriteServiceList: "
        "FAVORITEQUERY_GetFavouriteServiceList: status[%d]", status));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }
    return status;
}

/* Refreshes the Favourite service list in NVRAM */
STATUS ENGAPIFavouritesRefreshFavouriteServiceList (_in_ LIST_REFRESH_MODE refresh_mode,
                                                    _in_ BOOLEAN defragment)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList "));
    EPGE_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList: refresh_mode: %u", refresh_mode));

    switch (refresh_mode)
    {
        case LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE:
            /*Checking whether  BAT is acquired or not*/
            if (DVBSIM_IsAllBATSucceed() == TRUE)
            {
                status = FAVORITEQUERY_RefreshFavouriteOnBatUpdate();
            }
            break;

        case LIST_REFRESH_ON_FTA_UPDATE:
            status = FAVORITEQUERY_RefreshFavouriteOnFTAUpdate();
            break;

/* Need to implement after profile supported */
#if 0
        case LIST_REFRESH_ON_PROFILE_SERVICE_UPDATE:
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            status = RefreshFavListOnProfileServiceUpdate();
#endif
            break;

#ifdef FEATURE_SKIPPED_SERVICE
        case LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE:
            status = SDBM_API_RefreshDbOnSkippedServiceUpdate(SDBMAdapter_GetHandle(),SDBM_FAVDB);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if (status == OK)
            {
                FAVOURITES_Rollback();
            }
#endif
            break;
#endif /* FEATURE_SKIPPED_SERVICE */
#endif

    default:
         EPGE_ERROR_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList ::: Illegal Refresh Mode"));
        break;
    }

    EPGE_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList "));

    return status;
}

USHORT ENGAPIFavouritesGetUserIdOfFavCh(_in_ USHORT pseudo_ch)
{
    STATUS status = ERROR;
    USHORT user_id = 0;

    status = FAVORITEQUERY_GetUserIdofFavCh(pseudo_ch, &user_id);
    EPGE_DBG(("ENGAPIFavouritesGetUserIdOfFavCh: FAVORITEQUERY_GetUserIdofFavCh: "
            "status[%d] user_id[%d]", status, user_id));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }

    return user_id;
}

STATUS ENGAPIFavouritesGetUserListCache(_in_ SERVICE_CHANNEL_NUM ch_num,
        _out_ USHORT *user_list, _out_ USHORT *user_list_size)
{
    STATUS status = ERROR;

    status = FAVORITEQUERY_GetUserListCache(ch_num, user_list, user_list_size);
    EPGE_DBG(("ENGAPIFavouritesGetUserListCache: FAVORITEQUERY_GetUserListCache: "
            "status[%d] user_list_size[%d]", status, *user_list_size));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }

    return status;
}

STATUS ENGAPIFavouritesGetServiceListCache(_in_ USHORT userID,
        _out_ DVB_SERVICE_LIST *srv_list, _in_ USHORT max_fav)
{
    STATUS status = ERROR;

    if (NULL == srv_list)
    {
        return status;
    }

    status = FAVORITEQUERY_GetServiceListCache(userID, srv_list, max_fav);
    EPGE_DBG(("ENGAPIFavouritesGetServiceListCache: FAVORITEQUERY_GetServiceListCache:"
            " status[%d] max_fav[%d]", status, max_fav));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }
    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS ENGAPIFavouritesAddServiceToFavourite(_in_ LOCATOR *loc, _in_ ULONG fav_user_id_mask)
{
    STATUS status = ERROR;
    UBYTE user_id = 0;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesAddServiceToFavourite "));

    FAVOURITES_GetUserIDFromFavouriteUserIDMask(fav_user_id_mask, &user_id);

    status = FAVORITEQUERY_AddServiceToFavourite(loc, user_id);
    EPGE_DBG(("ENGAPIFavouritesAddServiceToFavourite: "
        "FAVORITEQUERY_AddServiceToFavourite: status[%d] user_id[%d]", status, user_id));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }

    EPGE_EXIT_DBG(("ENGAPIFavouritesAddServiceToFavourite "));
    return status;
}
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/****************Functions Internal To AppEngine ******************************/

/* Function to initialize unitialized global variables */
void FAVOURITES_InitGlobals()
{
}

/* Get the num of the favourite channels set by the user    */
STATUS FAVOURITES_GetNumOfFavCh(_in_ USHORT user_id,_in_ USHORT filter_type,
    _out_ USHORT* num_fav_ch)
{
    STATUS status = ERROR;

    EPGE_DBG(("FAVOURITES_GetNumOfFavCh: user_id[%u] filter_type[%u] "
        "num_fav_ch[%p]", user_id, filter_type, num_fav_ch));

    if (((user_id < EPGE_NV_MAX_NUM_USERS) || (user_id == ALL_USER_ID))
            && (NULL != num_fav_ch))
    {
        status = FAVORITEQUERY_GetNumOfFavCh(user_id, filter_type, num_fav_ch);
    }

    EPGE_DBG(("FAVOURITES_GetNumOfFavCh: status[%d] num_fav_channel[%d]",
            status, *num_fav_ch));

    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS FAVOURITES_GetUserIDFromFavouriteUserIDMask(_in_ ULONG fav_user_id_mask, _out_ UBYTE *user_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask "));
    EPGE_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask: fav_user_id_mask: %lu, user_id: %p", fav_user_id_mask, user_id));

    /*left shift by one is required because first bit is used for block information in USER_INFO_MASK*/
    fav_user_id_mask = fav_user_id_mask<<1;
    if(user_id != NULL)
    {
        if((fav_user_id_mask & USER_INFO_FAV_ID_0_MASK) == USER_INFO_FAV_ID_0_MASK)
        {
            *user_id = 0;
        }
        else if((fav_user_id_mask & USER_INFO_FAV_ID_1_MASK) == USER_INFO_FAV_ID_1_MASK)
        {
            *user_id = 1;
        }
        else if((fav_user_id_mask & USER_INFO_FAV_ID_2_MASK) == USER_INFO_FAV_ID_2_MASK)
        {
            *user_id = 2;
        }
        else if((fav_user_id_mask & USER_INFO_FAV_ID_3_MASK) == USER_INFO_FAV_ID_3_MASK)
        {
            *user_id = 3;
        }
        else if((fav_user_id_mask & USER_INFO_FAV_ID_4_MASK) == USER_INFO_FAV_ID_4_MASK)
        {
            *user_id = 4;
        }

        else if((fav_user_id_mask & USER_INFO_FAV_ID_ALL_MASK) == USER_INFO_FAV_ID_ALL_MASK)
        {
            *user_id = ALL_USER_ID;
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask :: user id is not correct"));
        }
    }

    EPGE_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask: return status: %u, user id: %u",
        status, *user_id));
    EPGE_EXIT_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask "));
    return status;
}

STATUS FAVOURITES_Rollback(void)
{
    return OK;
}

STATUS FAVOURITES_Init(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_Init "));

    status = PopulateFavouriteCache();

    EPGE_DBG(("FAVOURITES_Init:: PopulateFavouriteCache: status = %d", status));
    EPGE_EXIT_DBG(("FAVOURITES_Init "));

    return status;
}

USHORT FAVOURITES_GetUserIDMaskFromUserID(_in_ UBYTE user_id)
{
    USHORT user_id_mask = 0;

    switch(user_id)
    {
        case 0:
        user_id_mask = USER_INFO_FAV_ID_0_MASK;
        break;

        case 1:
        user_id_mask = USER_INFO_FAV_ID_1_MASK;
        break;

        case 2:
        user_id_mask = USER_INFO_FAV_ID_2_MASK;
        break;

        case 3:
        user_id_mask = USER_INFO_FAV_ID_3_MASK;
        break;

        case 4:
        user_id_mask = USER_INFO_FAV_ID_4_MASK;
        break;

        case ALL_USER_ID:
        user_id_mask = USER_INFO_FAV_ID_ALL_MASK;
        break;

        default:
        user_id_mask = USER_INFO_NONE;
        break;
    }

    EPGE_DBG(("FAVOURITES_GetUserIDMaskFromUserID user_id_mask[%x]",user_id_mask));
    return user_id_mask;
}

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS FAVOURITES_GetServiceRefList(_in_ USHORT userID,
    _out_ SERVICE_REF *srv_ref_list, _out_ ULONG *num_of_services)
{
    STATUS status = ERROR;

// Need to implement
#if 0
    USHORT fav_index = 0;
    USHORT serv_index = 0;
    USHORT channel_index = 0;
    USHORT nv_fav_ch_num = 0;
    EPG_SERVICE_INFO epg_serv_info = {{0}};
    NVRAM_FAVORITE_CHANNEL *fav_ch = NULL;
    NVRAM_FAVORITE_CHANNEL  *favourite_ch_ptr = NULL;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_ENTRY_DBG(("FAVOURITES_GetServiceRefList"));
    EPGE_DBG(("FAVOURITES_GetServiceRefList: userID: %u, srv_list: %p, max_fav: %u",
                userID, srv_ref_list, *num_of_services));

    if ((srv_ref_list != NULL) && (num_of_services != NULL))
    {
        favourite_ch_ptr = (NVRAM_FAVORITE_CHANNEL  *)f_stored_fav_info.stored_favourite;
        for(fav_index = 0; fav_index < *num_of_services &&
            fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            fav_ch = &f_stored_fav_info.stored_favourite[fav_index];
            nv_fav_ch_num = fav_ch->pseudo_ch;
            EPGE_DBG(("FAVOURITES_GetServiceRefList: fav_ch_num[%d] user_id[%d]",
                nv_fav_ch_num, fav_ch->user_id));

            if ((nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER) &&
                ((userID == ALL_USER_ID) || (fav_ch->user_id == userID)))
            {
                for (channel_index = 0; channel_index < fav_index; channel_index++)
                {
                    if (favourite_ch_ptr[channel_index].pseudo_ch == nv_fav_ch_num)
                        break;
                }

                if (fav_index == channel_index)
                {
                    channel_num = (nv_fav_ch_num < BASE_ONS_FAV_INDEX)? nv_fav_ch_num :
                        ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num -BASE_ONS_FAV_INDEX);
                    status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
                        channel_num, &epg_serv_info, FALSE);

                    if(status == OK)
                    {
                        srv_ref_list[serv_index] = epg_serv_info.serv_locator.loc.srv_ref;
                        serv_index++;
                    }
                }
            }
        }
        *num_of_services = serv_index;
    }
    else
    {
        EPGE_FATAL_DBG(("FAVOURITES_GetServiceRefList: srv_ref_list is NULL"));
    }
    EPGE_DBG(("FAVOURITES_GetServiceRefList: return status: %u", status));
    EPGE_EXIT_DBG(("FAVOURITES_GetServiceRefList"));
#endif
    return status;
}


/****************Internal Static Functions ******************************/

/* This API is used to update the pseudo channel of Favorites from BAT format
 * to ONS format (slot number + BASE_ONS_FAV_INDEX).
 * This is used to Map the Fovirites entry of Telecolombus Phase-1 to Phase-2
 * Warning: Please think twice before using this API.
 */

STATUS FAVOURITES_CheckAndUpdateList(void)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        FAVOURITES_Rollback();
        status = OK;
#endif

    return status;
}

#ifdef FEATURE_AMS
void FAVOURITES_LogServiceModified(_in_ UBYTE ams_data_type,
                                     _in_ USHORT channel_number,
                                     _in_ UBYTE user_id,
                                     _in_ UBYTE operation_type)
{
    f_ams_data.data_set.list.type = AMS_LIST_TYPE_FAVOURITE;
    f_ams_data.data_set.list.list_data.fav.user_id = user_id;
    f_ams_data.data_set.list.list_data.fav.ch_num = channel_number;

    if (f_ams_data.ams_log_info.action_id != AMS_ACTION_ID_NONE)
    {
        f_ams_data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
    }
    else
    {
        f_ams_data.ams_log_info.action_id = operation_type;
    }

    /* EPG will add all favourites one by one, so if EPG saves more than 1 fav,
       Then it ihas to be logged as favourite list with action as changed */
    if (f_ams_data.ams_log_info.data_type == AMS_DATA_TYPE_CHANNEL_LIST_CHANGE)
    {
        f_ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST;
    }
    else if (f_ams_data.ams_log_info.data_type == AMS_DATA_TYPE_NONE)
    {
        f_ams_data.ams_log_info.data_type = ams_data_type;
    }
}
#endif /* FEATURE_AMS */

void FAVOURITE_GetBATFavouriteList(_in_ UBYTE user_id, _in_ USHORT* fav_list,
        _in_ USHORT* size)
{
    EPGE_DBG(("FAVOURITE_GetBATFavouriteList: user_id[%d]", user_id));

// Need to check
#if 0
    SDBM_API_GetBatFavouriteEntries (fav_list, size, user_id);
#endif
    EPGE_DBG(("FAVOURITE_GetBATFavouriteList: size[%d]", *size));
}

STATUS FAVOURITES_RemoveUser (_in_ USHORT user_id)
{
    return FAVORITEQUERY_RemoveUser(user_id);
}

#ifdef FEATURE_FFS
STATUS FAVOURITES_MapperRetainOldServiceList(void)
{
// Need to check
#if 0
    return SDBM_API_MapperRetainOldFavList (SDBMAdapter_GetHandle());
#endif
    return ERROR;
}
#endif /* FEATURE_FFS */

STATUS FAVOURITES_GetActualChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
        _out_ SERVICE_CHANNEL_NUM *actual_chan_num,
        _in_ BOOLEAN find_nearest_serv,
        _out_ BOOLEAN *ch_found)
{
    STATUS status = ERROR;
    USHORT fav_chan_num = 0;
    USHORT slot = 0;

    EPGE_DBG(("FAVOURITES_GetActualChannelNumber: chan_num[%u]"
            "find_nearest_serv[%u]", chan_num, find_nearest_serv));
    status = CLIENT_GetStartFavouriteChannelNumber(&fav_chan_num);
    if ((ERROR != status) && (find_nearest_serv == FALSE))
    {
        slot = (chan_num - fav_chan_num);
        status = FAVORITEQUERY_GetFavouriteActualChannelNumber(slot, actual_chan_num);
    }
    EPGE_DBG(("FAVOURITES_GetActualChannelNumber: actual_channel_num[%d]",
            *actual_chan_num));
    return status;
}

BOOLEAN FAVOURITES_IsChannelNumberBelongsToFavourite(_in_ SERVICE_CHANNEL_NUM chan_num)
{
    BOOLEAN is_fav_chan_num = FALSE;
    USHORT fav_chan_num = 0;

    if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
    {
        if (CLIENT_GetStartFavouriteChannelNumber(&fav_chan_num) == OK)
        {
            if ((chan_num >= fav_chan_num)
                && (chan_num < (fav_chan_num + ENGAPIFavouritesMaxNumOfFavServices())))
            {
                is_fav_chan_num = TRUE;
            }
        }
    }

    EPGE_DBG(("FAVOURITES_IsChannelNumberBelongsToFavourite: is_fav_chan_num[%d]",
        is_fav_chan_num));

    return is_fav_chan_num;
}
/****************Internal Static Functions ******************************/
static STATUS PopulateFavouriteCache(void)
{
    STATUS status = ERROR;

    status = DBS_API_UpdateList(DBSAdapter_GetClientHandle(), DBS_DB_FAVDB);

    return status;
}

