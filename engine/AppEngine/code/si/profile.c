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
*  Task/Module Name    :  Service Query Module                                *
*  File Name           :  Profile.c											  *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal Profile							  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   surendras  $$Date:   Jul 19 2007 17:17:54  $*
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
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apirtc.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "appevent.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "blocked.h"
#include "autofav.h"
#include "states.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
	#define EPGE_DBG(params)  EPGE_PROFILE_DBG(params)
#else
	#define EPGE_DBG(params)
#endif

#define ILLEGAL_STORED_INDEX            (0xFF)

/*User profile status for notification */
typedef enum _VIEWING_TIME_STATUS
{
	VIEWING_TIME_STATUS_NONE 		= 0,
	VIEWING_TIME_STATUS_BLOCKED     = 1,
    VIEWING_TIME_STATUS_ALLOWED     = 2
}VIEWING_TIME_STATUS;

typedef enum _VIEWING_TIME_STATE
{
    VIEWING_TIME_STATE_INIT     		= 0,
    VIEWING_TIME_STATE_INACTIVE   		= 1,
    VIEWING_TIME_STATE_ACTIVE   		= 2,
    VIEWING_TIME_STATE_INVALID     		= 3
}VIEWING_TIME_STATE;

/*controls the user profile's state transition */
typedef struct _VIEWING_TIME_CONTROL
{
    UBYTE                   user_id;            /* current user ID */
	VIEWING_TIME_STATE 		current_state;		/* current state of state machine */
	VIEWING_TIME_STATE 		previous_state;		/* previous state of state machine */
	VIEWING_TIME_STATUS 	status;
	ULONG                   start_time;          /*start time for user profile in seconds */
	ULONG                   duration;           /* expired time duration for user profile in minutes*/
}VIEWING_TIME_CONTROL;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
typedef struct
    _STORED_PROFILE_SERVICE_LIST_INFO
    {
        NVRAM_PROFILE_SERVICE_LIST  stored_profile_service_list; /* Profile List NVRAM Cache */
        USHORT                      stored_profile_list_size;
    } STORED_PROFILE_SERVICE_LIST_INFO;
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

/* Maximum viewing hours is in seconds*/
#define MAX_VIEWING_TIME (HOURS_PER_DAY * MINUTES_PER_HOUR * SECONDS_PER_MINUTE)

/* Below function pointer is used to handle the state transition */
typedef STATUS(*STATE_CHANGE_EVENT_HANDLER)(void);

static ViewingTimeStatusClBk f_notify_viewing_time_status_handler = NULL;

/* Auto standby timer handle */
static TIMEUTIL_TIMER f_viewing_timer = {0, NULL, NULL};

static VIEWING_TIME_CONTROL f_viewing_time_control ={
														ILLEGAL_USER_ID,
														VIEWING_TIME_STATE_INVALID,
														VIEWING_TIME_STATE_INVALID,
														VIEWING_TIME_STATUS_BLOCKED,
														0,
														0
													};

/*Internal function related to User profile state transition*/
static STATUS InitStateHandler(void);
static STATUS InactiveStateHandler(void);
static STATUS ActiveStateHandler(void);
static STATUS ChangeViewingTimeState(_in_ VIEWING_TIME_STATE new_state);

static STATE_CHANGE_EVENT_HANDLER f_Viewing_time_state_handlers[] = {
					InitStateHandler,
					InactiveStateHandler,
					ActiveStateHandler};

/*Timer handling function*/
static STATUS StartViweingTimer(ULONG time_duration);
static void StopViweingTimer(void);
static STATUS HandleViweingTimer(void);

static STATUS ViewingTimerCallback(TIMEUTIL_TIMER *timer);

/*Function to notify Viewing Time Status*/
static STATUS NotifyViewingTimeStatus(void);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static FILTERED_PROFILE_SERVICE_LIST     f_filt_profile_serv_list[SAFE_ARRAY_SIZE(EPGE_MAX_FILTERED_PROFILE_SERVICE_LIST)];
static STORED_PROFILE_SERVICE_LIST_INFO  f_stored_profile_serv_list_info[SAFE_ARRAY_SIZE(EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST)] = {{{0}}};
static USHORT f_stored_profile_index[EPGE_NV_MAX_NUM_USERS] = {ILLEGAL_STORED_INDEX};

static STATUS
    GetNewFilteredProfileServiceList(_out_ UBYTE *profile_serv_list_index);

static BOOLEAN IsProfileServiceAvailable(USHORT pcn);

static BOOLEAN
    IsServiceNeedToAddInFilteredProfileServiceList(_in_ USHORT nv_profile_ch_num, _in_ ULONG network_type,
                                                    _in_ EPG_SERVICE_LIST_FILTER *bat_filter , _in_ EPG_SERVICE_LIST_FILTER *ons_filter);

static STATUS PopulateFilteredProfileServiceList(_in_ UBYTE profile_serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count);

static void
    RefreshFilteredProfileServiceList(_in_ UBYTE list_index);

/* This function will re-arrange all the services of the list by removing any illegal channels in between */
static void
    AutoArrangeStoredProfileServiceList(_in_out_ STORED_PROFILE_SERVICE_LIST_INFO* stored_profile_serv_list_info);

static void
    CheckIfChannelPresentInProfileServiceList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _out_ BOOLEAN *found,
                                            _out_ USHORT *profile_serv_index, _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list);

static STATUS
    PopulateProfileServiceListCache(_in_out_ STORED_PROFILE_SERVICE_LIST_INFO *info);

static STATUS
    RefreshProfileServiceListOnBroadcasterUpdate(void);

static STATUS
    GetProfileServicePropertyInfo(PROFILE_PROPERTY_INFO** property_info);

/* Function to get Profile service list size for active profile */
static USHORT
    GetServiceListSizeForActiveProfile(void);

/* Function to update Profile Service User Info for Broadcaster services */
void UpdateUserInfo(ULONG source_mask, NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, USHORT user_mask);

#ifdef _DEBUG
void PrintProfileServiceList(void);
#endif

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static BOOLEAN
    IsValidViewingTimeInfo(_in_ VIEWING_TIME_INFO info);

/*********************External Functions exposed*****************************/

void ENGAPIProfileRegisterViewingTimeStatusHandler( _in_ ViewingTimeStatusClBk clbkFunc)
{
	EPGE_ENTRY_DBG(("ENGAPIProfileRegisterViewingTimeInfoHandler"));
	f_notify_viewing_time_status_handler = clbkFunc;
	EPGE_EXIT_DBG((" ENGAPIProfileRegisterViewingTimeInfoHandler"));
}


