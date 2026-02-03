/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  skippedservice                                      *
*  File Name           :  skippedservice.c                                    *
*  Author              :  Basavaraj Natikar                                   *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with skipped services             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:          $$Author:           $$Date:                        $   *
*                                                                             *
******************************************************************************/
#include <time.h>
#include <string.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apigui.h"
#include "apigfx.h"
#include "apisvm.h"
#include "apidld.h"
#include "apisienq.h"
#include "apidlddg.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apimodem.h"
#include "api_cmm.h"
#include "apicaprv.h"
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
#include "skippedservice.h"
#include "servicequery.h"
#include "states.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif /* FEATURE_AMS */
#include "remotebook.h"
#include "parental.h"
#include "simonitoring.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "sdbmadapter.h"
#include "sdbm.h"

/* For Logging */
#include "appenglog.h"


#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_SKIPPEDSERVICE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*To get ALL User index*/
#define ALL_USER_ID_INDEX (EPGE_NV_MAX_NUM_USERS)

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

/*Skipped user information*/
typedef struct _USER_SKIPPED_CH_INFO
{
	UBYTE  user_id;	/*Actual user id which stored in NVRAM*/
	USHORT count; 	/*Number of Service stored for User ID*/
} USER_SKIPPED_CH_INFO;

typedef struct _STORED_SKIPPED_SERVICE_INFO
{
    SKIPPED_CHANNEL  skipped_ch[EPGE_NV_MAX_SKIPPED_SERVICES]; /* Skipped List NVRAM Cache */
	USER_SKIPPED_CH_INFO user_skipped_ch_info[EPGE_NV_MAX_NUM_USERS + 1];
} STORED_SKIPPED_SERVICE_INFO;

static FILTERED_SKIPPED_SERVICE_LIST f_filt_skipped_list[SAFE_ARRAY_SIZE(EPGE_MAX_FILTERED_SKIPPED_LIST)];
static STORED_SKIPPED_SERVICE_INFO   f_stored_skipped_info;

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static STATUS PopulateFilteredSkippedServiceList(_in_ UBYTE skipped_serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count);

static STATUS
    GetNewFilteredSkippedServiceList(_out_ UBYTE *skipped_serv_list_index);

static BOOLEAN IsSkippedServiceAvailable(USHORT pcn);

static STATUS IsServiceNeedToAddInFilteredSkippedList(
    _in_ USHORT nv_skipped_ch_num, _in_ ULONG network_type,
    _in_ EPG_SERVICE_LIST_FILTER *bat_filter , _in_ EPG_SERVICE_LIST_FILTER *ons_filter,
    _out_ BOOLEAN *add_to_filtered_list);


static STATUS PopulateSkippedCache(_in_ STORED_SKIPPED_SERVICE_INFO *info);
static STATUS GetUserInfoIndexFromUserID(  _in_ STORED_SKIPPED_SERVICE_INFO *info,
    _in_ UBYTE user_id, _out_ USHORT *info_index);
static STATUS SKIPPED_GetChannelNumberAndUserIDFromServiceIndex(_in_ USHORT service_index,
    _out_ SERVICE_CHANNEL_NUM *channel_num, _out_ UBYTE *user_id);

static void CheckIfChannelPresentInSkippedList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _out_ BOOLEAN *found, _out_ USHORT *skipped_index, _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list);


static STATUS GetFreeSlotInList(_in_ UBYTE user_id, _out_ USHORT *slot, _out_ USHORT *filt_size_count);

static void RefreshFilteredSkippedList(_in_ UBYTE list_index);

static STATUS AddServiceToAutoSkippedList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
    _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list, _in_ USHORT *stored_skipped_count);

static void SkippedListResetChannelInfo(_in_ USHORT service_index);

static STATUS RemoveSkippedServicesInAutoListForAllUserID(_in_ USHORT service_index);

static STATUS RemoveSkippedServicesInAutoListForSpecificUserID(_in_ USHORT service_index);

static USHORT SkippedServiceMaxNumOfUsers(void);

static USHORT SkippedServiceMaxNumOfSkipServices(void);

static USHORT SkippedServiceUserMaxNumOfSkipServices(_in_ UBYTE  userid);

static void ResetSkippedServiceToDefault(_in_ SKIPPED_CHANNEL *skipped_list);

