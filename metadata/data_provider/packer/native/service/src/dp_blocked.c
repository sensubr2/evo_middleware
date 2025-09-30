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
*  File Name           :  dp_blocked.c                                           *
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
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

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

#include "clientdef.h"

#include "sqlite3.h"

#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"

#include "blocked_query.h"
#include "dbutil.h"
#include "dbsadapter.h"

/* For Logging */
#include "applog.h"

#ifdef FEATURE_DAI_SDK
#include "api_dai_sdk.h"
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_BLOCKED_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*************************    Local Variables     ****************************/

/*
 * The time when overriding of blocked channel expires. This changes every
 * time the timer is set
 */
NDS_TIME f_blocked_unlock_timeout = {0,0};

/* BLOCKED CHANNELS RELATED STATES */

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
static void SetTimeout (TAG private_data);

static void ClearTimeout(void);

static void SetState(TAG private_data, BLOCKED_CHANNEL_STATE state);

static void ResetAll(void);

static void NotifyVideoguard(TAG private_data);

static BOOLEAN WithinTimeout(void);

static BOOLEAN IsGivenChannelInBlockedList(LOCATOR *locator);

static STATUS HandleFromStandby (PL_BLOCKED_EVENT * payload);

static STATUS HandleSmartCardRemoval(PL_BLOCKED_EVENT * payload);

static STATUS HandleChannelChange(PL_BLOCKED_EVENT* payload);

static STATUS HandleOverrideBlocking(PL_BLOCKED_EVENT * payload, BLOCKED_CHANNEL_STATE state);

static STATUS AutoOverrideBlocking(PL_BLOCKED_EVENT *payload);

static STATUS Block(TAG private_data, BOOLEAN before_tune);

static BLOCKED_CHANNEL_STATE GetState(void);

static STATUS FillBlockedEventPayload(_in_ LOCATOR * locator,
                                _out_ PL_BLOCKED_EVENT * blocked_event_payload);

static STATUS PopulateBlockedCache(void);

/****************External Functions Exposed ******************************/

/* Gets the blocked service list from NVRAM */
STATUS ENGAPIBlockedGetBlockedServiceList(_out_ LONG *channel_list,
        _in_ USHORT size, _in_ USHORT filter)
{
    STATUS status = ERROR;

    if ((NULL == channel_list) || (size > EPGE_NV_MAX_BLOCKED_SERVICES))
    {
        EPGE_ERROR_DBG(("ENGAPIBlockedGetBlockedServiceList: Invalid Parameters"));
        return status;
    }

    EPGE_ENTRY_DBG(("ENGAPIBlockedGetBlockedServiceList"));
    EPGE_DBG(("ENGAPIBlockedGetBlockedServiceList: Filter[%d] size[%d]",
            filter, size));

    status = BLOCKEDQUERY_GetBlockedServiceList(channel_list, filter, size);
    EPGE_DBG(("ENGAPIBlockedGetBlockedServiceList: BLOCKEDQUERY_GetBlockedServiceList:"
        "status[%d]", status));
    return status;
}

/* Gets the blocked service list from NVRAM */
STATUS ENGAPIBlockedSetBlockedServiceList(_in_ LONG *channel_list,
        _in_ USHORT size)
{
    STATUS                  status                      = ERROR;
    LOCATOR                 locator                     =   {0};
    PL_BLOCKED_EVENT        blocked_event_payload       = {{0},{0}};
    BOOLEAN                 before_update               = FALSE;
    BOOLEAN                 after_update                = TRUE;
    BOOLEAN                 pinlock_state               = FALSE;
    XCONNECTION             xconnection                 =   XCONNECTION_INVALID;
    STREAM_TYPE             stream_type                 =   STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG((" ENGAPIBlockedSetBlockedServiceList "));
    EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList size:%d", size));

    if(channel_list != NULL)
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

            before_update = IsGivenChannelInBlockedList(&locator);
            EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList before_update:%d", before_update));

            status = BLOCKEDQUERY_SetBlockedServiceList(channel_list, size);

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

            after_update = IsGivenChannelInBlockedList(&locator);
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

                    if (OK == FillBlockedEventPayload(&locator, &blocked_event_payload))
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
    }/* end of if(channel_list != NULL) */
    else
    {
    	EPGE_ERROR_DBG(("channel_list is NULL"));
    }

	EPGE_DBG(("ENGAPIBlockedSetBlockedServiceList() status[%d]",status));
    EPGE_EXIT_DBG((" ENGAPIBlockedSetBlockedServiceList "));

    return status;

}/* end of ENGAPIBlockedSetBlockedServiceList() */