STATUS ENGAPIProfileGetViewingTimeStatus(_out_ USHORT *viewing_status)
{
	STATUS status = ERROR;

	EPGE_ENTRY_DBG(("ENGAPIProfileGetViewingTimeStatus"));

	if(viewing_status != NULL)
	{
		*viewing_status = (USHORT)f_viewing_time_control.status;
		status = OK;
		EPGE_DBG(("ENGAPIProfileGetViewingTimeStatus:*viewing_status[%d]",*viewing_status));
	}

	EPGE_DBG(("ENGAPIProfileGetViewingTimeStatus:status[%d]",status));
	EPGE_EXIT_DBG((" ENGAPIProfileGetViewingTimeStatus"));
	return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* Refreshes the Profile Service List in NVRAM */
STATUS
    ENGAPIProfileRefreshServiceList (_in_ LIST_REFRESH_MODE refresh_mode)
    {
        STATUS      status      =   ERROR;

        EPGE_ENTRY_DBG(("ENGAPIProfileRefreshServiceList "));
        EPGE_DBG(("ENGAPIProfileRefreshServiceList: refresh_mode: %u", refresh_mode));

        switch (refresh_mode)
        {
            case LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE:
#ifdef FEATURE_HYBRID_SERVICE_LIST
                /* Checking whether  BAT is acquired for both the front
                ends or not, if not then don't refresh the Profile Service List */
                if (DVBSIM_IsAllBATSucceed() == TRUE)
#endif /* FEATURE_HYBRID_SERVICE_LIST */
                {
                    status = RefreshProfileServiceListOnBroadcasterUpdate();
                }
                break;
            case LIST_REFRESH_ON_FTA_UPDATE:
                status = OK;
                break;

            default:
                EPGE_ERROR_DBG(("ENGAPIProfileRefreshServiceList ::: Illegal Refresh Mode"));
                break;
        }

        EPGE_DBG(("ENGAPIProfileRefreshServiceList: Return status: %u", status));
        EPGE_EXIT_DBG(("ENGAPIProfileRefreshServiceList "));

        return status;
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS ENGAPIProfileUpdateAvatarImage(_in_ USHORT user_id, _in_ UBYTE *avatar_url)
{
    EPGE_ERROR_DBG(("Not implemented"));
    return ERROR;
}

/****************Functions Internal To AppEngine ******************************/

STATUS PROFILE_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    return OK;
}

STATUS PROFILE_DeleteAvatarImage(_in_ UBYTE *avatar_filename)
{
    return OK;
}

STATUS PROFILE_UpdateSettings(void)
{
    STATUS status = ERROR;
    USHORT user_id = 0;
    USER   user   = {0};
    VIEWING_TIME_INFO viewing_time_info = {0};

    EPGE_ENTRY_DBG(("PROFILE_UpdateSettings"));
    StopViweingTimer();

    status = ENGAPIStorageGetActiveUser(&user_id);
    if(status == OK)
    {
        status = ENGAPIStorageGetUser(user_id,&user);
    }
    if(status == OK)
    {
		if(ENGAPIStorageIsValidUserProfileProperty(COMMIT_PROFILE_VIEWING_TIME_MASK) == TRUE)
		{
			if(IsValidViewingTimeInfo(user.viewing_time_info) == TRUE)
			{
				viewing_time_info                    = user.viewing_time_info;
				f_viewing_time_control.user_id       = (UBYTE)user_id;
				f_viewing_time_control.start_time    = APPBASE_ConvertHoursToSeconds(viewing_time_info.start_time);
				f_viewing_time_control.duration      = viewing_time_info.duration * SECONDS_PER_MINUTE;

				if(f_viewing_time_control.duration >= MAX_VIEWING_TIME)
				{
					f_viewing_time_control.status = VIEWING_TIME_STATUS_ALLOWED;
				}

				if((f_viewing_time_control.current_state == VIEWING_TIME_STATE_ACTIVE) ||
					(f_viewing_time_control.current_state == VIEWING_TIME_STATE_INACTIVE))
				{
					status = ChangeViewingTimeState(VIEWING_TIME_STATE_INIT);
					EPGE_DBG(("PROFILE_UpdateSettings:: ChangeViewingTimeState::status[%d]",status));
				}
			}
			else
			{
				status = ERROR;
				EPGE_ERROR_DBG(("PROFILE_UpdateSettings:: IsValidViewingTimeInfo is FALSE"));
			}
		}
    }
    EPGE_DBG(("PROFILE_UpdateSettings:Status[%d]",status));
    EPGE_EXIT_DBG(("PROFILE_UpdateSettings"));
    return status;
}

void PROFILE_HandleTimeAvailable(void)
{
	STATUS status = ERROR;

	EPGE_ENTRY_DBG(("PROFILE_HandleTimeAvailable "));

	status = ChangeViewingTimeState(VIEWING_TIME_STATE_INIT);

	EPGE_DBG(("PROFILE_HandleTimeAvailable:: Status = %d ", status));

	EPGE_EXIT_DBG(("PROFILE_HandleTimeAvailable"));
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* To get the service list filtered for a particular profile */
STATUS
    PROFILE_GetFilteredProfileServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
                                            _in_ UBYTE filter_count, _out_ FILTERED_PROFILE_SERVICE_LIST **profile_serv_list)
    {
        STATUS      status                   = ERROR;
        UBYTE       profile_serv_list_index  = INVALID_FILTER_LIST_INDEX;

        EPGE_ENTRY_DBG(("PROFILE_GetFilteredProfileServiceList "));

        if((srv_filter != NULL) && (profile_serv_list != NULL))
        {
            status = GetNewFilteredProfileServiceList(&profile_serv_list_index);
            if((status == OK) && (profile_serv_list_index != INVALID_FILTER_LIST_INDEX))
            {
                status = PopulateFilteredProfileServiceList(profile_serv_list_index, srv_filter, filter_count);
                if(status == OK)
                {
                    *profile_serv_list = &f_filt_profile_serv_list[profile_serv_list_index];
                    EPGE_DBG(("PROFILE_GetFilteredProfileServiceList::New list created: Status = %d ", status));
                }
            }
        }

        EPGE_EXIT_DBG(("PROFILE_GetFilteredProfileServiceList "));
        return status;
    }

STATUS
    PROFILE_GetChannelNumberFromServiceIndex(_in_ USHORT service_index, _out_ SERVICE_CHANNEL_NUM *channel_num,
                                                _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list)
    {
        STATUS      status              = ERROR;
        USHORT      serv_index          = 0;
        USHORT      nv_profile_ch_num   = 0;
        USHORT      nv_index            = ILLEGAL_STORED_INDEX;

        EPGE_ENTRY_DBG(("PROFILE_GetChannelNumberFromServiceIndex"));

        if((channel_num != NULL) && (profile_serv_list != NULL))
        {
            if(profile_serv_list->in_use == TRUE)
            {
                serv_index = profile_serv_list->cache_index[service_index];

                /* Identifying the user of this filter and then get corresponding stored info */
                nv_index = f_stored_profile_index[profile_serv_list->user_id];
                if(nv_index != ILLEGAL_STORED_INDEX)
                {
                    nv_profile_ch_num = f_stored_profile_serv_list_info[nv_index].stored_profile_service_list.pseudo_ch[serv_index];
                    *channel_num      = (nv_profile_ch_num < BASE_ONS_PROFILE_INDEX)? nv_profile_ch_num :
                                        ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_profile_ch_num - BASE_ONS_PROFILE_INDEX);
                    status = OK;
                }
            }
        }

        EPGE_DBG(("PROFILE_GetChannelNumberFromServiceIndex::status= %d",status));
        EPGE_EXIT_DBG(("PROFILE_GetChannelNumberFromServiceIndex"));
        return status;
    }

/* To add service */
STATUS
    PROFILE_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
                                    _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list,_in_ SERVICE_CHANNEL_NUM channel_number)
    {
        STATUS              status               = ERROR;
        BOOLEAN             found                = FALSE;
        USHORT              profile_serv_index   = 0;
        USHORT              nv_index             = ILLEGAL_STORED_INDEX;
        STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

        EPGE_ENTRY_DBG(("PROFILE_AddServiceAtIndex"));

        if((loc != NULL) && (profile_serv_list != NULL))
        {
            if(profile_serv_list->in_use == TRUE)
            {
                /* Identifying the user of this filter and then get corresponding stored info */
                nv_index = f_stored_profile_index[profile_serv_list->user_id];
                if(nv_index != ILLEGAL_STORED_INDEX)
                {
                    stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
                    if(stored_profile_serv_list_info->stored_profile_list_size < max_num_profile_services)
                    {
                        CheckIfChannelPresentInProfileServiceList(channel_number, &found, &profile_serv_index, profile_serv_list);
                        if(found == FALSE)
                        {
                            switch(profile_serv_list->list_type)
                            {
                                case EPG_SERVICE_LIST_TYPE_MANUAL:
                                    EPGE_ERROR_DBG(("PROFILE_AddServiceAtIndex: unsupported list type"));
                                    break;

                                case EPG_SERVICE_LIST_TYPE_AUTO:
                                    AutoArrangeStoredProfileServiceList(stored_profile_serv_list_info);
                                    channel_number = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)channel_number))?
                                              ONSIM_GetSlotIndexFromChannelNumber(channel_number, FALSE)+ BASE_ONS_PROFILE_INDEX : channel_number;
                                    stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[stored_profile_serv_list_info->stored_profile_list_size] = channel_number;
                                    stored_profile_serv_list_info->stored_profile_list_size++;
                                    RefreshFilteredProfileServiceList(profile_serv_list->list_index);
                                    status = OK;
                                    break;

                                default:
                                    EPGE_ERROR_DBG(("PROFILE_AddServiceAtIndex: Invalid list type"));
                            }
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("PROFILE_AddServiceAtIndex: Service already in Profile Service List ..."));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("PROFILE_AddServiceAtIndex: Profile Service List full..."));
                    }
                }
            }
        }

        EPGE_DBG(("PROFILE_AddServiceAtIndex::status= %d",status));
        EPGE_EXIT_DBG(("PROFILE_AddServiceAtIndex"));
        return status;
    }

STATUS
    PROFILE_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
                                        _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list)
    {
        STATUS status                       = ERROR;
        USHORT slot                         = 0;
        SERVICE_CHANNEL_NUM channel_num     = ILLEGAL_CHANNEL_NUMBER;
        USHORT nv_index                     = ILLEGAL_STORED_INDEX;
        STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;

        EPGE_ENTRY_DBG(("PROFILE_RemoveServiceAtIndex"));

        if((serv_info != NULL) && (profile_serv_list != NULL))
        {
            if(profile_serv_list->in_use == TRUE)
            {
                if(service_index < profile_serv_list->list_size)
                {
                    PROFILE_GetChannelNumberFromServiceIndex(service_index, &channel_num, profile_serv_list);

                    if (ILLEGAL_CHANNEL_NUMBER != channel_num)
                    {
                        SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(channel_num, serv_info, FALSE);
                        slot = profile_serv_list->cache_index[service_index];

                        /* Identifying the user of this filter and then get corresponding stored info */
                        nv_index = f_stored_profile_index[profile_serv_list->user_id];
                        if(nv_index != ILLEGAL_STORED_INDEX)
                        {
                            stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
                            stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[slot] = ILLEGAL_CHANNEL_NUMBER;
                            stored_profile_serv_list_info->stored_profile_list_size--;
                            RefreshFilteredProfileServiceList(profile_serv_list->list_index);
                            status = OK;
                        }
                    }
                    EPGE_DBG(("PROFILE_RemoveServiceAtIndex:: chan[%d] status[%d]",
                        channel_num, status));
                }
            }
        }

        EPGE_DBG(("PROFILE_RemoveServiceAtIndex::status= %d",status));
        EPGE_EXIT_DBG(("PROFILE_RemoveServiceAtIndex"));
        return status;
    }

