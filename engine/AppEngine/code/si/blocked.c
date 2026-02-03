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
*  Task/Module Name    :  XTV Application engine Blocked services module      *
*  File Name           :  Blocked.c                                           *
*  Author              :  Latish G                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with blocked services             *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.19  $$Author:   adityaa  $$Date:   Apr 12 2007 14:49:08  $   *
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

/* Application includes */
#include "appbase.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "blocked.h"
#include "appevent.h"
#include "stream.h"
#include "parental.h"
#include "videoguard.h"
#include "onsim.h"
#include "autofav.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "purchase.h"
#include "xtvsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "system.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "epgads.h"
#include "dlna.h"
#ifndef ENABLE_EMD_SUPPORT
#include "sdbmadapter.h"
#endif
#include "clientdef.h"
#include "context.h"
#include "timebasedblock.h"
#include "sdbm.h"
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

/* BEGIN_IRIS_LIVE  */
/* PURPOSE:  To handle channel block notify to IRIS-WRAPPER and IRIS-SDK Client */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
#include "api_dai_sdk.h"
#endif
/* END_IRIS_LIVE  */

/* For Logging */
#include "applog.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#if (defined _DEBUG  || defined WIN32)
         #define EPGE_DBG(params)   EPGE_BLOCKED_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static FILTERED_BLOCKED_LIST f_filt_block_list = {0};

typedef struct
	_STORED_BLOCKED_INFO
	{
		USHORT 					stored_block_count;
		NVRAM_BLOCKED_CHANNEL	blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] ;
	} STORED_BLOCKED_INFO;

static STORED_BLOCKED_INFO f_stored_blocked_info = {0};

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_TIME_BASED_BLOCK
static TIMEUTIL_TIMER f_time_based_timer = {0};
static BOOLEAN f_is_box_in_time_based_lock_period = FALSE;
#endif
/*************************    Local Variables     ****************************/

/*
    The time when overriding of blocked channel expires. This changes every
    time the timer is set
*/
NDS_TIME f_blocked_unlock_timeout = {0,0};


/*  BLOCKED CHANNELS RELATED STATES */

typedef enum
    {
        WAITING_FOR_LOCKED_CHANNEL,
        BLOCKED_BUT_WAITING_FOR_UNBLOCK,
        BLOCKED_BUT_MANUAL_OVERRIDDEN,
        BLOCKED_BUT_AUTO_OVERRIDDEN,
        BLOCKED_BUT_MASTER_LOCK_OVERRIDDEN       
    } BLOCKED_CHANNEL_STATE;


/* variable storing the current state   */

static BLOCKED_CHANNEL_STATE f_current_blocked_state = WAITING_FOR_LOCKED_CHANNEL;

/* This variable is now used for secondary context blocked state */
static BOOLEAN f_is_channel_blocked = FALSE;

/* Static functions */


static void
    SetTimeout    (TAG private_data);

static void
    ClearTimeout  (void);

static void
    SetState(TAG private_data, BLOCKED_CHANNEL_STATE state);

static void
    ResetAll    (void);
static void
    NotifyVideoguard    (TAG private_data);

static BOOLEAN
    WithinTimeout (void);

static BOOLEAN
    IsGivenChannelInBlockedServiceList (LOCATOR *locator);

static BOOLEAN
    IsGivenChannelInBlockedServiceCategoryList(_in_ LOCATOR *locator);

static BOOLEAN
    IsGivenChannelBlocked (LOCATOR *locator);

static STATUS
    HandleFromStandby       (PL_BLOCKED_EVENT * payload);

static STATUS
    HandleSmartCardRemoval(PL_BLOCKED_EVENT * payload);

static STATUS
    HandleChannelChange(PL_BLOCKED_EVENT* payload);

static STATUS
    HandleOverrideBlocking(PL_BLOCKED_EVENT * payload, BLOCKED_CHANNEL_STATE state);

static STATUS
    AutoOverrideBlocking        (PL_BLOCKED_EVENT *payload);

static STATUS
    Block               (TAG private_data, BOOLEAN before_tune);

static BLOCKED_CHANNEL_STATE
    GetState(void);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static void
    PopulateFilteredBlockServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter, _in_ UBYTE filter_count);

static void
    CheckIfChannelPresentInBlockedList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,_out_ BOOLEAN *found,
                                            _out_ USHORT *blocked_index, _in_ FILTERED_BLOCKED_LIST *block_serv_list);

static STATUS
    AddServiceToAutoBlockList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
                                _in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT *stored_count);
static STATUS
    AddServiceToManualBlockList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
                                _in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT *stored_count);

static STATUS SetServiceToManualBlockList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
    _in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT *stored_count, _out_ EPG_SERVICE_INFO *serv_info);

static STATUS
    GetFreeSlotInList(_out_ USHORT *slot, _out_ USHORT *filt_size_count);

static void
    RefreshFilteredBlockList(void);

static STATUS IsServiceNeedToAddInFilteredBlockList(_in_ USHORT nv_fav_ch_num,
    _in_ ULONG network_type, _out_ EPG_SERVICE_LIST_FILTER *bat_filter ,
    _out_ EPG_SERVICE_LIST_FILTER *ons_filter, _out_ BOOLEAN *add_to_filtered_list);

static STATUS
      PopulateBlockedCache(_in_ STORED_BLOCKED_INFO *info);

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

static BOOLEAN IsBlockedServiceAvailable(_in_ USHORT pcn);

static void RemovedBlockServiceUpdation(_in_ USHORT blocked_index,
    _out_ USHORT *num_removed_services);

static STATUS FillBlockedEventPayload(_in_ CONTEXT_ID context_id, _in_ LOCATOR * locator,
                                _out_ PL_BLOCKED_EVENT * blocked_event_payload);

static void CheckServiceInContextIsInBlockedList(_in_ CONTEXT_ID context_id,
                    _out_ LOCATOR *locator, _out_ BOOLEAN *in_blocked_list);

static STATUS NotifyAppPostCommit(CONTEXT_ID context_id);

static STATUS getServiceInfo(_in_ LOCATOR *locator, _out_ DVB_SERVICE_INFO *service_info);

static BOOLEAN MatchServiceGenre(DVB_SERVICE_GENRE_INFO *srv_genre_info,NVRAM_SERVICE_CATEGORY *nv_genre_info);
#ifdef FEATURE_TIME_BASED_BLOCK
static STATUS UpdateTimeBasedLockState(BOOLEAN *notify);
static STATUS StartTimeBasedBlockTimer(_in_ ULONG delay);
static STATUS TimeBasedBlockTimerProc(_in_ TIMEUTIL_TIMER *timer);
static void ClearTimeBasedBlockTimer(void);
#endif
#ifdef _DEBUG

void PrintBlocked(void);

#endif

/****************External Functions Exposed ******************************/

/* Gets the blocked service list from NVRAM */
STATUS ENGAPIBlockedGetBlockedServiceList (_out_ LONG *channelListPtr,
    _in_ USHORT size, _in_ USHORT filter)
{
    STATUS status = ERROR;
    EPG_SERVICE_LIST_TYPE list_type = EPG_SERVICE_LIST_TYPE_NONE;

    EPGE_ENTRY_DBG((" ENGAPIBlockedGetBlockedServiceList "));
    EPGE_DBG(("ENGAPIBlockedGetBlockedServiceList Filter:%d  size:%d", filter, size));

    if (channelListPtr == NULL || size > EPGE_NV_MAX_BLOCKED_SERVICES)
    {
        EPGE_ERROR_DBG(("ENGAPIBlockedGetBlockedServiceList: Invalid Parameters"));
        EPGE_EXIT_DBG((" ENGAPIBlockedGetBlockedServiceList "));

        return status;
    }

    if (LIST_TYPE_BLOCKED == filter)
    {
        list_type = EPG_SERVICE_LIST_TYPE_AUTO;
    }
    else if (LIST_TYPE_ALL_BLOCKED == filter)
    {
        list_type = EPG_SERVICE_LIST_TYPE_MANUAL;
    }

    status = SDBM_API_GetBlkdServiceList (SDBMAdapter_GetHandle(), channelListPtr,
        list_type, size);

    EPGE_DBG(("ENGAPIBlockedGetBlockedServiceList() status[%d]", status));
    EPGE_EXIT_DBG((" ENGAPIBlockedGetBlockedServiceList "));

    return status;
}

/* Gets the blocked service list from NVRAM */
STATUS
    ENGAPIBlockedSetBlockedServiceList (_in_ LONG *channelListPtr, _in_ USHORT size)
    {
        STATUS                  status                      = ERROR;
        LOCATOR                 locator                     =   {0};
        PL_BLOCKED_EVENT        blocked_event_payload       = {{0},{0}};
        BOOLEAN                 before_update               = FALSE;
        BOOLEAN                 after_update                = TRUE;
        BOOLEAN                 pinlock_state               = FALSE;
        XCONNECTION             xconnection                 =   XCONNECTION_INVALID;
        STREAM_TYPE             stream_type                 =   STREAM_TYPE_NONE;
        CONTEXT_ID              context_id                     = CONTEXT_ID_INVALID;

        EPGE_ENTRY_DBG((" ENGAPIBlockedSetBlockedServiceList "));
        EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList size:%d", size));

        if(channelListPtr != NULL)
        {
            if(size <= EPGE_NV_MAX_BLOCKED_SERVICES)
            {
                ENGAPIStreamStateGetCurrentDecoderLocator(&locator);

                EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList current locator Type:%d", locator.loc_type));
                if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
                {
                    ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

                     EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList Stream Type:%d", stream_type));
                    /* CLIENT_EnableBlockOnPlayback() check is required as some customer
                       doesn't want a block OSD to be displayed on playback */
                    if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                        || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                    {
                        STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
                    }
                    else
                   {
                /*MISRA*/
                   }
                }
                else
                {
                /*MISRA*/
                }

                before_update = IsGivenChannelBlocked(&locator);
                EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList before_update:%d", before_update));

                status = SDBM_API_SetBlkdServiceList (SDBMAdapter_GetHandle(), channelListPtr, size);

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
               if(status == OK)
              {
                    BLOCKED_Rollback();
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIBlockedSetBlockedServiceList(): SDBM_API_SetServiceListFromDb Falied!"));
                }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

                after_update = IsGivenChannelBlocked(&locator);
                 EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList after_update:%d", after_update));
                if(after_update != before_update)
                {
                    pinlock_state = CLIENT_GetAutoOverridePinAfterSetup();
                    EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList pinlock_state:%d", pinlock_state));
                    if((GetState()!=BLOCKED_BUT_MANUAL_OVERRIDDEN && GetState()!=BLOCKED_BUT_AUTO_OVERRIDDEN)|| !pinlock_state)
                    {
                        ResetAll();
                        status |=  ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
                        EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList current locator Type:%d", locator.loc_type));
                        if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
                        {
                            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

                             EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList stream_type [%d]", stream_type));
                            /* CLIENT_EnableBlockOnPlayback() check is required as some customer
                               doesn't want a block OSD to be displayed on playback */
                            if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                                || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                            {
                                STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
                            }
                            else
                            {
                            	/*MISRA*/
                            }
                        }
                        else
                        {
                        	/*MISRA*/
                        }

                        if ((OK == ENGAPIContextGetPrimaryContextID(&context_id)) &&
                            (OK == FillBlockedEventPayload(context_id, &locator, &blocked_event_payload)))

                        {

                            status |= BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE,&blocked_event_payload);
                        }
                    }
                    else
                    {
                    	/*MISRA*/
                    }
                }/* end of if(after_update != before_update) */
                else
                {
                	EPGE_DBG(("There is no update in the list"));
                }
            }/* end of if( size <= client_max_blocked_services) */
            else
            {
                EPGE_DBG(("NOTICE:Exceeding max_blocked_services = %d",size));
            }/* end of if( size <= client_max_blocked_services) */
        }/* end of if(channelListPtr != NULL) */
        else
        {
        	EPGE_ERROR_DBG(("channelListPtr is NULL"));
        }

		EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList() status[%d]",status));
        EPGE_EXIT_DBG((" ENGAPIBlockedSetBlockedServiceList "));

        return status;

    }/* end of ENGAPIBlockedSetBlockedServiceList() */



