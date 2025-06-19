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
*  File Name           :  FAVOURITE.C                                         *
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
#include "sdbm.h"
#include "sdbmadapter.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_FAVOURITES_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/*Favourite user information*/
typedef struct _USER_FAVOURITE_COUNT
{
    UBYTE user_id;        /*Actual user id which stored in NVRAM*/
    USHORT fav_count;     /*Number of Service stored for User ID*/
} USER_FAVOURITE_COUNT;

typedef struct _STORED_FAVOURITE_INFO
{
    NVRAM_FAVORITE_CHANNEL stored_favourite[EPGE_NV_MAX_FAV_SERVICES]; /*Favourite NVRAM Cache*/

    /*Favourite user information for  each user including ALL_USER*/
    USER_FAVOURITE_COUNT user_fav_count[EPGE_NV_MAX_NUM_USERS + 1];
} STORED_FAVOURITE_INFO;

/*To get ALL User index in USER_FAVOURITE_COUNT*/
#define ALL_USER_ID_INDEX (EPGE_NV_MAX_NUM_USERS)

#endif

/* static methods */
static STATUS RefreshFavListOnProfileServiceUpdate(void);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

static void SortFilteredFavouriteServiceList(_in_ UBYTE fav_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter);

static STATUS PopulateFilteredFavouriteServiceList(_in_ UBYTE fav_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter,_in_ UBYTE filter_count);

static STATUS GetNewFilteredFavouriteServiceList(_out_ UBYTE *fav_list_index);

static void CheckIfChannelPresentInFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,_out_ BOOLEAN *found,
    _out_ USHORT*fav_index, _in_ FILTERED_FAVOURITE_LIST *fav_serv_list);

static STATUS SetServiceToManualFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_out_ USHORT *stored_fav_count,_out_ EPG_SERVICE_INFO *serv_info);

static STATUS AddServiceToAutoFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ USHORT service_index,_in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ USHORT *stored_fav_count);

static STATUS AddServiceToManualFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ USHORT service_index,_in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ USHORT *stored_fav_count);

static STATUS GetFreeSlotInList(_in_ UBYTE user_id,_out_ USHORT *slot,
    _out_ USHORT *filt_size_count);

static void RefreshFilteredFavouriteList(_in_ UBYTE list_index);

static void ReleaseFilteredFavouriteList(_in_ UBYTE list_index);

static void GetFilterdFavouriteListSize(_in_ UBYTE user_id,_out_ USHORT *filt_list_size);

static STATUS MoveService(_in_ USHORT svc_index,_in_ USHORT to_index,_in_ UBYTE user_id);

static STATUS SwapServices(_in_ USHORT index1,_in_ USHORT index2);

static STATUS IsServiceNeedToAddInFilteredFavouriteList(_in_ USHORT nv_fav_ch_num,
    _in_ ULONG network_type, _in_ EPG_SERVICE_LIST_FILTER *bat_filter ,
    _in_ EPG_SERVICE_LIST_FILTER *ons_filter, _out_ BOOLEAN *add_to_filtered_list);

static STATUS PopulateFavouriteCache(_in_ STORED_FAVOURITE_INFO *info);

static STATUS GetUserInfromationIndexFromUserID(  _in_ STORED_FAVOURITE_INFO *info,
    _in_ UBYTE user_id, _out_ USHORT *info_index);

static STATUS RemoveServicesInAutoListForAllUserID(_in_ USHORT service_index);

static STATUS RemoveServicesInAutoListForSpecificUserID(_in_ USHORT service_index);

static STATUS RemoveServicesInManualList(
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ UBYTE remove_type,
    _out_ USHORT *removed_services);

static STATUS RemoveServicesInAutoList(
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ UBYTE remove_type,
    _out_ USHORT *num_removed_services);

static void FavListResetChannelInfo(_in_ USHORT service_index);

static void Defragment(_in_ UBYTE user_id);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static BOOLEAN IsFavouriteServiceAvailable(USHORT pcn);

static void ResetFavouritesToDefault(_in_ NVRAM_FAVORITE_CHANNEL *favourite_list);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static FILTERED_FAVOURITE_LIST f_filt_fav_list[EPGE_MAX_FILTERED_FAVOURITE_LIST];

static STORED_FAVOURITE_INFO  f_stored_fav_info;

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_AMS
static AMS_DATA_BUCKET f_ams_data;
#endif /* FEATURE_AMS */

#ifdef _DEBUG
void PrintFavorites(void);
#endif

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