STATUS
    PROFILE_RemoveAllService(_in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list)
    {
        STATUS          status               = ERROR;
        USHORT          profile_serv_index   = 0;
        USHORT          nv_index             = ILLEGAL_STORED_INDEX;
        STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

        EPGE_ENTRY_DBG(("PROFILE_RemoveAllService"));

        if(profile_serv_list != NULL)
        {
            if(profile_serv_list->in_use == TRUE)
            {
                /* Identifying the user of this filter and then get corresponding stored info */
                nv_index = f_stored_profile_index[profile_serv_list->user_id];
                if(nv_index != ILLEGAL_STORED_INDEX)
                {
                    stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
                    for(profile_serv_index = 0; profile_serv_index < max_num_profile_services; profile_serv_index++)
                    {
                        stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[profile_serv_index] = ILLEGAL_CHANNEL_NUMBER;
                    }

                    profile_serv_list->list_size         = 0;
                    profile_serv_list->num_valid_service = 0;
                    stored_profile_serv_list_info->stored_profile_list_size = 0;
                    status = OK;
                }
            }
        }

        EPGE_DBG(("PROFILE_RemoveAllService::status= %d",status));
        EPGE_EXIT_DBG(("PROFILE_RemoveAllService"));
        return status;
    }

STATUS
    PROFILE_MoveService(_in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, _in_ USHORT from_index, _in_ USHORT to_index)
    {
        STATUS  status     = ERROR;
        USHORT  loop_index = 0;
        USHORT  nv_index   = ILLEGAL_STORED_INDEX;
        STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;
        USHORT pseudo_ch_scratch = ILLEGAL_CHANNEL_NUMBER;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

        EPGE_ENTRY_DBG(("PROFILE_MoveService"));

        if((profile_serv_list != NULL) && (profile_serv_list->in_use == TRUE))
        {
            /* Validation of input params */
            if ((from_index < max_num_profile_services) && (to_index < max_num_profile_services))
            {
                /* Identifying the user of this filter and then get corresponding stored info */
                nv_index = f_stored_profile_index[profile_serv_list->user_id];
                if(nv_index != ILLEGAL_STORED_INDEX)
                {
                    stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
                    if(from_index > to_index)
                    {
                        pseudo_ch_scratch = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[from_index];
                        /* Move services down */
                        for(loop_index = from_index; loop_index > to_index; loop_index--)
                        {
                            stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[loop_index] =
                                                stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[loop_index-1];
                        }
                        stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[to_index] = pseudo_ch_scratch;
                    }
                    else if(from_index < to_index)
                    {
                        pseudo_ch_scratch = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[from_index];
                        /* Move services down */
                        for(loop_index = from_index; loop_index < to_index; loop_index++)
                        {
                            stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[loop_index] =
                                                stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[loop_index+1];
                        }
                        stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[to_index] = pseudo_ch_scratch;
                    }
                    else
                    {
                        EPGE_DBG(("MoveService: source and dest index are equal"));
                    }
                    RefreshFilteredProfileServiceList(profile_serv_list->list_index);
                    status = OK;
                }
            }
        }

        EPGE_DBG(("PROFILE_MoveService status= %d",status));
        EPGE_EXIT_DBG(("PROFILE_MoveService"));

        return status;
    }

STATUS
    PROFILE_SwapService(_in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list, _in_ USHORT index1, _in_ USHORT index2)
    {
        STATUS status = ERROR;
        USHORT pseudo_ch_scratch = ILLEGAL_CHANNEL_NUMBER;
        USHORT nv_index          = ILLEGAL_STORED_INDEX;
        STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

        EPGE_ENTRY_DBG(("PROFILE_SwapService"));

        if((profile_serv_list != NULL) && (profile_serv_list->in_use == TRUE))
        {
            if ((index1 < max_num_profile_services) && (index2 < max_num_profile_services))
            {
                if(index1 != index2)
                {
                    /* Identifying the user of this filter and then get corresponding stored info */
                    nv_index = f_stored_profile_index[profile_serv_list->user_id];
                    if(nv_index != ILLEGAL_STORED_INDEX)
                    {
                        stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
                        pseudo_ch_scratch = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[index1];
                        stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[index1] =
                                                stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[index2];
                        stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[index2] = pseudo_ch_scratch;
                        status = OK;
                    }
                }
                else
                {
                    status = OK;
                    EPGE_DBG(("SwapServices: index are equal "));
                }
            }
        }

        EPGE_DBG(("PROFILE_SwapService status= %d", status));
        EPGE_EXIT_DBG(("PROFILE_SwapService"));
        return status;
    }

STATUS
    PROFILE_Rollback(void)
    {
        STATUS  status      = ERROR;

        EPGE_ENTRY_DBG(("PROFILE_Rollback "));

        status = PopulateProfileServiceListCache(&f_stored_profile_serv_list_info[0]);
        EPGE_DBG(("PROFILE_Rollback:: PopulateProfileServiceListCache: status = %d", status));

        EPGE_EXIT_DBG(("PROFILE_Rollback "));
        return status;
    }

STATUS
    PROFILE_Commit(void)
    {
        STATUS status     = ERROR;
        USHORT list_index = 0;
        USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

        EPGE_ENTRY_DBG(("PROFILE_Commit "));

        for(list_index = 0; list_index < max_profile_service_lists; list_index++)
        {
            status = STORAGE_PutProfileServiceList(&f_stored_profile_serv_list_info[list_index].stored_profile_service_list, list_index);
            if(status != OK)
            {
                break;
            }
        }

        if(status == OK)
        {
            PROFILE_InitialiseUserInfo(TRUE, SERVICE_CACHE_TYPE_MASK_BROADCASTER | SERVICE_CACHE_TYPE_MASK_FTA);
        }

        EPGE_DBG(("PROFILE_Commit:: STORAGE_PutProfileServiceList: status = %d", status));

        EPGE_EXIT_DBG(("PROFILE_Commit "));
        return status;
    }

STATUS
    PROFILE_Init(void)
    {
        STATUS      status   = ERROR;

        EPGE_ENTRY_DBG(("PROFILE_Init "));

        status = PopulateProfileServiceListCache(&f_stored_profile_serv_list_info[0]);
        EPGE_DBG(("PROFILE_Init:: PopulateProfileServiceListCache: status = %d", status));

        EPGE_EXIT_DBG(("PROFILE_Init "));

        return status;
    }

BOOLEAN PROFILE_IsProfileModeActive(void)
{
    BOOLEAN is_profile_mode = FALSE;

    EPGE_ENTRY_DBG(("PROFILE_IsProfileModeActive "));

    if(GetServiceListSizeForActiveProfile() > 0)
    {
        is_profile_mode = TRUE;
    }
    EPGE_EXIT_DBG(("PROFILE_IsProfileModeActive "));

    return is_profile_mode;
}

STATUS PROFILE_GetServiceListForActiveProfile(_out_ DVB_SERVICE_LIST *srv_list)
{
    STATUS   status                = ERROR;
    USHORT   serv_count            = 0;
    USHORT   chan_num              = 0;
    USHORT   serv_index            = 0;
    USHORT   nv_profile_ch_num     = ILLEGAL_CHANNEL_NUMBER;
    USHORT   nv_index              = ILLEGAL_STORED_INDEX;
    USHORT active_userid        = 0;
    LOCATOR  serv_loc              = {0};

    STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    EPGE_ENTRY_DBG(("PROFILE_GetServiceListForActiveProfile "));

    status = ENGAPIStorageGetActiveUser(&active_userid);

    if((status == OK) && (active_userid < EPGE_NV_MAX_NUM_USERS))
    {
        nv_index = f_stored_profile_index[active_userid];
        if(nv_index != ILLEGAL_STORED_INDEX)
        {
            stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
            for(serv_count = 0; serv_count < max_num_profile_services; serv_count++)
            {
                /* Get the channel number from the pseudo channel */
                nv_profile_ch_num = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_count];
                chan_num = (nv_profile_ch_num < BASE_ONS_PROFILE_INDEX)? nv_profile_ch_num :
                                ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_profile_ch_num-BASE_ONS_PROFILE_INDEX);

                /* Getting the service locator for this chan num */
                if (nv_profile_ch_num >= BASE_ONS_PROFILE_INDEX)
                {
                    /* Other Network Service */
                    EPGE_DBG(("PROFILE_GetServiceListForActiveProfile: ch num: %u is ONS", chan_num));
                }
                else
                {
                    status = DVBSIM_GetServiceLocatorFromActualChannelNumber(chan_num, &serv_loc, FALSE);
                    EPGE_DBG(("DVBSIM_GetServiceLocatorFromActualChannelNumber() returned: status: %u", status));

                    if(status == OK)
                    {
                        /* Populating the DVB Service List */
                        EPGE_DBG(("PROFILE_GetServiceListForActiveProfile: populating ser list, ch num: %u", chan_num));
                        srv_list->serv_ref_list[serv_index].serv_ref  = serv_loc.loc.srv_ref;
                        srv_list->serv_ref_list[serv_index].index     = serv_index;
                        serv_index++;
                    }
                }
            }
            srv_list->serv_ref_list_size  = serv_index;
            status = OK;
        }
    }
    else
    {
        EPGE_DBG(("PROFILE_GetServiceListForActiveProfile: ENGAPIStorageGetActiveUser status [%d] and user id = %d",
            status, active_userid));
        status = ERROR;
    }

    EPGE_DBG(("PROFILE_GetServiceListForActiveProfile: status [%d]", status));
    EPGE_EXIT_DBG(("PROFILE_GetServiceListForActiveProfile "));
    return status;
}