/* Get the num of the blocked channels set by the user */
STATUS ENGAPIBlockedGetBlockedListSize(_out_ LONG* size)
{
    USHORT num_of_services = 0;
    EPGE_ENTRY_DBG((" ENGAPIBlockedGetBlockedListSize "));

    if (size == NULL)
    {
        EPGE_ERROR_DBG(("Illegal parameter: size is NULL"));
        goto Exit;
    }

    SDBM_API_GetNumOfServices(SDBMAdapter_GetHandle(), &num_of_services,
            SDBM_BLKDB);

    *size = (LONG)num_of_services;

Exit:
    EPGE_DBG(("ENGAPIBlockedGetBlockedListSize() size:%d", *size));

    EPGE_EXIT_DBG((" ENGAPIBlockedGetBlockedListSize "));

    return OK;
}


/* Get the Max num of the blocked channels that can be set by the user      */
STATUS
    ENGAPIBlockedGetMaxBlockedListSize(_out_ LONG* size)
    {
        STATUS  status  =   OK;

        EPGE_ENTRY_DBG((" ENGAPIBlockedGetMaxBlockedListSize "));

        *size = EPGE_NV_MAX_BLOCKED_SERVICES;

		EPGE_DBG(("ENGAPIBlockedGetMaxBlockedListSize() status[%d] size:%d",status, *size));
        EPGE_EXIT_DBG((" ENGAPIBlockedGetMaxBlockedListSize "));

        return status;
    }

/* Remove all channel from the Blocked channel's list */
STATUS
    ENGAPIBlockedRemoveAllChannels(void)
    {
        STATUS status                                   = ERROR;

        EPGE_ENTRY_DBG((" ENGAPIBlockedRemoveAllChannels "));

        status = SDBM_API_ResetDb(SDBMAdapter_GetHandle(), SDBM_BLKDB);
		EPGE_DBG(("ENGAPIBlockedRemoveAllChannels() status[%d]",status));
        EPGE_EXIT_DBG((" ENGAPIBlockedRemoveAllChannels "));
        return status;
    }

/* Remove a channel from the Blocked channel's list at the index specified  */
STATUS
    ENGAPIBlockedRemoveChannelAtIndex(_in_ USHORT blocked_index)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("  ENGAPIBlockedRemoveChannelAtIndex "));
        EPGE_DBG(("ENGAPIBlockedRemoveChannelAtIndex() blocked_index[%d]", blocked_index));

        status = SDBM_API_RemoveChannelAtIndex (SDBMAdapter_GetHandle(),
            blocked_index, SDBM_BLKDB);

        EPGE_DBG(("ENGAPIBlockedRemoveChannelAtIndex() status[%d]",status));

        EPGE_EXIT_DBG((" ENGAPIBlockedRemoveChannelAtIndex "));

        return status;
    }

/* To determine whether a given pseudo channel is in the  blocked channel list or not    */
BOOLEAN
    ENGAPIBlockedIsBlocked(_in_ USHORT pseudo_channel)
    {
        BOOLEAN                 is_blocked      = FALSE;

        EPGE_ENTRY_DBG((" ENGAPIBlockedIsBlocked "));


        is_blocked = SDBM_API_IsServiceAvailable (SDBMAdapter_GetHandle(), pseudo_channel, SDBM_BLKDB);

		EPGE_DBG(("ENGAPIBlockedIsBlocked() is_blocked[%d]",is_blocked));
        EPGE_EXIT_DBG((" ENGAPIBlockedIsBlocked "));
        return is_blocked;
    }

BOOLEAN
    ENGAPIBlockedIsServiceBlockedByServiceCategory(_in_ LOCATOR *locator)
    {
        BOOLEAN                 is_blocked      = FALSE;

        EPGE_ENTRY_DBG((" ENGAPIBlockedIsServiceBlockedByServiceCategory "));


        is_blocked = IsGivenChannelInBlockedServiceCategoryList(locator);

		EPGE_DBG(("ENGAPIBlockedIsServiceBlockedByServiceCategory() is_blocked[%d]",is_blocked));
        EPGE_EXIT_DBG((" ENGAPIBlockedIsServiceBlockedByServiceCategory "));
        return is_blocked;
    }

/* Manually Override Blocking */
STATUS
    ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT event)
    {
        PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};
        STATUS			 status = ERROR;

        EPGE_ENTRY_DBG((" ENGAPIBlockedOverrideBlocking "));

        blocked_event_payload.before_tune = FALSE;
        if (OK == VIDEOGUARD_GetDefaultPrivateData(&blocked_event_payload.private_data))
        {
             status = BLOCKED_Handler(event, &blocked_event_payload);
        }
        EPGE_DBG(("ENGAPIBlockedIsBlocked() status[%d]",status));
        EPGE_EXIT_DBG((" ENGAPIBlockedOverrideBlocking "));

        return status;
    }


STATUS 
    ENGAPIBlockedGetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info, _in_ USHORT size)
    {
        STATUS status = ERROR;
        USHORT blocked_index = 0;
        USHORT nv_blocked_index = 0;    
        LONG max_blocked_service_categories = EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES;    		
        UBYTE genre_count = 0;
        NVRAM_SERVICE_CATEGORY nv_blocked[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};

        EPGE_ENTRY_DBG((" ENGAPIBlockedGetBlockedServiceCategoryList "));
        EPGE_DBG(("ENGAPIBlockedGetBlockedServiceCategoryList svc_genre_info:%d  size:%d", svc_genre_info, size));

        if (svc_genre_info != NULL && size <= EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)
        {
            status = STORAGE_API_GetBlockedServiceCategoryList(nv_blocked);

            if(status == OK)
            {
                for (nv_blocked_index = 0; (nv_blocked_index < max_blocked_service_categories) && (blocked_index < size); nv_blocked_index++)
                {
                    if(nv_blocked[nv_blocked_index].genre_list_size != 0)
                    {
                        for (genre_count=0; genre_count < nv_blocked[nv_blocked_index].genre_list_size; genre_count++)
                        {
                            svc_genre_info[blocked_index].genre_list[genre_count] = nv_blocked[nv_blocked_index].genre_list[genre_count];
                        }
                        svc_genre_info[blocked_index].genre_list_size = nv_blocked[nv_blocked_index].genre_list_size;
                        svc_genre_info[blocked_index].exclude = nv_blocked[nv_blocked_index].exclude;
                        svc_genre_info[blocked_index].match_all= nv_blocked[nv_blocked_index].match_all;                    
                        blocked_index++;
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIBlockedGetBlockedServiceList: Invalid Parameters"));
        }       

        EPGE_DBG(("ENGAPIBlockedGetBlockedServiceCategoryList() status[%d]", status));
        EPGE_EXIT_DBG((" ENGAPIBlockedGetBlockedServiceCategoryList "));

        return status;
    }

STATUS 
    ENGAPIBlockedSetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info, _in_ USHORT size)
    {
        STATUS status = ERROR;
        USHORT blocked_index = 0;
        USHORT nv_blocked_index = 0;    
        UBYTE genre_count = 0;
        NVRAM_SERVICE_CATEGORY nv_blocked[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};
        LOCATOR locator[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};
        BOOLEAN before_update[EPGE_MAX_NUMBER_OF_CONTEXTS]= {0};
        BOOLEAN after_update = FALSE;
        USHORT no_of_contexts = 0;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT loop_idx = 0;
        LONG max_blocked_service_categories = EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES;

        EPGE_ENTRY_DBG((" ENGAPIBlockedSetBlockedServiceCategoryList "));
        EPGE_DBG(("ENGAPIBlockedSetBlockedServiceCategoryList svc_genre_info:%d  size:%d", svc_genre_info, size));

        if (svc_genre_info != NULL && size <= EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)
        {
            for(nv_blocked_index = 0; (nv_blocked_index < max_blocked_service_categories) && (blocked_index < size); blocked_index++)
            {
                if((svc_genre_info[blocked_index].genre_list_size != 0) && (svc_genre_info[blocked_index].genre_list_size <= EPGE_NV_MAX_GENRE_INFO_LENGTH)) 
                {
                    for (genre_count=0; genre_count < svc_genre_info[blocked_index].genre_list_size; genre_count++)
                    {
                        nv_blocked[nv_blocked_index].genre_list[genre_count] = svc_genre_info[blocked_index].genre_list[genre_count];
                    }
                    nv_blocked[nv_blocked_index].genre_list_size = svc_genre_info[blocked_index].genre_list_size;
                    nv_blocked[nv_blocked_index].exclude = svc_genre_info[blocked_index].exclude;
                    nv_blocked[nv_blocked_index].match_all = svc_genre_info[blocked_index].match_all;                   
                    nv_blocked_index++;
                }
            }
            status = OK;
        }
        else if(size ==0)
        {
            status = OK;
        }
        if(status == OK)
        {
            if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &no_of_contexts))
            {
                for (loop_idx = 0; loop_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_idx++)
                {
                    CheckServiceInContextIsInBlockedList(context_id_list[loop_idx],
                                                    &locator[loop_idx], &before_update[loop_idx]);
                }

                status = STORAGE_API_PutBlockedServiceCategoryList(nv_blocked);
#ifdef FEATURE_AMS
                if (OK == status)
                {
                    AMSDATA_LogChannelLockGenreInfo(nv_blocked, size);
                }
#endif
                for (loop_idx = 0; loop_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_idx++)
                {
                    after_update = IsGivenChannelBlocked(&locator[loop_idx]);
                    if(after_update != before_update[loop_idx])
                    {
                        status = NotifyAppPostCommit(context_id_list[loop_idx]);
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIBlockedSetBlockedServiceCategoryList: Invalid Parameters"));
        }       

        EPGE_DBG(("ENGAPIBlockedSetBlockedServiceCategoryList() status[%d]", status));
        EPGE_EXIT_DBG((" ENGAPIBlockedSetBlockedServiceCategoryList "));

        return status;
    }

STATUS
    ENGAPIBlockedGetMaxServiceCategoryListSize(_out_ LONG* size)
    {
        STATUS  status  =   OK;

        EPGE_ENTRY_DBG((" ENGAPIBlockedGetMaxBlockedListSize "));

        *size = EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES;

        EPGE_DBG(("ENGAPIBlockedGetMaxBlockedListSize() status[%d] size:%d",status, *size));
        EPGE_EXIT_DBG((" ENGAPIBlockedGetMaxBlockedListSize "));

        return status;
    }

STATUS 
    ENGAPIBlockedGetBlockedServiceCategoryListSize(_out_ LONG* size)
    {
        STATUS status = ERROR;
        USHORT nv_blocked_index = 0;
        UBYTE blocked_list_size = 0;
        NVRAM_SERVICE_CATEGORY nv_blocked[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};
        LONG max_blocked_service_categories = EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES;

        EPGE_ENTRY_DBG((" ENGAPIBlockedGetBlockedServiceCategoryListSize "));

        if (size != NULL)
        {
            status = STORAGE_API_GetBlockedServiceCategoryList(nv_blocked);

            if(status == OK)
            {
                for (nv_blocked_index = 0; (nv_blocked_index < max_blocked_service_categories); nv_blocked_index++)
                {
                    if(nv_blocked[nv_blocked_index].genre_list_size != 0)
                    {
                        blocked_list_size++;
                    }
                }           
            }
            *size = blocked_list_size;          

            EPGE_DBG(("ENGAPIBlockedGetBlockedServiceCategoryListSize() size:%d", *size));
        }
        
        EPGE_EXIT_DBG((" ENGAPIBlockedGetBlockedServiceCategoryListSize "));
 
        return OK;
    }

/****************Functions Internal To AppEngine ******************************/

/* Implementation of Blocked related functions */

/* Handles the events of interest to blocked module      */
STATUS
    BLOCKED_Handler(_in_ BLOCKED_EVENT event, _in_ PL_BLOCKED_EVENT *payload)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG((" BLOCKED_Handler"));
        if (NULL != payload)
        {
            EPGE_DBG(("BLOCKED_Handler() event[%d] service_id[%d] before_tune[%d] cache_type[%u] cache_index[%u]",event,
                           payload->service_ref.service_id, payload->before_tune, payload->cache_info.cache_type,
                           payload->cache_info.cache_type));
            switch(event)
            {
            case BLOCKED_EVENT_CHANNEL_CHANGE:
                status = HandleChannelChange(payload);
                break;

            case BLOCKED_EVENT_OVERRIDE_BLOCKING:
                status = HandleOverrideBlocking(payload,BLOCKED_BUT_MANUAL_OVERRIDDEN);

                /* when we receive override blocking service event we are sending Channel Unlock
                 * callback notification to dai-sdk*/
/* BEGIN_IRIS_LIVE  */
/* PURPOSE:  To handle channel block notify to IRIS-WRAPPER and IRIS-SDK Client  */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
                if(status == OK)
                {
                    EPGE_DBG(("BLOCKED_Handler: calling APIDaiSdkSetCAInfo with event[%d]",event));
                    APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_UNLOCKED);
                }
#endif
/* END_IRIS_LIVE  */
                break;

            case BLOCKED_EVENT_OVERRIDE_BLOCKING_ON_MASTER_LOCK_OVERRIDE:
                status = HandleOverrideBlocking(payload,BLOCKED_BUT_MASTER_LOCK_OVERRIDDEN);
                break;

            case BLOCKED_EVENT_FROM_STANDBY:
            case BLOCKED_EVENT_ENABLE_BLOCKING_ON_MASTER_LOCK_UNBLOCK:	
                status = HandleFromStandby(payload);
                break;

            case BLOCKED_EVENT_SMART_CARD_REMOVAL:
                if(CLIENT_IsSecondaryPinUsedForBlockedChannels() == FALSE)
                {
                   status = HandleSmartCardRemoval(payload);
                }
                break;

            default:
                EPGE_ERROR_DBG(("Unknown BLOCKED_Handler event"));
                break;
            }

            if (OK == status)
            {
                if (payload->before_tune == FALSE)
                {
                   NotifyVideoguard(payload->private_data);
                }
                else
                {
                      EPGE_DBG(("Event not notified! payload= 0x%x and before tune status:%d",payload, payload->before_tune));
                }
            }
            else
            {
                 /*MISRA*/
            }
            EPGE_DBG(("BLOCKED_Handler() status[%d]",status));
        }
        else
        {
             EPGE_DBG(("Payload is null"));
        }
        EPGE_EXIT_DBG((" BLOCKED_Handler "));
        return status;
    }


/* Set all the elements of blocked channel array of NVRAM    */
void BLOCKED_ResetBlockedToDefault(void)
{
    EPGE_ENTRY_DBG((" BLOCKED_ResetBlockedToDefault "));

    SDBM_API_ResetDb(SDBMAdapter_GetHandle(), SDBM_BLKDB);

    EPGE_EXIT_DBG((" BLOCKED_ResetBlockedToDefault "));
}

/* Refresh the Blocked Service List in the NVRAM on BAT Table update */
STATUS
    BLOCKED_RefreshBlockedOnBroadcasterUpdate(void)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("BLOCKED_RefreshBlockedOnBroadcasterUpdate"));

        status  = SDBM_API_RefreshDbOnBatUpdate(SDBMAdapter_GetHandle(), 0, SDBM_BLKDB);

        if (status == OK)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
		  BLOCKED_Rollback();
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */
            }
            else
            {
        	EPGE_ERROR_DBG(("SDBM_API_RefreshDbOnBatUpdate failed status [%d]", status));
        }
        EPGE_EXIT_DBG(("BLOCKED_RefreshBlockedOnBroadcasterUpdate with status [%d]",status));

        return status;
    }