/* Get the num of the blocked channels set by the user */
STATUS ENGAPIBlockedGetBlockedListSize(_out_ LONG* size)
{
    STATUS status = ERROR;

    status = BLOCKEDQUERY_GetBlockedListSize((USHORT*)size);
    EPGE_DBG(("ENGAPIBlockedGetBlockedListSize: BLOCKEDQUERY_GetBlockedListSize: "
        "status[%d] ", status));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }
    return status;
}

STATUS ENGAPIBlockedGetMaxBlockedListSize(_out_ LONG *size)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBlockedGetMaxBlockedListSize"));

    if (NULL != size)
    {
        *size = EPGE_NV_MAX_BLOCKED_SERVICES;
        status = OK;
    }

    EPGE_DBG(("ENGAPIBlockedGetMaxBlockedListSize: size: %d", *size));
    EPGE_EXIT_DBG(("ENGAPIBlockedGetMaxBlockedListSize"));
    return status;
}

STATUS ENGAPIBlockedRemoveAllChannels(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBlockedRemoveAllChannels"));

    status = BLOCKEDQUERY_RemoveAllBlockedChannels();
    EPGE_DBG(("ENGAPIBlockedRemoveAllChannels: BLOCKEDQUERY_RemoveAllBlockedChannels:"
            " status[%d]", status));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }
    return status;
}

STATUS ENGAPIBlockedRemoveChannelAtIndex(_in_ USHORT blocked_index)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIBlockedRemoveChannelAtIndex"));
    EPGE_DBG(("ENGAPIBlockedRemoveChannelAtIndex(): blocked_index[%d]",
            blocked_index));

    status = BLOCKEDQUERY_RemoveBlockedChannelAtIndex(blocked_index);
    EPGE_DBG(("ENGAPIBlockedRemoveChannelAtIndex: "
        "BLOCKEDQUERY_RemoveBlockedChannelAtIndex: status[%d]", status));
    if (SQLITE_OK != status)
    {
        status = ERROR;
    }

    return status;
}

BOOLEAN ENGAPIBlockedIsBlocked(_in_ USHORT pseudo_channel)
{
    STATUS status = ERROR;
    BOOLEAN is_blocked = FALSE;

    status = BLOCKEDQUERY_IsBlocked(pseudo_channel, &is_blocked);
    EPGE_DBG(("ENGAPIBlockedIsBlocked: BLOCKEDQUERY_IsBlocked: status[%d] "
        "is_blocked[%d] pseudo_channel[%d]", status, is_blocked, pseudo_channel));
    return is_blocked;
}

STATUS ENGAPIBlockedOverrideBlocking(BLOCKED_EVENT event)
{
    STATUS status = ERROR;
    PL_BLOCKED_EVENT blocked_event_payload = {{0},{0}};

    EPGE_ENTRY_DBG(("ENGAPIBlockedOverrideBlocking"));

    blocked_event_payload.before_tune = FALSE;
    if (OK == VIDEOGUARD_GetDefaultPrivateData(
        &blocked_event_payload.private_data))
    {
        status = BLOCKED_Handler(event,
                    &blocked_event_payload);
    }
    EPGE_DBG(("ENGAPIBlockedIsBlocked() status[%d]",status));
    EPGE_EXIT_DBG(("ENGAPIBlockedOverrideBlocking"));

    return status;
}