/* Gets the number of services that have been set as fav in the list for a given user */
USHORT ENGAPIFavouritesGetListSize(_in_ USHORT userID, _in_ USHORT filter)
{
    USHORT size = 0;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesGetListSize "));
    EPGE_DBG(("ENGAPIFavouritesGetListSize: userID: %u, filter: %u", userID, filter));

    if ((userID < EPGE_NV_MAX_NUM_USERS) || (userID == ALL_USER_ID))
    {
        switch (filter)
        {
        case FAVOURITES_LIST: /* Auto */
            FAVOURITES_GetNumOfFavCh(userID,filter, (USHORT*) &size);
            break;

        case FAVOURITES_LIST_UNIQUE:
            FAVOURITES_GetNumOfFavCh(userID,filter, (USHORT*) &size);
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
            EPGE_DBG(("ENGAPIFavouritesGetListSize size = %d, userID = %d ", size,userID));
        break;

        default:
            EPGE_ERROR_DBG(("ENGAPIFavouritesGetListSize ::: Illegal filter received from EPG"));
            break;
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIFavouritesGetListSize: invalid user id"));
    }

    EPGE_DBG(("ENGAPIFavouritesGetListSize size = %d", size));
    EPGE_EXIT_DBG(("ENGAPIFavouritesGetListSize"));

    return size;
}


/* copy the list of services from another user */
STATUS ENGAPIFavouritesCopyServiceList (_in_ USHORT userIDFrom, _in_ USHORT userIDTo)
{
    STATUS status = ERROR;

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


/* Determine whether the ORIGINAL channel represented by
pseudoChan is in favourite channels list or not       */
BOOLEAN ENGAPIFavouritesIsFavourite(_in_ USHORT pseudo_channel, _in_ USHORT user_id)
{
    BOOLEAN is_favourite = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesIsFavourite "));

    EPGE_DBG(("ENGAPIFavouritesIsFavourite: pseudo_channel: %u, user_id: %u", pseudo_channel, user_id));

    is_favourite = SDBM_API_IsFavService (SDBMAdapter_GetHandle(), pseudo_channel,
        user_id);

    EPGE_DBG(("ENGAPIFavouritesIsFavourite ::: pseudoChannel = %d , is_favourite = %d",
        pseudo_channel, is_favourite));
    EPGE_EXIT_DBG(("ENGAPIFavouritesIsFavourite"));
    return is_favourite;
}

/* Sets the channel as favourite in the favourite service list in NVRAM at the given index */
STATUS ENGAPIFavouritesSetFavouriteServiceList(_in_ USHORT userID,
    _in_ FAV_SERVICE *fav_service_array, _in_ USHORT length)
{
    STATUS status           = ERROR;
    USHORT fav_index        = 0;
    USHORT temp             = 0;
    USHORT max_fav          = 0;
    USHORT fav_ch_num       = ILLEGAL_CHANNEL_NUMBER;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};
    USHORT psuedo_ch_no = 0;
#ifdef FEATURE_AMS
    USHORT num_of_fav_in_nvram = 0;
    USHORT num_of_fav_in_epg_list = 0;
    USHORT ch_no_to_be_logged = ILLEGAL_CHANNEL_NUMBER;
#endif

 EPGE_ENTRY_DBG(("ENGAPIFavouritesSetFavouriteServiceList "));
EPGE_DBG(("ENGAPIFavouritesSetFavouriteServiceList: userID: %u, fav_service_array: %p",
    userID, fav_service_array));

    if((userID < ENGAPIFavouritesMaxNumOfUsers()) || (userID == ALL_USER_ID))
    {
        max_fav    = ENGAPIFavouritesMaxNumOfFavServices();

        if (userID == ALL_USER_ID)
        {
#ifdef FEATURE_AMS
        status = SDBM_API_RetrieveList ((void *)favourite_list, SDBM_FAVDB);

        if (SDBM_API_RetrieveList ((void *)favourite_list, SDBM_FAVDB) == OK)
        {
            for (fav_index = 0; fav_index < max_fav; fav_index++)
            {
                if ((favourite_list[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER) &&
                    (favourite_list[fav_index].user_id != ILLEGAL_USER_ID))
                    num_of_fav_in_nvram++; /* Get number of fav in NVRAM */
            }
        }
#endif
            for(fav_index = 0; fav_index < max_fav; fav_index++)
            {
                if (fav_index < length)
                {
                    fav_ch_num = fav_service_array[fav_index].chanNum;
                    psuedo_ch_no =
                        (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)fav_ch_num)) ?
                        ONSIM_GetSlotIndexFromChannelNumber(fav_ch_num , FALSE)+BASE_ONS_FAV_INDEX : fav_ch_num;
#ifdef FEATURE_AMS
                    if ((favourite_list[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER) && (psuedo_ch_no == ILLEGAL_CHANNEL_NUMBER))
                        ch_no_to_be_logged = favourite_list[fav_index].pseudo_ch; /* Removed */
                    else if ((favourite_list[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER) && (psuedo_ch_no != ILLEGAL_CHANNEL_NUMBER))
                        ch_no_to_be_logged = psuedo_ch_no; /* Added */

                    if ((fav_service_array[fav_index].chanNum != ILLEGAL_CHANNEL_NUMBER) &&
                        (fav_service_array[fav_index].userID != ILLEGAL_USER_ID))
                        num_of_fav_in_epg_list++; /* Number of fav in the EPG given list */
#endif
                    favourite_list[fav_index].pseudo_ch = psuedo_ch_no;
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
        status = SDBM_API_RetrieveList ((void *)favourite_list, SDBM_FAVDB);

        EPGE_DBG(("SDBM_API_RetrieveList Status = %d", status));

            if (status == OK)
            {
#ifdef FEATURE_AMS
            for(fav_index = 0; fav_index < max_fav; fav_index++)
            {
                if ((favourite_list[fav_index].user_id == userID) &&
                    (favourite_list[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER))
                    num_of_fav_in_nvram++;
            }
#endif
                for(fav_index = 0, temp = 0; fav_index < max_fav; fav_index++)
                {
                    /*if it is not a super user, overwrite array content into NVRAM which
                    	contains that userID or illegal reference*/
                if ((temp < length)
                    && ((favourite_list[fav_index].user_id == (UBYTE)userID)
                    || (favourite_list[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)))
                {
                    fav_ch_num = fav_service_array[temp].chanNum;

                    psuedo_ch_no =
                        (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)fav_ch_num)) ?
                         ONSIM_GetSlotIndexFromChannelNumber(fav_ch_num , FALSE)+BASE_ONS_FAV_INDEX : fav_ch_num;
#ifdef FEATURE_AMS
                    if ((favourite_list[temp].pseudo_ch != ILLEGAL_CHANNEL_NUMBER) && (psuedo_ch_no == ILLEGAL_CHANNEL_NUMBER))
                        ch_no_to_be_logged = favourite_list[temp].pseudo_ch; /* Removed */
                    else if ((favourite_list[temp].pseudo_ch == ILLEGAL_CHANNEL_NUMBER) && (psuedo_ch_no != ILLEGAL_CHANNEL_NUMBER))
                        ch_no_to_be_logged = psuedo_ch_no; /* Added */

                    if ((fav_service_array[temp].chanNum != ILLEGAL_CHANNEL_NUMBER) &&
                        (fav_service_array[temp].userID != ILLEGAL_USER_ID))
                        num_of_fav_in_epg_list++; /* Number of fav in the EPG given list */
#endif
                    favourite_list[fav_index].pseudo_ch = psuedo_ch_no;
                    favourite_list[fav_index].user_id = fav_service_array[temp].userID;
                    temp++;
                }
                else if(favourite_list[fav_index].user_id == (UBYTE)userID)
                    {
                    favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    favourite_list[fav_index].user_id = (UBYTE)ILLEGAL_USER_ID;
                    }
                }
            }
        }

        if (status == OK)
        {
            status  = SDBM_API_CommitList (SDBMAdapter_GetHandle(),
                (void *)favourite_list, SDBM_FAVDB);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if(status == OK)
            {
                FAVOURITES_Rollback();
                SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_FAV_UPDATE);
            }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

            EPGE_DBG(("SDBM_API_CommitList Status = %d", status));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIFavouritesSetFavouriteServiceList: invalid user id"));
    }

#ifdef FEATURE_AMS
    if (status == OK)
    {
        if (num_of_fav_in_nvram < num_of_fav_in_epg_list)
        {
            if ((num_of_fav_in_epg_list - num_of_fav_in_nvram) > 1)
            {
                f_ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST;
                f_ams_data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
            }
            else
            {
                f_ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST_CHANGE;
                f_ams_data.ams_log_info.action_id = AMS_ACTION_ID_ADDED;
                f_ams_data.data_set.list.list_data.fav.ch_num = ch_no_to_be_logged;
            }
        }
        else if (num_of_fav_in_nvram > num_of_fav_in_epg_list)
        {
            if ((num_of_fav_in_nvram - num_of_fav_in_epg_list) > 1)
            {
                f_ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST;
                f_ams_data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
            }
            else
            {
                f_ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST_CHANGE;
                f_ams_data.ams_log_info.action_id = AMS_ACTION_ID_DELETED;
                f_ams_data.data_set.list.list_data.fav.ch_num = ch_no_to_be_logged;
            }
        }
        else if (ch_no_to_be_logged != ILLEGAL_CHANNEL_NUMBER)
        {
            f_ams_data.ams_log_info.data_type = AMS_DATA_TYPE_CHANNEL_LIST;
            f_ams_data.ams_log_info.action_id = AMS_ACTION_ID_CHANGED;
        }

        f_ams_data.data_set.list.type = AMS_LIST_TYPE_FAVOURITE;
        f_ams_data.data_set.list.list_data.fav.user_id = (UBYTE)userID;
        EPGE_DBG(("ENGAPIFavouritesSetFavouriteServiceList: Log for setting the list"));
#ifndef FEATURE_OPTIMIZED_SERVICE_LIST
        AMSDATA_MakePayloadAndLog(&f_ams_data);
        memset(&f_ams_data, 0, sizeof(AMS_DATA_BUCKET));
#endif
    }
#endif

    EPGE_DBG(("ENGAPIFavouritesSetFavouriteServiceList: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIFavouritesSetFavouriteServiceList "));
    return status;
}

/* Gets the list of favourite service channels from NVRAM */
STATUS ENGAPIFavouritesGetFavouriteServiceList (_in_ USHORT userID,
    _out_ FAV_SERVICE *fav_service_array, _in_ USHORT filter)
{
    STATUS status = ERROR;
    EPG_SERVICE_LIST_TYPE list_type = EPG_SERVICE_LIST_TYPE_NONE;

    EPGE_ENTRY_DBG((" ENGAPIFavouritesGetFavouriteServiceList "));
    EPGE_DBG(("ENGAPIFavouritesGetFavouriteServiceList: userID: %u, fav_service_array: %p,"
        " filter: %u", userID, fav_service_array, filter));

    if ((userID < ENGAPIFavouritesMaxNumOfUsers()) || (userID == ALL_USER_ID))
    {
        if (FAVOURITES_LIST == filter)
        {
            list_type = EPG_SERVICE_LIST_TYPE_AUTO;
        }
        if (FAVOURITES_LIST_UNIQUE == filter)
        {
            list_type = EPG_SERVICE_LIST_TYPE_UNIQUE;
        }
        if (FAVOURITES_ALL == filter)
        {
            list_type = EPG_SERVICE_LIST_TYPE_MANUAL;
        }

        status = SDBM_API_GetFavServiceList (SDBMAdapter_GetHandle(), fav_service_array,
            userID, list_type, EPGE_NV_MAX_FAV_SERVICES);
    }
    else
    {
        EPGE_DBG(("ENGAPIFavouritesGetFavouriteServiceList: invalid user id"));
    }

    EPGE_DBG(("ENGAPIFavouritesGetFavouriteServiceList: Return status: %u", status));
    EPGE_EXIT_DBG((" ENGAPIFavouritesGetFavouriteServiceList "));
    return status;
}

   /* Refreshes the Favourite service list in NVRAM */
STATUS ENGAPIFavouritesRefreshFavouriteServiceList (_in_ LIST_REFRESH_MODE refresh_mode,
                                                    _in_ BOOLEAN defragment)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        UBYTE user_index = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList "));
    EPGE_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList: refresh_mode: %u", refresh_mode));

    switch (refresh_mode)
    {
    case LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE:
        /*Checking whether  BAT is acquired or not*/
        if (DVBSIM_IsAllBATSucceed() == TRUE)
        {
            status = SDBM_API_RefreshDbOnBatUpdate (SDBMAdapter_GetHandle(), 0,SDBM_FAVDB);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            if (status == OK)
            {
                FAVOURITES_Rollback();
                if ((TRUE == defragment) &&
                    (TRUE == CLIENT_IsFavouriteLCNSupportEnabled()))
                {
                        while (user_index < ENGAPIFavouritesMaxNumOfUsers())
                        {
                            Defragment(user_index);
                            user_index++;
                        }
                        FAVOURITES_Commit();
                }
            }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
        }
        break;
    case LIST_REFRESH_ON_FTA_UPDATE:
        status = SDBM_API_RefreshDbOnFtaUpdate (SDBMAdapter_GetHandle(), SDBM_FAVDB);
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
        if (status == OK)
        {
            FAVOURITES_Rollback();
        }
#endif
        status = OK;
        break;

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

    default:
         EPGE_ERROR_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList ::: Illegal Refresh Mode"));
        break;
    }

    EPGE_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList "));

    return status;
}

USHORT ENGAPIFavouritesGetUserIdOfFavCh(_in_ USHORT pseudoChannel)
{
    USHORT userID = (UBYTE)ILLEGAL_USER_ID;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesGetUserIdOfFavCh"));
    EPGE_DBG(("ENGAPIFavouritesGetUserIdOfFavCh: pseudo_Channel: %u", pseudoChannel));

    if (pseudoChannel != ILLEGAL_CHANNEL_NUMBER)
    {
        status = SDBM_API_GetUserIdOfFavChannel (SDBMAdapter_GetHandle(), &userID, pseudoChannel);
    }
    else
    {
        EPGE_DBG(("ENGAPIFavouritesGetUserIdOfFavCh: invalid pseudo channel"));
    }

    EPGE_DBG(("ENGAPIFavouritesGetUserIdOfFavCh ::: PseudoChannel = %d , UserId =  %d",
        pseudoChannel, userID));
    EPGE_EXIT_DBG(("ENGAPIFavouritesGetUserIdOfFavCh"));

    return userID;
}

/*Gets the list of users for the given favourite channel*/
STATUS ENGAPIFavouritesGetUserListCache(_in_ SERVICE_CHANNEL_NUM serviceChannelNum,
    _out_ USHORT *user_list, _out_ USHORT *user_list_size )
{
    STATUS status = OK ;
    BOOLEAN is_equal = FALSE ;
    static SERVICE_CHANNEL_NUM svc_num = ILLEGAL_CHANNEL_NUMBER;
    static BOOLEAN is_list_valid = FALSE;
    static USHORT user_list_cache[EPGE_NV_MAX_NUM_USERS] = {0};

    EPGE_ENTRY_DBG(("ENGAPIFavouritesGetUserListCache"));
    EPGE_DBG(("ENGAPIFavouritesGetUserListCache: serviceChannelNum: %u, user_list: %p, user_list_size: %p",
        serviceChannelNum, user_list, user_list_size));

    if (serviceChannelNum != ILLEGAL_CHANNEL_NUMBER && user_list != NULL)
    {
        if (is_list_valid == TRUE)
        {
            is_equal = (serviceChannelNum == svc_num );
        }

        if (is_equal == FALSE)
        {
            EPGE_DBG(("ENGAPIFavouritesGetUserListCache: is_equal == FALSE"));

            status = SDBM_API_GetFavUserList (SDBMAdapter_GetHandle(),
                        user_list_cache, user_list_size, serviceChannelNum);

            /*if list size is 0 then no need to cache the channel number*/
            if ((status == OK) && (*user_list_size > 0))
            {
                is_list_valid = TRUE;
                svc_num = serviceChannelNum;
            }
        }
        else
        {
            is_list_valid = FALSE;
            svc_num = ILLEGAL_CHANNEL_NUMBER;
        }
        EPGE_DBG(("ENGAPIFavouritesGetUserListCache: populating user list"));

        memcpy (user_list, user_list_cache, sizeof(user_list_cache) );
    }
    else
    {
        EPGE_DBG(("ENGAPIFavouritesGetUserListCache: invalid channel number or user list"));
    }

    EPGE_DBG(("ENGAPIFavouritesGetUserListCache: return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIFavouritesGetUserListCache"));

    return status;
}

/* Gets the favourite list which consists of psuedo channels and convert it into service list structure */
STATUS ENGAPIFavouritesGetServiceListCache(_in_ USHORT userID, _out_ DVB_SERVICE_LIST *srv_list, USHORT max_fav)
{
    STATUS status = ERROR;
    USHORT serv_index = 0;
    USHORT fav_ch_num = 0;
    USHORT fav_index = 0;
    FAV_SERVICE *fav_service_array = NULL;
    LOCATOR serv_loc = {0};


     EPGE_ENTRY_DBG(("ENGAPIFavouritesGetServiceListCache"));
     EPGE_DBG(("ENGAPIFavouritesGetServiceListCache: userID: %u, srv_list: %p, max_fav: %u",
        userID, srv_list, max_fav));

    fav_service_array = (FAV_SERVICE*)APIMalloc((size_t)(max_fav * sizeof (FAV_SERVICE)));

    if (fav_service_array != NULL && srv_list != NULL)
    {
        for (fav_index = 0; fav_index < max_fav; fav_index++)
        {
            fav_service_array[fav_index].chanNum = ILLEGAL_CHANNEL_NUMBER;
            fav_service_array[fav_index].userID  = (UBYTE)ILLEGAL_USER_ID;
        }
        status = ENGAPIFavouritesGetFavouriteServiceList(userID, fav_service_array, FAVOURITES_LIST) ; /* Auto  */
        EPGE_DBG(("ENGAPIFavouritesGetFavouriteServiceList() returned: status: %u", status));
    }
    else
    {
        EPGE_FATAL_DBG(("ENGAPIFavouritesGetServiceListCache: APIMalloc() failed or invalid service list"));
    }

    if (status == OK)
    {
        for (fav_index = 0; fav_index < max_fav; fav_index++)
        {
            fav_ch_num = fav_service_array[fav_index].chanNum;
            if (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)fav_ch_num))
            {
                /* Other Network Service */
                EPGE_DBG(("ENGAPIFavouritesGetServiceListCache: ch num: %u is ONS", fav_ch_num));
            }
            else
            {
                status = DVBSIM_GetServiceLocatorFromActualChannelNumber(fav_service_array[fav_index].chanNum, &serv_loc, FALSE);
                EPGE_DBG(("DVBSIM_GetServiceLocatorFromActualChannelNumber() returned: status: %u", status));

                if (status == OK)
                {
                    EPGE_DBG(("ENGAPIFavouritesGetServiceListCache: populating ser list, ch num: %u",
                        fav_ch_num));
                    srv_list->serv_ref_list[serv_index].serv_ref = serv_loc.loc.srv_ref;
                    srv_list->serv_ref_list[serv_index].index    = serv_index;
                    serv_index++;
                }
            }
        }
        srv_list->serv_ref_list_size = serv_index;
    }

    APIFree(fav_service_array);
    fav_service_array = NULL;

    EPGE_DBG(("ENGAPIFavouritesGetServiceListCache: return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIFavouritesGetServiceListCache"));

    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
STATUS ENGAPIFavouritesAddServiceToFavourite(_in_ LOCATOR *loc, _in_ ULONG fav_user_id_mask)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    USHORT count = 0;
    UBYTE user_id = 0;
    USHORT nv_channel_no = 0;
    USHORT filt_size_count = 0;
    USHORT list_size = 0;
    USHORT max_list_size = 0;
    USHORT fav_index = 0;
    USHORT fav_end_index = 0;

    USHORT fav_info_index = 0;
    SERVICE_CHANNEL_NUM pseudo_ch = ILLEGAL_CHANNEL_NUMBER;

    EPGE_ENTRY_DBG(("ENGAPIFavouritesAddServiceToFavourite "));
    EPGE_DBG(("ENGAPIFavouritesAddServiceToFavourite: loc: %p, fav_user_id_mask: %lu", loc, fav_user_id_mask));

    if (loc != NULL)
    {
        status = FAVOURITES_GetUserIDFromFavouriteUserIDMask(fav_user_id_mask, &user_id);
        EPGE_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask: Returned status: %u", status));

        status |= SERVICEQUERY_GetPseudoChannelNumberFromServLocator(loc, &pseudo_ch);
        EPGE_DBG(("SERVICEQUERY_GetPseudoChannelNumberFromServLocator: Returned status: %u", status));

        if ((ALL_USER_ID == user_id) && (TRUE == CLIENT_IsFavouriteLCNSupportEnabled()))
        {
            status = ERROR;
            EPGE_DBG(("ENGAPIFavouritesAddServiceToFavourite: ALL_USER_ID is not supported"));
        }

        if (status == OK)
        {
            GetFilterdFavouriteListSize(user_id, &list_size);
            EPGE_DBG(("GetFilterdFavouriteListSize: Returned: list_size: %u", list_size));

            if (user_id == ALL_USER_ID)
            {
                max_list_size = ENGAPIFavouritesMaxNumOfFavServices();
                EPGE_DBG(("ENGAPIFavouritesMaxNumOfFavServices : Returned with max_list_size: %u", max_list_size));
            }
            else
            {
                max_list_size = ENGAPIFavouritesUserMaxNumOfFavServices ();
                EPGE_DBG(("ENGAPIFavouritesUserMaxNumOfFavServices: Returned with max_list_size: %u", max_list_size));
            }

            status = GetUserInfromationIndexFromUserID(&f_stored_fav_info, user_id, &fav_info_index);

            if (status == OK)
            {
                if (f_stored_fav_info.user_fav_count[fav_info_index].fav_count < max_list_size)
                {
                    nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch)) ?
                      ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+BASE_ONS_FAV_INDEX : pseudo_ch;

                    if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
                    {
                        fav_index = (user_id * ENGAPIFavouritesUserMaxNumOfFavServices());
                        fav_end_index = ((user_id + 1) * ENGAPIFavouritesUserMaxNumOfFavServices());

                        EPGE_DBG(("ENGAPIFavouritesAddServiceToFavourite: Added in manual fav_index[%d] fav_end_index[%d]",
                            fav_index, fav_end_index));

                        while (fav_index < fav_end_index)
                        {
                            if (f_stored_fav_info.stored_favourite[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)
                            {
                                f_stored_fav_info.stored_favourite[fav_index].pseudo_ch = nv_channel_no;
                                f_stored_fav_info.stored_favourite[fav_index].user_id = user_id;
                                f_stored_fav_info.user_fav_count[fav_info_index].fav_count++;
                                EPGE_DBG(("ENGAPIFavouritesAddServiceToFavourite: Added index[%d]", fav_index));
                                break;
                            }
                            ++fav_index;
                        }
                    }
                    else
                    {
                        status = GetFreeSlotInList(user_id, &slot, &filt_size_count);
                        EPGE_DBG(("GetFreeSlotInList: Returned: status: %u, filt_size_count: %u", status, filt_size_count));

                        for (count = slot; count < EPGE_NV_MAX_FAV_SERVICES; count++)
                        {
                            if((user_id == f_stored_fav_info.stored_favourite[count].user_id) ||
                                ((user_id == ALL_USER_ID) && (f_stored_fav_info.stored_favourite[count].pseudo_ch !=ILLEGAL_CHANNEL_NUMBER)))
                            {
                                f_stored_fav_info.stored_favourite[slot].user_id     = f_stored_fav_info.stored_favourite[count].user_id;
                                f_stored_fav_info.stored_favourite[slot].pseudo_ch   = f_stored_fav_info.stored_favourite[count].pseudo_ch;
                                slot = count;
                                filt_size_count++;
                            }

                            if(filt_size_count == f_stored_fav_info.user_fav_count[fav_info_index].fav_count)
                            {
                                f_stored_fav_info.stored_favourite[slot].pseudo_ch   = nv_channel_no;
                                f_stored_fav_info.stored_favourite[slot].user_id     = user_id;
                                f_stored_fav_info.user_fav_count[fav_info_index].fav_count++;
                                break;
                            }
                        }
                    }
                    status = FAVOURITES_Commit();
                    EPGE_DBG(("ENGAPIFavouritesAddServiceToFavourite::FAVOURITES_Commit: Status = %d ", status));
                }
            }
            else
            {
                 status = ERROR;
                 EPGE_ERROR_DBG(("ENGAPIFavouritesRefreshFavouriteServiceList :: List size exceed the max list size"));
            }
        }
    }
    EPGE_EXIT_DBG(("ENGAPIFavouritesAddServiceToFavourite "));
    return status;
}

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
/****************Functions Internal To AppEngine ******************************/

