/*****************************************************************************
*  Copyright (c) 2014  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC(Personal Planner Server - Client)
*  File Name         : ppsc_urlConfig.c
*  Author            : Raviteja K
*  Originated        :
*
*  Description       : This file contains the configuration required for PSSC URL generation
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdint.h>
#include <string.h>
#include "memman.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "http_api_async.h"
#include "ppsc_api.h"
#include "ppsc_int.h"
#include "ppsc_init.h"
#include "ppsc_task.h"
#include "ppsc_store.h"
#include "ppsc_urlConfig.h"

/*
 * Structure is indexed to get configuration of filter params
 * so the configuration of all the enums PPSC_API_REQUEST_PARAM_TYPE are defined here in the order defined 
 */
static PPSC_Request_Param_Config_t queryParamInfo[PPSC_MAX_OPTIONAL_PARAMS] =
{
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_START,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_START,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_TIME,
        "&filter:startTime=",
        PPSC_FILTER_PARAM_TYPE_SYSTIME,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_TIME,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSTIME,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_TITLE,
        "&title=",
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID,
        "",
        PPSC_FILTER_PARAM_TYPE_SYSLOC,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE,
        "&filter:pvr=",
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_IGNORE_CONFLICTS,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_KEEP,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_LOCK,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_RECURRENCE,
        "&filter:recurrence=",
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_GUARD_TIME,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSTIME,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_GUARD_TIME,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSTIME,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_LINK_EPISODE_TYPE,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_LINK_CHANNEL_TYPE,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_PRIORITY,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_EVENT_START_TIME,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSTIME,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_EVENTCHANNEL,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_LAST_VIEWED_POSITION,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLANG_LANGUAGE,
        "&lang=",
        PPSC_FILTER_PARAM_TYPE_SYSLANG,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT,
        "&limit=",
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET,
        "&offset=",
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_QUERY_ITEM_TOTAL,
        "&total=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE,
        "&filter:type=",
        PPSC_FILTER_PARAM_TYPE_BITFIELD,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE,
        "&filter:state=",
        PPSC_FILTER_PARAM_TYPE_BITFIELD,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP,
        "&pset=",
        PPSC_FILTER_PARAM_TYPE_ENUM,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_COLLAPSE,
        "&collapse=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_IS_PLAYED,
        "&filter:played=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_BOOKING_PENDING,
        "&filter:bookingPending=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_ADULT,
        "&filter:adult=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA,
        "&metadata=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_FRAGMENTS,
        "&fragments=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_PRIVATE_DATA,
        "&privateData=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_LIST_ONLY_CONFLICTED_ITEMS,
        "&filter:hasConflicts=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_CONFLICTED_ITEMS,
        "&conflicts=",
        PPSC_FILTER_PARAM_TYPE_BOOL,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_PARENTAL_RATING,
        "&filter:parentalRating=",
        PPSC_FILTER_PARAM_TYPE_INT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_SERIES_ID,
        "&filter:series=",
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL,
        "",
        PPSC_FILTER_PARAM_TYPE_URI,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE,
        "&filter:notificationHandle=",
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP,
        "&pset=",
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP,
        "&channel-pset=",
        PPSC_FILTER_PARAM_TYPE_SYSSTR,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_END,
        "",                                             /*This will be defined when use case is realised.Presently it is not used*/
        PPSC_FILTER_PARAM_TYPE_START,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID,
        "",
        PPSC_FILTER_PARAM_TYPE_CONFIG_INFO,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_URI,
        "",
        PPSC_FILTER_PARAM_TYPE_SYSLOC,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_EVENT_REF,
        "",
        PPSC_FILTER_PARAM_TYPE_SYSLOC,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_SERVICE_REF,
        "",
        PPSC_FILTER_PARAM_TYPE_SYSLOC,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_CONTENT_ID,
        "&filter:contentId=",
        PPSC_FILTER_PARAM_TYPE_DEPENDENT,
        0U
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_INSTANCE_ID,
        "",
        PPSC_FILTER_PARAM_TYPE_DEPENDENT,
        0U
    }
};


static PPSC_Urlg_Request_Config_t requestConfigArray[(int32_t)PPSC_API_REQUEST_TYPE_END + 1] =
{
    {
        PPSC_API_REQUEST_TYPE_START,
        "",
        "",
        0U,
        {{0U}}
    },

    {
        PPSC_API_REQUEST_TYPE_ADD_BOOKING,
        "",
        "",
        0U,
        {{0U}}
    },
    {
        PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM,
        "",
        "",
        0U,
        {{0U}}
    },
    {
        PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM,
        "",
        "",
        0U,
        {{0U}}
    },
    {
        PPSC_API_REQUEST_TYPE_GET_CONFLICTED_ITEMS,
        "",
        "",
        0U,
        {{0U}}
    },
    {
        PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS,
        "/pps/",
        "/catalog?",
        1U,
        {
            {
                PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID,
                "households/",
                PPSC_FILTER_PARAM_TYPE_CONFIG_INFO,
                0U
            }
        }
    },
    {
        PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM,
        "",
        "?",
        1U,
        {
            {
                PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_URI,
                "",
                PPSC_FILTER_PARAM_TYPE_SYSLOC,
                0U
            }
        }
    },
    {
        PPSC_API_REQUEST_TYPE_GET_PVRS,
        "/pps/",
        "",
        2U,
        {
            {
                PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID,
                "households/",
                PPSC_FILTER_PARAM_TYPE_CONFIG_INFO,
                1U
            },
            {
                 PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE,
                "/pvrs/",
                PPSC_FILTER_PARAM_TYPE_SYSSTR,
                2U
            }
        }
    }
};