STATUS ENGAPIBlockedHandleCurrentChannel(_in_ USHORT lcn)
{
        BOOLEAN                 pinlock_state               = FALSE;
        STATUS                  status                      = ERROR;
        LOCATOR                 locator                     = {0};
        EPG_SERVICE_INFO        serv_info                   = {{0}};
        PL_BLOCKED_EVENT        blocked_event_payload       = {{0},{0}};
        XCONNECTION             xconnection                 = XCONNECTION_INVALID;
        STREAM_TYPE             stream_type                 = STREAM_TYPE_NONE;
        CONTEXT_ID              context_id                  = CONTEXT_ID_INVALID;
#ifdef FEATURE_DAI_SDK
        BOOLEAN                 is_service_blocked          = FALSE;
#endif /* FEATURE_DAI_SDK */


        EPGE_ENTRY_DBG(("ENGAPIBlockedHandleCurrentChannel"));

        status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
        EPGE_DBG(("ENGAPIBlockedHandleCurrentChannel lcn : %d status %d", lcn, status));
        if (status == OK)
        {
            EPGE_DBG(("ENGAPIBlockedHandleCurrentChannel current locator Type:%d", locator.loc_type));
            if (locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);
                EPGE_DBG(("ENGAPIBlockedHandleCurrentChannel Stream Type:%d", stream_type));
                /* CLIENT_EnableBlockOnPlayback() check is required as some customer
                    doesn't want a block OSD to be displayed on playback */
                if ((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                    || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                {
                    STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
                }
            }
        }
            status = ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator(&locator, &serv_info);
            if ((status == OK) && (serv_info.actual_channel_num == lcn))
            {
                pinlock_state = CLIENT_GetAutoOverridePinAfterSetup();
                if((GetState()!=BLOCKED_BUT_MANUAL_OVERRIDDEN && GetState()!=BLOCKED_BUT_AUTO_OVERRIDDEN) || !pinlock_state)
                {
                    ResetAll();
                    if (OK == FillBlockedEventPayload(&locator, &blocked_event_payload))
                    {
#ifdef FEATURE_DAI_SDK
                        is_service_blocked = IsGivenChannelInBlockedList(&locator);
                        if(is_service_blocked == TRUE)
                        {
                            EPGE_DBG(("NotifyAppPostCommit: is_service_blocked: %d calling "
                                " APIDaiSdkSetCAInfo for blocked notification",is_service_blocked));
                            (void)APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_LOCKED);
                        }
#endif /* FEATURE_DAI_SDK */
                        status = BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE,&blocked_event_payload);
                    }
                }
            }
        else
        {
            EPGE_ERROR_DBG((" ENGAPIServiceQueryGetEPGServiceInfoFromServiceLocator "
                " status %d OR not current LCN %d" ,status , serv_info.actual_channel_num));
        }

    EPGE_DBG(("ENGAPIBlockedHandleCurrentChannel exit status :%d", status));
    EPGE_EXIT_DBG(("ENGAPIBlockedHandleCurrentChannel"));
   return status;
}

STATUS
    ENGAPIBlockedGetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info, _in_ USHORT size)
    {
		return ERROR;
	}

STATUS
    ENGAPIBlockedSetBlockedServiceCategoryList(DVB_SERVICE_GENRE_INFO *svc_genre_info, _in_ USHORT size)
    {
		return ERROR;
	}

STATUS
    ENGAPIBlockedGetMaxServiceCategoryListSize(_out_ LONG* size)
    {
		return ERROR;
	}

STATUS
    ENGAPIBlockedGetBlockedServiceCategoryListSize(_out_ LONG* size)
    {
		return ERROR;
	}

BOOLEAN
    ENGAPIBlockedIsServiceBlockedByServiceCategory(_in_ LOCATOR *locator)
	{
		return ERROR;
	}
/****************Functions Internal To AppEngine ******************************/
STATUS BLOCKED_Init(void)
{
    return PopulateBlockedCache();
}