/* To get the service list filtered for a skipped */
STATUS
    SKIPPEDSERVICE_GetFilteredSkippedServiceList (_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _in_ UBYTE filter_count, _out_ FILTERED_SKIPPED_SERVICE_LIST **skipped_serv_list) 
    {
        STATUS      status                   = ERROR;
        UBYTE       skipped_serv_list_index  = INVALID_FILTER_LIST_INDEX;

        EPGE_ENTRY_DBG(("SKIPPEDSERVICE_GetFilteredSkippedServiceList "));

        if((srv_filter != NULL) && (skipped_serv_list != NULL))
        {
            status = GetNewFilteredSkippedServiceList(&skipped_serv_list_index);
            if((status == OK) && (skipped_serv_list_index != INVALID_FILTER_LIST_INDEX))
            {
                status = PopulateFilteredSkippedServiceList(skipped_serv_list_index, srv_filter, filter_count);
                if(status == OK)
                {
                    *skipped_serv_list = &f_filt_skipped_list[skipped_serv_list_index];
                    EPGE_DBG(("SKIPPEDSERVICE_GetFilteredSkippedServiceList::New list created: Status = %d ", status));
                }
            }
        }

        EPGE_EXIT_DBG(("SKIPPEDSERVICE_GetFilteredSkippedServiceList "));
        return status;
    }

static STATUS PopulateFilteredSkippedServiceList(_in_ UBYTE skipped_serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count) 
{
    STATUS status = ERROR;
    UBYTE user_id = 0;
    USHORT nv_skipped_ch_num = 0;
    USHORT count = 0;
    USHORT num_valid_service = 0;
    BOOLEAN add = FALSE;
    ULONG network_type = NETWORK_TYPE_MASK_UNKNOWN;
    USHORT skipped_index = 0;
    USHORT  max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;
    EPG_SERVICE_LIST_FILTER bat_filter = {0};
    EPG_SERVICE_LIST_FILTER ons_filter = {0};

    SKIPPED_CHANNEL *skipped_ch = NULL;

    EPGE_DBG(("PopulateFilteredSkippedServiceList: skipped_serv_list_index: %u, srv_filter: %p",
        skipped_serv_list_index, srv_filter));

    memset(&f_filt_skipped_list[skipped_serv_list_index], 0, sizeof(FILTERED_SKIPPED_SERVICE_LIST));

    status = FAVOURITES_GetUserIDFromFavouriteUserIDMask(srv_filter[0].fav_user_id_mask, &user_id);
    EPGE_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask: Returned: status: %u", status));

        /* ALL_USER_ID is supported for skipped service  ??? */ 
    status |= SERVICEQUERY_GetEPGServiceListFilterDetails(srv_filter, filter_count,
        &network_type, &bat_filter, &ons_filter);

    if(status == OK)
    {
        EPGE_DBG(("PopulateFilteredSkippedServiceList: List Type:%d, List Sub Type:%d",
            srv_filter[0].list_type, srv_filter[0].list_sub_type));
        switch (srv_filter[0].list_type)
        {
        case EPG_SERVICE_LIST_TYPE_AUTO:
            EPGE_DBG(("PopulateFilteredSkippedServiceList: List Type: AUTO"));
            for (skipped_index = 0; skipped_index < max_skipped_services ; skipped_index++)
            {
                skipped_ch = &f_stored_skipped_info.skipped_ch[skipped_index];
                nv_skipped_ch_num = skipped_ch->pseudo_ch;
                EPGE_DBG(("PopulateFilteredSkippedServiceList: sk_ch_num[%d] user_id[%d] index %d EPGE_NV_MAX_SKIPPED_SERVICES %d",
                    nv_skipped_ch_num, skipped_ch->user_id,skipped_index,EPGE_NV_MAX_SKIPPED_SERVICES));
            
                if ((nv_skipped_ch_num != ILLEGAL_CHANNEL_NUMBER)
                    && ((user_id == ALL_USER_ID)
                    || (skipped_ch->user_id == user_id)))
                {
                    if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL)
                        || (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID
                        && IsSkippedServiceAvailable(nv_skipped_ch_num) == TRUE))
                    {
                        status = IsServiceNeedToAddInFilteredSkippedList(nv_skipped_ch_num,
                            network_type, &bat_filter , &ons_filter, &add);
                        if ((status == SQ_ERROR_SERVICE_NOT_FOUND)
                            && (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL))
                        {
                            add = TRUE;
                            status = OK;
                        }
                        if (add == TRUE)
                        {
                            f_filt_skipped_list[skipped_serv_list_index].cache_index[count++] = skipped_index;
                        }
                    }
                }
            }
            num_valid_service = count;
            status = OK;
            break;


        case EPG_SERVICE_LIST_TYPE_UNIQUE:
        case EPG_SERVICE_LIST_TYPE_MANUAL:
            EPGE_ERROR_DBG(("PopulateFilteredSkippedServiceList: List Type not supported"));
            break;

        default:
            EPGE_ERROR_DBG(("PopulateFilteredSkippedServiceList: List Type: Unknown"));
            break;
        }

        EPGE_DBG(("PopulateFilteredSkippedServiceList: Filter List Size:%d num_service:%d",
            count, num_valid_service));
        f_filt_skipped_list[skipped_serv_list_index].list_size = count;
        f_filt_skipped_list[skipped_serv_list_index].num_valid_service = num_valid_service;
        f_filt_skipped_list[skipped_serv_list_index].in_use = TRUE;
        f_filt_skipped_list[skipped_serv_list_index].list_index = skipped_serv_list_index;
        f_filt_skipped_list[skipped_serv_list_index].user_id = user_id;
        f_filt_skipped_list[skipped_serv_list_index].filter_count = filter_count;

        memcpy(&(f_filt_skipped_list[skipped_serv_list_index].service_filter), srv_filter,
            (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
    }

    EPGE_DBG(("PopulateFilteredSkippedServiceList: Return status: %u", status));
    return status;
}