BOOLEAN PROFILE_FindServiceInActiveProfile(_in_ LOCATOR *serv_locator)
{
    STATUS  status                = ERROR;
    BOOLEAN serv_found            = FALSE;
    USHORT  serv_count            = 0;
    USHORT  inp_chan_num          = 0;
    USHORT active_userid         = 0;
    USHORT   nv_profile_ch_num    = ILLEGAL_CHANNEL_NUMBER;
    USHORT   nv_index             = ILLEGAL_STORED_INDEX;
    STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    EPGE_ENTRY_DBG(("PROFILE_FindServiceInActiveProfile "));

    status = ENGAPIStorageGetActiveUser (&active_userid);

    if((status == OK) && (active_userid < EPGE_NV_MAX_NUM_USERS))
    {
        status = SERVICEQUERY_GetPseudoChannelNumberFromServLocator(serv_locator, &inp_chan_num);
        if(status == OK)
        {
            nv_index = f_stored_profile_index[active_userid];
            if(nv_index != ILLEGAL_STORED_INDEX)
            {
                stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];
                for(serv_count = 0; serv_count < max_num_profile_services; serv_count++)
                {
                    /* Get the channel number from the pseudo channel */
                    nv_profile_ch_num = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_count];
                    nv_profile_ch_num = (nv_profile_ch_num < BASE_ONS_PROFILE_INDEX)? nv_profile_ch_num :
                                            ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_profile_ch_num-BASE_ONS_PROFILE_INDEX);
                    if(inp_chan_num == nv_profile_ch_num)
                    {
                        serv_found = TRUE;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("PROFILE_FindServiceInActiveProfile: ENGAPIStorageGetActiveUser status [%d] and user id = %d",
            status, active_userid));
        status = ERROR;
    }

    EPGE_DBG(("PROFILE_FindServiceInActiveProfile: servive found: %u", serv_found));
    EPGE_EXIT_DBG(("PROFILE_FindServiceInActiveProfile "));
    return serv_found;
}

/* To check if Profile Service List is enabled in client.h  */
BOOLEAN PROFILE_IsProfileServiceListEnabled( void )
{
    STATUS status = ERROR;
    PROFILE_PROPERTY_INFO* property_list = NULL;
    UBYTE   num_elements  = 0;
    USHORT  property_index = 0;
    BOOLEAN is_enable = FALSE;

    EPGE_ENTRY_DBG((" PROFILE_IsProfileServiceListEnabled "));

    status = CLIENT_GetUserPropertyList(&num_elements,(void**)&property_list);
    if(status == OK)
    {
        for (property_index = 0 ; property_index < num_elements; property_index++)
        {
            if(property_list[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
            {
                is_enable = TRUE;
                break;
            }
        }
    }

    EPGE_DBG(("PROFILE_IsProfileServiceListEnabled: is_enable = %d", is_enable));
    EPGE_EXIT_DBG((" PROFILE_IsProfileServiceListEnabled "));

    return is_enable;
}

/* Reset the corrupted Profile Service List */
void PROFILE_ResetProfileServiceListToDefault( void )
{
    STATUS                     status            = ERROR;
    USHORT                     user_index        = 0;
    USHORT                     ch_index          = 0;
    NVRAM_PROFILE_SERVICE_LIST profile_serv_list = {0};
    PROFILE_PROPERTY_INFO* property_list = NULL;
    USHORT  nvram_index = 0;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    EPGE_ENTRY_DBG((" PROFILE_ResetProfileServiceListToDefault "));

    status = GetProfileServicePropertyInfo(&property_list);

    if(status == OK)
    {
        for (user_index = 0; user_index < EPGE_NV_MAX_NUM_USERS ; user_index++)
        {
            if(property_list->default_value[user_index] != 0)
            {
                status = STORAGE_GetProfileServiceList(&profile_serv_list, nvram_index );
                EPGE_DBG(("PROFILE_ResetProfileServiceListToDefault: STORAGE_GetProfileServiceList status[%d]",status));
                profile_serv_list.user_id =(UBYTE)user_index;
                f_stored_profile_index[user_index] = nvram_index;
                EPGE_DBG(("PROFILE_ResetProfileServiceListToDefault: Service List is required for user-%d", profile_serv_list.user_id));
                for (ch_index = 0; ch_index < max_num_profile_services ; ch_index++)
                {
                    profile_serv_list.pseudo_ch[ch_index] = ILLEGAL_CHANNEL_NUMBER;
                }
                status = STORAGE_PutProfileServiceList(&profile_serv_list, nvram_index );
                EPGE_DBG(("PROFILE_ResetProfileServiceListToDefault: STORAGE_PutProfileServiceList status[%d]",status));
                nvram_index++;
            }
            else
            {
                f_stored_profile_index[user_index] = ILLEGAL_STORED_INDEX;

            }
        }
    }

    EPGE_EXIT_DBG((" PROFILE_ResetProfileServiceListToDefault "));
}

STATUS
    PROFILE_RefreshProfileServiceListOnFTAUpdate(_out_ NVRAM_PROFILE_SERVICE_LIST* profile_serv_list, _out_ BOOLEAN *is_refreshed)
    {
        STATUS  status          = ERROR;
        USHORT  nv_ch_num       = 0;
        USHORT  serv_index      = 0;
        USHORT list_index       = 0;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
        USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

        EPGE_ENTRY_DBG(("PROFILE_RefreshProfileServiceListOnFTAUpdate"));
        EPGE_DBG(("PROFILE_RefreshProfileServiceListOnFTAUpdate: profile_serv_list: %p, is_refreshed: %p",
            profile_serv_list, is_refreshed));

        if((profile_serv_list != NULL) && (is_refreshed != NULL))
        {
            *is_refreshed = FALSE;
            for(list_index = 0; list_index < max_profile_service_lists; list_index++)
            {
                status  = STORAGE_GetProfileServiceList(profile_serv_list, list_index);
                EPGE_DBG(("STORAGE_GetProfileServiceList() returned, status: %u", status));

                if((status == OK) && (profile_serv_list->user_id != ILLEGAL_USER_ID))
                {
                    for (serv_index = 0; serv_index < max_num_profile_services; serv_index++)
                    {
                        nv_ch_num = profile_serv_list->pseudo_ch[serv_index];

                        if (nv_ch_num != ILLEGAL_CHANNEL_NUMBER)
                        {
                            /* Profile Service is FTA channel if stored value is greater than or equal to BASE_ONS_PROFILE_INDEX */
                            if (nv_ch_num >= BASE_ONS_PROFILE_INDEX)
                            {
                                if(ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_ch_num - BASE_ONS_PROFILE_INDEX)
                                    == INVALID_ONS_PSUEDO_CHANNEL_NUMBER)
                                {
                                    profile_serv_list->pseudo_ch[serv_index] = ILLEGAL_CHANNEL_NUMBER;
                                    *is_refreshed = TRUE;
                                }
                            }
                            else
                            {
                                EPGE_DBG(("PROFILE_RefreshProfileServiceListOnFTAUpdate: Profile Service: %u is not FTA", nv_ch_num));
                            }
                        }
                    }
                }
                profile_serv_list++;
            }
        }

        EPGE_DBG(("PROFILE_RefreshProfileServiceListOnFTAUpdate: return status: %u", status));
        EPGE_EXIT_DBG(("PROFILE_RefreshProfileServiceListOnFTAUpdate"));

        return status;
    }

STATUS
    PROFILE_RebuildONSProfileServiceListForNVRAM(NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, BOOLEAN *is_rebuilt)
    {
        STATUS status               = ERROR;
        USHORT count                = 0;
        USHORT nv_ch_num            = 0;
        USHORT new_ons_slot_index   = 0;
        USHORT list_index           = 0;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
        USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

        EPGE_ENTRY_DBG(("PROFILE_RebuildONSProfileServiceListForNVRAM"));
        EPGE_DBG(("PROFILE_RebuildONSProfileServiceListForNVRAM: profile_serv_list: %p, is_rebuilt: %p", profile_serv_list, is_rebuilt));

        if((profile_serv_list != NULL) && (is_rebuilt != NULL))
        {
            *is_rebuilt = FALSE;
            for(list_index = 0; list_index < max_profile_service_lists; list_index++)
            {
                if(profile_serv_list->user_id != ILLEGAL_USER_ID)
                {
                    for(count=0; count < max_num_profile_services; count++)
                    {
                        nv_ch_num = profile_serv_list->pseudo_ch[count];

                        if(nv_ch_num != ILLEGAL_CHANNEL_NUMBER &&
                            nv_ch_num >= BASE_ONS_PROFILE_INDEX)
                        {
                            new_ons_slot_index = ONSIM_GetListIndexOfSlot(nv_ch_num - BASE_ONS_PROFILE_INDEX);
                            if(new_ons_slot_index != INVALID_ONS_SERVICE_INDEX)
                            {
                                profile_serv_list->pseudo_ch[count] = new_ons_slot_index + BASE_ONS_PROFILE_INDEX;
                            }
                            else
                            {
                                profile_serv_list->pseudo_ch[count] = ILLEGAL_CHANNEL_NUMBER;
                            }
                            *is_rebuilt = TRUE;
                        }
                        else
                        {
                            EPGE_DBG(("PROFILE_RebuildONSProfileServiceListForNVRAM: channel num: %u is not other nw service", nv_ch_num));
                        }
                    }
                }
                profile_serv_list++;
            }
        }

        EPGE_DBG(("PROFILE_RebuildONSProfileServiceListForNVRAM: return status: %u", status));
        EPGE_EXIT_DBG(("PROFILE_RebuildONSProfileServiceListForNVRAM"));

        return status;
    }

STATUS
    PROFILE_PutAllServiceLists(NVRAM_PROFILE_SERVICE_LIST *profile_serv_list)
{
    STATUS status = ERROR;
    USHORT list_index           = 0;
    USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

    EPGE_ENTRY_DBG(("PROFILE_PutAllServiceLists"));
    EPGE_DBG(("PROFILE_PutAllServiceLists: profile_serv_list: %p", profile_serv_list));

    if(profile_serv_list != NULL)
    {
        for(list_index = 0; list_index < max_profile_service_lists; list_index++)
        {
            status |= STORAGE_PutProfileServiceList(profile_serv_list, list_index);
            profile_serv_list++;
            if(status != OK)
            {
                break;
            }
        }
    }

    EPGE_DBG(("PROFILE_PutAllServiceLists: return status: %u", status));
    EPGE_EXIT_DBG(("PROFILE_PutAllServiceLists"));
    return status;
}

void PROFILE_InitialiseUserInfo(BOOLEAN flush, ULONG source_mask)
{
    STATUS status = ERROR;
    BOOLEAN is_source_mask_valid = FALSE;
    USHORT list_index = 0;
    USHORT user_mask = 0;
    NVRAM_PROFILE_SERVICE_LIST profile_serv_list = {0};
    USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

    EPGE_ENTRY_DBG(("PROFILE_InitialiseUserInfo"));

    if((source_mask & SERVICE_CACHE_TYPE_MASK_BROADCASTER) == SERVICE_CACHE_TYPE_MASK_BROADCASTER)
    {
        is_source_mask_valid = TRUE;
        if(flush == TRUE)
        {
            DVBSIM_ResetUserInfo(USER_INFO_PROFILE_SERVICE_RESET_MASK);
        }
    }

    if((source_mask & SERVICE_CACHE_TYPE_MASK_FTA) == SERVICE_CACHE_TYPE_MASK_FTA)
    {
        is_source_mask_valid = TRUE;
        if(flush == TRUE)
        {
            ONSIM_ResetUserInfo(USER_INFO_PROFILE_SERVICE_RESET_MASK);
        }
    }

    if(is_source_mask_valid == TRUE)
    {
        for(list_index = 0; list_index < max_profile_service_lists; list_index++)
        {
            status = STORAGE_GetProfileServiceList(&profile_serv_list, list_index);
            if(status == OK)
            {
                switch(profile_serv_list.user_id)
                {
                    case 0:
                        user_mask = USER_INFO_PROFILE_ID_0_MASK;
                        break;

                    case 1:
                        user_mask = USER_INFO_PROFILE_ID_1_MASK;
                        break;

                    case 2:
                        user_mask = USER_INFO_PROFILE_ID_2_MASK;
                        break;

                    case 3:
                        user_mask = USER_INFO_PROFILE_ID_3_MASK;
                        break;

                    case 4:
                        user_mask = USER_INFO_PROFILE_ID_4_MASK;
                        break;

                    default:
                        user_mask = 0;
                        EPGE_ERROR_DBG(("PROFILE_InitialiseUserInfo: Invalid user id "));
                        break;
                }

                if(user_mask != 0)
                {
                    UpdateUserInfo(source_mask, &profile_serv_list, user_mask);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("PROFILE_InitialiseUserInfo: Unable to get"
                    " Profile Service List from NVRAM "));
                break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("PROFILE_InitialiseUserInfo: Invalid source_mask "));
    }

    EPGE_DBG(("PROFILE_InitialiseUserInfo: status [%d] ", status));
    EPGE_EXIT_DBG(("PROFILE_InitialiseUserInfo"));
}

STATUS PROFILE_CheckIfPseudoChIsInProfileServiceList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE fav_user_id,
                                                     _out_ BOOLEAN *found)
{
  	STATUS status              = ERROR;
    USHORT serv_count          = 0;
    USHORT nv_index            = ILLEGAL_STORED_INDEX;
    USHORT nv_profile_ch_num   = ILLEGAL_CHANNEL_NUMBER;
    USHORT max_profile_service = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
    STORED_PROFILE_SERVICE_LIST_INFO *stored_profile_serv_list_info = NULL;

    EPGE_ENTRY_DBG(("PROFILE_CheckIfPseudoChIsInProfileServiceList"));

    if((found != NULL) && (fav_user_id != ILLEGAL_USER_ID) && (fav_user_id != ALL_USER_ID))
    {
        nv_index = f_stored_profile_index[fav_user_id];
        EPGE_DBG(("PROFILE_CheckIfPseudoChIsInProfileServiceList : fav_user_id[%d] nv_index[%d] ", fav_user_id, nv_index));

        if(nv_index != ILLEGAL_STORED_INDEX)
        {
            stored_profile_serv_list_info = &f_stored_profile_serv_list_info[nv_index];

            for(serv_count = 0; serv_count < max_profile_service; serv_count++)
            {
                nv_profile_ch_num = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_count];
                nv_profile_ch_num = (nv_profile_ch_num < BASE_ONS_PROFILE_INDEX)? nv_profile_ch_num :
                                     ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_profile_ch_num-BASE_ONS_PROFILE_INDEX);

                if(pseudo_ch == nv_profile_ch_num)
                {
                    *found = TRUE;
                    break;
                }
            }
            status = OK;
        }
    }
    EPGE_EXIT_DBG(("PROFILE_CheckIfPseudoChIsInProfileServiceList: return status [%d]", status));

    return status;
}