STATUS
    BLOCKED_RefreshOnFTAUpdate(void)
    {
        STATUS                status                  = ERROR;

        EPGE_ENTRY_DBG(("BLOCKED_RefreshOnFTAUpdate"));

        status = SDBM_API_RefreshDbOnFtaUpdate (SDBMAdapter_GetHandle(), SDBM_BLKDB);

        if(status == OK)
        {
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            BLOCKED_Rollback();
#endif
        }

        EPGE_EXIT_DBG(("BLOCKED_RefreshOnFTAUpdate"));

        return status;
    }

STATUS
    BLOCKED_RefreshOnSDTUpdate(USHORT sdt_ts_id)
    {
        STATUS status = ERROR;
        LOCATOR locator[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{0}};
        USHORT no_of_contexts = 0;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT loop_idx = 0;
        XCONNECTION xconnection = XCONNECTION_INVALID;
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;
        PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};
        NVRAM_SERVICE_CATEGORY nv_blocked[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};
        
        EPGE_DBG(("BLOCKED_RefreshOnSDTUpdate sdt_ts_id[%d] ",sdt_ts_id));

        if (OK == STORAGE_API_GetBlockedServiceCategoryList(nv_blocked))
        {
             if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &no_of_contexts))
              {
                   for (loop_idx = 0; loop_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_idx++)
                  {               
                       if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderLocatorEx(
                                                context_id_list[loop_idx], &locator[loop_idx]))
                      {
                           if(locator[loop_idx].loc_type == LOCATOR_TYPE_XTV_EVENT)
                         {
                               ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id_list[loop_idx], &xconnection, &stream_type);
                              
                               /* CLIENT_EnableBlockOnPlayback() check is required as some customer
                             doesn't want a block OSD to be displayed on playback */
                             if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                               || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                               {
                                   STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_id_list[loop_idx], &locator[loop_idx]);
                               }
                        }
                    
                    /*  If SDTA is reieved check whether given channel blocked by genre. 
                    This is to handle if SDT of the tuned service was not available before tune*/
                         if((locator[loop_idx].loc.srv_ref.transport_stream_id == sdt_ts_id) && (IsGivenChannelBlocked(&locator[loop_idx])))
                          {
                              if (OK == FillBlockedEventPayload(context_id_list[loop_idx], &locator[loop_idx], &blocked_event_payload))
                              {                       
                                   status = BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE,&blocked_event_payload);
                               }

                       }
                    }                   
                }
            }
        }
        return status;
    }

/* This API is used to update the pseudo channel of Favorites from BAT/NIT format
 * to ONS format (slot number + ONS_BLOCKED_BASE_OFFSET).
 * This is used to Map the Blocked channel entry of Telecolombus Phase-1 to Phase-2
 * Warning: Please think twice before using this API.
 */
STATUS
    BLOCKED_CheckAndUpdateList(void)
    {
        STATUS status = ERROR;

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
            BLOCKED_Rollback();
            status = OK;
#endif

        return status;
    }

/* Start/Stop audio & video decoding based on 'hide' parameter
    hide - If TRUE AV Components are hidden. If FLASE components are shown. */
STATUS BLOCKED_HideAVComponents(_in_ TAG private_data,
                            _in_ BOOLEAN hide, _in_ BOOLEAN before_tune)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("BLOCKED_HideAVComponents"));
    EPGE_DBG(("BLOCKED_HideAVComponents: hide[%d], before_tune[%d]", hide, before_tune));

    if (hide)
    {
        status = STREAM_HideAVComponents(private_data, AV_BLOCK_REQ_MODULE_BLOCKED, hide);
        EPGE_DBG(("BLOCKED_HideAVComponents: STREAM_HideAVComponents status [%d]",status));
    }
    else
    {
#ifndef FEATURE_CONTEXT_SUPPORT
        if(before_tune == FALSE)
#endif
        {
            status = STREAM_HideAVComponents(private_data, AV_BLOCK_REQ_MODULE_BLOCKED, hide);
            EPGE_DBG(("BLOCKED_HideAVComponents: STREAM_HideAVComponents status [%d]",status));
        }
    }/* End if(hide)*/

    EPGE_EXIT_DBG(("BLOCKED_HideAVComponents with status [%d]",status));

    return status;
}

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

STATUS BLOCKED_GetFilteredBlockServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count,_out_ FILTERED_BLOCKED_LIST **block_serv_list)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("BLOCKED_GetFilteredBlockServiceList"));

    if ((srv_filter != NULL) && (block_serv_list != NULL))
    {
        if (!f_filt_block_list.in_use)
        {
            PopulateFilteredBlockServiceList(srv_filter, filter_count);
            *block_serv_list = &f_filt_block_list;
            status = OK;
        }
    }

    EPGE_EXIT_DBG(("BLOCKED_GetFilteredBlockServiceList::status= %d",status));
    return status;
}

STATUS
    BLOCKED_GetChannelNumberFromServiceIndex(_in_ USHORT service_index , _out_ SERVICE_CHANNEL_NUM *channel_num,
                                                _in_ FILTERED_BLOCKED_LIST *block_serv_list)
    {
        STATUS      status              = ERROR;
        USHORT      serv_index          = 0;
        USHORT      nv_block_ch_num     = 0;

		EPGE_ENTRY_DBG(("BLOCKED_GetChannelNumberFromServiceIndex"));

        if((channel_num != NULL) && (block_serv_list != NULL))
        {
            if(block_serv_list->in_use == TRUE)
            {
                serv_index      = SERVICE_INDEX(block_serv_list->mark_cache_index[service_index]);
                nv_block_ch_num = f_stored_blocked_info.blocked_channels[serv_index].pseudo_channel;
                *channel_num    = (nv_block_ch_num < ONS_BLOCKED_BASE_OFFSET)? nv_block_ch_num :
                                    ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_block_ch_num - ONS_BLOCKED_BASE_OFFSET);

                status          = OK;
            }
        }
		EPGE_EXIT_DBG(("BLOCKED_GetChannelNumberFromServiceIndex::status= %d",status));
        return status;
    }