static STATUS GetNewFilteredSkippedServiceList(_out_ UBYTE *skipped_serv_list_index)
{
    STATUS      status              = ERROR;
    UBYTE       list_index          = 0;
    UBYTE       max_filtered_lists  = EPGE_MAX_FILTERED_SKIPPED_LIST; 
    
    
    for(list_index = 0; list_index < max_filtered_lists; list_index++)
    {
        if(!f_filt_skipped_list[list_index].in_use)
        {
            *skipped_serv_list_index = list_index;
            status              = OK;
            break;
        }
    }

    EPGE_DBG(("GetNewFilteredSkippedServiceList: Return status: %u skipped_serv_list_index: %d",
        status, *skipped_serv_list_index));

    return status;
}

static BOOLEAN IsSkippedServiceAvailable(USHORT pcn)
{
    BOOLEAN available = FALSE;

    if (pcn >= BASE_ONS_SKIPPEDSERVICE_INDEX)
        available = ONSIM_IsServiceAvailable(pcn - BASE_ONS_SKIPPEDSERVICE_INDEX);
    else
        available = DVBSIM_IsServiceAvailable(pcn);

    return available;
}


static STATUS IsServiceNeedToAddInFilteredSkippedList(
    _in_ USHORT nv_skipped_ch_num, _in_ ULONG network_type,
    _in_ EPG_SERVICE_LIST_FILTER *bat_filter , _in_ EPG_SERVICE_LIST_FILTER *ons_filter,
    _out_ BOOLEAN *add_to_filtered_list)
{
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;
    USHORT slot = INVALID_ONS_SERVICE_INDEX;

    slot = (nv_skipped_ch_num -BASE_ONS_SKIPPEDSERVICE_INDEX);
    channel_num = (nv_skipped_ch_num < BASE_ONS_SKIPPEDSERVICE_INDEX)? nv_skipped_ch_num :
        ONSIM_GetPseudoChannelNumberAtSlotIndex(slot);

    EPGE_DBG(("IsServiceNeedToAddInFilteredSkippedList: channel_num[%d]", channel_num));

    if (nv_skipped_ch_num < BASE_ONS_SKIPPEDSERVICE_INDEX )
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
            EPGE_DBG(("IsServiceNeedToAddInFilteredSkippedList:NETWORK_TYPE_MASK_OTHER channel_num[%d] slot %d", channel_num, slot));
            *add_to_filtered_list = SERVICEQUERY_ProcessServiceBasedOnSlot(SERVICE_BELONGS_TO_FTA, slot, ons_filter);
            status = OK;
        }
    }

    EPGE_DBG(("IsServiceNeedToAddInFilteredSkippedList: match_status[%d]", *add_to_filtered_list));
    return status;
}

/* Refresh the Skipped Service List in the NVRAM on BAT Table update */
STATUS
    SKIPPEDSERVICE_RefreshSkippedServiceOnBroadcasterUpdate(void)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("SKIPPEDSERVICE_RefreshSkippedChannelOnBroadcasterUpdate"));

        status  = SDBM_API_RefreshDbOnBatUpdate(SDBMAdapter_GetHandle(), 0, SDBM_SKCHDB);

        if (status == OK)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
		  SKIPPEDSERVICE_Rollback();
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
            }
            else
            {
        	EPGE_ERROR_DBG(("SDBM_API_RefreshDbOnBatUpdate failed status [%d]", status));
        }
        EPGE_EXIT_DBG(("SKIPPEDSERVICE_RefreshSkippedChannelOnBroadcasterUpdate with status [%d]",status));

        return status;
    }


   /* Refreshes the skipped service list in NVRAM */