STATUS BLOCKED_Handler(_in_ BLOCKED_EVENT event, _in_ PL_BLOCKED_EVENT *payload)
{
    STATUS status = ERROR;

    if (NULL == payload)
    {
        return status;
    }
    EPGE_ENTRY_DBG(("BLOCKED_Handler"));

    EPGE_DBG(("BLOCKED_Handler() event[%d] service_id[%d] before_tune[%d] "
        "cache_type[%u] cache_index[%u]",event, payload->service_ref.service_id,
        payload->before_tune, payload->cache_info.cache_type,
        payload->cache_info.cache_type));

    switch(event)
    {
    case BLOCKED_EVENT_CHANNEL_CHANGE:
        status = HandleChannelChange(payload);
        break;

   case BLOCKED_EVENT_OVERRIDE_BLOCKING:
        status = HandleOverrideBlocking(payload,BLOCKED_BUT_MANUAL_OVERRIDDEN);
#ifdef FEATURE_DAI_SDK
        if(status == OK)
        {
            EPGE_DBG(("BLOCKED_Handler: calling APIDaiSdkSetCAInfo(CHANNEL_UNLOCKED) for event[%d]",event));
            (void)APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE_CHANNEL_UNLOCKED);
        }
#endif /* FEATURE_DAI_SDK */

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
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)TRUE);
#endif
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
            EPGE_DBG(("Event not notified! payload= 0x%x and before tune "
                "status:%d",payload, payload->before_tune));
        }
    }
    else
    {
        /*MISRA*/
    }
    EPGE_DBG(("BLOCKED_Handler() status[%d]",status));

    EPGE_EXIT_DBG(("BLOCKED_Handler"));

    return status;
}

STATUS BLOCKED_RefreshBlockedOnBroadcasterUpdate(void)
{
    STATUS status = ERROR;

    status = BLOCKEDQUERY_RefreshBlockedOnBatUpdate();
#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
    if (OK == status)
    {
        BLOCKED_Rollback();
    }
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

    return status;
}

/* This API is used to update the pseudo channel of Favorites from BAT/NIT format
 * to ONS format (slot number + ONS_BLOCKED_BASE_OFFSET).
 * This is used to Map the Blocked channel entry of Telecolombus Phase-1 to Phase-2
 * Warning: Please think twice before using this API.
 */
STATUS BLOCKED_CheckAndUpdateList(void)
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
STATUS BLOCKED_HideAVComponents(_in_ TAG private_data, _in_ BOOLEAN hide,
        _in_ BOOLEAN before_tune)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("BLOCKED_HideAVComponents"));
    EPGE_DBG(("BLOCKED_HideAVComponents: hide[%d], before_tune[%d]",
        hide, before_tune));

    if (hide)
    {
        /* Disable Subtitles on zapping to blocked channel for IVP Projects */
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)FALSE);
#endif
        status = STREAM_HideAVComponents(private_data,
                    AV_BLOCK_REQ_MODULE_BLOCKED, hide);
        EPGE_DBG(("BLOCKED_HideAVComponents: STREAM_HideAVComponents "
            "status[%d]",status));
    }
    else
    {
        /* Enable Subtitles on unblocking channel while starting AV Decoding for IVP Projects */
#ifdef FEATURE_OPEN_APP_SUPPORT
        status = APISetCoreConfigParam(ENABLE_INTERACTIVE_APPS_SUBTITLES, (TAG)TRUE);
#endif
        if(before_tune == FALSE)
        {
            status = STREAM_HideAVComponents(private_data,
                        AV_BLOCK_REQ_MODULE_BLOCKED, hide);
            EPGE_DBG(("BLOCKED_HideAVComponents: STREAM_HideAVComponents "
                "status [%d]",status));
        }
    }/* End if(hide)*/

    EPGE_EXIT_DBG(("BLOCKED_HideAVComponents with status [%d]",status));

    return status;
}

STATUS BLOCKED_Rollback(void)
{
    STATUS status = ERROR;
	SYSTEM_STATUS loc_status = DP_API_STATUS_NOT_OK;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    EPGE_DBG(("BLOCKED_Rollback"));

    status = STORAGE_API_GetBlockedChannelList(blocked_channels);
    EPGE_DBG(("BLOCKED_Rollback: STORAGE_API_GetBlockedChannelList: status[%d]", status));

    if (OK == status)
    {
        loc_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
            blocked_channels, DBS_DB_BLKDB);
        EPGE_DBG(("BLOCKED_Rollback: DBS_API_CommitList: loc_status[%u]", loc_status));

        if (DP_API_STATUS_OK == loc_status)
        {
            status = OK;
        }
        else
        {
            status = ERROR;
        }
    }
    return status;
}