BOOLEAN PROFILE_IsProfileServiceListSupported(_in_ UBYTE fav_user_id)
{
    BOOLEAN is_profile_mode = FALSE;
    USHORT  nv_index        = ILLEGAL_STORED_INDEX;

    EPGE_ENTRY_DBG(("PROFILE_IsProfileServiceListSupported "));

    nv_index = f_stored_profile_index[fav_user_id];

    if(nv_index != ILLEGAL_STORED_INDEX)
    {
        is_profile_mode = TRUE;
    }

    EPGE_EXIT_DBG(("PROFILE_IsProfileServiceListSupported() is_profile_mode[%d] ", is_profile_mode));

    return is_profile_mode;
}

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

STATUS PROFILE_HandleStatusChange(_in_ ULONG event, _in_ void* payload)
{
    STATUS status  = ERROR;
    BOOLEAN is_allowed = FALSE;
    BOOLEAN notify	   = TRUE;

    EPGE_ENTRY_DBG(("PROFILE_HandleStatusChange"));

        is_allowed = (f_viewing_time_control.status == VIEWING_TIME_STATUS_ALLOWED);

#ifdef FEATURE_AUTO_FAVOURITES
        AUTOFAVOURITES_HandleViewingStateChange(is_allowed);
#endif

    if(is_allowed == FALSE)
    {
        /* Status is changed to BLOCKED */
        /* So, exit interactive application if it is active */
        if(ENGAPIStatesGetApplicationType() == A_ITV)
        {
            EPGE_DBG(("PROFILE_HandleStatusChange: ITV is active"));
            ENGAPIAppStateSetLastITVExitEvent(AP_EV_MISC_PROFILE_VIEWING_STATUS_CHANGE);
            status = ApplicationExitInteractive();
            EPGE_DBG(("ApplicationExitInteractive status [%d]", status));
            notify = FALSE;
        }
    }
    if((f_notify_viewing_time_status_handler != NULL) && (notify == TRUE))
    {
        f_notify_viewing_time_status_handler(f_viewing_time_control.status);
        EPGE_DBG(("PROFILE_HandleStatusChange: Notification status[%d]", f_viewing_time_control.status));
    }
    else
    {
        EPGE_DBG(("PROFILE_HandleStatusChange: Listener not registered and interactive application is not active"));
    }
    EPGE_EXIT_DBG(("PROFILE_HandleStatusChange: return status [%d]", status));

    return status;
}