STATUS ENGAPISkippedServiceRefreshServiceList (_in_ LIST_REFRESH_MODE refresh_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPISkippedChannelRefreshServiceList "));
    EPGE_DBG(("ENGAPISkippedChannelRefreshServiceList: refresh_mode: %u", refresh_mode));

    switch (refresh_mode)
    {
        case LIST_REFRESH_ON_FTA_UPDATE:
                status = SDBM_API_RefreshDbOnFtaUpdate (SDBMAdapter_GetHandle(), SDBM_SKCHDB);
                break;
                
        case LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE:
                status = SDBM_API_RefreshDbOnBatUpdate (SDBMAdapter_GetHandle(), 0,SDBM_SKCHDB);
                break;

        default:
             EPGE_ERROR_DBG(("ENGAPISkippedChannelRefreshServiceList ::: Illegal Refresh Mode"));
            break;
    }

    if (status == OK)
    {
        #ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            SKIPPEDSERVICE_Rollback();
        #endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
    }

    EPGE_DBG(("ENGAPISkippedChannelRefreshServiceList: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPISkippedChannelRefreshServiceList "));

    return status;
}

/* Get the num of the skipped users */
static USHORT SkippedServiceMaxNumOfUsers(void)
{
    EPGE_DBG(("SkippedServiceMaxNumOfUsers: max users: %u", EPGE_NV_MAX_NUM_USERS));
    return EPGE_NV_MAX_NUM_USERS;
}

/* Gets the maximum available skipped size that can be added in all user */
static USHORT SkippedServiceMaxNumOfSkipServices(void)
{
    EPGE_DBG(("SkippedServiceMaxNumOfSkipServices: maxSkipService = %d ", EPGE_NV_MAX_SKIPPED_SERVICES));
    return EPGE_NV_MAX_SKIPPED_SERVICES;
}

/* Gets the maximum available skipped size */
static USHORT SkippedServiceUserMaxNumOfSkipServices(_in_ UBYTE  userid)
{
    (void)(userid);
    USHORT maxSkippedService = 0;

    EPGE_ENTRY_DBG(("SkippedServiceUserMaxNumOfSkipServices "));
    if (SkippedServiceMaxNumOfUsers() != 0)
    {
    	// now, we are support only single user.
        maxSkippedService = EPGE_NV_MAX_SKIPPED_SERVICES;
        EPGE_DBG(("SkippedServiceUserMaxNumOfSkipServices : maxSkippedService = %d ", maxSkippedService));
    }
    EPGE_EXIT_DBG(("SkippedServiceUserMaxNumOfSkipServices"));
    return maxSkippedService;
}

/* Function to initialize unitialized global variables */
void SKIPPEDSERVICE_InitGlobals()
{
    EPGE_ENTRY_DBG(("SKIPPEDSERVICE_InitGlobals "));
	
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

    memset(f_filt_skipped_list, 0, (EPGE_MAX_FILTERED_SKIPPED_LIST* sizeof(FILTERED_SKIPPED_SERVICE_LIST)));

    memset(&f_stored_skipped_info, 0, sizeof(STORED_SKIPPED_SERVICE_INFO));

    ResetSkippedServiceToDefault(f_stored_skipped_info.skipped_ch);

#endif
    EPGE_EXIT_DBG(("SKIPPEDSERVICE_InitGlobals "));
}

STATUS SKIPPEDSERVICE_Init(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SKIPPED_Init "));

    status = PopulateSkippedCache(&f_stored_skipped_info);

    EPGE_DBG(("SKIPPED_Init:: PopulateSkippedCache: status = %d", status));
    EPGE_EXIT_DBG(("SKIPPED_Init "));
	
    return status;
}