STATUS
    BLOCKED_AddServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
                                    _in_ FILTERED_BLOCKED_LIST *block_serv_list,_in_ SERVICE_CHANNEL_NUM channel_number)
    {
        STATUS              status          = ERROR;
        BOOLEAN             found           = FALSE;
        USHORT              blocked_index   = 0;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        EPGE_ENTRY_DBG(("BLOCKED_AddServiceAtIndex"));

        if((loc != NULL) && (block_serv_list != NULL))
        {
            if(block_serv_list->in_use == TRUE)
            {
                if(f_stored_blocked_info.stored_block_count < EPGE_NV_MAX_BLOCKED_SERVICES)
                {
                    CheckIfChannelPresentInBlockedList(channel_number,&found,&blocked_index,block_serv_list);
                    if(found == FALSE)
                    {
                        switch(block_serv_list->list_type)
                        {
                            case EPG_SERVICE_LIST_TYPE_MANUAL:
                                status = AddServiceToManualBlockList(channel_number,service_index,block_serv_list,
                                                                &f_stored_blocked_info.stored_block_count);
                                EPGE_DBG(("BLOCKED_AddServiceAtIndex::AddServiceToManualBlockList: status= %d",status));
                                break;
                            case EPG_SERVICE_LIST_TYPE_AUTO:
                                status = AddServiceToAutoBlockList(channel_number,service_index,block_serv_list,
                                                                &f_stored_blocked_info.stored_block_count);
                                EPGE_DBG(("BLOCKED_AddServiceAtIndex::AddServiceToAutoBlockList: status= %d",status));
                                break;

                            default:
                                EPGE_ERROR_DBG(("BLOCKED_AddServiceAtIndex: Invalid list type"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("BLOCKED_AddServiceAtIndex: Service already in blocked list..."));
                    }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    if(EMS_RunLevelState_IsRunning())
                    {
                        ems_msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
                        ems_msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_BLOCKED;
                        ems_msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_ADDED;
                        ems_msg.info.ch_monitor_info.channel_number = channel_number;
                        EMS_MONITOR_SendMessage(&ems_msg);
                    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

                }
                else
                {
                    EPGE_ERROR_DBG(("BLOCKED_AddServiceAtIndex: Blocked list full..."));
                }
            }
        }
        EPGE_EXIT_DBG(("BLOCKED_AddServiceAtIndex::status= %d",status));
        return status;
    }

STATUS BLOCKED_SetServiceAtIndex(_in_ LOCATOR *loc, _in_ USHORT service_index,
        _in_ FILTERED_BLOCKED_LIST *block_serv_list,_in_ SERVICE_CHANNEL_NUM channel_number,
        _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS              status          = ERROR;
    BOOLEAN             found           = FALSE;
    USHORT              blocked_index   = 0;

    EPGE_ENTRY_DBG(("BLOCKED_SetServiceAtIndex"));

    if ((loc != NULL) && (block_serv_list != NULL))
    {
        if(block_serv_list->in_use == TRUE)
        {
            CheckIfChannelPresentInBlockedList(channel_number,&found,&blocked_index,block_serv_list);

            if(found == FALSE)
            {
                switch(block_serv_list->list_type)
                {
                case EPG_SERVICE_LIST_TYPE_MANUAL:
                    status = SetServiceToManualBlockList(channel_number,service_index,block_serv_list,
                                                    &f_stored_blocked_info.stored_block_count, serv_info);
                    EPGE_DBG(("BLOCKED_SetServiceAtIndex::SetServiceToManualBlockList: replaced_with[%d] status[%d]",
                        serv_info->pseudo_ch, status));
                    break;

                case EPG_SERVICE_LIST_TYPE_AUTO:
                    /* set at index is not supported in auto list */
                    break;

                default:
                    EPGE_ERROR_DBG(("BLOCKED_SetServiceAtIndex: Invalid list type"));
                    break;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("BLOCKED_SetServiceAtIndex: Service already in blocked list..."));
            }
        }
    }
    EPGE_EXIT_DBG(("BLOCKED_SetServiceAtIndex::status= %d",status));
    return status;
}

STATUS
    BLOCKED_RemoveServiceAtIndex(_out_ EPG_SERVICE_INFO *serv_info, _in_ USHORT service_index,
                                        _in_ FILTERED_BLOCKED_LIST *block_serv_list)
    {
        STATUS              status          = ERROR;
        USHORT              slot            = 0;
        SERVICE_CHANNEL_NUM channel_num     = ILLEGAL_CHANNEL_NUMBER;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        EMS_SRV_MSG ems_msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        EPGE_ENTRY_DBG(("BLOCKED_RemoveServiceAtIndex"));

        if((serv_info != NULL) && (block_serv_list != NULL))
        {
            if(block_serv_list->in_use == TRUE)
            {
                if(service_index < block_serv_list->list_size)
                {
                    BLOCKED_GetChannelNumberFromServiceIndex(service_index , &channel_num, block_serv_list);

                    if (ILLEGAL_CHANNEL_NUMBER != channel_num)
                    {
                        status = SERVICEQUERY_GetEPGServiceInfoFromActualChannelNumber(channel_num, serv_info, FALSE);

                        /*This condition check handles the case where service is available in Blocked
                        service list but it's not available in the Broadcaster list (BAT/NIT).*/
                        if (status != OK)
                        {
                            status = SERVICEQUERY_GetEPGServiceInfoForInvalidService(
                                channel_num, serv_info);
                        }
                        slot = SERVICE_INDEX(block_serv_list->mark_cache_index[service_index]);
                        f_stored_blocked_info.blocked_channels[slot].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
                        f_stored_blocked_info.stored_block_count--;
                        status = OK;

                        RefreshFilteredBlockList();

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                        if(EMS_RunLevelState_IsRunning())
                        {
                            ems_msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
                            ems_msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_BLOCKED;
                            ems_msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_REMOVED;
                            ems_msg.info.ch_monitor_info.channel_number = channel_num;
                            EMS_MONITOR_SendMessage(&ems_msg);
                        }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
                    }
					EPGE_DBG(("BLOCKED_RemoveServiceAtIndex:: chan[%d] status[%d]",
                        channel_num, status));
                }
            }
        }
		EPGE_EXIT_DBG(("BLOCKED_RemoveServiceAtIndex::status= %d",status));
        return status;
    }

STATUS BLOCKED_RemoveServices(_in_ FILTERED_BLOCKED_LIST *block_serv_list,
    _in_ UBYTE remove_type, _out_ USHORT *num_removed_services)
{
    STATUS          status          = ERROR;
    USHORT          blocked_index   = 0;
    BOOLEAN         is_marked       = FALSE;

    EPGE_ENTRY_DBG(("BLOCKED_RemoveServices"));

    EPGE_DBG(("BLOCKED_RemoveServices::Remove Type[%d]", remove_type));

    if ((block_serv_list != NULL) && (block_serv_list->in_use == TRUE)
        && (num_removed_services != NULL))
    {
        for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
        {
            is_marked = IS_SERVICE_MARKED(block_serv_list->mark_cache_index[blocked_index]);

            if ((remove_type == REMOVE_ALL_SERVICES) ||
                ((remove_type == REMOVE_ONLY_MARKED_SERVICES) && (is_marked == TRUE)))
            {
                RemovedBlockServiceUpdation(blocked_index, num_removed_services);

                status = OK;
            }
        }

        if ( status == OK )
        {
            if (remove_type == REMOVE_ALL_SERVICES)
            {
                f_filt_block_list.list_size                 = 0;
                f_filt_block_list.num_valid_service         = 0;
                f_stored_blocked_info.stored_block_count    = 0;
            }
            else
            {
                f_stored_blocked_info.stored_block_count -= *num_removed_services;
            }

            RefreshFilteredBlockList();
        }
    }

    EPGE_EXIT_DBG(("BLOCKED_RemoveServices::status[%d]", status));

    return status;
}

STATUS
    BLOCKED_MoveService(_in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT from_index, _in_ USHORT to_index)
    {
        return ERROR;
    }

STATUS
    BLOCKED_SwapService(_in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT index1, _in_ USHORT index2)
    {
        return ERROR;
    }

SHORT BLOCKED_GetFirstFreeSlot(_in_ FILTERED_BLOCKED_LIST *block_serv_list)
{
    SHORT slot = -1;
    SHORT list_index = 0;
    USHORT list_size = 0;

    EPGE_ENTRY_DBG(("BLOCKED_GetFirstFreeSlot"));

    if (NULL != block_serv_list)
    {
        list_size = block_serv_list->list_size;

        for(list_index = 0; list_index < list_size; ++list_index)
        {
            slot = SERVICE_INDEX(block_serv_list->mark_cache_index[list_index]);
            if (f_stored_blocked_info.blocked_channels[slot].pseudo_channel == ILLEGAL_CHANNEL_NUMBER)
            {
                break;
            }
        }

        if (list_index == list_size)
            list_index = -1;
    }

    EPGE_DBG(("BLOCKED_GetFirstFreeSlot: slot[%d]",
        list_index));

    EPGE_EXIT_DBG(("BLOCKED_GetFirstFreeSlot"));
    return list_index;
}


STATUS
    BLOCKED_Rollback(void)
    {
        STATUS      status              = ERROR;

        EPGE_ENTRY_DBG(("BLOCKED_Rollback"));

        status = PopulateBlockedCache(&f_stored_blocked_info);

        EPGE_EXIT_DBG(("BLOCKED_Rollback::status= %d",status));
        return status;
    }

STATUS
    BLOCKED_Commit(void)
    {
        STATUS                  status                      = ERROR;
        LOCATOR                 locator[EPGE_MAX_NUMBER_OF_CONTEXTS]                     = {{0}};
        BOOLEAN                 before_update[EPGE_MAX_NUMBER_OF_CONTEXTS]               = {0};
        BOOLEAN                 after_update                = FALSE;
        USHORT no_of_contexts = 0;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT loop_idx = 0;

        EPGE_ENTRY_DBG(("BLOCKED_Commit"));

        if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &no_of_contexts))
        {
            for (loop_idx = 0; loop_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_idx++)
            {
                CheckServiceInContextIsInBlockedList(context_id_list[loop_idx],
                                                &locator[loop_idx], &before_update[loop_idx]);
            }
            status = SDBM_API_CommitList (SDBMAdapter_GetHandle(),
                (void *)f_stored_blocked_info.blocked_channels, SDBM_BLKDB);
            for (loop_idx = 0; loop_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_idx++)
            {
                after_update = IsGivenChannelBlocked(&locator[loop_idx]);
                if(after_update != before_update[loop_idx])
                {
                    status = NotifyAppPostCommit(context_id_list[loop_idx]);
                }
            }
#ifdef FEATURE_AMS
            AMSDATA_LogChannelLockInfo(AMS_ACTION_ID_CHANGED, f_stored_blocked_info.blocked_channels);
#endif
        }
        EPGE_EXIT_DBG(("BLOCKED_Commit::status= %d",status));
        return status;
    }

STATUS
    BLOCKED_Init(void)
    {
        STATUS      status   = ERROR;

        EPGE_ENTRY_DBG(("BLOCKED_Init"));

        status = PopulateBlockedCache(&f_stored_blocked_info);
#ifdef FEATURE_TIME_BASED_BLOCK
		BLOCKED_ProcessTimeBasedBlock();
#endif

        EPGE_EXIT_DBG(("BLOCKED_Init::status= %d",status));
        return status;
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

#ifdef FEATURE_TIME_BASED_BLOCK
STATUS BLOCKED_ProcessTimeBasedBlock(void)
{
    STATUS status = ERROR;
    USHORT no_of_contexts = 0;
    USHORT loop_idx = 0;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    STORAGE_TIME_BASED_BLOCK_CONFIG time_based_block_config = {0};
    BOOLEAN notify = TRUE;

    EPGE_DBG((" BLOCKED_ProcessTimeBasedBlock received "));

    if(STORAGE_GetTimeBasedBlockConfig(&time_based_block_config,TIME_BASED_BLOCKED_MODE_SERVICE_LOCK) ==OK)
    {
       if(time_based_block_config.enabled == TRUE)
       {
          UpdateTimeBasedLockState(&notify);
       }
       else
       {
          f_is_box_in_time_based_lock_period = TRUE;
       }
    }
    else
    {
       f_is_box_in_time_based_lock_period = TRUE;
    }

    if(notify)
    {
       if (OK == ENGAPIStreamStateGetContextIDList(context_id_list, &no_of_contexts))
       {       
          for (loop_idx = 0; loop_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_idx++)
          {
            status = NotifyAppPostCommit(context_id_list[loop_idx]);
          }
       }
    }
    
    EPGE_DBG(("BLOCKED_ProcessTimeBasedBlock: Return status: %d", status));
    return status;
}
#endif

BOOLEAN
BLOCKED_IsCurrentViewingChannelBlocked(void)
  {
     return f_is_channel_blocked;
  }

void BLOCKED_HandleStreamStop(_in_ TAG private_data)
{
    BLOCKED_CHANNEL_STATE state = GetState();

    EPGE_DBG(("BLOCKED_HandleStreamStop"));
if(BLOCKED_BUT_MASTER_LOCK_OVERRIDDEN != GetState())
{
    VIDEOGUARD_SetBlockedStatus(private_data, FALSE);

    if ((state == BLOCKED_BUT_MANUAL_OVERRIDDEN) || (state == BLOCKED_BUT_AUTO_OVERRIDDEN))
    {
        SetTimeout(private_data);
    }

    SetState(private_data, WAITING_FOR_LOCKED_CHANNEL);
}
    EPGE_EXIT_DBG(("BLOCKED_HandleStreamStop"));
}
/*************************Static Functions**************************************/
static void CheckServiceInContextIsInBlockedList(_in_ CONTEXT_ID context_id,
                    _out_ LOCATOR *locator, _out_ BOOLEAN *in_blocked_list)
{
    XCONNECTION             xconnection                 = XCONNECTION_INVALID;
    STREAM_TYPE             stream_type                 = STREAM_TYPE_NONE;

    if (XSTATUS_OK == ENGAPIStreamStateGetCurrentDecoderLocatorEx(
                                    context_id, locator))
    {
        if(locator->loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, &stream_type);

            /* CLIENT_EnableBlockOnPlayback() check is required as some customer
               doesn't want a block OSD to be displayed on playback */
            if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_id, locator);
            }
        }

        *in_blocked_list = IsGivenChannelBlocked(locator);
    }
    else
    {
        *in_blocked_list = FALSE;
    }
}