STATUS BLOCKED_CommitIntoDB(_in_ NVRAM_BLOCKED_CHANNEL *block_list)
{
    STATUS                  status                      = ERROR;
    LOCATOR                 locator                     = {0};
    PL_BLOCKED_EVENT        blocked_event_payload       = {{0},{0}};
    BOOLEAN                 before_update               = FALSE;
    BOOLEAN                 after_update                = FALSE;
    BOOLEAN                 pinlock_state               = FALSE;
    XCONNECTION             xconnection                 = XCONNECTION_INVALID;
    STREAM_TYPE             stream_type                 = STREAM_TYPE_NONE;

    EPGE_ENTRY_DBG(("BLOCKED_Commit"));

    ENGAPIStreamStateGetCurrentDecoderLocator(&locator);

    if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

        /* CLIENT_EnableBlockOnPlayback() check is required as some customer
           doesn't want a block OSD to be displayed on playback */
        if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
            || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
        {
            STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
        }
    }

    before_update = IsGivenChannelInBlockedList(&locator);

    status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
            (void *) block_list, DBS_DB_BLKDB);

    after_update = IsGivenChannelInBlockedList(&locator);

    if(after_update != before_update)
    {
        pinlock_state = CLIENT_GetAutoOverridePinAfterSetup();
        if((GetState()!=BLOCKED_BUT_MANUAL_OVERRIDDEN && GetState()!=BLOCKED_BUT_AUTO_OVERRIDDEN)|| !pinlock_state)
        {
            ResetAll();
            status |=  ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
            if(locator.loc_type == LOCATOR_TYPE_XTV_EVENT)
            {
                ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection, &stream_type);

                /* CLIENT_EnableBlockOnPlayback() check is required as some customer
                   doesn't want a block OSD to be displayed on playback */
                if((stream_type == STREAM_TYPE_PLAYBACK && CLIENT_EnableBlockOnPlayback())
                    || (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
                {
                    STREAMSTATE_GetCurrentDecoderServiceLocator(&locator);
                }
            }
            if (OK == FillBlockedEventPayload(&locator, &blocked_event_payload))
            {
                status |= BLOCKED_Handler(BLOCKED_EVENT_CHANNEL_CHANGE,&blocked_event_payload);
            }
        }
    }/* end of if(after_update != before_update) */

	EPGE_EXIT_DBG(("BLOCKED_Commit::status= %d",status));
    return status;
}

BOOLEAN BLOCKED_IsCurrentViewingChannelBlocked(void)
{
    return f_is_channel_blocked;
}

void BLOCKED_HandleStreamStop(_in_ TAG private_data)
{
    BLOCKED_CHANNEL_STATE state = GetState();

    EPGE_DBG(("BLOCKED_HandleStreamStop"));

    VIDEOGUARD_SetBlockedStatus(private_data, FALSE);

    if ((state == BLOCKED_BUT_MANUAL_OVERRIDDEN) ||
        (state == BLOCKED_BUT_AUTO_OVERRIDDEN))
    {
        SetTimeout(private_data);
    }

    SetState(private_data, WAITING_FOR_LOCKED_CHANNEL);

    EPGE_EXIT_DBG(("BLOCKED_HandleStreamStop"));
}

/*************************Static Functions**************************************/
/* Internal functions */
static STATUS PopulateBlockedCache(void)
{
    STATUS status = ERROR;
	SYSTEM_STATUS loc_status = DP_API_STATUS_NOT_OK;

    EPGE_DBG(("PopulateBlockedCache"));

    loc_status = DBS_API_UpdateList(DBSAdapter_GetClientHandle(), DBS_DB_BLKDB);
    EPGE_DBG(("PopulateBlockedCache: DBS_API_UpdateList: loc_status[%u]", loc_status));

    if (DP_API_STATUS_OK == loc_status)
    {
        status = OK;
    }
    else
    {
        status = ERROR;
    }
    return status;
}

