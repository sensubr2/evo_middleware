/*****************************************************************************
*  Copyright (c) 2020       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Task/Module Name     : Service
*  File Name            : service_statistics.c
*  Author               : Jaison Francis
*  Originated           : 15-Apr-2020
*
*  Description          : Service statistics update.
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"


/* API Includes */
#include "apitype.h"

#include "locator.h"
#include "systemutil_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "ppsc_api.h"
#include "apirtc.h"
#include "rtc.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_client_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "dp_db_service.h"
#include "service_db.h"
#include "service_statistics.h"


#include "setypes.h"
#include "sequery.h"


typedef struct _STASTISTICS_DATA
{
    bool is_update_started;
    SERVICE_VIEWED_DURATION *duration_cache;
    SERVICE_VIEWED_DURATION *updated_duration;
    void        *statistics_buffer;
    uint16_t    nb_cached_items;
    ULONG       update_timer_id;
}STASTISTICS_DATA;

static STASTISTICS_DATA f_statistics_data = {0};
#define SEC_TO_MILLISEC 1000

/* ************* Static functions ********************** */
static void StatisticsUpdateTimerCb(ULONG timer_id, TAG user_data);
static SYSTEM_STATUS StartStatisticsUpdateTimer(void);
static void StopStatisticsUpdateTimer(void);
static SYSTEM_STATUS Allocate_buffers(void);
static void Free_buffers(void);
static SYSTEM_STATUS FetchStatisticsDataFromSE(uint16_t *items_cnt);
static SYSTEM_STATUS PopulateUpdatedStatisticsList(uint16_t nb_se_items, uint16_t *nb_updates);
static SYSTEM_STATUS UpdateStatisticsDataInDB(uint16_t nb_updates);
static SYSTEM_STATUS UpdateStatiscticsDataCache(uint16_t nb_se_items);

/******************************************************************************
*  Timer callback
******************************************************************************/
static void StatisticsUpdateTimerCb(ULONG timer_id, TAG user_data)
{
    DBS_PostEvent(DP_EV_STATISTICS_UPDATE_TIMER, NULL, 0);
}

/******************************************************************************
*  Starts the update timer
******************************************************************************/
static SYSTEM_STATUS StartStatisticsUpdateTimer(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    if ((0 != g_dbs_configurations.serv_duration_update_frequency) &&
    (OK == SetTimerCallbackWithUserData(g_dbs_configurations.serv_duration_update_frequency * SEC_TO_MILLISEC,
                                        NULL,
                                        StatisticsUpdateTimerCb,
                                        &f_statistics_data.update_timer_id)))
    {
        status = DP_API_STATUS_OK;
    }
    return (status);
}

/******************************************************************************
*  Stops the update timer
******************************************************************************/
static void StopStatisticsUpdateTimer(void)
{
    (void)CancelAlarmWithUserData(f_statistics_data.update_timer_id);
    f_statistics_data.update_timer_id = INVALID_TIMER_ID;

}

/******************************************************************************
*  Allocates internal buffers
******************************************************************************/
static SYSTEM_STATUS Allocate_buffers(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    uint16_t list_size = g_dbs_configurations.max_most_viewed_services;

    if(f_statistics_data.duration_cache == NULL)
    {
        /* Buffer for caching last updated services data*/
        f_statistics_data.duration_cache = (SERVICE_VIEWED_DURATION *)DP_Malloc(list_size * sizeof(SERVICE_VIEWED_DURATION));
        memset(f_statistics_data.duration_cache, 0x00, list_size * sizeof(SERVICE_VIEWED_DURATION));
    }
    if(f_statistics_data.updated_duration == NULL)
    {
        /* Buffer for the changed list*/
        f_statistics_data.updated_duration = (SERVICE_VIEWED_DURATION *)DP_Malloc(2*list_size * sizeof(SERVICE_VIEWED_DURATION));
        memset(f_statistics_data.updated_duration, 0x00, 2*list_size * sizeof(SERVICE_VIEWED_DURATION));
    }
    if(f_statistics_data.statistics_buffer == NULL)
    {
        /* Buffer to get data from Statistics Engine*/
        f_statistics_data.statistics_buffer = DP_Malloc(list_size * sizeof(SE_SERVICE_RECORD));
        memset(f_statistics_data.statistics_buffer, 0x00, list_size * sizeof(SE_SERVICE_RECORD));
    }

    if((f_statistics_data.duration_cache != NULL) &&
        (f_statistics_data.updated_duration != NULL) &&
        (f_statistics_data.statistics_buffer != NULL))
    {
        status = DP_API_STATUS_OK;
    }

    return (status);
}