/********************************Internal static function **************************************/
/*Function to changes Viewing Time State*/
static STATUS ChangeViewingTimeState(_in_ VIEWING_TIME_STATE new_state)
{
	STATUS status = ERROR;

	EPGE_DBG(("ChangeViewingTimeState: new_state: %u", new_state));

	f_viewing_time_control.previous_state	=	f_viewing_time_control.current_state;
	f_viewing_time_control.current_state	=	new_state;

	EPGE_DBG(("state change: from %d state to %d state",
									f_viewing_time_control.previous_state,
									f_viewing_time_control.current_state));

	if(new_state < VIEWING_TIME_STATE_INVALID)
	{
		EPGE_DBG(("ChangeViewingTimeState: calling state handler"));
		status = f_Viewing_time_state_handlers[new_state]();
	}
	else
	{
		EPGE_DBG(("ChangeViewingTimeState: invalid state"));
	}

	EPGE_DBG(("ChangeViewingTimeState: return status: %u", status));

	return status;
}


static STATUS InitStateHandler(void)
{
    STATUS status = ERROR;

    VIEWING_TIME_STATE next_state = VIEWING_TIME_STATE_INVALID;

    EPGE_DBG(("InitStateHandler"));

    if((f_viewing_time_control.duration < MAX_VIEWING_TIME) && (f_viewing_time_control.duration > 0))
    {
        /* Transit from INIT to ACTIVE state */
        next_state = VIEWING_TIME_STATE_ACTIVE;
    }
    else
    {
        /* Transit from INIT to IN ACTIVE state */
        next_state = VIEWING_TIME_STATE_INACTIVE;
    }

    status = ChangeViewingTimeState(next_state);

    EPGE_DBG(("InitStateHandler: Return status[%d]", status));

    return status;
}

static STATUS ActiveStateHandler(void)
{
	STATUS status = ERROR;

	status = HandleViweingTimer();

	EPGE_DBG(("ActiveStateHandler: Return status[%d]", status));
	return status;
}

/* InactiveStateHandler will call if viewing duration is 24 hrs/0 hrs and
VIEWING_TIME_STATUS_ALLOWED/VIEWING_TIME_STATUS_BLOCKED notification will send
respectively if last notification should not be same */
static STATUS InactiveStateHandler(void)
{
    STATUS status = OK;
    VIEWING_TIME_STATUS	last_status = VIEWING_TIME_STATUS_NONE;

    last_status = f_viewing_time_control.status;

    if(f_viewing_time_control.duration >= MAX_VIEWING_TIME)
    {
        f_viewing_time_control.status = VIEWING_TIME_STATUS_ALLOWED;
    }
    else if(f_viewing_time_control.duration == 0)
    {
        f_viewing_time_control.status = VIEWING_TIME_STATUS_BLOCKED;
    }
    else
    {
        status = ERROR;
    }

    StopViweingTimer();
    if(last_status != f_viewing_time_control.status)
    {
        status = NotifyViewingTimeStatus();
    }

    EPGE_DBG(("InactiveStateHandler: Return status[%d]", status));
    return status;
}

static STATUS StartViweingTimer(ULONG time_duration)
{
    STATUS status = ERROR;

    EPGE_DBG(("StartViweingTimer: time_duration: %u", time_duration));
	StopViweingTimer();

    f_viewing_timer.delay      = time_duration;
    f_viewing_timer.timer_proc = ViewingTimerCallback;
    f_viewing_timer.userdata   = NULL;

    status = TIMEUTIL_SetTimer(&f_viewing_timer);

    EPGE_DBG(("StartViweingTimer: Return status[%d]", status));
    return status;
}


static void StopViweingTimer(void)
{
	EPGE_DBG(("StopViweingTimer"));

	if((TIMEUTIL_IsTimerRunning(&f_viewing_timer)) == TRUE)
	{
		TIMEUTIL_ClearTimer(&f_viewing_timer);
	}
}

static STATUS HandleViweingTimer(void)
{
	NDS_TIME current_time = { 0 };
	LONG time_diff = 0;
	STATUS status = ERROR;
	VIEWING_TIME_STATUS 	last_status = VIEWING_TIME_STATUS_NONE;
	ULONG overlap_time_diff = 0;

    if(APIGetLocalNdsCurrentTime(&current_time) == OK)
    {

        EPGE_DBG(("HandleViweingTimer: Current time[%lu],start time[%lu],duration[%lu]",
                            current_time.mutc, f_viewing_time_control.start_time, f_viewing_time_control.duration));

    	last_status = f_viewing_time_control.status;

    	/* Calculate the time diff. b/w current time and viewing start time */
    	if(current_time.mutc < f_viewing_time_control.start_time)
    	{
    		if(((f_viewing_time_control.start_time + f_viewing_time_control.duration)/SECONDS_PER_DAY) == 0)
    		{
    			/*if current time is lesser than period start time. eg: current time is 20:00 and start time is 22:00
    			then viewing time status is Blocked and start timer to allow viewing*/
    			time_diff = f_viewing_time_control.start_time - current_time.mutc;
    			f_viewing_time_control.status = VIEWING_TIME_STATUS_BLOCKED;
    			status = OK;
    			EPGE_DBG(("HandleViweingTimer:Current Time less than Start time:time_diff[%d]",time_diff));
    		}
    		else
    		{
    			/*Day overlapping found (cross day boundary)*/
    			EPGE_DBG(("HandleViweingTimer: Day overlapping found"));

    			overlap_time_diff = ((f_viewing_time_control.start_time + f_viewing_time_control.duration)%SECONDS_PER_DAY);

    			EPGE_DBG(("HandleViweingTimer: overlap_time_diff[%lu] ", overlap_time_diff));

    			time_diff = (overlap_time_diff - current_time.mutc);
    			if(time_diff > 0)
    			{
    				f_viewing_time_control.status = VIEWING_TIME_STATUS_ALLOWED;
    				status = OK;
    			}
    			else
    			{
    				time_diff = f_viewing_time_control.start_time - current_time.mutc;
    				f_viewing_time_control.status = VIEWING_TIME_STATUS_BLOCKED;
    				status = OK;
    			}
    			EPGE_DBG(("HandleViweingTimer:Day overlapping found :time_diff[%lu] ", time_diff));
    		}
    		EPGE_DBG(("HandleViweingTimer:Current Viewing Time Status[%d]", f_viewing_time_control.status));
    	}
    	else
    	{
    		/*if current time is greater than period start time. eg: current time is 21:00  and start time is 09:00
    		  then viewing time status is Allowed and start timer to block viewing*/
    		time_diff =  (f_viewing_time_control.start_time + f_viewing_time_control.duration) - current_time.mutc;
    		EPGE_DBG(("HandleViweingTimer:Current Time Greater than or Equal to Start time:time_diff[%d]",time_diff));
    		if(time_diff > 0)
    		{
    			f_viewing_time_control.status = VIEWING_TIME_STATUS_ALLOWED;
    			status = OK;
    		}
    		else
    		{
    			time_diff = (SECONDS_PER_DAY - current_time.mutc) + f_viewing_time_control.start_time;
    			f_viewing_time_control.status = VIEWING_TIME_STATUS_BLOCKED;
    			status = OK;
    		}
    		EPGE_DBG(("HandleViweingTimer:Current Viewing Time Status[%d]",f_viewing_time_control.status));
    	}

    	if(status == OK)
    	{
    		status = StartViweingTimer(time_diff);

    		if((status == OK) &&(last_status != f_viewing_time_control.status))
    		{
    			status = NotifyViewingTimeStatus();
    		}
    	}
    }

	EPGE_DBG(("HandleViweingTimer: Return status[%d]", status));

	return status;
}

static STATUS ViewingTimerCallback(TIMEUTIL_TIMER *timer)
{
    STATUS status = ERROR;

	EPGE_DBG(("ViewingTimerCallback"));

	status = HandleViweingTimer();

	return(OK);
}



/*StatusNotification*/
static STATUS NotifyViewingTimeStatus()
{
    STATUS status  = ERROR;
    USHORT user_id = 0;

    status = APISendSelfEvent(AP_EV_MISC_PROFILE_VIEWING_STATUS_CHANGE, &user_id, sizeof(user_id));

    EPGE_DBG(("NotifyViewingTimeStatus returns [%d] ",status));

    return status;
}