STATUS SKIPPEDSERVICE_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
        _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list,_in_ SERVICE_CHANNEL_NUM channel_number)
{
    STATUS status = ERROR;
    BOOLEAN found = FALSE;
    USHORT skipped_index = 0;
    USHORT skipped_info_index = 0;
    USHORT max_list_size = 0;

    EPGE_ENTRY_DBG(("SKIPPED_AddServiceAtIndex "));

    if ((loc != NULL) && (skipped_serv_list != NULL))
    {
        if (skipped_serv_list->in_use == TRUE)
        {
            if (GetUserInfoIndexFromUserID(&f_stored_skipped_info,
                skipped_serv_list->user_id, &skipped_info_index) == OK)
            {
                if (skipped_serv_list->user_id == ALL_USER_ID)
                {
                    max_list_size = SkippedServiceMaxNumOfSkipServices();
                }
                else
                {
                    max_list_size = SkippedServiceUserMaxNumOfSkipServices(skipped_serv_list->user_id);
                }

				// check the maximum list size.
                if (f_stored_skipped_info.user_skipped_ch_info[skipped_info_index].count < max_list_size)
                {
                	// check channel is already present or not.
                    CheckIfChannelPresentInSkippedList(channel_number, &found, &skipped_index, skipped_serv_list);
                    
                    if (found == FALSE)
                    {
                        switch (skipped_serv_list->service_filter[0].list_type) // change it to skipped_serv_list->list_type
                        {
                            case EPG_SERVICE_LIST_TYPE_MANUAL:
    							EPGE_ERROR_DBG(("SKIPPED_AddServiceAtIndex: unsupported list type"));
                                break;
    
                            case EPG_SERVICE_LIST_TYPE_AUTO:                                                               
                                status = AddServiceToAutoSkippedList(channel_number,service_index,skipped_serv_list,
                                    &f_stored_skipped_info.user_skipped_ch_info[skipped_info_index].count);
                                
                                EPGE_DBG(("SKIPPED_AddServiceAtIndex::AddServiceToAutoSkippedList: status = %d", status));
                                break;
                            default:
                                EPGE_ERROR_DBG(("SKIPPED_AddServiceAtIndex: Invalid list type"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("SKIPPED_AddServiceAtIndex :: channel already exist as skipped"));
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("SKIPPED_AddServiceAtIndex ::Service cant add as skipped, list size reached to max list size"));
                }
            }
        }
    }

    EPGE_DBG(("SKIPPED_AddServiceAtIndex:: status = %d", status));
    EPGE_EXIT_DBG(("SKIPPED_AddServiceAtIndex "));
    return status;
}

STATUS SKIPPEDSERVICE_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
                                        _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    UBYTE user_id = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_ENTRY_DBG(("SKIPPED_RemoveServiceAtIndex "));

    if ((serv_info != NULL) && (skipped_serv_list != NULL))
    {
        if (skipped_serv_list->in_use == TRUE)
        {
            if (service_index < skipped_serv_list->list_size)
            {
                slot = SERVICE_INDEX(skipped_serv_list->cache_index[service_index]);
                SKIPPED_GetChannelNumberAndUserIDFromServiceIndex(slot,
                    &channel_num, &user_id);
				
                status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(
                    channel_num, serv_info, FALSE);

                if(skipped_serv_list->user_id == ALL_USER_ID)
                {
                    status = RemoveSkippedServicesInAutoListForAllUserID(slot);
                }
                else
                {
                    status = RemoveSkippedServicesInAutoListForSpecificUserID(slot);
                }

                RefreshFilteredSkippedList(skipped_serv_list->list_index);
            }
        }
    }

    EPGE_EXIT_DBG(("SKIPPED_RemoveServiceAtIndex "));
    return status;


}

STATUS SKIPPEDSERVICE_GetChannelNumberFromServiceIndex(_in_ USHORT service_index,
    _out_ SERVICE_CHANNEL_NUM *channel_num, _out_ UBYTE *user_id)
{
    STATUS status = ERROR;
    USHORT nv_skipped_ch_num = 0;
    
    EPGE_ENTRY_DBG(("SKIPPEDSERVICE_GetChannelNumberFromServiceIndex"));

    if (channel_num != NULL)
    {
        nv_skipped_ch_num = f_stored_skipped_info.skipped_ch[service_index].pseudo_ch;
        if (nv_skipped_ch_num != ILLEGAL_CHANNEL_NUMBER)
        { 
            *channel_num = (nv_skipped_ch_num < BASE_ONS_SKIPPEDSERVICE_INDEX)? nv_skipped_ch_num :
                ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_skipped_ch_num -BASE_ONS_SKIPPEDSERVICE_INDEX);
            EPGE_DBG(("SKIPPEDSERVICE_GetChannelNumberFromServiceIndex:: channel_num = %d",*channel_num));
            status          = OK;
         }
     }

    if (user_id != NULL)
    {
        *user_id = f_stored_skipped_info.skipped_ch[service_index].user_id;
        EPGE_DBG(("SKIPPEDSERVICE_GetChannelNumberFromServiceIndex:: user_id = %d", *user_id));
        status = OK;
    }

    EPGE_EXIT_DBG(("SKIPPEDSERVICE_GetChannelNumberFromServiceIndex "));
    return status;
}