/* Function to initialize unitialized global variables */
void FAVOURITES_InitGlobals()
{
    EPGE_ENTRY_DBG(("FAVOURITES_InitGlobals "));

#ifdef FEATURE_AMS
    memset(&f_ams_data, 0, sizeof(AMS_DATA_BUCKET));
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

    memset(f_filt_fav_list, 0, (EPGE_MAX_FILTERED_FAVOURITE_LIST* sizeof(FILTERED_FAVOURITE_LIST)));

    memset(&f_stored_fav_info, 0, sizeof(STORED_FAVOURITE_INFO));

    ResetFavouritesToDefault(f_stored_fav_info.stored_favourite);

#endif
    EPGE_EXIT_DBG(("FAVOURITES_InitGlobals "));
}

/* Set all the elements of fav channel array of NVRAM to ILLEGAL_CHANNEL_NUMBER */
void FAVOURITES_ResetFavouritesToDefault()
{
    EPGE_ENTRY_DBG(("FAVOURITES_ResetFavouritesToDefault"));

    SDBM_API_ResetDb (SDBMAdapter_GetHandle(), SDBM_FAVDB);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    ResetFavouritesToDefault(f_stored_fav_info.stored_favourite);
#endif

    EPGE_EXIT_DBG(("FAVOURITES_ResetFavouritesToDefault"));
}

/* Get the num of the favourite channels set by the user    */
STATUS FAVOURITES_GetNumOfFavCh(_in_ USHORT userID,_in_ USHORT filterType,
    _out_ USHORT* num_fav_ch)
{
    STATUS status = ERROR;
    EPG_SERVICE_LIST_TYPE list_type = EPG_SERVICE_LIST_TYPE_NONE;

    EPGE_DBG(("FAVOURITES_GetNumOfFavCh: input paramsL userID: %u, filterType: %u, "
        "num_fav_ch: %p", userID, filterType, num_fav_ch));

    if ( ((userID < EPGE_NV_MAX_NUM_USERS) || (userID == ALL_USER_ID)) && num_fav_ch != NULL)
    {
        if (FAVOURITES_LIST == filterType)
        {
            list_type = EPG_SERVICE_LIST_TYPE_AUTO;
        }
        if (FAVOURITES_LIST_UNIQUE == filterType)
        {
            list_type = EPG_SERVICE_LIST_TYPE_UNIQUE;
        }
        if (FAVOURITES_ALL == filterType)
        {
            list_type = EPG_SERVICE_LIST_TYPE_MANUAL;
        }

        status = SDBM_API_GetNumOfFavServicesByUser (SDBMAdapter_GetHandle(), num_fav_ch,
            userID, filterType);
    }
    else
    {
        EPGE_DBG(("FAVOURITES_GetNumOfFavCh: invalid user id"));
    }

    EPGE_DBG(("FAVOURITES_GetNumOfFavCh ::: Num_fav_channel = %d, return status %d", *num_fav_ch, status));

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

STATUS FAVOURITES_GetFilteredFavouriteServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count,_out_ FILTERED_FAVOURITE_LIST **fav_serv_list)
{
    STATUS status = ERROR;
    UBYTE fav_list_index = INVALID_FILTER_LIST_INDEX;

    EPGE_ENTRY_DBG(("FAVOURITES_GetFilteredFavouriteServiceList "));

    if ((srv_filter != NULL) && (fav_serv_list != NULL))
    {
        status = GetNewFilteredFavouriteServiceList(&fav_list_index);
        if ((status == OK) && (fav_list_index != INVALID_FILTER_LIST_INDEX))
        {
            status = PopulateFilteredFavouriteServiceList(fav_list_index, srv_filter, filter_count);
            if (status == OK)
            {
                *fav_serv_list = &f_filt_fav_list[fav_list_index];
                EPGE_DBG(("FAVOURITES_GetFilteredFavouriteServiceList::New list created: Status = %d ", status));
            }
        }
    }

    EPGE_EXIT_DBG(("FAVOURITES_GetFilteredFavouriteServiceList "));
    return status;
}

/*This function returns the freely avaliable favourite filter list which is used for filtered sort list */
STATUS FAVOURITES_GetNewFilteredFavouriteServiceList(_out_ FILTERED_FAVOURITE_LIST **fav_serv_list)
{
    STATUS status = ERROR;
    UBYTE fav_list_index = INVALID_FILTER_LIST_INDEX;

    EPGE_ENTRY_DBG(("FAVOURITES_GetNewFilteredFavouriteServiceList"));

    if (fav_serv_list != NULL)
    {
        status = GetNewFilteredFavouriteServiceList(&fav_list_index);
        if (status == OK)
        {
            memset(&f_filt_fav_list[fav_list_index], 0, sizeof(FILTERED_FAVOURITE_LIST));
            *fav_serv_list = &f_filt_fav_list[fav_list_index];
        }
    }

    EPGE_DBG(("FAVOURITES_GetNewFilteredFavouriteServiceList::Favourite list index = [%d] Return Status = %d ",
        fav_list_index, status));
    EPGE_EXIT_DBG(("FAVOURITES_GetNewFilteredFavouriteServiceList"));
    return status;
}

STATUS FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(_in_ USHORT service_index,
    _out_ SERVICE_CHANNEL_NUM *channel_num, _out_ UBYTE *user_id)
{
    STATUS status = ERROR;
    USHORT nv_fav_ch_num = 0;

    EPGE_ENTRY_DBG(("FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex "));

    if (channel_num != NULL)
    {
        nv_fav_ch_num = f_stored_fav_info.stored_favourite[service_index].pseudo_ch;
        if (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER)
        {
            *channel_num = (nv_fav_ch_num < BASE_ONS_FAV_INDEX)? nv_fav_ch_num :
                ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num -BASE_ONS_FAV_INDEX);
            EPGE_DBG(("FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex:: channel_num = %d",*channel_num));
            status = OK;
        }
    }

    if (user_id != NULL)
    {
        *user_id = f_stored_fav_info.stored_favourite[service_index].user_id;
        EPGE_DBG(("FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex:: user_id = %d", *user_id));
        status = OK;
    }

    EPGE_EXIT_DBG(("FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex "));
    return status;
}

STATUS FAVOURITES_GetFTAServiceSlotIndexFromFavouriteIndex(_in_ USHORT service_index, _out_ USHORT* slot_num)
{
    STATUS status = ERROR;
    USHORT nv_fav_ch_num = 0;

    EPGE_ENTRY_DBG(("FAVOURITES_GetFTAServiceSlotFromFavouriteIndex"));

    if (slot_num != NULL)
    {
        nv_fav_ch_num  = f_stored_fav_info.stored_favourite[service_index].pseudo_ch;
        if (nv_fav_ch_num >= BASE_ONS_FAV_INDEX)
        {
           *slot_num = nv_fav_ch_num - BASE_ONS_FAV_INDEX;
            status = OK;
        }
        else
        {
           *slot_num = INVALID_ONS_SERVICE_INDEX;
        }
        EPGE_DBG(("FAVOURITES_GetFTAServiceSlotFromFavouriteIndex:: status =[%d],*slot_num=[%d]",
            status,*slot_num));
    }

    EPGE_EXIT_DBG(("FAVOURITES_GetFTAServiceSlotFromFavouriteIndex"));

    return status;
}