static STATUS NotifyAppPostCommit(CONTEXT_ID context_id)
{
    BOOLEAN                 pinlock_state               = FALSE;
    LOCATOR                 locator                         = {0};
    XCONNECTION          xconnection                 = XCONNECTION_INVALID;
    STREAM_TYPE           stream_type                 = STREAM_TYPE_NONE;
    PL_BLOCKED_EVENT  blocked_event_payload       = {{0},{0}};
    BOOLEAN                 update = FALSE;
    STATUS                    status = ERROR;
/* BEGIN_IRIS_LIVE  */
/* PURPOSE:    To handle channel block notify to IRIS-WRAPPER and IRIS-SDK Client */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
    BOOLEAN           is_service_blocked = FALSE;
#endif
/* END_IRIS_LIVE  */

    pinlock_state = CLIENT_GetAutoOverridePinAfterSetup();
    if(GetState()!=BLOCKED_BUT_MASTER_LOCK_OVERRIDDEN)
    {
        if((GetState()!=BLOCKED_BUT_MANUAL_OVERRIDDEN && GetState()!=BLOCKED_BUT_AUTO_OVERRIDDEN)|| !pinlock_state)
    {
        if (OK == VIDEOGUARD_IsSystemStateUpdateRequired((TAG)(ULONG)context_id, &update)
             && (TRUE == update))
        {
            ResetAll();
        }
        status = ENGAPIStreamStateGetCurrentDecoderLocatorEx(context_id, &locator);
        if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
        {
            ENGAPIStreamStateGetCurrentDecoderInfoEx(context_id, &xconnection, &stream_type);

            /* CLIENT_EnableBlockOnPlayback() check is required as some customer
               doesn't want a block OSD to be displayed on playback */
            if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                STREAMSTATE_GetCurrentDecoderServiceLocatorEx(context_id, &locator);
            }
        }
        if (OK == FillBlockedEventPayload(context_id, &locator, &blocked_event_payload))
        {
            /* When block/unblock current service or other services while watching service
             * NotifyAppPostCommit updates the info and send notification to decoders as well as
             * blocked module accordingly. Additionally we are sending Channel locked callback
             * notification to dai-sdk
             */
/* BEGIN_IRIS_LIVE  */
/* PURPOSE:    To handle channel block notify to IRIS-WRAPPER and IRIS-SDK Client */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
            is_service_blocked = IsGivenChannelBlocked(&locator);
            if(is_service_blocked == TRUE)
            {
                EPGE_DBG(("NotifyAppPostCommit: is_service_blocked: %d  calling APIDaiSdkSetCAInfo for blocked notification",is_service_blocked));
                APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_LOCKED);
            }
#endif
/* END_IRIS_LIVE  */

            status = BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE,&blocked_event_payload);
        }
    }
    }
    else
    {
        status =OK;
    }
    return status;
}

static BOOLEAN
    IsGivenChannelBlocked(_in_ LOCATOR *locator)
    {
        BOOLEAN     retValue        = FALSE;

        EPGE_DBG(("IsGivenChannelBlocked service_id[%d] cache_type[%d]", locator->loc.srv_ref.service_id,
                            locator->extra_info.cache_info.cache_type));
        
        if(IsGivenChannelInBlockedServiceList(locator) == TRUE)
        {
            retValue = TRUE;
        }
        else if(IsGivenChannelInBlockedServiceCategoryList(locator) == TRUE)
        {
            retValue = TRUE;
        }

#ifdef FEATURE_TIME_BASED_BLOCK
        retValue = retValue & f_is_box_in_time_based_lock_period;
#endif
        EPGE_DBG(("IsGivenChannelBlocked: status[%d]",retValue));
        return retValue;
    }

static STATUS getServiceInfo(_in_ LOCATOR *locator, _out_ DVB_SERVICE_INFO *service_info)
{
    STATUS              status              = ERROR;
    LOCATOR         xtv_event_locator = {0};
    XCONNECTION     xconnection             = XCONNECTION_INVALID;
    STREAM_TYPE     stream_type             = STREAM_TYPE_NONE;

    EPGE_DBG(("getServiceInfo service_id[%d] cache_type[%d]", locator->loc.srv_ref.service_id,
                locator->extra_info.cache_info.cache_type));

    if(locator != NULL && service_info != NULL)
    {
        switch(locator->extra_info.cache_info.cache_type)
        {
            case LOCATOR_CACHE_TYPE_DVB_SI:
                status = DVBSIM_getDVBServiceInfo(locator, service_info);
                break;
        
            case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
                status =  ENGAPIOnSimGetServiceInfo(locator, service_info);
                break;
        
            default:
                break;
        }
        
        /* CQ#260886 - if DVBSIM_getDVBServiceInfo() API returns error (no live signal) then EPGEngine need to get the event service information from XTV */
        if (status != OK)
        {
            ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,&stream_type);
        
            EPGE_DBG(("getServiceInfo: stream_type[%d]",stream_type));
            if((stream_type == STREAM_TYPE_PLAYBACK) || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
            {
                status = ENGAPIStreamStateGetCurrentDecoderLocator(&xtv_event_locator);
            if (status == OK)
            {
                status = ENGAPIXtvEimGetXTVEventServiceInfo(&xtv_event_locator, service_info);
                    EPGE_DBG(("getServiceInfo: ENGAPIXtvEimGetXTVEventServiceInfo status[%d]",status));
                }
                else
                {
                    EPGE_ERROR_DBG(("getServiceInfo: Getting current decoder locator Failed status[%d]", status));
                }
            }
            else
            {
                /*MISRA*/
            }
        }
        else
        {
            EPGE_ERROR_DBG(("getServiceInfo: Getting service info Failed status[%d]", status));
        }
    }   
    return status;
}

/* To determing if the channel represented by service_ref is there is nvram list of blocked channels    */
static BOOLEAN
    IsGivenChannelInBlockedServiceList(_in_ LOCATOR *locator)
    {
        BOOLEAN     retValue        = FALSE;
        USHORT      pseudo_channel  = 0;
        STATUS              status              = ERROR;
        DVB_SERVICE_INFO    service_info        = {0};

        EPGE_DBG(("IsGivenChannelInBlockedServiceList service_id[%d] cache_type[%d]", locator->loc.srv_ref.service_id,
                    locator->extra_info.cache_info.cache_type));

        status = getServiceInfo(locator,&service_info);

        if (status == OK)
        {
            pseudo_channel = service_info.pseudo_ch;
            retValue = SDBM_API_IsServiceAvailable (SDBMAdapter_GetHandle(), pseudo_channel, SDBM_BLKDB);
        }
        else
        {
        	/*MISRA*/
        }

		EPGE_DBG(("IsGivenChannelInBlockedServiceList: status[%d]",retValue));
        return retValue;
    }

/* To determing if the service category of channel represented by service_ref is there in 
nvram list of blocked service categories  */
static BOOLEAN
    IsGivenChannelInBlockedServiceCategoryList(_in_ LOCATOR *locator)
    {
        BOOLEAN     retValue        = FALSE;
        STATUS              status              = ERROR;
        DVB_SERVICE_INFO    service_info        = {0};
        USHORT nv_blocked_index = 0;
        NVRAM_SERVICE_CATEGORY nv_blocked[SAFE_ARRAY_SIZE(EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES)] = {{0}};
        LONG max_blocked_service_categories = EPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES;    		
		
        EPGE_DBG(("IsGivenChannelInBlockedServiceCategoryList service_id[%d] cache_type[%d]", locator->loc.srv_ref.service_id,
                    locator->extra_info.cache_info.cache_type));

        status = STORAGE_API_GetBlockedServiceCategoryList(nv_blocked);

        if (status == OK)
        {
            status = getServiceInfo(locator,&service_info);
            if(status == OK)
            {
                for (nv_blocked_index = 0; (nv_blocked_index < max_blocked_service_categories) && (retValue == FALSE); nv_blocked_index++)
                {
                    if(nv_blocked[nv_blocked_index].genre_list_size != 0)
                    {
                        retValue = MatchServiceGenre(&service_info.service_genre,&nv_blocked[nv_blocked_index]);
                    }
                }
            }
        }
        else
        {
            /*MISRA*/           
        }

        EPGE_DBG(("IsGivenChannelInBlockedServiceList: status[%d]",retValue));
        return retValue;
    }