STATUS SKIPPEDSERVICE_Commit(void)
{
	STATUS status = ERROR;
	
	EPGE_ENTRY_DBG(("SKIPPED_Commit "));

	status = SDBM_API_CommitList (SDBMAdapter_GetHandle(),
		(void *) f_stored_skipped_info.skipped_ch, SDBM_SKCHDB );

	EPGE_DBG(("SKIPPED_Commit:: SDBM_API_CommitList: status = %d", status));
	
	EPGE_EXIT_DBG(("SKIPPED_Commit "));
	return status;
}

STATUS SKIPPEDSERVICE_Rollback(void)
{
    STATUS status = ERROR;
  
    EPGE_ENTRY_DBG(("SKIPPED_Rollback "));

    status = PopulateSkippedCache(&f_stored_skipped_info);
    EPGE_DBG(("SKIPPED_Rollback:: PopulateSkippedCache: status = %d", status));
    EPGE_EXIT_DBG(("SKIPPED_Rollback "));
    return status;
}

/****************Internal Static Functions ******************************/

static STATUS RemoveSkippedServicesInAutoListForAllUserID(_in_ USHORT service_index)
{
    STATUS  status          = ERROR;
    USHORT  skipped_info_idx    = 0;
    USHORT  svc_index       = 0;
    USHORT  nv_skipped_ch_num   = 0;
    USHORT  max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;	

    EPGE_DBG(("RemoveSkippedServicesInAutoListForAllUserID:: Service Index[%d]",
        service_index));

    nv_skipped_ch_num = f_stored_skipped_info.skipped_ch[service_index].pseudo_ch;

    for (svc_index = 0; svc_index < max_skipped_services; svc_index++)
    {
        if (f_stored_skipped_info.skipped_ch[svc_index].pseudo_ch == nv_skipped_ch_num)
        {
            status  = GetUserInfoIndexFromUserID(&f_stored_skipped_info,
                f_stored_skipped_info.skipped_ch[svc_index].user_id,
                &skipped_info_idx);

            if (status == OK)
            {
                if (f_stored_skipped_info.skipped_ch[svc_index].user_id == ALL_USER_ID)
                {
                    f_stored_skipped_info.user_skipped_ch_info[skipped_info_idx].count-- ;
                }
                else
                {
                    f_stored_skipped_info.user_skipped_ch_info[skipped_info_idx].count-- ;
                    f_stored_skipped_info.user_skipped_ch_info[ALL_USER_ID_INDEX].count--;
                }

                SkippedListResetChannelInfo(svc_index);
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

static STATUS RemoveSkippedServicesInAutoListForSpecificUserID(_in_ USHORT service_index)
{
    STATUS status       = ERROR;
    USHORT skipped_info_idx = 0;
    USHORT  max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;	

    EPGE_DBG(("RemoveSkippedServicesInAutoListForSpecificUserID:: Service Index[%d]",
        service_index));

    if (service_index < max_skipped_services)
    {
        status = GetUserInfoIndexFromUserID(&f_stored_skipped_info,
            f_stored_skipped_info.skipped_ch[service_index].user_id,
            &skipped_info_idx);

        if (status == OK)
        {
            SkippedListResetChannelInfo(service_index);
            f_stored_skipped_info.user_skipped_ch_info[skipped_info_idx].count-- ;
            f_stored_skipped_info.user_skipped_ch_info[ALL_USER_ID_INDEX].count--;
        }
    }

    return status;
}

static void SkippedListResetChannelInfo(_in_ USHORT service_index)
{
    EPGE_DBG(("SkippedListResetChannelInfo:: Service Index[%d]", service_index));

    f_stored_skipped_info.skipped_ch[service_index].pseudo_ch  = ILLEGAL_CHANNEL_NUMBER;
    f_stored_skipped_info.skipped_ch[service_index].user_id    = (UBYTE)ILLEGAL_USER_ID;
}

static STATUS AddServiceToAutoSkippedList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
    _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list, _in_ USHORT *stored_skipped_count)
{
    STATUS status = ERROR;
    USHORT slot = 0;
    USHORT nv_channel_no = 0;
    USHORT count = 0;
    USHORT filt_size_count = 0;
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;	

    EPGE_DBG(("AddServiceToAutoSkippedList: pseudo_ch: %u, service_index: %u, skipped_serv_list: %p",
        pseudo_ch, service_index, skipped_serv_list));

    status = GetFreeSlotInList(skipped_serv_list->user_id, &slot, &filt_size_count);

    EPGE_DBG(("GetFreeSlotInList: Returned with status: %u", status));

    if (status == OK)
    {
        for (count = slot; count < max_skipped_services; count++)
        {
        	// here, re-arrange the skipped service list;
            if((f_stored_skipped_info.skipped_ch[count].user_id == skipped_serv_list->user_id)
                    || ((skipped_serv_list->user_id == ALL_USER_ID)
                    && (f_stored_skipped_info.skipped_ch[count].pseudo_ch !=ILLEGAL_CHANNEL_NUMBER)))
            {
                f_stored_skipped_info.skipped_ch[slot].user_id     = f_stored_skipped_info.skipped_ch[count].user_id;
                f_stored_skipped_info.skipped_ch[slot].pseudo_ch   = f_stored_skipped_info.skipped_ch[count].pseudo_ch;
                slot = count;
                filt_size_count++;
            }

            if (filt_size_count == *stored_skipped_count)
            {
                nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch)) ?
                    ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+BASE_ONS_SKIPPEDSERVICE_INDEX : pseudo_ch;
				
                f_stored_skipped_info.skipped_ch[slot].pseudo_ch = nv_channel_no;
                f_stored_skipped_info.skipped_ch[slot].user_id   = skipped_serv_list->user_id;

                if (skipped_serv_list->user_id == ALL_USER_ID)
                {
                    *stored_skipped_count = *stored_skipped_count + 1;
                }
                else
                {
                    *stored_skipped_count = *stored_skipped_count + 1;
                    f_stored_skipped_info.user_skipped_ch_info[ALL_USER_ID_INDEX].count++;
                }
                break;
            }
        }
        RefreshFilteredSkippedList(skipped_serv_list->list_index);
    }

    EPGE_DBG(("AddServiceToAutoSkippedList: Return status: %u", status));
    return status;
}

static void RefreshFilteredSkippedList(_in_ UBYTE list_index)
{
    UBYTE filter_count = 0;
    EPG_SERVICE_LIST_FILTER service_filter[EPGE_MAX_FILTER_COUNT] = {{0}};

    EPGE_DBG(("RefreshFilteredSkippedList: list_index: %u", list_index));

    filter_count = f_filt_skipped_list[list_index].filter_count;
    memcpy(service_filter, &(f_filt_skipped_list[list_index].service_filter),
        (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

    PopulateFilteredSkippedServiceList(list_index, service_filter, filter_count);
}

static STATUS GetFreeSlotInList(_in_ UBYTE user_id, _out_ USHORT *slot, _out_ USHORT *filt_size_count)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT size_count = 0;
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;	

    for (count = 0; count< max_skipped_services; count++)
    {
        if((user_id == f_stored_skipped_info.skipped_ch[count].user_id) ||((user_id == ALL_USER_ID)
            && (f_stored_skipped_info.skipped_ch[count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)))
        {
            size_count++;
        }
        else if((f_stored_skipped_info.skipped_ch[count].pseudo_ch == ILLEGAL_CHANNEL_NUMBER) &&
            (f_stored_skipped_info.skipped_ch[count].user_id  == (UBYTE)ILLEGAL_USER_ID))
        {
            *slot = count; // free slots
            *filt_size_count = size_count; // total size 
            status = OK;
            break;
        }
    }
    return status;
}

static void CheckIfChannelPresentInSkippedList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _out_ BOOLEAN *found, _out_ USHORT *skipped_index, _in_ FILTERED_SKIPPED_SERVICE_LIST *skipped_serv_list)
{
    UBYTE user_id = 0;
    USHORT count = 0;
    SERVICE_CHANNEL_NUM channel_num = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("CheckIfChannelPresentInSkippedList: pseudo_ch: %u, found: %p, skipped_index: %p, skipped_serv_list: %p",
        pseudo_ch, found, skipped_index, skipped_serv_list));

	//listsize is total number of valid service.
    for (count = 0; count < skipped_serv_list->list_size; count++)
    {
        SKIPPED_GetChannelNumberAndUserIDFromServiceIndex(
            SERVICE_INDEX(skipped_serv_list->cache_index[count]),
            &channel_num, &user_id);

		// if channel number and userid is same then the given channel number is already
		// present in skipped service list
        if ((pseudo_ch == channel_num) && (user_id == skipped_serv_list->user_id))
        {
            *skipped_index  = count;
            *found      	= TRUE;
            break;
        }
    }
}

static STATUS SKIPPED_GetChannelNumberAndUserIDFromServiceIndex(_in_ USHORT service_index,
    _out_ SERVICE_CHANNEL_NUM *channel_num, _out_ UBYTE *user_id)
{
    STATUS status = ERROR;
    USHORT nv_skipped_ch_num = 0;

    EPGE_ENTRY_DBG(("SKIPPED_GetChannelNumberAndUserIDFromServiceIndex"));

    if (channel_num != NULL)
    {
        nv_skipped_ch_num = f_stored_skipped_info.skipped_ch[service_index].pseudo_ch;
        if (nv_skipped_ch_num != ILLEGAL_CHANNEL_NUMBER)
        {
            *channel_num = (nv_skipped_ch_num < BASE_ONS_SKIPPEDSERVICE_INDEX)? nv_skipped_ch_num :
                ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_skipped_ch_num - BASE_ONS_SKIPPEDSERVICE_INDEX);
            EPGE_DBG(("SKIPPED_GetChannelNumberAndUserIDFromServiceIndex:: channel_num = %d",*channel_num));
            status = OK;
        }
    }

    if (user_id != NULL)
    {
        *user_id = f_stored_skipped_info.skipped_ch[service_index].user_id;
        EPGE_DBG(("SKIPPED_GetChannelNumberAndUserIDFromServiceIndex:: user_id = %d", *user_id));
        status = OK;
    }

    EPGE_EXIT_DBG(("SKIPPED_GetChannelNumberAndUserIDFromServiceIndex"));
    return status;
}