BOOLEAN IsValidViewingTimeInfo(_in_ VIEWING_TIME_INFO info)
{
	BOOLEAN is_valid = FALSE;

	is_valid = APPBASE_IsValidTime(info.start_time);
	is_valid = (is_valid) && ((info.duration <= (HOURS_PER_DAY * MINUTES_PER_HOUR)) ? TRUE : FALSE);

	return is_valid;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
/* Refresh the Profile Service List in the NVRAM on BAT/NIT Table update */
static STATUS
    RefreshProfileServiceListOnBroadcasterUpdate(void)
    {
        STATUS                  status              =   ERROR;
        BOOLEAN                 is_refreshed        =   FALSE;
        BOOLEAN                 is_ch_present       =   FALSE;
        USHORT                  list_index          =   0;
        USHORT                  serv_index          =   0;
        USHORT                  ch_index_number     =   0;
        USHORT                  nv_ch_num           =   0;
        NVRAM_PROFILE_SERVICE_LIST profile_serv_list = {0};
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
        USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

        EPGE_DBG(("RefreshProfileServiceListOnBroadcasterUpdate"));

        for(list_index = 0; list_index < max_profile_service_lists; list_index++)
        {
            status  = STORAGE_GetProfileServiceList(&profile_serv_list, list_index);
            EPGE_DBG(("STORAGE_GetProfileServiceList() returned, status: %u", status));
            if (status == OK)
            {
                if(profile_serv_list.user_id != ILLEGAL_USER_ID)
                {
                    for (serv_index = 0; serv_index < max_num_profile_services; serv_index++)
                    {
                        nv_ch_num = profile_serv_list.pseudo_ch[serv_index];

                        if (nv_ch_num != ILLEGAL_CHANNEL_NUMBER && nv_ch_num < BASE_ONS_PROFILE_INDEX)
                        {
                            /* Check if the pseudo channel number represents own network service (BAT Service) */
                            /* Service is BAT channel if stored value is lesser than BASE_ONS_PROFILE_INDEX */
                            DVBSIM_CheckIfPseudoChIsInTable(nv_ch_num, &is_ch_present, &ch_index_number, FALSE);
                            /* If service is not in the BAT table invalidate the channel number in NVRAM favorite service list */
                            if ((is_ch_present == FALSE) && CLIENT_IsBATServicesSubsetOfOtherNetwork() == TRUE)
                            {
                                if(ONSIM_GetSlotIndexFromChannelNumber(nv_ch_num, FALSE) != INVALID_ONS_SERVICE_INDEX)
                                {
                                    is_ch_present = TRUE;
                                }
                            }

                            if (is_ch_present == FALSE)
                            {
                                EPGE_DBG(("Profile Service [No = %d] deleted !!!", nv_ch_num));

                                is_refreshed = TRUE;
                                profile_serv_list.pseudo_ch[serv_index] = ILLEGAL_CHANNEL_NUMBER;
                            }
                        }
                    }
                    if (is_refreshed == TRUE)
                    {
                        EPGE_DBG(("RefreshProfileServiceListOnBroadcasterUpdate: is_refreshed = TRUE, updating NVRAM"));
                        is_refreshed = FALSE;
                        status  = STORAGE_PutProfileServiceList(&profile_serv_list, list_index);
                        EPGE_DBG(("STORAGE_PutProfileServiceList() returned, status: %u", status));
                        PROFILE_Rollback();
                    }
                    else
                    {
                        EPGE_DBG(("RefreshProfileServiceListOnBroadcasterUpdate: is_refreshed = FALSE, not updating NVRAM"));
                    }
                }
            }
            else
            {
                break;
            }
        }

        EPGE_DBG(("RefreshProfileServiceListOnBroadcasterUpdate: return status: %u", status));

        return status;
    }



static STATUS
    GetNewFilteredProfileServiceList(_out_ UBYTE *profile_serv_list_index)
    {
        STATUS      status              = ERROR;
        UBYTE       list_index          = 0;
        UBYTE       max_filtered_lists  = EPGE_MAX_FILTERED_PROFILE_SERVICE_LIST;

        for(list_index = 0; list_index < max_filtered_lists; list_index++)
        {
            if(!f_filt_profile_serv_list[list_index].in_use)
            {
                *profile_serv_list_index = list_index;
                status              = OK;
                break;
            }
        }

        EPGE_DBG(("GetNewFilteredProfileServiceList: Return status: %u profile_serv_list_index: %d",
            status, *profile_serv_list_index));

        return status;
    }

static BOOLEAN IsProfileServiceAvailable(USHORT pcn)
{
    BOOLEAN available = FALSE;

    if (pcn >= BASE_ONS_PROFILE_INDEX)
        available = ONSIM_IsServiceAvailable(pcn - BASE_ONS_PROFILE_INDEX);
    else
        available = DVBSIM_IsServiceAvailable(pcn);

    return available;
}

static BOOLEAN
    IsServiceNeedToAddInFilteredProfileServiceList(_in_ USHORT nv_profile_ch_num, _in_ ULONG network_type,
                                                    _in_ EPG_SERVICE_LIST_FILTER *bat_filter , _in_ EPG_SERVICE_LIST_FILTER *ons_filter)
    {
        STATUS              status                  = ERROR;
        BOOLEAN             add_to_filtered_list    = FALSE;
        SERVICE_CHANNEL_NUM channel_num             = ILLEGAL_CHANNEL_NUMBER;


        channel_num    = (nv_profile_ch_num < BASE_ONS_PROFILE_INDEX)? nv_profile_ch_num :
                            ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_profile_ch_num -BASE_ONS_PROFILE_INDEX);

        EPGE_DBG(("IsServiceNeedToAddInFilteredProfileServiceList: channel_num[%d]",
            channel_num));
        if(nv_profile_ch_num < BASE_ONS_PROFILE_INDEX )
        {
            if((network_type & NETWORK_TYPE_MASK_BROADCASTER) == NETWORK_TYPE_MASK_BROADCASTER)
            {
                status = SERVICEQUERY_ProcessServiceBasedOnChannelNum(channel_num, bat_filter, SERVICE_BELONGS_TO_BROADCASTER, &add_to_filtered_list);
            }
        }
        else
        {
            if((network_type & NETWORK_TYPE_MASK_OTHER) == NETWORK_TYPE_MASK_OTHER)
            {
                status = SERVICEQUERY_ProcessServiceBasedOnChannelNum(channel_num, ons_filter, SERVICE_BELONGS_TO_FTA, &add_to_filtered_list);
            }
        }

        EPGE_DBG(("IsServiceNeedToAddInFilteredProfileServiceList: match_status[%d]",
            add_to_filtered_list));

        return add_to_filtered_list;
    }


static STATUS PopulateFilteredProfileServiceList(_in_ UBYTE profile_serv_list_index,
    _in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count)
{
    STATUS status = ERROR;
    UBYTE user_id = 0;
    USHORT list_index = 0;
    USHORT serv_index = 0;
    USHORT nv_profile_ch_num = 0;
    USHORT count = 0;
    USHORT num_valid_service = 0;
    BOOLEAN add = FALSE;
    ULONG network_type = NETWORK_TYPE_MASK_UNKNOWN;

    EPG_SERVICE_LIST_FILTER bat_filter = {0};
    EPG_SERVICE_LIST_FILTER ons_filter = {0};
    NVRAM_PROFILE_SERVICE_LIST *nv_profile_serv_list = NULL;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
    USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

    EPGE_DBG(("PopulateFilteredProfileServiceList: profile_serv_list_index: %u, srv_filter: %p",
        profile_serv_list_index, srv_filter));

    memset(&f_filt_profile_serv_list[profile_serv_list_index], 0, sizeof(FILTERED_PROFILE_SERVICE_LIST));

    status = FAVOURITES_GetUserIDFromFavouriteUserIDMask(srv_filter[0].fav_user_id_mask, &user_id);
    EPGE_DBG(("FAVOURITES_GetUserIDFromFavouriteUserIDMask: Returned: status: %u", status));
    if(user_id == ALL_USER_ID)
    {
        /* ALL_USER_ID is not supported for profile service */
        status = ERROR;
    }

    status |= SERVICEQUERY_GetEPGServiceListFilterDetails(srv_filter, filter_count,
        &network_type, &bat_filter, &ons_filter);

    if(status == OK)
    {
        EPGE_DBG(("PopulateFilteredProfileServiceList: List Type:%d, List Sub Type:%d",
            srv_filter[0].list_type, srv_filter[0].list_sub_type));
        switch (srv_filter[0].list_type)
        {
        case EPG_SERVICE_LIST_TYPE_AUTO:
            EPGE_DBG(("PopulateFilteredProfileServiceList: List Type: AUTO"));
            for (list_index = 0; list_index < max_profile_service_lists; list_index++)
            {
                count = 0;
                nv_profile_serv_list = &f_stored_profile_serv_list_info[list_index].stored_profile_service_list;
                if(nv_profile_serv_list->user_id == user_id)
                {
                    for (serv_index = 0; serv_index < max_num_profile_services; serv_index++)
                    {
                        nv_profile_ch_num = nv_profile_serv_list->pseudo_ch[serv_index];
                        EPGE_DBG(("PopulateFilteredProfileServiceList: profile_ch_num[%d] user_id[%d]",
                            nv_profile_ch_num, nv_profile_serv_list->user_id));

                        if (nv_profile_ch_num != ILLEGAL_CHANNEL_NUMBER)
                        {
                            if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL) ||
                                (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID &&
                                IsProfileServiceAvailable(nv_profile_ch_num) == TRUE))
                            {
                                add = IsServiceNeedToAddInFilteredProfileServiceList(nv_profile_ch_num,
                                    network_type, &bat_filter, &ons_filter);

                                if (add == TRUE)
                                    f_filt_profile_serv_list[profile_serv_list_index].cache_index[count++] = serv_index;
                            }
                        }
                    }
                    num_valid_service = count;
                    break;
                }
            }
            break;

        case EPG_SERVICE_LIST_TYPE_UNIQUE:
        case EPG_SERVICE_LIST_TYPE_MANUAL:
            EPGE_ERROR_DBG(("PopulateFilteredProfileServiceList: List Type not supported"));
            break;

        default:
            EPGE_ERROR_DBG(("PopulateFilteredProfileServiceList: List Type: Unknown"));
            break;
        }

        EPGE_DBG(("PopulateFilteredProfileServiceList: Filter List Size:%d num_service:%d",
            count, num_valid_service));
        f_filt_profile_serv_list[profile_serv_list_index].list_size = count;
        f_filt_profile_serv_list[profile_serv_list_index].num_valid_service = num_valid_service;
        f_filt_profile_serv_list[profile_serv_list_index].in_use = TRUE;
        f_filt_profile_serv_list[profile_serv_list_index].list_index = profile_serv_list_index;
        f_filt_profile_serv_list[profile_serv_list_index].list_type = (UBYTE)srv_filter[0].list_type;
        f_filt_profile_serv_list[profile_serv_list_index].list_sub_type = (UBYTE)srv_filter[0].list_sub_type;
        f_filt_profile_serv_list[profile_serv_list_index].user_id = user_id;
        f_filt_profile_serv_list[profile_serv_list_index].filter_count = filter_count;

        memcpy(&(f_filt_profile_serv_list[profile_serv_list_index].service_filter), srv_filter,
            (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));
    }

    EPGE_DBG(("PopulateFilteredProfileServiceList: Return status: %u", status));
    return status;
}