static BOOLEAN MatchServiceGenre(DVB_SERVICE_GENRE_INFO *srv_genre_info,NVRAM_SERVICE_CATEGORY *nv_genre_info)
{
    UBYTE genre_cnt = 0;
    UBYTE nv_genre_cnt = 0;
    UBYTE genre_match_cnt = 0;  
    BOOLEAN service_found = FALSE;

    for (genre_cnt = 0; (genre_cnt < srv_genre_info->genre_list_size)
                    && (FALSE == service_found); genre_cnt++)
    {
        for (nv_genre_cnt = 0;
            (nv_genre_cnt < nv_genre_info->genre_list_size) &&
            (FALSE == service_found); nv_genre_cnt++)
        {
            if (srv_genre_info->genre_list[genre_cnt] ==
                nv_genre_info->genre_list[nv_genre_cnt])
            {
                if(TRUE == nv_genre_info->match_all)
                {
                    genre_match_cnt++;
                    if(genre_match_cnt == nv_genre_info->genre_list_size)
                    {
                        /* Service found with the given genre combination*/
                        service_found = TRUE;
                        EPGE_DBG(("MatchServiceGenre :: service found"));
                    }
                }
                else
                {
                    /* Service found with the given genre */
                    service_found = TRUE;
                    EPGE_DBG(("MatchServiceGenre :: service found"));
                }                        
            }
        }
    }

    if (TRUE == nv_genre_info->exclude)
    {
        /* Toggle 'service_found', as 'exclude' option is set. */
        service_found = !service_found;
        EPGE_DBG(("MatchServiceGenre :: service found [%d]",service_found));
    }

    return service_found;
}

/****************************************************************************
 *
 *  Function Name : SetTimeout
 *  Description   : Sets a time CLIENT_BlockedChannelOverrideTimeout() in the
                    future and stores to be checked later.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
static void
    SetTimeout(TAG private_data)
    {
        LONG timeout;
        BOOLEAN update = FALSE;

        EPGE_DBG(("SetTimeout: called"));
        if ((OK == VIDEOGUARD_IsSystemStateUpdateRequired(private_data, &update))
             && (TRUE == update))
        {
            TIMEUTIL_GetUtcNdsCurrentTime(&f_blocked_unlock_timeout);
            timeout = CLIENT_BlockedChannelOverrideTimeout();
            APIAddSecondsToNdsTime(&f_blocked_unlock_timeout, timeout);
        }

    }

/****************************************************************************
 *
 *  Function Name : ClearTimeout
 *  Description   : Sets f_blocked_unlock_timeout to the current time. This will
 *                  mean that if it is checked it will identify a timeout.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : None
 *
 ******************************************************************************/
static void
    ClearTimeout(void)
    {
    	EPGE_DBG(("ClearTimeout: Time reset to current time"));
        TIMEUTIL_GetUtcNdsCurrentTime(&f_blocked_unlock_timeout);

        /* Go one second back in time so that timeout is garenteed to happen. */
        f_blocked_unlock_timeout.mutc--;
    }

/****************************************************************************
 *
 *  Function Name : WithinTimeout
 *  Description   : Checks to see if the timeout has occurred.
 *
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : TRUE is we are within the timeout.
 *                  FALSE otherwise.
 *
 ******************************************************************************/
static BOOLEAN
    WithinTimeout(void)
    {
        NDS_TIME        current_time    = {0};
        LONG            difference      = 0;
        BOOLEAN         within_timeout  = FALSE;

        /* Check whehter blocked unlock timeout is set or not */
        if ((f_blocked_unlock_timeout.mjd != 0) && (f_blocked_unlock_timeout.mutc != 0))
        {
            TIMEUTIL_GetUtcNdsCurrentTime(&current_time);
			EPGE_DBG(("WithinTimeout()current time[sec:%u mjd:%u] unlock time[sec:%u mjd:%u]",
			  current_time.mutc, current_time.mjd, f_blocked_unlock_timeout.mutc, f_blocked_unlock_timeout.mjd));
            difference = APPBASE_TimeDiff(f_blocked_unlock_timeout, current_time);

            if(difference > 0)
            {
                /* Return TRUE if the timeout hasn't occurred. */
                within_timeout = TRUE;
            }
            else
            {
            	/*MISRA*/
            }
        }

		EPGE_DBG(("WithinTimeout()within_timeout[%d]",within_timeout));

        return within_timeout;
    }

/***********************************************************************************************
 *
 *  Function Name : ResetAll
 *
 *  Description   : 1. Clear the timeout.
 *                  2. Set the state to WAITING_FOR_LOCKED_CHANNEL.
 *
 *  Arguments In  : None
 *  Modifies      : None
 *
 *  Returns       : NONE
 *
 **********************************************************************************************/
static void
    ResetAll(void)
    {
        TAG private_data = 0;

        EPGE_DBG(("Blocked ResetAll()"));

        ClearTimeout();
        if (OK == VIDEOGUARD_GetDefaultPrivateData(&private_data))
        {
            SetState(private_data, WAITING_FOR_LOCKED_CHANNEL);
        }
    }



/***********************************************************************************************
 *
 *  Function Name : HandleFromStandby
 *  Description   : Handles the event STB comes out from standby mode.
 *                  In this case we:
 *                  1. Clear the timeout.
 *                  2. Set the state to WAITING_FOR_LOCKED_CHANNEL.
 *                  All the above steps are wrapped in a ResetAll( ) function
 *                  3. If required Block the current channel.
 *                  4. Notify the videoguard module about this change.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : OK if event is handeled properly.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS
    HandleFromStandby(_in_ PL_BLOCKED_EVENT *payload)
    {
        STATUS      status      = ERROR;
        LOCATOR     activeLocator = {0};
        BOOLEAN update = FALSE;

        if (OK == VIDEOGUARD_IsSystemStateUpdateRequired(payload->private_data,&update)
             && (TRUE == update))
        {
            ResetAll();
        }
        else
        {
            /* Done only for secondary context */
            f_is_channel_blocked = FALSE;
        }

        status = STREAMSTATE_GetCurrentDecoderServiceLocatorEx((CONTEXT_ID)(ULONG)payload->private_data, &activeLocator);
        if(OK == status)
        {
            if (IsGivenChannelBlocked(&activeLocator))
            {
                Block(payload->private_data, FALSE);
            }
        }
        return status;
    }

/***********************************************************************************************
 *
 *  Function Name : HandleSmartCardRemoval
 *  Description   : Handles the event STB comes out from standby mode.
 *                  In this case we:
 *                  1. Clear the timeout.
 *                  2. Set the state to WAITING_FOR_LOCKED_CHANNEL.
 *                  All the above steps are wrapped in a ResetAll( ) function
 *                  3. If required Block the current channel.
 *                  4. Notify the videoguard module about this change.
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : OK if event is handeled properly.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS
    HandleSmartCardRemoval(_in_ PL_BLOCKED_EVENT *payload)
    {
        STATUS      status      = ERROR;
        LOCATOR     activeLocator = {0};
        BOOLEAN update = FALSE;

        status = STREAMSTATE_GetCurrentDecoderServiceLocatorEx((CONTEXT_ID)(ULONG)payload->private_data, &activeLocator);
        if(status == OK)
        {
            if (OK == VIDEOGUARD_IsSystemStateUpdateRequired(payload->private_data,&update)
                            && (TRUE == update))
            {
                ResetAll();
            }
            else
            {
                /* Used for secondary context */
                f_is_channel_blocked = FALSE;
            }

            if (IsGivenChannelBlocked(&activeLocator))
            {
                Block(payload->private_data, FALSE);
            }
        }

        return status;
    }

/***********************************************************************************************
 *  Function Name : HandleChannelChange
 *
 *  Description   : Handle the channel change
 *
 *  Arguments In  : PL_BLOCKED_EVENT *payload, containing the service_ref of the tuned channel
 *
 *  Returns       : void
 *
 **********************************************************************************************/
static STATUS
    HandleChannelChange(_in_ PL_BLOCKED_EVENT *payload)
    {
        SERVICE_REF service_ref = {0};
        LOCATOR locator = {0};
        BOOLEAN update = FALSE;

        if ((OK == VIDEOGUARD_IsSystemStateUpdateRequired(payload->private_data, &update))
            && (FALSE == update))
        {
            f_is_channel_blocked = FALSE;
        }

        service_ref = payload->service_ref;

        locator.loc_type    =   LOCATOR_TYPE_DVB_SERVICE;
        locator.loc.srv_ref =   service_ref;
        locator.extra_info.cache_info = payload->cache_info;

        if(BLOCKED_BUT_MASTER_LOCK_OVERRIDDEN != GetState())
       {
            if( (BLOCKED_BUT_MANUAL_OVERRIDDEN == GetState()) ||
                (BLOCKED_BUT_AUTO_OVERRIDDEN == GetState()) )
            {
                  SetTimeout(payload->private_data);
             }

            if (IsGivenChannelBlocked(&locator))
           {
                 if (WithinTimeout())
                {
                     AutoOverrideBlocking(payload);
                 }
                else
               {
                    Block(payload->private_data, payload->before_tune);
                }
            }
            else
           {
                BLOCKED_HideAVComponents(payload->private_data, FALSE, payload->before_tune);
                 SetState(payload->private_data, WAITING_FOR_LOCKED_CHANNEL);
            }
        }

        return OK;
    }

/***********************************************************************************************
 *  Function Name : HandleOverrideBlocking
 *
 *  Description   : Handle the override unblocking of a channel (usually preceeded by valid pin
 *                  by viewer). This function enables the AV components and sets the state appropriately
 *
 *  Arguments In  : PL_BLOCKED_EVENT *payload (which is ignored)
 *
 *  Returns       : void
 *
 **********************************************************************************************/

static STATUS
    HandleOverrideBlocking(_in_ PL_BLOCKED_EVENT *payload, _in_ BLOCKED_CHANNEL_STATE state)
    {
        STATUS status = ERROR;
        BOOLEAN update = FALSE;

        status = BLOCKED_HideAVComponents(payload->private_data, FALSE,FALSE);
        if (OK == status)
        {
            SetState(payload->private_data, state);
            if ((OK == VIDEOGUARD_IsSystemStateUpdateRequired(payload->private_data, &update))
                 && (FALSE == update))
            {
                /* Updated only for secondary context . Primary case is handled through  SetState API .
                Timer logic is not extended to secondary context */
                f_is_channel_blocked = FALSE;
            }
        }
        else
        {
            /*MISRA*/
        }
        return status;
    }