STATUS FAVOURITES_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ SERVICE_CHANNEL_NUM channel_number)
{
    STATUS status = ERROR;
    BOOLEAN found = FALSE;
    USHORT fav_index = 0;
    USHORT fav_info_index = 0;
    USHORT max_list_size = 0;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG(("FAVOURITES_AddServiceAtIndex "));

    if ((loc != NULL) && (fav_serv_list != NULL))
    {
        if (fav_serv_list->in_use == TRUE)
        {
            if (GetUserInfromationIndexFromUserID(&f_stored_fav_info,
                fav_serv_list->user_id, &fav_info_index) == OK)
            {
                if (fav_serv_list->user_id == ALL_USER_ID)
                {
                    max_list_size = ENGAPIFavouritesMaxNumOfFavServices ();
                }
                else
                {
                    max_list_size = ENGAPIFavouritesUserMaxNumOfFavServices();
                }

                if (f_stored_fav_info.user_fav_count[fav_info_index].fav_count < max_list_size)
                {
                    CheckIfChannelPresentInFavouriteList(channel_number, &found, &fav_index, fav_serv_list);
                    if (found == FALSE)
                    {
                        switch (fav_serv_list->list_type)
                        {
                        case EPG_SERVICE_LIST_TYPE_MANUAL:
                            status = AddServiceToManualFavouriteList(channel_number,service_index,fav_serv_list,
                                &f_stored_fav_info.user_fav_count[fav_info_index].fav_count);
                            EPGE_DBG(("FAVOURITES_AddServiceAtIndex::AddServiceToanualFavouriteList: status = %d", status));
                            break;

                        case EPG_SERVICE_LIST_TYPE_AUTO:
                            status = AddServiceToAutoFavouriteList(channel_number,service_index,fav_serv_list,
                                &f_stored_fav_info.user_fav_count[fav_info_index].fav_count);
                            EPGE_DBG(("FAVOURITES_AddServiceAtIndex::AddServiceToAutoFavouriteList: status = %d", status));
                            break;
                        default:
                            EPGE_ERROR_DBG(("FAVOURITES_AddServiceAtIndex: Invalid list type"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("FAVOURITES_AddServiceAtIndex :: channel already exist as favourite"));
                    }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    if(EMS_RunLevelState_IsRunning())
                    {
                        ems_msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
                        ems_msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_FAVOURITE;
                        ems_msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_ADDED;
                        ems_msg.info.ch_monitor_info.channel_number = channel_number;
                        EMS_MONITOR_SendMessage(&ems_msg);
                    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
                }
                else
                {
                    EPGE_ERROR_DBG(("FAVOURITES_AddServiceAtIndex ::Service cant add as favourite, list size reached to max list size"));
                }
            }
        }
    }

#ifdef FEATURE_AMS
    if (status == OK)
    {
        FAVOURITES_LogServiceModified(
            AMS_DATA_TYPE_CHANNEL_LIST_CHANGE, channel_number,
            fav_serv_list->user_id, AMS_ACTION_ID_ADDED);
        EPGE_DBG(("FAVOURITES_AddServiceAtIndex: Log for adding a fav"));
    }
#endif

    EPGE_DBG(("FAVOURITES_AddServiceAtIndex:: status = %d", status));
    EPGE_EXIT_DBG(("FAVOURITES_AddServiceAtIndex "));
    return status;
}

STATUS FAVOURITES_SetServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ SERVICE_CHANNEL_NUM channel_number,
    _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    BOOLEAN found = FALSE;
    USHORT fav_index = 0;
    USHORT fav_info_index = 0;

    EPGE_ENTRY_DBG(("FAVOURITES_SetServiceAtIndex "));

    if ((loc != NULL) && (fav_serv_list != NULL))
    {
        if (fav_serv_list->in_use == TRUE)
        {
            if (GetUserInfromationIndexFromUserID(&f_stored_fav_info,
                fav_serv_list->user_id, &fav_info_index) == OK)
            {
                CheckIfChannelPresentInFavouriteList(channel_number,&found,&fav_index,fav_serv_list);

                if (found == FALSE)
                {
                    switch (fav_serv_list->list_type)
                    {
                    case EPG_SERVICE_LIST_TYPE_MANUAL:
                        status = SetServiceToManualFavouriteList(channel_number, service_index, fav_serv_list,
                            &f_stored_fav_info.user_fav_count[fav_info_index].fav_count, serv_info);
                        break;

                    case EPG_SERVICE_LIST_TYPE_AUTO:
                        /* Set at index is supported only in manual list */
                        break;

                    default:
                        EPGE_ERROR_DBG(("FAVOURITES_SetServiceAtIndex: Invalid list type"));
                        break;
                    }
                }
                else
                {
                    EPGE_DBG(("FAVOURITES_SetServiceAtIndex: This service already present in the list"));
                }
            }
        }
    }

    EPGE_DBG(("FAVOURITES_SetServiceAtIndex: status[%d] replaced_with_ch[%d]",
        status, serv_info->actual_channel_num));

    EPGE_EXIT_DBG(("FAVOURITES_SetServiceAtIndex"));
    return status;
}

STATUS FAVOURITES_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info,
    _in_ USHORT service_index, _in_ FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    UBYTE user_id = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    EPGE_ENTRY_DBG(("FAVOURITES_RemoveServiceAtIndex "));

    if ((serv_info != NULL) && (fav_serv_list != NULL))
    {
        if (fav_serv_list->in_use == TRUE)
        {
            if (service_index < fav_serv_list->list_size)
            {
                slot = SERVICE_INDEX(fav_serv_list->mark_cache_index[service_index]);
                FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(slot,
                    &channel_num, &user_id);
                status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
                    channel_num, serv_info, FALSE);

                /*This condition check handles the case where service is available in Bloked
                service list but it's not available in the Broadcaster list (BAT/NIT).*/
                if (status != OK)
                {
                    status = SERVICEQUERY_GetEPGServiceInfoForInvalidService(
                        channel_num, serv_info);
                }

                if(fav_serv_list->user_id == ALL_USER_ID)
                {
                    status = RemoveServicesInAutoListForAllUserID(slot);
                }
                else
                {
                    status = RemoveServicesInAutoListForSpecificUserID(slot);
                }

                RefreshFilteredFavouriteList(fav_serv_list->list_index);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                if(EMS_RunLevelState_IsRunning())
                {
                    ems_msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
                    ems_msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_FAVOURITE;
                    ems_msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_REMOVED;
                    ems_msg.info.ch_monitor_info.channel_number = channel_num;
                    EMS_MONITOR_SendMessage(&ems_msg);
                }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
            }
        }
    }

    EPGE_EXIT_DBG(("FAVOURITES_RemoveServiceAtIndex "));
    return status;
}

STATUS FAVOURITES_RemoveServices(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services)
{
    STATUS  status      = ERROR;
    UBYTE   list_type   = 0;

    EPGE_ENTRY_DBG(("FAVOURITES_RemoveServices "));

    if ((fav_serv_list != NULL) && (fav_serv_list->in_use == TRUE)
        && (num_removed_services != NULL))
    {
        list_type   = fav_serv_list->list_type;

        EPGE_DBG(("FAVOURITES_RemoveServices: list_type[%d] remove_type[%d]",
            list_type, remove_type));

        switch (list_type)
        {
            case EPG_SERVICE_LIST_TYPE_AUTO:
            {
                status = RemoveServicesInAutoList(fav_serv_list, remove_type,
                    num_removed_services);

                /* At end of remove all, refresh the fav list, so that all the
                   cache index and list properties are updated correctly
                   Refresh it even though the staus is error or all the services
                   are removed, it will update all the properties */
                RefreshFilteredFavouriteList(fav_serv_list->list_index);

                if (remove_type == REMOVE_ALL_SERVICES)
                {
                    ReleaseFilteredFavouriteList(fav_serv_list->list_index);
                }
            }
                break;

            case EPG_SERVICE_LIST_TYPE_MANUAL:
            {
                status = RemoveServicesInManualList(fav_serv_list, remove_type,
                    num_removed_services);
            }
                break;

            default:
                EPGE_ERROR_DBG(("FAVOURITES_RemoveServices:: List type is not supported"));
                break;
        }
    }

#ifdef FEATURE_AMS
    if (status == OK)
    {
        FAVOURITES_LogServiceModified(
            AMS_DATA_TYPE_CHANNEL_LIST, 0,
            fav_serv_list->user_id, AMS_ACTION_ID_CHANGED);
        EPGE_DBG(("FAVOURITES_RemoveServices: Log for Removing all fav"));
    }
#endif

    EPGE_EXIT_DBG(("FAVOURITES_RemoveServices "));
    return status;
}

STATUS FAVOURITES_MoveService(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ USHORT from_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_MoveService"));

    if((fav_serv_list != NULL) && (fav_serv_list->in_use == TRUE))
    {
        status = MoveService(
            SERVICE_INDEX(fav_serv_list->mark_cache_index[from_index]),
            SERVICE_INDEX(fav_serv_list->mark_cache_index[ to_index]),
            fav_serv_list->user_id);

        RefreshFilteredFavouriteList(fav_serv_list->list_index);
    }

    EPGE_EXIT_DBG(("FAVOURITES_MoveService status= %d",status));

    return status;
}

/* Function to remove the holes from the service list */
STATUS FAVOURITES_DeFragmentServiceList(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_DeFragmentServiceList"));

    if ((fav_serv_list != NULL) && (fav_serv_list->in_use == TRUE) && (fav_serv_list->list_type == EPG_SERVICE_LIST_TYPE_MANUAL))
    {
        Defragment(fav_serv_list->user_id);
        status = OK;
    }

    EPGE_DBG((" FAVOURITES_DeFragmentServiceList: status = %d",status));
    EPGE_EXIT_DBG((" FAVOURITES_DeFragmentServiceList"));
    return status;
}

STATUS FAVOURITES_SwapService(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_SwapService"));

    if((fav_serv_list != NULL) && (fav_serv_list->in_use == TRUE))
    {
        status = SwapServices(
            SERVICE_INDEX(fav_serv_list->mark_cache_index[index1]),
            SERVICE_INDEX(fav_serv_list->mark_cache_index[index2]));
    }

    EPGE_EXIT_DBG(("FAVOURITES_SwapService status= %d",status));
    return status;
}

SHORT FAVOURITES_GetFirstFreeSlot(_in_ FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    SHORT slot = -1;
    SHORT list_index = -1;
    USHORT list_size = 0;

    EPGE_ENTRY_DBG(("FAVOURITES_GetFirstFreeSlot"));

    if (NULL != fav_serv_list)
    {
        list_size = fav_serv_list->list_size;

        for (list_index = 0; list_index < list_size; ++list_index)
        {
            slot = SERVICE_INDEX(fav_serv_list->mark_cache_index[list_index]);
            if (f_stored_fav_info.stored_favourite[slot].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)
            {
                break;
            }
        }

        if (list_index == list_size)
            list_index = -1;
    }

    EPGE_DBG(("FAVOURITES_GetFirstFreeSlot: list index[%d] slot %d",list_index, slot));

    EPGE_EXIT_DBG(("FAVOURITES_GetFirstFreeSlot"));
    return list_index;
}

STATUS FAVOURITES_Rollback(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_Rollback "));

    status = PopulateFavouriteCache(&f_stored_fav_info);
    EPGE_DBG(("FAVOURITES_Rollback:: PopulateFavouriteCache: status = %d", status));

#ifdef FEATURE_AMS
    memset(&f_ams_data, 0, sizeof(AMS_DATA_BUCKET));
#endif /* FEATURE_AMS */

    EPGE_EXIT_DBG(("FAVOURITES_Rollback "));
    return status;
}

STATUS FAVOURITES_Commit(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_AMS
    STATUS  ams_status  = ERROR;
#endif

    EPGE_ENTRY_DBG(("FAVOURITES_Commit "));

    status = SDBM_API_CommitList (SDBMAdapter_GetHandle(),
        (void *) f_stored_fav_info.stored_favourite, SDBM_FAVDB );

    EPGE_DBG(("FAVOURITES_Commit:: SDBM_API_CommitList: status = %d", status));

    if (status == OK)
    {
        SERVICEQUERY_CreateSortedServiceDatebase(SORT_ACTION_FAV_UPDATE);
    }

#ifdef FEATURE_AMS
    if ((status == OK) && (f_ams_data.ams_log_info.data_type != AMS_DATA_TYPE_NONE))
    {
        ams_status = AMSDATA_MakePayloadAndLog(&f_ams_data);
        EPGE_DBG(("FAVOURITES_Commit: Log changed favourite list, status[%d]",
            ams_status));
        memset(&f_ams_data, 0, sizeof(AMS_DATA_BUCKET));
    }
#endif /* FEATURE_AMS */

    EPGE_EXIT_DBG(("FAVOURITES_Commit "));
    return status;
}