/******************************************************************************
*  Free internal buffers
******************************************************************************/
static void Free_buffers(void)
{
    if(f_statistics_data.duration_cache != NULL)
    {
        DP_Free(f_statistics_data.duration_cache);
        f_statistics_data.duration_cache = NULL;
    }
    if(f_statistics_data.updated_duration != NULL)
    {
        DP_Free(f_statistics_data.updated_duration);
        f_statistics_data.updated_duration = NULL;
    }
    if(f_statistics_data.statistics_buffer != NULL)
    {
        DP_Free(f_statistics_data.statistics_buffer);
        f_statistics_data.statistics_buffer = NULL;
    }
}

/******************************************************************************
*  Fetches the most viewed list from Statitics Engine
******************************************************************************/
static SYSTEM_STATUS FetchStatisticsDataFromSE(uint16_t *items_cnt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SESTATUS se_status = SESTATUS_ERROR;
    SE_LIST_PARAM list_param;
    uint16_t nb_items = g_dbs_configurations.max_most_viewed_services;
    void * buffer = f_statistics_data.statistics_buffer;

    DBS_DECLARE_FUNCTION("FetchStatisticsDataFromSE");
    DBS_LOG_FN_ENTRY();

    if((items_cnt != NULL) && (buffer != NULL))
    {
        list_param.list_type = FAOURITE_CHANNEL;
        list_param.sort_order = DESCENDING;
        list_param.sort_type = SE_LIST_SORT_TYPE_DURATION;
        list_param.list_user_id = 0U;
        memset(buffer, 0x00, nb_items * sizeof(SE_SERVICE_RECORD));
        *items_cnt = 0U;

        if(SESTATUS_OK == (se_status = SEQUERYAPI_GetList(&list_param, 0, &nb_items, buffer)))
        {
            *items_cnt = nb_items;
            status = DP_API_STATUS_OK;
            DBS_LOG_INFO1(("SE returned[%d] items ",nb_items));
        }
        else
        {
            DBS_LOG_ERROR(("SEQUERYAPI_GetList() Failed with [0x%X] ", se_status));
        }
    }

    DBS_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
*  Finds the modified list
******************************************************************************/
static SYSTEM_STATUS PopulateUpdatedStatisticsList(uint16_t nb_se_items, uint16_t *nb_updates)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    uint16_t    cache_cnt = 0U;
    uint16_t    stcs_cnt = 0U;
    uint16_t    updated_cnt = 0U;
    uint16_t    nb_cached_items = f_statistics_data.nb_cached_items;
    SE_SERVICE_RECORD   *statistics_buffer = (SE_SERVICE_RECORD *)f_statistics_data.statistics_buffer;
    SERVICE_VIEWED_DURATION *duration_cache = f_statistics_data.duration_cache;
    SERVICE_VIEWED_DURATION *updated_duration = f_statistics_data.updated_duration;
    uint16_t list_size = g_dbs_configurations.max_most_viewed_services;

    DBS_DECLARE_FUNCTION("PopulateUpdatedStatisticsList");
    DBS_LOG_FN_ENTRY();

    memset(updated_duration, 0x00, 2*list_size * sizeof(SERVICE_VIEWED_DURATION));
    *nb_updates = 0U;

    /*
        There are 3 cases:
        1. Duration changed for a service which is in cache. Update this entry
        2. New entry found in list retrieved from SE. Update this entry
        3. Last cached entry missing in new SE list. Update this entry with 0 duration 
    */
    for(stcs_cnt = 0U; stcs_cnt<nb_se_items; stcs_cnt++)
    {
        if(statistics_buffer[stcs_cnt].duration != 0U)
        {
            for(cache_cnt = 0U; cache_cnt<nb_cached_items; cache_cnt++)
            {
                if((statistics_buffer[stcs_cnt].serv_ref.service_id == duration_cache[cache_cnt].service_reference.service_id) &&
                    (statistics_buffer[stcs_cnt].serv_ref.transport_stream_id == duration_cache[cache_cnt].service_reference.transport_stream_id) &&
                    (statistics_buffer[stcs_cnt].serv_ref.original_network_id == duration_cache[cache_cnt].service_reference.original_network_id))
                {
                    if(statistics_buffer[stcs_cnt].duration != duration_cache[cache_cnt].duration)
                    {
                        /* Case1: Duration changed for existing service entry*/
                        updated_duration[updated_cnt].duration = statistics_buffer[stcs_cnt].duration;
                        updated_duration[updated_cnt].service_reference.service_id = statistics_buffer[stcs_cnt].serv_ref.service_id;
                        updated_duration[updated_cnt].service_reference.original_network_id = statistics_buffer[stcs_cnt].serv_ref.original_network_id;
                        updated_duration[updated_cnt].service_reference.transport_stream_id = statistics_buffer[stcs_cnt].serv_ref.transport_stream_id;
                        updated_cnt++;
                    }
                    duration_cache[cache_cnt].duration = 0U; //to denote this entry is taken care
                    break;
                }
            }

            if(cache_cnt == nb_cached_items)
            {
                /* Case 2: This is a new service we got from SE*/
                updated_duration[updated_cnt].duration = statistics_buffer[stcs_cnt].duration;
                updated_duration[updated_cnt].service_reference.service_id = statistics_buffer[stcs_cnt].serv_ref.service_id;
                updated_duration[updated_cnt].service_reference.original_network_id = statistics_buffer[stcs_cnt].serv_ref.original_network_id;
                updated_duration[updated_cnt].service_reference.transport_stream_id = statistics_buffer[stcs_cnt].serv_ref.transport_stream_id;
                updated_cnt++;
            }
        }
    }
    /*
        Handle case 3:
        Now all entries in cached list with non zero duration values are entries missing in new SE list
    */
    for(cache_cnt = 0U; cache_cnt<nb_cached_items; cache_cnt++)
    {
        if(duration_cache[cache_cnt].duration != 0U)
        {
            updated_duration[updated_cnt].duration = 0U;
            updated_duration[updated_cnt].service_reference.service_id = duration_cache[cache_cnt].service_reference.service_id;
            updated_duration[updated_cnt].service_reference.original_network_id = duration_cache[cache_cnt].service_reference.original_network_id;
            updated_duration[updated_cnt].service_reference.transport_stream_id = duration_cache[cache_cnt].service_reference.transport_stream_id;
            updated_cnt++;
        }
    }

    if(status == DP_API_STATUS_OK)
    {
        *nb_updates = updated_cnt;
    }

    DBS_LOG_FN_EXIT(status);
    return (status);

}