/***********************************************************************************************
 *
 *  Function Name : AutoOverrideBlocking
 *  Description   : Automatically unblock the blocked channel
 *                  1. Set the state to BLOCKED_BUT_AUTO_OVERRIDDEN
 *                  2. Show AV Components
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : OK if succesfully disabled the restictions.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS
    AutoOverrideBlocking(PL_BLOCKED_EVENT *payload)
    {
        STATUS status = ERROR;

        status = BLOCKED_HideAVComponents(payload->private_data, FALSE, payload->before_tune);

        if (status == OK)
        {
            SetState(payload->private_data, BLOCKED_BUT_AUTO_OVERRIDDEN);
        }

        return status;
    }


/***********************************************************************************************
 *
 *  Function Name : Block
 *  Description   : Block the channel
 *                  1. Set the state to BLOCKED_BUT_WAITING_FOR_UNBLOCK
 *                  2. Hide AV Components
 *
 *  Arguments In  : None
 *
 *  Modifies      : None
 *  Returns       : OK if succesfully disabled the restictions.
 *                  ERROR otherwise.
 *
 **********************************************************************************************/
static STATUS
    Block(TAG private_data, BOOLEAN before_tune)
    {
        STATUS status = ERROR;
        BOOLEAN update = FALSE;

        if ((OK == VIDEOGUARD_IsSystemStateUpdateRequired(private_data, &update))
            && (FALSE == update))
        {
            /* Updated only for secondary context */
            f_is_channel_blocked = TRUE;
        }

        status = BLOCKED_HideAVComponents(private_data, TRUE,before_tune);

        if (status == OK)
        {
            SetState(private_data, BLOCKED_BUT_WAITING_FOR_UNBLOCK);
        }
        return status;
    }

/***********************************************************************************************
 *  Function Name : SetState
 *
 *  Description   : Sets the state (f_current_blocked_state) to the state specified
 *
 *  Arguments In  : BLOCKED_CHANNEL_STATE state - The state to be set.
 *
 *  Returns       : void
 *
 **********************************************************************************************/
static void
    SetState(_in_ TAG private_data, _in_ BLOCKED_CHANNEL_STATE state)
    {
        BOOLEAN update = FALSE;

        if ((OK == VIDEOGUARD_IsSystemStateUpdateRequired(private_data, &update))
             && (TRUE == update))
    {
        f_current_blocked_state = state;
        EPGE_DBG(("SetState() state[%d]", state));
    }
    }


/***********************************************************************************************
 *  Function Name : GetState
 *
 *  Description   : Returns the current state (f_current_blocked_state).
 *
 *  Arguments In  : void.
 *
 *  Returns       : BLOCKED_CHANNEL_STATE state - The current state.
 *
 **********************************************************************************************/
static BLOCKED_CHANNEL_STATE
    GetState(void)
    {
    	EPGE_DBG(("GetState() state[%d]", f_current_blocked_state));
        return f_current_blocked_state;
    }

/***********************************************************************************************
 *  Function Name : NotifyVideoguard
 *
 *  Description   : Notify the blocking/unblocking to videoguard, which will forward the
 *                  notification to the application is so desired.
 *
 *  Arguments In  : void
 *
 *  Returns       : void
 *
 **********************************************************************************************/

static void
    NotifyVideoguard(_in_ TAG private_data)
    {
        /* Private data is the data which is abstract to this module
            and it is used to interact with videoguard and stream modules*/
        BOOLEAN                 blocked = FALSE;
        BLOCKED_CHANNEL_STATE   state   = GetState();
        PL_BLOCKED_STATUS       payload = {FALSE};
        STATUS					status = ERROR;
        BOOLEAN                         update = FALSE;

        if ((OK == VIDEOGUARD_IsSystemStateUpdateRequired(private_data, &update))
            && (TRUE == update))
        {
            if(state == BLOCKED_BUT_WAITING_FOR_UNBLOCK)
            {
                blocked = TRUE;
            }
            else
            {
            	/*MISRA*/
            }
        }
        else
        {
            /* Since we are relying on blocked state machine to know whether
                secondary context is blocked or not, we are using the below
                variable to set the state with videoguard */
             /* TODO : Handle blocked state machine for secondary context as well */
            blocked = f_is_channel_blocked;
        }

        /* Set the state with videoguard.c, so that it has the updated value */
        VIDEOGUARD_SetBlockedStatus(private_data, blocked);
        payload.blocked = blocked;
        payload.private_data = private_data;

        status = APISendSelfEvent(AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL, &payload, sizeof(PL_BLOCKED_STATUS));
        EPGE_DBG(("NotifyVideoguard() APISendSelfEvent status[%d]", status));
    }

static BOOLEAN IsBlockedServiceAvailable(_in_ USHORT pcn)
{
    BOOLEAN available = FALSE;

    if (pcn >= ONS_BLOCKED_BASE_OFFSET)
        available = ONSIM_IsServiceAvailable(pcn - ONS_BLOCKED_BASE_OFFSET);
    else
        available = DVBSIM_IsServiceAvailable(pcn);

    return available;
}

#ifdef FEATURE_TIME_BASED_BLOCK
static STATUS UpdateTimeBasedLockState(BOOLEAN *notify)
{
    STATUS status = ERROR;
    ULONG time_diff = 0;
    BOOLEAN current_lock_state = f_is_box_in_time_based_lock_period;
    f_is_box_in_time_based_lock_period = TIMEBASEDBLOCK_IsBoxInBlockPeriod(TIME_BASED_BLOCKED_MODE_SERVICE_LOCK);
    
    if(f_is_box_in_time_based_lock_period == TRUE)
    {
        status = TIMEBASEDBLOCK_CalculateWaitDuration(TIME_BASED_BLOCKED_MODE_SERVICE_LOCK,TIME_BASED_BLOCKED_STATE_UNBLOCKED,&time_diff);
    }
    else
    {
        status  = TIMEBASEDBLOCK_CalculateWaitDuration(TIME_BASED_BLOCKED_MODE_SERVICE_LOCK,TIME_BASED_BLOCKED_STATE_BLOCKED,&time_diff);
    }

    if(status == OK)
    {
        ClearTimeBasedBlockTimer();
        /*start the timer with time diff */
        StartTimeBasedBlockTimer(time_diff);
    }
  
    if(current_lock_state==f_is_box_in_time_based_lock_period)
    {
      *notify=FALSE;
    }
    else
    {
      *notify=TRUE;
    }
  
    return status;
}

static STATUS StartTimeBasedBlockTimer(ULONG delay)
{
    STATUS status = ERROR;

    EPGE_DBG((" StartTimeBasedBlockTimer delay [%d]", delay));

    if(delay > 0)
    {
        f_time_based_timer.delay = delay;
        f_time_based_timer.timer_proc = TimeBasedBlockTimerProc;
        status = TIMEUTIL_SetTimer(&f_time_based_timer);

        if (status != OK)
        {
            EPGE_ERROR_DBG((" Failed to Set State Machine Timer "));
        }
    }

    EPGE_DBG((" StartTimeBasedBlockTimer status ", status));
    return status;
}

static STATUS TimeBasedBlockTimerProc(_in_ TIMEUTIL_TIMER *timer)
{

      STATUS status = ERROR;

    status= BLOCKED_ProcessTimeBasedBlock();
    return status;
}

static void ClearTimeBasedBlockTimer(void)
{
    if (TIMEUTIL_IsTimerRunning(&f_time_based_timer))
    {
        TIMEUTIL_ClearTimer(&f_time_based_timer);
    }
}
#endif

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST

static void PopulateFilteredBlockServiceList(_in_ EPG_SERVICE_LIST_FILTER *srv_filter,
    _in_ UBYTE filter_count)
{
    STATUS status = ERROR;
    USHORT blocked_index = 0;
    USHORT pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    USHORT count = 0;
    USHORT num_valid_service = 0;
    BOOLEAN add = FALSE;
    ULONG network_type = NETWORK_TYPE_MASK_UNKNOWN;

    EPG_SERVICE_LIST_FILTER     bat_filter              = {0};
    EPG_SERVICE_LIST_FILTER     ons_filter              = {0};

    memset(&f_filt_block_list, 0, sizeof(FILTERED_BLOCKED_LIST));
    SERVICEQUERY_GetEPGServiceListFilterDetails(srv_filter, filter_count,
        &network_type, &bat_filter, &ons_filter);

    switch (srv_filter[0].list_type)
    {
    case EPG_SERVICE_LIST_TYPE_AUTO:
        EPGE_DBG(("PopulateFilteredBlockServiceList :: EPG_SERVICE_LIST_TYPE_AUTO"));
        for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
        {
            pseudo_channel = f_stored_blocked_info.blocked_channels[blocked_index].pseudo_channel;
            if (pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
            {
                if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL) ||
                (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID &&
                IsBlockedServiceAvailable(pseudo_channel) == TRUE) ||
                (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID &&
                IsBlockedServiceAvailable(pseudo_channel) == FALSE))
                {
                    status = IsServiceNeedToAddInFilteredBlockList(pseudo_channel,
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
                        f_filt_block_list.mark_cache_index[count++] = blocked_index;
                    }
                }
            }
        }
        num_valid_service = count;
        break;

    case EPG_SERVICE_LIST_TYPE_MANUAL:
        EPGE_DBG(("PopulateFilteredBlockServiceList :: EPG_SERVICE_LIST_TYPE_MANUAL"));
        for (blocked_index = 0;
        ( (blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES) && (count < EPGE_NV_MAX_BLOCKED_SERVICES) );
        blocked_index++)
        {
            pseudo_channel = f_stored_blocked_info.blocked_channels[blocked_index].pseudo_channel;

            if ((srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_ALL) ||
                (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_VALID &&
                IsBlockedServiceAvailable(pseudo_channel) == TRUE) ||
                (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID &&
                IsBlockedServiceAvailable(pseudo_channel) == FALSE ))
            {
                if (pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
                {
                    /*No need to handle the status of below API here, as status tells whether
                    service is valid service or not which is not required it to handle it here.*/
                     status = IsServiceNeedToAddInFilteredBlockList(pseudo_channel,
                        network_type, &bat_filter , &ons_filter, &add);
                    if ((SQ_ERROR_SERVICE_NOT_FOUND == status) &&
                        (srv_filter[0].list_sub_type == EPG_SERVICE_LIST_SUB_TYPE_INVALID))
                    {
                        add = TRUE;
                        status = OK;
                    }
                    if (add == TRUE)
                    {
                        f_filt_block_list.mark_cache_index[count] = blocked_index;
                        ++count;
                        ++num_valid_service;
                    }
                }
                else
                {
                    f_filt_block_list.mark_cache_index[count] = blocked_index;
                    ++count;
                }
            }
        }
        break;

    default:
        EPGE_ERROR_DBG(("PopulateFilteredBlockServiceList: List Type: Unknown"));
        break;
    }

    EPGE_DBG(("PopulateFilteredBlockServiceList: Filter List Size:%d", count));
    f_filt_block_list.in_use = TRUE;
    f_filt_block_list.list_size  = count;
    f_filt_block_list.num_valid_service = num_valid_service;
    f_filt_block_list.list_type = (UBYTE)srv_filter[0].list_type;
    f_filt_block_list.list_sub_type = (UBYTE)srv_filter[0].list_sub_type;
    f_filt_block_list.filter_count = filter_count;
    memcpy(&(f_filt_block_list.service_filter), srv_filter,
        (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

    EPGE_DBG(("PopulateFilteredBlockServiceList::list size[%d] num_service[%d]",
        f_filt_block_list.list_size, num_valid_service));
}

static void
    CheckIfChannelPresentInBlockedList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,_out_ BOOLEAN *found,
                                            _out_ USHORT *blocked_index, _in_ FILTERED_BLOCKED_LIST *block_serv_list)
    {
        USHORT              count                   = 0;
        SERVICE_CHANNEL_NUM channel_num             = ILLEGAL_CHANNEL_NUMBER;

        for(count = 0; count < block_serv_list->list_size; count++)
        {
            BLOCKED_GetChannelNumberFromServiceIndex(count, &channel_num, block_serv_list);
            if(pseudo_ch == channel_num)
            {
                *blocked_index  = count;
                *found          = TRUE;
                break;
            }
        }
    }

static STATUS AddServiceToManualBlockList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ USHORT service_index, _in_ FILTERED_BLOCKED_LIST *block_serv_list,
    _in_ USHORT *stored_count)
{
    USHORT nv_channel_no = 0;
    STATUS status = ERROR;
    USHORT nvram_index = 0;

    EPGE_DBG(("AddServiceToManualBlockList"));
    nvram_index = SERVICE_INDEX(block_serv_list->mark_cache_index[service_index]);
    EPGE_DBG(("AddServiceToManualBlockList: nvram_index[%d]",
        nvram_index));

    if (f_stored_blocked_info.blocked_channels[nvram_index].pseudo_channel == ILLEGAL_CHANNEL_NUMBER)
    {
        nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch))?
                  ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+ ONS_BLOCKED_BASE_OFFSET : pseudo_ch;
        f_stored_blocked_info.blocked_channels[nvram_index].pseudo_channel = (USHORT)nv_channel_no;
        *stored_count = *stored_count + 1;
        status = OK;
    }
    else
    {
        EPGE_ERROR_DBG(("Trying to override valid data"));
    }
    RefreshFilteredBlockList();

    return status;
}