STATUS FAVOURITES_Init(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_Init "));

    status = PopulateFavouriteCache(&f_stored_fav_info);

    EPGE_DBG(("FAVOURITES_Init:: PopulateFavouriteCache: status = %d", status));
    EPGE_EXIT_DBG(("FAVOURITES_Init "));

    return status;
}

STATUS FAVOURITES_GetActualChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
    _out_ SERVICE_CHANNEL_NUM *actual_chan_num, _in_ BOOLEAN find_nearest_serv, _out_ BOOLEAN *ch_found)
{
    STATUS status = ERROR;
    USHORT fav_chan_num = 0;
    USHORT slot = 0;

    EPGE_DBG(("FAVOURITES_GetActualChannelNumber: chan_num = %u, find_nearest_serv = %u", chan_num, find_nearest_serv));
    status = CLIENT_GetStartFavouriteChannelNumber(&fav_chan_num);
    if ((ERROR != status) && (find_nearest_serv == FALSE))
    {
        slot = (chan_num - fav_chan_num);
        if (f_stored_fav_info.stored_favourite[slot].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
        {
            *actual_chan_num = f_stored_fav_info.stored_favourite[slot].pseudo_ch;
            *actual_chan_num = (*actual_chan_num < BASE_ONS_FAV_INDEX)? *actual_chan_num:
                ONSIM_GetPseudoChannelNumberAtSlotIndex(*actual_chan_num - BASE_ONS_FAV_INDEX);
        }
        else
        {
            status = ERROR;
        }
    }

    EPGE_DBG(("FAVOURITES_GetActualChannelNumber: slot[%d] actual_channel_num[%d]",
        slot,*actual_chan_num));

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
            if(CLIENT_IsFavPseudoNumberRangeDifferent () == TRUE)
            {
               if ((chan_num >= fav_chan_num)
                   && (chan_num <= (ENGAPIFavouritesMaxNumOfFavServices())))
               {
                   is_fav_chan_num = TRUE;
               }
            }
            else
            {
               if ((chan_num >= fav_chan_num)
                   && (chan_num < (fav_chan_num + ENGAPIFavouritesMaxNumOfFavServices())))
               {
                   is_fav_chan_num = TRUE;
               }
            }
        }
    }

    EPGE_DBG(("FAVOURITES_IsChannelNumberBelongsToFavourite: is_fav_chan_num[%d]",
        is_fav_chan_num));

    return is_fav_chan_num;
}

BOOLEAN FAVOURITES_IsFavLCN(_in_ SERVICE_CHANNEL_NUM chan_num, _in_ UBYTE user_id, _out_ USHORT *slot_index)
{
    BOOLEAN is_fav_chan_num = FALSE;
    USHORT fav_chan_num = 0;
    USHORT max_fav_service = 0;

    if(user_id == ALL_USER_ID)
    {
        *slot_index = chan_num;
        max_fav_service = ENGAPIFavouritesMaxNumOfFavServices();
    }
    else
    {
        if(CLIENT_IsFavPseudoNumberRangeDifferent () == TRUE)
        {
           *slot_index = chan_num;
        }
        else
        {
           *slot_index = chan_num + (user_id * ENGAPIFavouritesUserMaxNumOfFavServices());
        }
        max_fav_service = ENGAPIFavouritesUserMaxNumOfFavServices();
    }

    if (TRUE == CLIENT_IsFavouriteLCNSupportEnabled())
    {
        if (CLIENT_GetStartFavouriteChannelNumber(&fav_chan_num) == OK)
        {
            if(CLIENT_IsFavPseudoNumberRangeDifferent () == TRUE)
            {
               if ((chan_num >= fav_chan_num)
                   && (chan_num <= (ENGAPIFavouritesMaxNumOfFavServices())))
               {
                   is_fav_chan_num = TRUE;
               }
            }
            else
            {
               if ((chan_num >= fav_chan_num)
                  && (chan_num < (fav_chan_num + max_fav_service)))
               {
                  is_fav_chan_num = TRUE;
               }
            }
        }
    }

    EPGE_DBG(("FAVOURITES_IsFavLCN: is_fav_chan_num[%d] chan_num %d, user_id %d slot_index %d",
        is_fav_chan_num, chan_num, user_id, slot_index));

    return is_fav_chan_num;
}

void FAVOURITES_GetNumberOfFavourites(_out_ FAVOURITE_SLOTS *fav_slots)
{
    USHORT count = 0;
    USHORT slot = 0;

    for (count = 0; count < EPGE_NV_MAX_FAV_SERVICES; count++)
    {
        if (f_stored_fav_info.stored_favourite[count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
        {
            fav_slots->slots[slot] = count;
            ++slot;
            fav_slots->no_of_favourite += 1;
        }
    }
    EPGE_DBG(("FAVOURITES_GetNumberOfFavourites: fav_slots->no_of_favourite[%d]",
        fav_slots->no_of_favourite));
}


STATUS FAVOURITES_GetServiceLocatorAtIndex(_in_ USHORT list_index, _out_ LOCATOR *serv_loc)
{
    STATUS status = ERROR;
    USHORT nv_fav_ch_num = 0;
    USHORT channel_num = 0;

    EPGE_ENTRY_DBG(("FAVOURITES_GetServiceLocatorAtIndex"));
    nv_fav_ch_num = f_stored_fav_info.stored_favourite[list_index].pseudo_ch;

    channel_num = (nv_fav_ch_num < BASE_ONS_FAV_INDEX)? nv_fav_ch_num :
        ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num -BASE_ONS_FAV_INDEX);
    status = DVBSIM_GetServiceLocatorFromActualChannelNumber(channel_num, serv_loc, FALSE);

    EPGE_EXIT_DBG(("FAVOURITES_GetServiceLocatorAtIndex"));
    return status;
}

BOOLEAN  FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count, _in_  USHORT  fav_index, _out_ USHORT *nv_fav_ch_num)
{
    STATUS status = ERROR;
    UBYTE user_id = 0;
    BOOLEAN add = FALSE;
    ULONG network_type = NETWORK_TYPE_MASK_UNKNOWN;
    EPG_SERVICE_LIST_FILTER bat_filter = {0};
    EPG_SERVICE_LIST_FILTER ons_filter = {0};
    NVRAM_FAVORITE_CHANNEL *fav_ch = NULL;

    EPGE_ENTRY_DBG(("FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList"));

    status = FAVOURITES_GetUserIDFromFavouriteUserIDMask(srv_filter[0].fav_user_id_mask, &user_id);
    status |= SERVICEQUERY_GetEPGServiceListFilterDetails(srv_filter, filter_count,
        &network_type, &bat_filter, &ons_filter);

    EPGE_DBG(("PopulateFilteredFavouriteServiceList: List Type:%lu, List Sub Type:%lu",
        srv_filter[0].list_type, srv_filter[0].list_sub_type));

    if (OK == status)
    {
        EPGE_DBG(("PopulateFilteredFavouriteServiceList: List Type: AUTO"));

        fav_ch = &f_stored_fav_info.stored_favourite[fav_index];
        *nv_fav_ch_num = fav_ch->pseudo_ch;
        EPGE_DBG(("PopulateFilteredFavouriteServiceList: fav_ch_num[%d] user_id[%d]",
            *nv_fav_ch_num, fav_ch->user_id));

        if ((*nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER)
            && ((user_id == ALL_USER_ID)
            || (fav_ch->user_id == user_id)))
        {
            if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL) ||
            (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID &&
            IsFavouriteServiceAvailable(*nv_fav_ch_num) == TRUE) || 
                    ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID) 
                    && IsFavouriteServiceAvailable(*nv_fav_ch_num) == FALSE))
            {
                status = IsServiceNeedToAddInFilteredFavouriteList(*nv_fav_ch_num,
                    network_type, &bat_filter , &ons_filter, &add);
                if ((status == SQ_ERROR_SERVICE_NOT_FOUND)
                    && ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL) ||
                    (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)))
                {
                    add = TRUE;
                    status = OK;
                }
            }
        }
    }

    EPGE_EXIT_DBG(("FAVOURITES_IsServiceNeedToAddInFilteredFavouriteList"));
    return add;
}

STATUS FAVOURITES_FindNearestChannelNumber(_in_ SERVICE_CHANNEL_NUM chan_num,
                _out_ SERVICE_CHANNEL_NUM *fav_chan_num, _out_ BOOLEAN *ch_found)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("FAVOURITES_FindNearestChannelNumber"));

    EPGE_DBG(("FAVOURITES_FindNearestChannelNumber: chan_num = %u",chan_num));

    if ((fav_chan_num != NULL) && (ch_found != NULL))
    {
        status = FAVOURITES_GetActualChannelNumber(chan_num, fav_chan_num, TRUE, ch_found);
        EPGE_DBG(("FAVOURITES_FindNearestChannelNumber: fav_chan_num = %u",*fav_chan_num));
    }

    EPGE_EXIT_DBG(("FAVOURITES_FindNearestChannelNumber"));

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

    SDBM_API_GetBatFavouriteEntries (fav_list, size, user_id);

    EPGE_DBG(("FAVOURITE_GetBATFavouriteList: size[%d]", *size));
}

STATUS FAVOURITES_RemoveUser (_in_ USHORT user_id)
{
    return SDBM_API_RemoveFavouriteUser (SDBMAdapter_GetHandle(), user_id);
}

#ifdef FEATURE_FFS
STATUS FAVOURITES_MapperRetainOldServiceList(void)
{
    return SDBM_API_MapperRetainOldFavList (SDBMAdapter_GetHandle());
}
#endif /* FEATURE_FFS */

/****************Internal Static Functions ******************************/
static BOOLEAN IsFavouriteServiceAvailable(USHORT pcn)
{
    BOOLEAN available;

    if (pcn >= BASE_ONS_FAV_INDEX)
        available = ONSIM_IsServiceAvailable(pcn - BASE_ONS_FAV_INDEX);
    else
        available = DVBSIM_IsServiceAvailable(pcn);

    return available;
}

static void ResetFavouritesToDefault(_in_ NVRAM_FAVORITE_CHANNEL *favourite_list)
{
    USHORT fav_index = 0;
    USHORT max_fav = 0;

    EPGE_DBG(("ResetFavouritesToDefault"));

    if (favourite_list != NULL)
    {
        max_fav = ENGAPIFavouritesMaxNumOfFavServices();
        for(fav_index = 0; fav_index < max_fav; fav_index++)
        {
            favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            favourite_list[fav_index].user_id   = (UBYTE)ILLEGAL_USER_ID;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ResetFavouritesToDefault(): Invalid list"));
    }
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

static void SortFilteredFavouriteServiceList(_in_ UBYTE fav_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter)
{
    USHORT counter = 0;
    USHORT loop = 0;
    USHORT fav_index = 0;
    USHORT check_index = 0;
    USHORT nv_fav_ch_num_cmp = 0;
    USHORT nv_fav_ch_num  = 0;

    EPGE_DBG(("SortFilteredFavouriteServiceList: fav_list_index: %u, srv_filter: %p",
        fav_list_index, srv_filter));

    if ((srv_filter[0].filter_mask & DVB_SERVICE_FILTER_SORT_LIST_TYPE)
        && (f_filt_fav_list[fav_list_index].list_size <= EPGE_NV_MAX_FAV_SERVICES))
    {
        /* Sort the list based on the options provided like by PCN, Name etc. */
        switch (srv_filter[0].list_sort_type)
        {
        case EPG_SERVICE_LIST_SORT_TYPE_PCN:
            EPGE_DBG(("SortFilteredFavouriteServiceList: Sort Type: PCN"));
            /* Traverse through the complete number of services. */
            for (counter = 0; counter < f_filt_fav_list[fav_list_index].list_size; counter++)
            {
                fav_index = SERVICE_INDEX(f_filt_fav_list[fav_list_index].mark_cache_index[counter]);

                /* Check whether the service is broadcast service or the ONS. */
                nv_fav_ch_num = f_stored_fav_info.stored_favourite[fav_index].pseudo_ch;
                fav_index = SERVICE_INDEX(f_filt_fav_list[fav_list_index].mark_cache_index[counter]);
                nv_fav_ch_num = (nv_fav_ch_num < BASE_ONS_FAV_INDEX) ? nv_fav_ch_num :
                     ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num - BASE_ONS_FAV_INDEX);

                for (loop = (counter + 1); loop < f_filt_fav_list[fav_list_index].list_size; loop++)
                {
                    check_index = SERVICE_INDEX(f_filt_fav_list[fav_list_index].mark_cache_index[loop]);

                    /* Check whether the service is broadcast service or the ONS. */
                    nv_fav_ch_num_cmp = f_stored_fav_info.stored_favourite[check_index].pseudo_ch;
                    nv_fav_ch_num_cmp = (nv_fav_ch_num_cmp < BASE_ONS_FAV_INDEX) ? nv_fav_ch_num_cmp :
                        ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num_cmp - BASE_ONS_FAV_INDEX);

                    if (nv_fav_ch_num > nv_fav_ch_num_cmp )
                    {
                        /* Swap the indexes stored in the favourite list. */
                        f_filt_fav_list[fav_list_index].mark_cache_index[counter] = check_index;
                        f_filt_fav_list[fav_list_index].mark_cache_index[loop] = fav_index;
                        fav_index = check_index;
                        nv_fav_ch_num = nv_fav_ch_num_cmp;
                    }
                }
            }
            break;

        default:
            EPGE_ERROR_DBG(("SortFilteredFavouriteServiceList: Sort Type: Unknown"));
            break;
        }
    }

    return;
}