static BOOLEAN IsGivenChannelInBlockedList(_in_ LOCATOR *locator)
{
    STATUS status = ERROR;
    DVB_SERVICE_INFO service_info = {0};
    LOCATOR xtv_event_locator = {0};
    XCONNECTION xconnection = XCONNECTION_INVALID;
    STREAM_TYPE stream_type = STREAM_TYPE_NONE;
    USHORT pseudo_channel = 0;
    BOOLEAN is_found = FALSE;

    EPGE_DBG(("IsGivenChannelInBlockedList service_id[%d] cache_type[%d]",
            locator->loc.srv_ref.service_id,
            locator->extra_info.cache_info.cache_type));

    switch (locator->extra_info.cache_info.cache_type)
    {
        case LOCATOR_CACHE_TYPE_DVB_SI:
            status = DVBSIM_getDVBServiceInfo(locator, &service_info);
            break;

        case LOCATOR_CACHE_TYPE_DVB_FTA_STORED:
            status =  ENGAPIOnSimGetServiceInfo(locator, &service_info);
            break;

        default:
            break;
    }

    /* CQ#260886 - if DVBSIM_getDVBServiceInfo() API returns error (no live signal) then EPGEngine need to get the event service information from XTV */
    if (status != OK)
    {
        ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,&stream_type);

        EPGE_DBG(("IsGivenChannelInBlockedList: stream_type[%d]",stream_type));
        if ((stream_type == STREAM_TYPE_PLAYBACK) ||
            (stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK))
        {
            status = ENGAPIStreamStateGetCurrentDecoderLocator(&xtv_event_locator);
            if (status == OK)
            {
                status = ENGAPIXtvEimGetXTVEventServiceInfo(&xtv_event_locator,
                            &service_info);
                EPGE_DBG(("IsGivenChannelInBlockedList: "
                    "ENGAPIXtvEimGetXTVEventServiceInfo status[%d]", status));
            }
            else
            {
                EPGE_ERROR_DBG(("IsGivenChannelInBlockedList: Getting current "
                    "decoder locator Failed status[%d]", status));
            }
        }
        else
        {
            /*MISRA*/
        }
    }
    else
    {
        EPGE_ERROR_DBG(("IsGivenChannelInBlockedList: Getting service info "
                "Failed status[%d]", status));
    }

    if (status == OK)
    {
        pseudo_channel = service_info.pseudo_ch;
        is_found = ENGAPIBlockedIsBlocked(pseudo_channel);
    }
    return is_found;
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
            if (IsGivenChannelInBlockedList(&activeLocator))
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

            if (IsGivenChannelInBlockedList(&activeLocator))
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

          if (IsGivenChannelInBlockedList(&locator))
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

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
static STATUS FillBlockedEventPayload(_in_ LOCATOR *locator,
                            _out_ PL_BLOCKED_EVENT *blocked_event_payload)
{
    STATUS status = ERROR;

    if (OK == VIDEOGUARD_GetDefaultPrivateData(&(blocked_event_payload->private_data)))
    {
        blocked_event_payload->service_ref = locator->loc.srv_ref;
        blocked_event_payload->before_tune = FALSE;
        blocked_event_payload->cache_info.cache_type  = locator->extra_info.cache_info.cache_type;
        blocked_event_payload->cache_info.cache_index = locator->extra_info.cache_info.cache_index;
        status = OK;
    }

    return status;
}

/* Refreshes the Blocked service list in NVRAM */
STATUS ENGAPIBlockedRefreshBlockedServiceList (_in_ UBYTE refresh_mode)
{
    STATUS status = ERROR;

// Need to be implemented after ONS integrated
#if 0
    EPGE_ENTRY_DBG(("ENGAPIBlockedRefreshBlockedServiceList "));
    EPGE_DBG(("ENGAPIBlockedRefreshBlockedServiceList: refresh_mode: %u", refresh_mode));

    switch (refresh_mode)
    {
#ifdef FEATURE_SKIPPED_SERVICE
        case LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE:
                status = SDBM_API_RefreshDbOnSkippedServiceUpdate(SDBMAdapter_GetHandle(), SDBM_BLKDB);
                break;
#endif /* FEATURE_SKIPPED_SERVICE */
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
#endif
    return status;
}
#endif /* FEATURE_OPTIMIZED_SERVICE_LIST */