static STATUS SetServiceToManualBlockList(_in_ SERVICE_CHANNEL_NUM pseudo_ch,
    _in_ USHORT service_index, _in_ FILTERED_BLOCKED_LIST *block_serv_list,
    _in_ USHORT *stored_count, _out_ EPG_SERVICE_INFO *serv_info)
{
    USHORT nv_channel_no = 0;
    STATUS status = ERROR;
    USHORT nvram_index = 0;
    USHORT serv_index = 0;
    BOOLEAN ch_found = FALSE;

    EPGE_DBG(("SetServiceToManualBlockList"));
    nvram_index = SERVICE_INDEX(block_serv_list->mark_cache_index[service_index]);
    EPGE_DBG(("SetServiceToManualBlockList: nvram_index[%d]",
        nvram_index));


    if (f_stored_blocked_info.blocked_channels[nvram_index].pseudo_channel == ILLEGAL_CHANNEL_NUMBER)
    {
        *stored_count = *stored_count + 1;
        EPGE_DBG(("SetServiceToManualBlockList: Inserted at Empty index[%d]", nvram_index));
    }
    else
    {
        nv_channel_no = f_stored_blocked_info.blocked_channels[nvram_index].pseudo_channel;

        if (nv_channel_no >= BASE_ONS_FAV_INDEX)
        {
            serv_index = (nv_channel_no - BASE_ONS_FAV_INDEX);
            status = ONSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info, EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED);
        }
        else
        {
            DVBSIM_CheckIfPseudoChIsInTable(nv_channel_no, &ch_found, &serv_index, FALSE);

            if (TRUE == ch_found)
                status = DVBSIM_GetEPGServiceInfoAtIndex(serv_index , serv_info);
        }
    }

    nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch))?
              ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+ ONS_BLOCKED_BASE_OFFSET : pseudo_ch;

    f_stored_blocked_info.blocked_channels[nvram_index].pseudo_channel = (USHORT)nv_channel_no;
    status = OK;

    RefreshFilteredBlockList();

    return status;
}

static STATUS
    AddServiceToAutoBlockList(_in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ USHORT service_index,
                                _in_ FILTERED_BLOCKED_LIST *block_serv_list, _in_ USHORT *stored_count)
    {
        STATUS      status              = ERROR;
        USHORT      slot                = 0;
        USHORT      count               = 0;
        USHORT      nv_channel_no       = 0;
        USHORT      filt_size_count     = 0;

        status = GetFreeSlotInList(&slot, &filt_size_count);
        if(status == OK)
        {
            for(count = slot; count < EPGE_NV_MAX_BLOCKED_SERVICES; count++)
            {
                if(f_stored_blocked_info.blocked_channels[count].pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
                {
                    f_stored_blocked_info.blocked_channels[slot].pseudo_channel = f_stored_blocked_info.blocked_channels[count].pseudo_channel;
                    slot = count;
                    filt_size_count++;
                }
                if(filt_size_count == *stored_count)
                {
					nv_channel_no = (TRUE == ONSIM_IsPCNBelongsToOtherNetworkServices((SERVICE_CHANNEL_NUM)pseudo_ch))?
                              ONSIM_GetSlotIndexFromChannelNumber(pseudo_ch, FALSE)+ ONS_BLOCKED_BASE_OFFSET : pseudo_ch;

                    f_stored_blocked_info.blocked_channels[slot].pseudo_channel         = nv_channel_no;
					*stored_count = *stored_count +1;
                    break;
                }
            }
			RefreshFilteredBlockList();
        }
        return status;
    }

static STATUS
    GetFreeSlotInList(_out_ USHORT *slot, _out_ USHORT *filt_size_count)
    {
        STATUS      status              = ERROR;
        USHORT      count               = 0;
        USHORT      size_count          = 0;

        for(count = 0; count< EPGE_NV_MAX_BLOCKED_SERVICES; count++)
        {

            if(f_stored_blocked_info.blocked_channels[count].pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
            {
                size_count++;
            }
            else
            {
                *slot               = count;
                *filt_size_count    = size_count;
                status              = OK;
                break;
            }
        }
        return status;
    }

static void
    RefreshFilteredBlockList(void)
    {
        UBYTE                           filter_count = 0;
        EPG_SERVICE_LIST_FILTER         service_filter[EPGE_MAX_FILTER_COUNT];

        filter_count = f_filt_block_list.filter_count;
        memcpy(service_filter, &(f_filt_block_list.service_filter), (EPGE_MAX_FILTER_COUNT*sizeof(EPG_SERVICE_LIST_FILTER)));

        PopulateFilteredBlockServiceList(service_filter,filter_count);
    }


static STATUS IsServiceNeedToAddInFilteredBlockList(_in_ USHORT nv_fav_ch_num,
    _in_ ULONG network_type, _out_ EPG_SERVICE_LIST_FILTER *bat_filter ,
    _out_ EPG_SERVICE_LIST_FILTER *ons_filter, _out_ BOOLEAN *add_to_filtered_list)
{
    STATUS status = ERROR;
    SERVICE_CHANNEL_NUM channel_num             = ILLEGAL_CHANNEL_NUMBER;

    channel_num = (nv_fav_ch_num < ONS_BLOCKED_BASE_OFFSET)? nv_fav_ch_num :
        ONSIM_GetPseudoChannelNumberAtSlotIndex(nv_fav_ch_num - ONS_BLOCKED_BASE_OFFSET);

    if (nv_fav_ch_num < ONS_BLOCKED_BASE_OFFSET)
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
            status = SERVICEQUERY_ProcessServiceBasedOnChannelNum(channel_num,
                ons_filter, SERVICE_BELONGS_TO_FTA, add_to_filtered_list);
        }
    }
    return status;
}

static STATUS
	PopulateBlockedCache(_in_ STORED_BLOCKED_INFO *info)
	{
		STATUS      status			= ERROR;
		USHORT 	   count 			= 0;

		memset(info,0,sizeof(STORED_BLOCKED_INFO));

        status = SDBM_API_RetrieveList ( (void *)info->blocked_channels, SDBM_BLKDB);

		if(status == OK)
		{
			for(count = 0; count < EPGE_NV_MAX_BLOCKED_SERVICES ; count++)
			{
				if(info->blocked_channels[count].pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
				{
					info->stored_block_count++;
				}
			}
		}
		return status;
	}

static void RemovedBlockServiceUpdation(_in_ USHORT blocked_index,
    _out_ USHORT *num_removed_services)
{
    f_stored_blocked_info.blocked_channels[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    (*num_removed_services)++;
}

static STATUS FillBlockedEventPayload(_in_ CONTEXT_ID context_id, _in_ LOCATOR *locator,
                            _out_ PL_BLOCKED_EVENT *blocked_event_payload)
{
    blocked_event_payload->private_data = (TAG)(ULONG)context_id;
    blocked_event_payload->service_ref = locator->loc.srv_ref;
    blocked_event_payload->before_tune = FALSE;
    blocked_event_payload->cache_info.cache_type  = locator->extra_info.cache_info.cache_type;
    blocked_event_payload->cache_info.cache_index = locator->extra_info.cache_info.cache_index;

    return OK;
}

/* Refreshes the Blocked service list in NVRAM */
STATUS ENGAPIBlockedRefreshBlockedServiceList (_in_ UBYTE refresh_mode)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBlockedRefreshBlockedServiceList "));
    EPGE_DBG(("ENGAPIBlockedRefreshBlockedServiceList: refresh_mode: %u", refresh_mode));

    switch (refresh_mode)
    {
#ifdef FEATURE_SKIPPED_SERVICE
        case LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE:
                status = SDBM_API_RefreshDbOnSkippedServiceUpdate(SDBMAdapter_GetHandle(), SDBM_BLKDB);
                break;
#endif /* FEATURE_SKIPPED_SERVICE */

        case LIST_REFRESH_ON_BROADCASTER_SERVICES_UPDATE:
                status  = SDBM_API_RefreshDbOnBatUpdate(SDBMAdapter_GetHandle(), 0, SDBM_BLKDB);
                break;

        default:
             EPGE_ERROR_DBG(("ENGAPIBlockedRefreshBlockedServiceList ::: Illegal Refresh Mode"));
            break;
    }

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
                if (status == OK)
                {
                    BLOCKED_Rollback();
                }
#endif

    EPGE_DBG(("ENGAPIBlockedRefreshBlockedServiceList: Return status: %u", status));
    EPGE_EXIT_DBG(("ENGAPIBlockedRefreshBlockedServiceList "));

    return status;
}

#ifdef _DEBUG

/* Please do not delete this debug API */
void PrintBlocked(void)
{
    USHORT blocked_index;
    USHORT  pseudo_channel  = ILLEGAL_CHANNEL_NUMBER;

    EPGE_DBG(("****************************************"));
    EPGE_DBG(("Print Blocked Channels:"));

    for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
    {
        pseudo_channel = f_stored_blocked_info.blocked_channels[blocked_index].pseudo_channel;
        if (pseudo_channel != ILLEGAL_CHANNEL_NUMBER)
            EPGE_DBG(("Blocked Channel PCN:%d", pseudo_channel));
    }
    EPGE_DBG(("Total Blocked Channels: %d", f_stored_blocked_info.stored_block_count));
    EPGE_DBG(("****************************************"));
}
#endif

#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