static STATUS PopulateFilteredFavouriteServiceList(_in_ UBYTE fav_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count)
{
    STATUS status = ERROR;
    UBYTE user_id = 0;
    USHORT fav_index = 0;
    USHORT nv_fav_ch_num = 0;
    USHORT count = 0;
    USHORT channel_index = 0;
    USHORT num_valid_service = 0;
    BOOLEAN add = FALSE;
    USHORT fav_end_index = 0;
    ULONG network_type = NETWORK_TYPE_MASK_UNKNOWN;
    EPG_SERVICE_LIST_FILTER bat_filter = {0};
    EPG_SERVICE_LIST_FILTER ons_filter = {0};
    NVRAM_FAVORITE_CHANNEL *favourite_ch_ptr = NULL;
    NVRAM_FAVORITE_CHANNEL *fav_ch = NULL;

    EPGE_DBG(("PopulateFilteredFavouriteServiceList: fav_list_index: %u, srv_filter: %p",
        fav_list_index, srv_filter));

    memset(&f_filt_fav_list[fav_list_index], 0, sizeof(FILTERED_FAVOURITE_LIST));

    status = FAVOURITES_GetUserIDFromFavouriteUserIDMask(srv_filter[0].fav_user_id_mask, &user_id);
    EPGE_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask: Returned: status: %u", status));
    status |= SERVICEQUERY_GetEPGServiceListFilterDetails(srv_filter, filter_count,
        &network_type, &bat_filter, &ons_filter);

    if (status != OK)
        goto Exit;

    EPGE_DBG(("PopulateFilteredFavouriteServiceList: List Type:%lu, List Sub Type:%lu",
        srv_filter[0].list_type, srv_filter[0].list_sub_type));
    switch (srv_filter[0].list_type)
    {
    case EPG_SERVICE_LIST_TYPE_AUTO:
        EPGE_DBG(("PopulateFilteredFavouriteServiceList: List Type: AUTO"));
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            fav_ch = &f_stored_fav_info.stored_favourite[fav_index];
            nv_fav_ch_num = fav_ch->pseudo_ch;
            EPGE_DBG(("PopulateFilteredFavouriteServiceList: fav_ch_num[%d] user_id[%d]",
                nv_fav_ch_num, fav_ch->user_id));

            if ((nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER)
                && ((user_id == ALL_USER_ID)
                || (fav_ch->user_id == user_id)))
            {
                if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL)
                    || (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID
                    && IsFavouriteServiceAvailable(nv_fav_ch_num) == TRUE) || 
                    ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID) 
                    && IsFavouriteServiceAvailable(nv_fav_ch_num) == FALSE))
                {
                    status = IsServiceNeedToAddInFilteredFavouriteList(nv_fav_ch_num,
                        network_type, &bat_filter , &ons_filter, &add);
                    if ((status == SQ_ERROR_SERVICE_NOT_FOUND)
                        && ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL) ||
                        (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)))
                    {
                        add = TRUE;
                        status = OK;
                    }
                    if (add == TRUE)
                    {
                        f_filt_fav_list[fav_list_index].mark_cache_index[count++] = fav_index;
                    }
                }
            }
        }
        num_valid_service = count;
        status = OK;
        break;

    case EPG_SERVICE_LIST_TYPE_UNIQUE:
        EPGE_DBG(("PopulateFilteredFavouriteServiceList: List Type: UNIQUE"));
        favourite_ch_ptr = (NVRAM_FAVORITE_CHANNEL  *)f_stored_fav_info.stored_favourite;
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            fav_ch = &f_stored_fav_info.stored_favourite[fav_index];
            nv_fav_ch_num = fav_ch->pseudo_ch;
            if (((user_id == ALL_USER_ID) || (user_id == fav_ch->user_id)) &&
                (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER))
            {
                for (channel_index = 0; channel_index < fav_index; channel_index++)
                {
                    if (favourite_ch_ptr[channel_index].pseudo_ch == nv_fav_ch_num)
                        break;
                }

                if ((fav_index == channel_index)
                    && ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL)
                    || (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID
                    && IsFavouriteServiceAvailable(nv_fav_ch_num) == TRUE)|| 
                    ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID) 
                    && IsFavouriteServiceAvailable(nv_fav_ch_num) == FALSE)))
                {
                    /*No need to handle the status of below API here, as status tells whether
                    service is valid service or not which is not required it to handle it here.*/
                    status = IsServiceNeedToAddInFilteredFavouriteList(nv_fav_ch_num,
                        network_type, &bat_filter, &ons_filter, &add);
                    if ((status == SQ_ERROR_SERVICE_NOT_FOUND) &&
                        ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)))
                    {
                        add = TRUE;
                        status = OK;
                    }
                     if (add == TRUE)
                    {
                        f_filt_fav_list[fav_list_index].mark_cache_index[count++] = fav_index;
                    }
                }
            }
        }
        status = OK;
        num_valid_service = count;
        break;

    case EPG_SERVICE_LIST_TYPE_MANUAL:
        EPGE_DBG(("PopulateFilteredFavouriteServiceList: List Type: MANUAL"));
        fav_index = (user_id * ENGAPIFavouritesUserMaxNumOfFavServices());
        fav_end_index = ((user_id + 1)  * ENGAPIFavouritesUserMaxNumOfFavServices());
        EPGE_DBG(("PopulateFilteredFavouriteServiceList: user_id[%d] start_index[%d] end_index[%d]",
            user_id, fav_index, fav_end_index));

        while((fav_index < fav_end_index) && (count < EPGE_NV_MAX_FAV_SERVICES))
        {
            fav_ch = &f_stored_fav_info.stored_favourite[fav_index];
            nv_fav_ch_num = fav_ch->pseudo_ch;

            if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL)
                || (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID
                && IsFavouriteServiceAvailable(nv_fav_ch_num) == TRUE) ||
                ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)
                && IsFavouriteServiceAvailable(nv_fav_ch_num) == FALSE))
            {
                if (f_stored_fav_info.stored_favourite[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
                {
                    /*No need to handle the status of below API here, as status tells whether
                    service is valid service or not which is not required it to handle it here.*/
                    status = IsServiceNeedToAddInFilteredFavouriteList(nv_fav_ch_num,
                        network_type, &bat_filter , &ons_filter, &add);

                    if ((status == SQ_ERROR_SERVICE_NOT_FOUND) && 
                        ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID)))
                    {
                        add = TRUE;
                        status = OK;
                    }
                    if (add == TRUE)
                    {
                        f_filt_fav_list[fav_list_index].mark_cache_index[count] = fav_index;
                        ++count;
                        ++num_valid_service;
                    }
                }
                else
                {
                    f_filt_fav_list[fav_list_index].mark_cache_index[count] = fav_index;
                    ++count;
                }
            }
            ++fav_index;
        }
        status = OK;
        break;

    default:
        EPGE_ERROR_DBG(("PopulateFilteredFavouriteServiceList: List Type: Unknown"));
        break;
    }

    EPGE_DBG(("PopulateFilteredFavouriteServiceList: Filter List Size:%d num_service:%d",
        count, num_valid_service));
    f_filt_fav_list[fav_list_index].list_size = count;
    f_filt_fav_list[fav_list_index].num_valid_service = num_valid_service;
    f_filt_fav_list[fav_list_index].in_use = TRUE;
    f_filt_fav_list[fav_list_index].list_index = fav_list_index;
    f_filt_fav_list[fav_list_index].list_type = (UBYTE)srv_filter[0].list_type;
    f_filt_fav_list[fav_list_index].list_sub_type = (UBYTE)srv_filter[0].list_sub_type;
    f_filt_fav_list[fav_list_index].user_id = user_id;
    f_filt_fav_list[fav_list_index].filter_count = filter_count;

    SortFilteredFavouriteServiceList(fav_list_index, srv_filter);
    memcpy(&(f_filt_fav_list[fav_list_index].service_filter), srv_filter,
        (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

Exit:

    EPGE_DBG(("PopulateFilteredFavouriteServiceList: Return status: %u", status));
    return status;
}

static STATUS GetNewFilteredFavouriteServiceList(_out_ UBYTE *fav_list_index)
{
    STATUS status = ERROR;
    UBYTE list_index = 0;

    for (list_index =0; list_index < EPGE_MAX_FILTERED_FAVOURITE_LIST; list_index++)
    {
        if (!f_filt_fav_list[list_index].in_use)
        {
            *fav_list_index = list_index;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetNewFilteredFavouriteServiceList: Return status: %u fav_list_index: %d",
        status, *fav_list_index));

    return status;
}

static void CheckIfChannelPresentInFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _out_ BOOLEAN *found, _out_ USHORT*fav_index, _in_ FILTERED_FAVOURITE_LIST *fav_serv_list)
{
    UBYTE user_id = 0;
    USHORT count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("CheckIfChannelPresentInFavouriteList: pseudo_ch: %u, found: %p, fav_index: %p, fav_serv_list: %p",
        pseudo_ch, found, fav_index, fav_serv_list));

    for (count = 0; count < fav_serv_list->list_size; count++)
    {
        FAVOURITE_GetChannelNumberAndUserIDFromServiceIndex(
            SERVICE_INDEX(fav_serv_list->mark_cache_index[count]),
            &channel_num, &user_id);
        if ((pseudo_ch == channel_num) && (user_id == fav_serv_list->user_id))
        {
            *fav_index  = count;
            *found      = TRUE;
            break;
        }
    }
}

static STATUS AddServiceToAutoFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ USHORT *stored_fav_count)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    USHORT nv_channel_no = 0;
    USHORT count = 0;
    USHORT filt_size_count = 0;

    EPGE_DBG(("AddServiceToAutoFavouriteList: pseudo_ch: %u, service_index: %u, fav_serv_list: %p",
        pseudo_ch, service_index, fav_serv_list));

    status = GetFreeSlotInList(fav_serv_list->user_id, &slot, &filt_size_count);
    EPGE_DBG(("GetFreeSlotInList: Returned with status: %u", status));

    if (status == OK)
    {
        for (count = slot; count < EPGE_NV_MAX_FAV_SERVICES; count++)
        {
                if((f_stored_fav_info.stored_favourite[count].user_id == fav_serv_list->user_id)
                    || ((fav_serv_list->user_id == ALL_USER_ID)
                    && (f_stored_fav_info.stored_favourite[count].pseudo_ch !=ILLEGAL_CHANNEL_NUMBER)))
                {
                    f_stored_fav_info.stored_favourite[slot].user_id     = f_stored_fav_info.stored_favourite[count].user_id;
                    f_stored_fav_info.stored_favourite[slot].pseudo_ch   = f_stored_fav_info.stored_favourite[count].pseudo_ch;
                slot = count;
                filt_size_count++;
            }

            if (filt_size_count == *stored_fav_count)
            {
                nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch)) ?
                    ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+BASE_ONS_FAV_INDEX : pseudo_ch;

                f_stored_fav_info.stored_favourite[slot].pseudo_ch = nv_channel_no;
                f_stored_fav_info.stored_favourite[slot].user_id   = fav_serv_list->user_id;

                if (fav_serv_list->user_id == ALL_USER_ID)
                {
                    *stored_fav_count = *stored_fav_count + 1;
                }
                else
                {
                    *stored_fav_count = *stored_fav_count + 1;
                    f_stored_fav_info.user_fav_count[ALL_USER_ID_INDEX].fav_count++;
                }
                break;
            }
        }
        RefreshFilteredFavouriteList(fav_serv_list->list_index);
    }

    EPGE_DBG(("AddServiceToAutoFavouriteList: Return status: %u", status));

    return status;
}