static void
    RefreshFilteredProfileServiceList(_in_ UBYTE list_index)
    {
        UBYTE                           filter_count = 0;
        EPG_SERVICE_LIST_FILTER         service_filter[EPGE_MAX_FILTER_COUNT];

        EPGE_DBG(("RefreshFilteredProfileServiceList: list_index: %u", list_index));
        filter_count = f_filt_profile_serv_list[list_index].filter_count;
        memcpy(service_filter, &(f_filt_profile_serv_list[list_index].service_filter), (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

        PopulateFilteredProfileServiceList(list_index, service_filter, filter_count);
    }

/* This function will re-arrange all the services of the list by removing any illegal channels in between */
static void
    AutoArrangeStoredProfileServiceList(_in_out_ STORED_PROFILE_SERVICE_LIST_INFO* stored_profile_serv_list_info)
{
    BOOLEAN free_slot_available = FALSE;
    USHORT free_slot            = 0;
    USHORT arranged_size        = 0;
    USHORT serv_index           = 0;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    /* Finding the first free slot in the stored list */
    for(serv_index = 0; serv_index< max_num_profile_services; serv_index++)
    {
        if(stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_index] == ILLEGAL_CHANNEL_NUMBER)
        {
            free_slot           = serv_index;
            free_slot_available = TRUE;
            break;
        }
        else
        {
            arranged_size++;
        }
    }

    if(free_slot_available == TRUE)
    {
        while(arranged_size < stored_profile_serv_list_info->stored_profile_list_size)
        {
            serv_index++;
            if(serv_index == EPGE_NV_MAX_NUM_PROFILE_SERVICES)
            {
                break;
            }
            if(stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_index] != ILLEGAL_CHANNEL_NUMBER)
            {
                stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[free_slot++] = stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_index];
                stored_profile_serv_list_info->stored_profile_service_list.pseudo_ch[serv_index]  = ILLEGAL_CHANNEL_NUMBER;
                arranged_size++;
            }
        }
    }
}

static void
    CheckIfChannelPresentInProfileServiceList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _out_ BOOLEAN *found,
                                            _out_ USHORT *profile_serv_index, _in_ FILTERED_PROFILE_SERVICE_LIST *profile_serv_list)
    {
        USHORT              count                   = 0;
        SERVICE_CHANNEL_NUM channel_num             = ILLEGAL_CHANNEL_NUMBER;

        for(count = 0; count < profile_serv_list->list_size; count++)
        {
            PROFILE_GetChannelNumberFromServiceIndex(count, &channel_num, profile_serv_list);
            if(pseudo_ch == channel_num)
            {
                *profile_serv_index  = count;
                *found               = TRUE;
                break;
            }
        }
    }


static STATUS
    PopulateProfileServiceListCache(_in_out_ STORED_PROFILE_SERVICE_LIST_INFO *info)
    {
        STATUS    status      = ERROR;
        USHORT    count       = 0;
        USHORT    list_index  = 0;
        USHORT    user_index  = 0;
        USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
        USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

        for (user_index = 0; user_index < EPGE_NV_MAX_NUM_USERS ; user_index++)
        {
            f_stored_profile_index[user_index] = ILLEGAL_STORED_INDEX;
        }

        for(list_index = 0; list_index < max_profile_service_lists; list_index++)
        {
            memset(info, 0, sizeof(STORED_PROFILE_SERVICE_LIST_INFO));

            status = STORAGE_GetProfileServiceList(&info->stored_profile_service_list, list_index);
            if(status == OK)
            {
                if(info->stored_profile_service_list.user_id != ILLEGAL_USER_ID)
                {
                    f_stored_profile_index[info->stored_profile_service_list.user_id] = list_index;
                    for(count = 0; count < max_num_profile_services; count++)
                    {
                        if(info->stored_profile_service_list.pseudo_ch[count] != ILLEGAL_CHANNEL_NUMBER)
                        {
                            info->stored_profile_list_size++;
                        }
                    }
                }
                info++;
            }
            else
            {
                break;
            }
        }
        return status;
    }

static STATUS
    GetProfileServicePropertyInfo(PROFILE_PROPERTY_INFO** property_info)
{
    STATUS status = ERROR;
    PROFILE_PROPERTY_INFO* property_list = NULL;
    UBYTE   num_elements  = 0;
    USHORT  property_index = 0;

    status = CLIENT_GetUserPropertyList(&num_elements,(void**)&property_list);
    if(status == OK)
    {
        status = ERROR;
        for (property_index = 0 ; property_index < num_elements; property_index++)
        {
            if(property_list[property_index].property_id == PROPERTY_ID_PROFILE_SERVICES)
            {
                status = OK;
                *property_info = &property_list[property_index];
                break;
            }
        }
    }

    return status;
}

/* Function to get Profile service list size for active profile */
USHORT GetServiceListSizeForActiveProfile(void)
{
    STATUS  status                = ERROR;
    USHORT  list_size             = 0;
    USHORT  nv_index              = ILLEGAL_STORED_INDEX;
    USHORT active_userid         = 0;

    status = ENGAPIStorageGetActiveUser(&active_userid);

    if((status == OK) && (active_userid < EPGE_NV_MAX_NUM_USERS))
    {
        nv_index = f_stored_profile_index[active_userid];
        if(nv_index != ILLEGAL_STORED_INDEX)
        {
            list_size = f_stored_profile_serv_list_info[nv_index].stored_profile_list_size;
        }
    }

    return list_size;
}

/* Function to update Profile Service User Info for Broadcaster services */
void UpdateUserInfo(ULONG source_mask, NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, USHORT user_mask)
{
    BOOLEAN channel_found = FALSE;
    USHORT serv_index = 0;
    USHORT pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
    USHORT bat_index = 0;
    USHORT ons_slot_index = INVALID_ONS_SERVICE_INDEX;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;

    for(serv_index = 0; serv_index < max_num_profile_services; serv_index++)
    {
        pseudo_ch = profile_serv_list->pseudo_ch[serv_index];
        if(pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
        {
            if(pseudo_ch < BASE_ONS_PROFILE_INDEX)
            {
                if((source_mask & SERVICE_CACHE_TYPE_MASK_BROADCASTER) == SERVICE_CACHE_TYPE_MASK_BROADCASTER)
                {
                    /*  Broadcaster services) */
                    DVBSIM_CheckIfPseudoChIsInTable(pseudo_ch, &channel_found, &bat_index, FALSE);
                    if(channel_found == TRUE)
                    {
                        DVBSIM_UpdateUserInfo(bat_index, user_mask);
                    }
                }
            }
            else
            {
                if((source_mask & SERVICE_CACHE_TYPE_MASK_FTA) == SERVICE_CACHE_TYPE_MASK_FTA)
                {
                    /* ONS */
                    ons_slot_index = pseudo_ch - BASE_ONS_PROFILE_INDEX;
                    ONSIM_UpdateUserInfo(ons_slot_index, user_mask);
                }
            }
        }
    }
}

#ifdef _DEBUG
/* Please do not delete this debug API */
void PrintProfileServiceList(void)
{
    USHORT  count = 0;
    USHORT  list_count = 0;
    USHORT  size_count = 0;
    USHORT  pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    USHORT  user_id = ILLEGAL_USER_ID;
    USHORT max_num_profile_services = EPGE_NV_MAX_NUM_PROFILE_SERVICES;
    USHORT max_profile_service_lists = EPGE_NV_MAX_NUM_PROFILES_WITH_SERVICE_LIST;

    for (list_count = 0; list_count< max_profile_service_lists; list_count++)
    {
        user_id = f_stored_profile_serv_list_info[list_count].stored_profile_service_list.user_id;
        EPGE_DBG(("****************************************"));
        EPGE_DBG(("Profile Service List for user id as in NVRAM = %d", user_id));
        for (count = 0; count< max_num_profile_services; count++)
        {
            pseudo_channel = f_stored_profile_serv_list_info[list_count].stored_profile_service_list.pseudo_ch[count];
            if (pseudo_channel!= ILLEGAL_CHANNEL_NUMBER)
            {
                EPGE_DBG(("Pseudo Channel[%d] = %d", count, pseudo_channel));
                size_count++;
            }
        }
        EPGE_DBG(("Total Services in Profile List: %d", size_count));
        EPGE_DBG(("****************************************"));
    }
}
#endif
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