/******************************************************************************
*  Updates statistics to db
******************************************************************************/
static SYSTEM_STATUS UpdateStatisticsDataInDB(uint16_t nb_updates)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    SERVICE_VIEWED_INFO updated_duration;

    DBS_DECLARE_FUNCTION("UpdateStatisticsDataInDB");
    DBS_LOG_FN_ENTRY();

    updated_duration.no_of_services = nb_updates;
    updated_duration.new_duration = f_statistics_data.updated_duration;

    if((status = DBS_DB_UpdateViewedDuration(&updated_duration)) != DP_API_STATUS_OK)
    {
        DBS_LOG_ERROR(("DBS_DB_UpdateViewedDuration() Failed with [0x%X] ", status));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DBS_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
*  Updates the cache with new list
******************************************************************************/
static SYSTEM_STATUS UpdateStatiscticsDataCache(uint16_t nb_se_items)
{
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    uint16_t list_size = g_dbs_configurations.max_most_viewed_services;
    uint16_t indx = 0U;
    SE_SERVICE_RECORD   *statistics_buffer = (SE_SERVICE_RECORD *)f_statistics_data.statistics_buffer;
    SERVICE_VIEWED_DURATION *duration_cache = f_statistics_data.duration_cache;

    DBS_DECLARE_FUNCTION("UpdateStatiscticsDataCache");
    DBS_LOG_FN_ENTRY();

    memset(duration_cache, 0x00, list_size * sizeof(SERVICE_VIEWED_DURATION));

    for(indx = 0U; indx < nb_se_items; indx++)
    {
        duration_cache[indx].duration = statistics_buffer[indx].duration;
        duration_cache[indx].service_reference.service_id = statistics_buffer[indx].serv_ref.service_id;
        duration_cache[indx].service_reference.original_network_id = statistics_buffer[indx].serv_ref.original_network_id;
        duration_cache[indx].service_reference.transport_stream_id = statistics_buffer[indx].serv_ref.transport_stream_id;
    }

    f_statistics_data.nb_cached_items = nb_se_items;
    DBS_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
*  Function Name : DBS_STAT_StartStatisticsUpdate
******************************************************************************/
/*!

*  \brief         Start the statistics update.
*                 Starts a timer to periodically update the data.
*
*  \param[in]     none.
*
*  \return        Returns status of the request
******************************************************************************/

SYSTEM_STATUS DBS_STAT_StartStatisticsUpdate(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_STAT_StartStatisticsUpdate");
    DBS_LOG_FN_ENTRY();

    if(!f_statistics_data.is_update_started)
    {
        if(Allocate_buffers() != DP_API_STATUS_OK)
        {
            DBS_LOG_ERROR(("Failed to allocate_buffers"));
        }
        else if((StartStatisticsUpdateTimer()) != DP_API_STATUS_OK)
        {
            DBS_LOG_ERROR(("Failed to start timer"));
        }
        else
        {
            f_statistics_data.is_update_started = TRUE;
            status = DP_API_STATUS_OK;
        }
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DBS_LOG_FN_EXIT(status);
    return (status);
}

/******************************************************************************
*  Function Name : DBS_STAT_StopStatisticsUpdate
******************************************************************************/
/*!

*  \brief         Stop the statistics update.
*                 Stops the periodic timer.
*
*  \param[in]     none.
*
*  \return        Returns status of the request
******************************************************************************/
SYSTEM_STATUS DBS_STAT_StopStatisticsUpdate(void)
{
    if(f_statistics_data.is_update_started)
    {
        StopStatisticsUpdateTimer();
        Free_buffers();
    }
    f_statistics_data.is_update_started = FALSE;

    return DP_API_STATUS_OK;
}

/******************************************************************************
*  Function Name : DBS_STAT_UpdateStatisticsData
******************************************************************************/
/*!

*  \brief         Update the statistics data.
*                 Used for context switching from periodic timer.
*
*  \param[in]     none.
*
*  \return        Returns status of the request
******************************************************************************/
SYSTEM_STATUS DBS_STAT_UpdateStatisticsData(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    uint16_t nb_se_items = 0U;
    uint16_t nb_updates = 0U;

    DBS_DECLARE_FUNCTION("DBS_STAT_UpdateStatisticsData");
    DBS_LOG_FN_ENTRY();

    do
    {
        if(DP_API_STATUS_OK != FetchStatisticsDataFromSE(&nb_se_items))
        {
            DBS_LOG_ERROR(("Failed to fetch statistics data from SE"));
        }
        else if(nb_se_items == 0U)
        {
            status = DP_API_STATUS_OK;
            break;
        }
        else if(DP_API_STATUS_OK != PopulateUpdatedStatisticsList(nb_se_items, &nb_updates))
        {
            DBS_LOG_ERROR(("PopulateUpdatedStatisticsList Failed"));
        }
        else if(nb_updates == 0U)
        {
            status = DP_API_STATUS_OK;
            break;
        }
        else if(DP_API_STATUS_OK != UpdateStatisticsDataInDB(nb_updates))
        {
            DBS_LOG_ERROR(("UpdateStatisticsDataInDB Failed"));
        }
        else if(DP_API_STATUS_OK != UpdateStatiscticsDataCache(nb_se_items))
        {
            DBS_LOG_ERROR(("UpdateStatiscticsDataCache Failed"));
        }
        else
        {
            status = DP_API_STATUS_OK;
        }
    }while(0);

    /* Restart the timer*/
    if(DP_API_STATUS_OK != StartStatisticsUpdateTimer())
    {
        DBS_LOG_ERROR(("Failed to restart update timer"));
    }

    DBS_LOG_FN_EXIT(status);
    return (status);
}

#ifdef __cplusplus

}

#endif