static STATUS AddServiceToManualFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ USHORT service_index, _in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_ USHORT *stored_fav_count)
{
    USHORT nv_channel_no = 0;
    USHORT nv_index = 0;
    STATUS status = ERROR;

    EPGE_DBG(("AddServiceToManualFavouriteList"));

    nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch)) ?
        ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+BASE_ONS_FAV_INDEX : pseudo_ch;
    nv_index = SERVICE_INDEX(fav_serv_list->mark_cache_index[service_index]);

    EPGE_DBG(("AddServiceToManualFavouriteList: list_index[%d] nv_index[%d] channel_num[%d] user_id[%d]",
        service_index, nv_index, nv_channel_no, fav_serv_list->list_index));

    if (f_stored_fav_info.stored_favourite[nv_index].user_id == ILLEGAL_USER_ID)
    {
        f_stored_fav_info.stored_favourite[nv_index].pseudo_ch = nv_channel_no;
        f_stored_fav_info.stored_favourite[nv_index].user_id = fav_serv_list->user_id;
        /* update the stored favourite information */
        *stored_fav_count = *stored_fav_count + 1;
        RefreshFilteredFavouriteList(fav_serv_list->list_index);
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("AddServiceToManualFavouriteList: Try to override on valid data"));
    }
    EPGE_DBG(("AddServiceToManualFavouriteList: status[%d]", status));

    return status;
}

static STATUS SetServiceToManualFavouriteList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ USHORT service_index, _in_ FILTERED_FAVOURITE_LIST *fav_serv_list,
    _in_out_ USHORT *stored_fav_count, _out_ EPG_SERVICE_INFO *serv_info)
{
    USHORT nv_channel_no = 0;
    USHORT nv_index = 0;
    STATUS status = ERROR;
    USHORT max_list_size = 0;
    USHORT serv_index = 0;
    BOOLEAN ch_found = FALSE;

    EPGE_DBG(("SetServiceToManualFavouriteList"));

    if (fav_serv_list->user_id == ALL_USER_ID)
    {
        max_list_size = ENGAPIFavouritesMaxNumOfFavServices ();
    }
    else
    {
        max_list_size = ENGAPIFavouritesUserMaxNumOfFavServices ();
    }

    nv_index = SERVICE_INDEX(fav_serv_list->mark_cache_index[service_index]);

    /*
     * We can allow to set the new service in two cases....
     * 1. Total number of services set under the specific user is less then max service.
     * 2. User try to override into any valid service with same user.
     */
    if ((*stored_fav_count < max_list_size) ||
        ((f_stored_fav_info.stored_favourite[nv_index].user_id == fav_serv_list->user_id) &&
        f_stored_fav_info.stored_favourite[nv_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER))
    {
        nv_channel_no = f_stored_fav_info.stored_favourite[nv_index].pseudo_ch;

        if (f_stored_fav_info.stored_favourite[nv_index].user_id == ILLEGAL_USER_ID)
        {
            *stored_fav_count = *stored_fav_count + 1;
            EPGE_DBG(("SetServiceToManualFavouriteList: Insert at Empty Index [%d]", nv_index));
        }
        else
        {
            if (nv_channel_no >= BASE_ONS_FAV_INDEX)
            {
                serv_index = (nv_channel_no - BASE_ONS_FAV_INDEX);
                status = ONSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info,
                    EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED);
            }
            else
            {
                DVBSIM_CheckIfPseudoChIsInTable(nv_channel_no, &ch_found, &serv_index, FALSE);

                if (TRUE == ch_found)
                    status = DVBSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info);
            }
        }

        nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch)) ?
            ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+BASE_ONS_FAV_INDEX : pseudo_ch;

        EPGE_DBG(("SetServiceToManualFavouriteList: list_index[%d] nv_index[%d] channel_num[%d] user_id[%d]",
            service_index, nv_index, nv_channel_no, fav_serv_list->list_index));


        f_stored_fav_info.stored_favourite[nv_index].pseudo_ch = nv_channel_no;
        f_stored_fav_info.stored_favourite[nv_index].user_id = fav_serv_list->user_id;
        /* update the stored favourite information */
        RefreshFilteredFavouriteList(fav_serv_list->list_index);
        status = OK;
        EPGE_DBG(("SetServiceToManualFavouriteList: status[%d]", status));
    }
    return status;
}