static PPSC_Request_Param_Config_t sortParamInfo[(int32_t)PPSC_API_LIST_SORT_TYPE_END] = 
{
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_START,
        "",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_TITLE,
        "title",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_GENRE,
        "genre",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_START_TIME,
        "startTime",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_CREATED_TIME,
        "created",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_END_AVAILABILITY_TIME,
        "endAvailability",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_EXPIRATION_TIME,
        "expiration ",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_LAST_PLAYED_TIME,
        "lastPlayed",
        0U,
        0U
    },
    {
        (uint32_t)PPSC_API_LIST_SORT_TYPE_LOGICAL_CHANNEL_NUMBER,
        "channel",
        0U,
        0U
    }
};

static PPSC_Param_Enum_Value_Mapping_t filterEnumValueMapping[PPSC_MAX_ENUMS] =
{
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP,
        4U,
        {
            {
                (uint32_t)PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP0,
                "Group0"
            },
            {
                (uint32_t)PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP1,
                "Group1"
            },
            {
                (uint32_t)PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP2,
                "Group2"
            },
            {
                (uint32_t)PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP3,
                "Group3"
            }
        }
    }
};

static PPSC_Param_BitMap_Value_Mapping_t filterBitmapValueMapping[PPSC_URLG_MAX_BITFIELDS] = 
{
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE,
        {
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_BOOKED,
                "BOOKED"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_RECORDING,
                "RECORDING"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_RECORDED,
                "RECORDED"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_DOWNLOADING,
                "DOWNLOADING"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_DOWNLOADED,
                "DOWNLOADED"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_FAILED,
                "FAILED"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_DELETED,
                "DELETED"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_EXPIRED,
                "EXPIRED"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_STATE_ACTIVE,
                "ACTIVE"
            }
        }
    },
    {
        (uint32_t)PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE,
        {
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_LINEAR_RECORDING,
                "LINEAR-RECORDING"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_REMINDER,
                "REMINDER"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_VOD_ASSET,
                "VOD-ASSET"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_RECOMMENDATION,
                "RECOMMENDATION"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_PDL,
                "PDL"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_RECURRENCE,
                "RECURRENCE"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_COLLAPSED_INSTANCE,
                "COLLAPSED-INSTANCE"
            },
            {
                (uint32_t)PPSC_API_CATALOG_ITEM_TYPE_LIST_ITEM,
                "LIST-ITEM"
            }
       }
    }
};

static PPSC_Param_Config_Info_Mapping_t configInfoMapping[PPSC_MAX_CONFIG_REQ_TYPE] =
{
    {
        (uint32_t)PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS,
        1,
        {PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID},
        0,
        {PPSC_API_REQUEST_PARAM_TYPE_START}
    },
    {
        (uint32_t)PPSC_API_REQUEST_TYPE_GET_PVRS,
        1,
        {PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID},
        0,
        {PPSC_API_REQUEST_PARAM_TYPE_START}
    }
};

static PPSC_Param_Dependent_Filter_Mapping dependentFilterMapping[PPSC_MAX_CONFIG_DEPENDENT_FILTERS] = 
{
    {
        PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_CONTENT_ID,
        PPSC_FILTER_PARAM_TYPE_SYSLOC,
        PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_INSTANCE_ID,
        PPSC_FILTER_DEPENDENCY_TYPE_POST,
        PPSC_FILTER_DEPENDENCY_LEVEL_SOFT,
        "&filter:scheduleInstance=" /*This string is used if dependent filter param id is set else use str from filter mapping*/
    },
    {
        PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_INSTANCE_ID,
        PPSC_FILTER_PARAM_TYPE_SYSLOC,
        PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_CONTENT_ID,
        PPSC_FILTER_DEPENDENCY_TYPE_PRE,
        PPSC_FILTER_DEPENDENCY_LEVEL_HARD,
        "~"
    }
};

PPSC_Request_Param_Config_t* PPSC_Urlg_Get_OptionaParamInfo(void)
{
    return queryParamInfo;
}

PPSC_Urlg_Request_Config_t* PPSC_Urlg_Get_RequestConfigInfo(void)
{
    return requestConfigArray;
}

PPSC_Param_Enum_Value_Mapping_t* PPSC_Urlg_Get_FilterEnumValueMapping(void)
{
    return filterEnumValueMapping;
}

PPSC_Param_BitMap_Value_Mapping_t* PPSC_Urlg_Get_FilterBitValueMapping(void)
{
    return filterBitmapValueMapping;
}

PPSC_Request_Param_Config_t* PPSC_Urlg_Get_SortParamInfo(void)
{
    return sortParamInfo;
}

PPSC_Param_Config_Info_Mapping_t* PPSC_Urlg_Get_ConfigInfoMapping(void)
{
    return configInfoMapping;
}

PPSC_Param_Dependent_Filter_Mapping* PPSC_Urlg_Get_DependentFilterMapping(void)
{
    return dependentFilterMapping;
}