static STATUS GetUserInfoIndexFromUserID(  _in_ STORED_SKIPPED_SERVICE_INFO *info,
    _in_ UBYTE user_id, _out_ USHORT *info_index)
{
    STATUS status = ERROR;
    USHORT count = 0;
	
    /*Includes ALL_USER also to find proper list id in user information.*/
    for (count = 0; count < (EPGE_NV_MAX_NUM_USERS + 1); count++)
    {
        if (info->user_skipped_ch_info[count].user_id == user_id)
        {
            *info_index = count;
            status = OK;
            break;
        }
    }
    return status;
}

static STATUS PopulateSkippedCache(_in_ STORED_SKIPPED_SERVICE_INFO *info)
{
    STATUS status = ERROR;
    USHORT count = 0;
    USHORT info_index = 0;
    USHORT max_skipped_services = EPGE_NV_MAX_SKIPPED_SERVICES;	

    memset(info, 0, sizeof(STORED_SKIPPED_SERVICE_INFO));

    status = SDBM_API_RetrieveList ( (void *)info->skipped_ch, SDBM_SKCHDB);
    EPGE_DBG(("SDBM_API_RetrieveList: status = %d", status));

    if (status == OK)
    {
        /*Assign the particular User ID in User Info*/
        for (count = 0; count < EPGE_NV_MAX_NUM_USERS; count++)
        {
            info->user_skipped_ch_info[count].user_id = (UBYTE)count;
        }

        /*Assigning the All User ID*/
        info->user_skipped_ch_info[ALL_USER_ID_INDEX].user_id = ALL_USER_ID;

        /*Populating the User information*/
        for (count = 0; count < max_skipped_services; count++)
        {
            if ((info->skipped_ch[count].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
                && ( info->skipped_ch[count].user_id != (UBYTE) ILLEGAL_USER_ID))
            {
                if (info->skipped_ch[count].user_id == ALL_USER_ID)
                {
                    info->user_skipped_ch_info[ALL_USER_ID_INDEX].count++;
                }
                else
                {
                    status = GetUserInfoIndexFromUserID(info,
                        info->skipped_ch[count].user_id, &info_index);
                    if (status == OK)
                    {
                        info->user_skipped_ch_info[info_index].count++;
                        info->user_skipped_ch_info[ALL_USER_ID_INDEX].count++;
                    }
                }
            }
        }
    }
    return status;
}

static void ResetSkippedServiceToDefault(_in_ SKIPPED_CHANNEL *skipped_list)
{
    USHORT skipped_index = 0;
    USHORT max_skip = 0;

    EPGE_DBG(("ResetSkippedServiceToDefault"));

    if (skipped_list != NULL)
    {
        max_skip = SkippedServiceMaxNumOfSkipServices();
        for(skipped_index = 0; skipped_index < max_skip; skipped_index++)
        {
            skipped_list[skipped_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            skipped_list[skipped_index].user_id   = (UBYTE)ILLEGAL_USER_ID;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ResetSkippedServiceToDefault(): Invalid list"));
    }
}