static STATUS GetFreeSlotInList(_in_ UBYTE user_id, _out_ USHORT *slot, _out_ USHORT *filt_size_count)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT size_count = 0;

    EPGE_DBG(("GetFreeSlotInList: user_id: %u, slot: %p, filt_size_count: %p",
        user_id, slot, filt_size_count));

    for (count = 0; count< EPGE_NV_MAX_FAV_SERVICES; count++)
    {
        if((user_id == f_stored_fav_info.stored_favourite[count].user_id) ||((user_id == ALL_USER_ID)
            && (f_stored_fav_info.stored_favourite[count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)))
        {
            size_count++;
        }
        else if((f_stored_fav_info.stored_favourite[count].pseudo_ch == ILLEGAL_CHANNEL_NUMBER) &&
            (f_stored_fav_info.stored_favourite[count].user_id  == (UBYTE)ILLEGAL_USER_ID))
        {
            *slot = count;
            *filt_size_count = size_count;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetFreeSlotInList: Return status: %u", status));

    return status;
}

static void RefreshFilteredFavouriteList(_in_ UBYTE list_index)
{
    UBYTE filter_count = 0;
    EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT] = {{0}};

    EPGE_DBG(("RefreshFilteredFavouriteList: list_index: %u", list_index));

    filter_count = f_filt_fav_list[list_index].filter_count;
    memcpy(service_filter, &(f_filt_fav_list[list_index].service_filter),
        (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

    PopulateFilteredFavouriteServiceList(list_index, service_filter, filter_count);
}

static void ReleaseFilteredFavouriteList(_in_ UBYTE list_index)
{
    EPGE_DBG(("ReleaseFilteredFavouriteList: list_index: %u", list_index));
    f_filt_fav_list[list_index].list_size = 0;
    f_filt_fav_list[list_index].num_valid_service = 0;
}

static void GetFilterdFavouriteListSize(_in_ UBYTE user_id, _out_ USHORT *filt_list_size)
{
    USHORT count = 0;
    USHORT size_count = 0;

    EPGE_DBG(("GetFilterdFavouriteListSize: user_id: %u, filt_list_size: %p", user_id, filt_list_size));

    for (count = 0; count< EPGE_NV_MAX_FAV_SERVICES; count++)
    {
        if((user_id == f_stored_fav_info.stored_favourite[count].user_id)
            || ((user_id == ALL_USER_ID)
            && (f_stored_fav_info.stored_favourite[count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)))
        {
            size_count++;
        }
    }
    *filt_list_size = size_count;
    EPGE_DBG(("GetFilterdFavouriteListSize: size_count: %u", size_count));
}

static STATUS MoveService(_in_ USHORT svc_index, _in_ USHORT to_index, _in_ UBYTE user_id)
{
    USHORT loop_index = 0;
    USHORT slot = svc_index;
    STATUS status = ERROR;
    NVRAM_FAVORITE_CHANNEL  src_fav_channel = f_stored_fav_info.stored_favourite[svc_index];


    EPGE_DBG((" MoveService: svc_index = %u, to_index= %u, user_id = %u",svc_index,to_index,user_id));

    /* Validation input params. */
    if ((svc_index < EPGE_NV_MAX_FAV_SERVICES) && (to_index < EPGE_NV_MAX_FAV_SERVICES))
    {
        if (svc_index > to_index)
        {
            /* Move services down */
            for (loop_index = svc_index; loop_index > to_index; loop_index--)
            {
                if ((f_stored_fav_info.stored_favourite[loop_index-1].user_id == user_id)
                    || (user_id == ALL_USER_ID) || (f_stored_fav_info.stored_favourite[loop_index-1].user_id == ILLEGAL_USER_ID))
                {
                    f_stored_fav_info.stored_favourite[slot] = f_stored_fav_info.stored_favourite[loop_index-1];
                    slot = loop_index-1;
                }
            }

            /* Copy the service */
            f_stored_fav_info.stored_favourite[loop_index] = src_fav_channel;

            status = OK;
        }

        else if (svc_index < to_index)
        {
            /* Move services up */
            for ((loop_index = (svc_index + 1)); ((loop_index <= to_index) &&
                (loop_index < EPGE_NV_MAX_FAV_SERVICES)); loop_index++)
            {
                if ((f_stored_fav_info.stored_favourite[loop_index].user_id == user_id)
                   || (user_id == ALL_USER_ID) || (f_stored_fav_info.stored_favourite[loop_index].user_id == ILLEGAL_USER_ID))
                {
                    f_stored_fav_info.stored_favourite[slot] = f_stored_fav_info.stored_favourite[loop_index];
                    slot = loop_index;
                }
            }

            /* Copy the service */
            f_stored_fav_info.stored_favourite[to_index] = src_fav_channel;

            status = OK;
        }
        else if (svc_index == to_index)
        {
            EPGE_DBG(("MoveService: source and dest index are equal"));
            status = OK;
        }
    }
    return status;

}

static STATUS SwapServices(_in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;
    NVRAM_FAVORITE_CHANNEL fav_index = {0};

    EPGE_DBG(("SwapServices: index1 = %u, index2 = %u", index1, index2));

    if (index1 != index2)
    {
        fav_index = f_stored_fav_info.stored_favourite[index1];

        f_stored_fav_info.stored_favourite[index1] = f_stored_fav_info.stored_favourite[index2];
        f_stored_fav_info.stored_favourite[index2] = fav_index;
        status = OK;
    }
    else
    {
        EPGE_DBG(("SwapServices: index are equal "));
        status = OK;
    }
    return status;
}


static STATUS IsServiceNeedToAddInFilteredFavouriteList(
    _in_ USHORT nv_fav_ch_num, _in_ ULONG network_type,
    _in_ EPG_SERVICE_LIST_FILTER *bat_filter , _in_ EPG_SERVICE_LIST_FILTER *ons_filter,
    _out_ BOOLEAN *add_to_filtered_list)
{
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
    USHORT slot = INVALID_ONS_SERVICE_INDEX;

    slot = (nv_fav_ch_num -BASE_ONS_FAV_INDEX);
    channel_num = (nv_fav_ch_num < BASE_ONS_FAV_INDEX)? nv_fav_ch_num :
        ONSIM_GetPseudoChannelNumberAtSlotIndex(slot);

    EPGE_DBG(("IsServiceNeedToAddInFilteredFavouriteList: channel_num[%d]", channel_num));

    if (nv_fav_ch_num < BASE_ONS_FAV_INDEX )
    {
        if ((network_type & NETWORK_TYPE_MASK_BROADCASTER) == NETWORK_TYPE_MASK_BROADCASTER)
        {
            status = SERVICEQUERY_ProcessServiceBasedOnChannelNum(channel_num,
                bat_filter, SERVICE_BELONGS_TO_BROADCASTER, add_to_filtered_list);
        }
    }
    else
    {
        if ((network_type & NETWORK_TYPE_MASK_OTHER) == NETWORK_TYPE_MASK_OTHER)
        {
            EPGE_DBG(("IsServiceNeedToAddInFilteredFavouriteList:NETWORK_TYPE_MASK_OTHER channel_num[%d] slot %d", channel_num, slot));
            *add_to_filtered_list = SERVICEQUERY_ProcessServiceBasedOnSlot(SERVICE_BELONGS_TO_FTA, slot, ons_filter);
            status = OK;
        }
    }

    EPGE_DBG(("IsServiceNeedToAddInFilteredFavouriteList: match_status[%d]", *add_to_filtered_list));
    return status;
}

static STATUS PopulateFavouriteCache(_in_ STORED_FAVOURITE_INFO *info)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT info_index = 0;

    memset(info, 0, sizeof(STORED_FAVOURITE_INFO));

    status = SDBM_API_RetrieveList ( (void *)info->stored_favourite, SDBM_FAVDB);
    EPGE_DBG(("FAVOURITES_Init:: SDBM_API_RetrieveList: status = %d", status));

    if (status == OK)
    {
        /*Assign the particular User ID in User Info*/
        for (count = 0; count < EPGE_NV_MAX_NUM_USERS; count++)
        {
            info->user_fav_count[count].user_id = (UBYTE)count;
        }

        /*Assigning the All User ID*/
        info->user_fav_count[ALL_USER_ID_INDEX].user_id = ALL_USER_ID;

        /*Populating the User information*/
        for (count = 0; count < EPGE_NV_MAX_FAV_SERVICES; count++)
        {
            if ((info->stored_favourite[count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
                && ( info->stored_favourite[count].user_id != (UBYTE) ILLEGAL_USER_ID))
            {
                if (info->stored_favourite[count].user_id == ALL_USER_ID)
                {
                    info->user_fav_count[ALL_USER_ID_INDEX].fav_count++;
                }
                else
                {
                    status = GetUserInfromationIndexFromUserID(info,
                        info->stored_favourite[count].user_id, &info_index);
                    if (status == OK)
                    {
                        info->user_fav_count[info_index].fav_count++;
                        info->user_fav_count[ALL_USER_ID_INDEX].fav_count++;
                    }
                }
            }
        }
    }
    return status;
}

static STATUS GetUserInfromationIndexFromUserID(  _in_ STORED_FAVOURITE_INFO *info,
    _in_ UBYTE user_id, _out_ USHORT *info_index)
{
    STATUS status = ERROR;
    USHORT count = 0;

    /*Includes ALL_USER also to find proper list id in user information.*/
    for (count = 0; count < (EPGE_NV_MAX_NUM_USERS + 1); count++)
    {
        if (info->user_fav_count[count].user_id == user_id)
        {
            *info_index = count;
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS RemoveServicesInAutoListForAllUserID(_in_ USHORT service_index)
{
    STATUS  status          = ERROR;
    USHORT  fav_info_idx    = 0;
    USHORT  svc_index       = 0;
    USHORT  nv_fav_ch_num   = 0;

    EPGE_DBG(("RemoveServicesInAutoListForAllUserID:: Service Index[%d]",
        service_index));

    /* Removing a service in all user id, should remove all the instance of the
       service. The same service can be added with different user ids. All the
       services will be removed in this function */

    nv_fav_ch_num = f_stored_fav_info.stored_favourite[service_index].pseudo_ch;

    for (svc_index = 0; svc_index < EPGE_NV_MAX_FAV_SERVICES; svc_index++)
    {
        if (f_stored_fav_info.stored_favourite[svc_index].pseudo_ch == nv_fav_ch_num)
        {
            status  = GetUserInfromationIndexFromUserID(&f_stored_fav_info,
                f_stored_fav_info.stored_favourite[svc_index].user_id,
                &fav_info_idx);

            if (status == OK)
            {
                if (f_stored_fav_info.stored_favourite[svc_index].user_id == ALL_USER_ID)
                {
                    f_stored_fav_info.user_fav_count[fav_info_idx].fav_count-- ;
                }
                else
                {
                    f_stored_fav_info.user_fav_count[fav_info_idx].fav_count-- ;
                    f_stored_fav_info.user_fav_count[ALL_USER_ID_INDEX].fav_count--;
                }

                FavListResetChannelInfo(svc_index);
            }
            else
            {
                status = ERROR;
                break;
            }
        }
    }

    return status;
}

static STATUS RemoveServicesInAutoListForSpecificUserID(_in_ USHORT service_index)
{
    STATUS status       = ERROR;
    USHORT fav_info_idx = 0;

    EPGE_DBG(("RemoveServicesInAutoListForSpecificUserID:: Service Index[%d]",
        service_index));

    if (service_index < EPGE_NV_MAX_FAV_SERVICES)
    {
        status = GetUserInfromationIndexFromUserID(&f_stored_fav_info,
            f_stored_fav_info.stored_favourite[service_index].user_id,
            &fav_info_idx);

        if (status == OK)
        {
            FavListResetChannelInfo(service_index);
            f_stored_fav_info.user_fav_count[fav_info_idx].fav_count-- ;
            f_stored_fav_info.user_fav_count[ALL_USER_ID_INDEX].fav_count--;
        }
    }

    return status;
}

static STATUS RemoveServicesInAutoList(
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ UBYTE remove_type,
    _out_ USHORT *num_removed_services)
{
    STATUS  status              = ERROR;
    USHORT  count               = 0;
    USHORT  list_size           = fav_serv_list->list_size;
    USHORT  service_index       = 0;
    USHORT  mark_cache_index    = 0;
    BOOLEAN is_marked           = FALSE;

    EPGE_DBG(("RemoveServicesInAutoList:: List Size[%d] Remove Type[%d]",
        list_size, remove_type));

    for (count = 0; count < list_size; count++)
    {
        mark_cache_index = fav_serv_list->mark_cache_index[count];
        service_index   = SERVICE_INDEX(mark_cache_index);
        is_marked   = IS_SERVICE_MARKED(mark_cache_index);

        EPGE_DBG(("FAVOURITES_RemoveServices: service_index[%d] marked_state[%d]",
            service_index, is_marked));

        if ((remove_type == REMOVE_ALL_SERVICES) ||
            ((remove_type == REMOVE_ONLY_MARKED_SERVICES) && (is_marked == TRUE)))
        {
            if (fav_serv_list->user_id == ALL_USER_ID)
            {
                status = RemoveServicesInAutoListForAllUserID(service_index);
            }
            else
            {
                status = RemoveServicesInAutoListForSpecificUserID(service_index);
            }

            if (status != OK)
            {
                break;
            }

            (*num_removed_services)++;
        }
    }

    return status;
}

static STATUS RemoveServicesInManualList(
    _in_ FILTERED_FAVOURITE_LIST *fav_serv_list, _in_ UBYTE remove_type,
    _out_ USHORT *removed_services)
{
    STATUS  status  = ERROR;
    USHORT  service_index       = 0;
    USHORT  list_size           = fav_serv_list->list_size;
    USHORT  fav_info_idx        = 0;
    USHORT  mark_cache_index    = 0;
    USHORT  slot                = 0;
    BOOLEAN is_marked           = FALSE;

    EPGE_DBG(("RemoveServicesInManualList:: List Size[%d] Remove Type[%d]",
        list_size, remove_type));

    if ((removed_services != NULL) && (list_size > 0))
    {
        for (service_index = 0; service_index < list_size; service_index++)
        {
            mark_cache_index    = fav_serv_list->mark_cache_index[service_index];
            slot = SERVICE_INDEX(mark_cache_index);
            is_marked = IS_SERVICE_MARKED(mark_cache_index);

            EPGE_DBG(("RemoveServicesInManualList:: slot[%d] Marked State[%d]",
                slot, is_marked));

            if ((remove_type == REMOVE_ALL_SERVICES) ||
                ((remove_type == REMOVE_ONLY_MARKED_SERVICES) && (is_marked == TRUE)))
            {
                status = GetUserInfromationIndexFromUserID(&f_stored_fav_info,
                    f_stored_fav_info.stored_favourite[slot].user_id,
                    &fav_info_idx);

                if (status == OK)
                {
                    FavListResetChannelInfo(slot);
                    (*removed_services)++;
                    f_stored_fav_info.user_fav_count[fav_info_idx].fav_count-- ;
                }
            }
        }

        if (remove_type == REMOVE_ALL_SERVICES)
        {
            fav_serv_list->num_valid_service = 0;
            f_stored_fav_info.user_fav_count[fav_serv_list->user_id].fav_count = 0;
            status = OK;
        }
    }

    return status;
}

static void FavListResetChannelInfo(_in_ USHORT service_index)
{
    EPGE_DBG(("FavListResetChannelInfo:: Service Index[%d]", service_index));

    f_stored_fav_info.stored_favourite[service_index].pseudo_ch  = ILLEGAL_CHANNEL_NUMBER;
    f_stored_fav_info.stored_favourite[service_index].user_id    = (UBYTE)ILLEGAL_USER_ID;
}

/* Refresh the Favorite Service List in the NVRAM on Profile service list update */
/* Franklin
   Probably this function will have to move to sdbm once we move the profile database */
static STATUS RefreshFavListOnProfileServiceUpdate(void)
{
    STATUS  status        = ERROR;
    BOOLEAN is_refreshed  = FALSE;
    BOOLEAN is_ch_present = FALSE;
    USHORT  max_fav       = 0;
    USHORT  fav_index     = 0;
    USHORT  nv_fav_ch_num = 0;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};

    EPGE_DBG(("RefreshFavListOnProfileServiceUpdate"));

    status = SDBM_API_RetrieveList( (void *)favourite_list, SDBM_FAVDB);
    EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: NVRAM_GetFavoriteList() return status [%d]", status));

    if (status == OK)
    {
        max_fav = ENGAPIFavouritesMaxNumOfFavServices();

        for (fav_index = 0; fav_index < max_fav; fav_index++)
        {
            nv_fav_ch_num = favourite_list[fav_index].pseudo_ch;
            is_ch_present = FALSE;

            if (nv_fav_ch_num != ILLEGAL_CHANNEL_NUMBER)
            {
                nv_fav_ch_num = (nv_fav_ch_num < BASE_ONS_FAV_INDEX)? nv_fav_ch_num :
                    ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num - BASE_ONS_FAV_INDEX);

                status = PROFILE_CheckIfPseudoChIsInProfileServiceList(nv_fav_ch_num,
                    favourite_list[fav_index].user_id, &is_ch_present);

                EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: "
                    "PROFILE_CheckIfPseudoChIsInProfileServiceList() returns [%d]", status));
            }

            if ((status == OK) && (is_ch_present == FALSE))
            {
                EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: Favourite channel "
                    "[No = %d] deleted !!!", nv_fav_ch_num));
                is_refreshed = TRUE;
                favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                favourite_list[fav_index].user_id   = ILLEGAL_USER_ID;
            }
        }

        if (is_refreshed == TRUE)
        {
            EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: is_refreshed = TRUE, updating NVRAM"));
            status = SDBM_API_CommitList (SDBMAdapter_GetHandle(), (void *) favourite_list, SDBM_FAVDB);
            EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: NVRAM_PutFavoriteList() return status [%d]",
                status));

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            FAVOURITES_Rollback();
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
        }
        else
        {
            EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: is_refreshed = FALSE, not updating NVRAM"));
        }
        status = OK;
    }

    EPGE_DBG(("RefreshFavListOnProfileServiceUpdate: return status [%d]", status));

    return status;
}

static void Defragment(_in_ UBYTE user_id)
{
    USHORT start_index = 0;
    USHORT end_index = 0;
    USHORT service_count = 0;
    USHORT temp_slot = 0;
    BOOLEAN free_slot_found = FALSE;

    start_index = (user_id * ENGAPIFavouritesUserMaxNumOfFavServices());
    end_index = start_index + ENGAPIFavouritesUserMaxNumOfFavServices();
    temp_slot = start_index;

    for (service_count = start_index ; service_count < end_index; service_count++)
    {
        if  ((f_stored_fav_info.stored_favourite[service_count].user_id == ILLEGAL_USER_ID) &&
             (f_stored_fav_info.stored_favourite[service_count].pseudo_ch == ILLEGAL_CHANNEL_NUMBER))
        {
            free_slot_found = TRUE;
        }
        else
        {
            if (free_slot_found)
            {
                /*Shift the servcie to free slot and make current slot as a empty slot*/
                f_stored_fav_info.stored_favourite[temp_slot] =
                    f_stored_fav_info.stored_favourite[service_count];
                f_stored_fav_info.stored_favourite[service_count].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                f_stored_fav_info.stored_favourite[service_count].user_id = ILLEGAL_USER_ID;
            }
           temp_slot ++;
        }
    }
}

#ifdef _DEBUG

/* Please do not delete this debug API */
void PrintFavorites(void)
{
    USHORT count = 0;
    USHORT size_count = 0;
    USHORT pseudo_channel = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("****************************************"));
    EPGE_DBG(("Print Favorites:"));

    for (count = 0; count< EPGE_NV_MAX_FAV_SERVICES; count++)
    {
        pseudo_channel = f_stored_fav_info.stored_favourite[count].pseudo_ch;
        if (pseudo_channel!= ILLEGAL_CHANNEL_NUMBER)
        {
            EPGE_DBG(("Fav PCN:%d, UserID:%d", pseudo_channel,
                f_stored_fav_info.stored_favourite[count].user_id));
            size_count++;
        }
    }
    EPGE_DBG(("Total Favorites: %d", size_count));
    EPGE_DBG(("****************************************"));
}
#endif

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

