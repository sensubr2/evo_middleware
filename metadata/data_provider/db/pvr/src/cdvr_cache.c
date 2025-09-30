/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution PVR Metadata
*  Task/Module Name     : PVR
*  File Name            : cdvr_cache.c
*  Author               : Dilip Kumar
*  Originated           : 14/11/2014
*
*  Description          : CDVR Cache interfaces implementation.
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/* ANSI Includes */
#include <string.h>
#include <nds/xstd.h>

#ifdef DP_JSON_PERFORMANCE_DEBUG
#include <sys/time.h>
#endif

/* General Includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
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
#include "apiprov.h"
#include "dupm_api.h"

/* Service includes */
#include "dp_api.h"
#include "dp_internal.h"
#include "pvr_internal.h"

#include "dp_db_planner.h"
#include "db_client_internal.h"
#include "db_client_api.h"
#include "cdvr_cache.h"
#include "pvr_log.h"
#include "pvr_cfg.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parse_catalogitem.h"

#define DP_CDVR_CACHE_NAME                             "CDVR_CACHE"     /* CDVR Cache for registering as client with PPSC */
#define DP_CDVR_CACHE_NUM_PPSC_REQ_PARAMS              9U               /* Number of PPSC params for CDVR Cache page request */
#define DP_CDVR_CACHE_INVALID_NUM_PPSC_REQ_PARAMS      0U               /* Invalid Number of PPSC params for CDVR Cache page request */
#define DP_CDVR_CACHE_NUM_PPSC_SORT_CRTIERIA           1U               /* Number of PPSC sort criterias for CDVR Caching */
#define DP_CDVR_CACHE_DEFAULT_QUERY_ITEM_LIMIT         30U              /* Default Items limit of PPSC Query for CDVR caching if
                                                                           CDVR_CACHE_REQUEST_ITEM_LIMIT is not defined in pvr cfg. */
#define DP_CDVR_CACHE_DEFAULT_MAX_CACHE_ITEMS          2500U            /* Default maximum number of cache items to be stored if
                                                                           CDVR_CACHE_MAX_TOTAL_RESULTS is not defined in pvr cfg. */
#define DP_CDVR_CACHE_DEFAULT_PAGE_RETRY_TIME          5000U            /* Default Page retry timer delay of CDVR Cache in miliseconds. */
#define DP_CDVR_CACHE_CDVR_CACHE_START_TIME            2000U            /* Timer delay for starting CDVR Caching after PPS Config Update. */
#define DP_CDVR_CACHE_NUM_PPSC_UPDATE_PROPERTIES       1U               /* Number of PPSC update properties for CDVR cache. */
#define DP_CDVR_CACHE_DEFAULT_MAX_NUMBER_OF_RETRIES    5U               /* Default Maximum number of PPSC request retries for CDVR Caching. */
#define DP_CDVR_CACHE_NUM_DUPM_UPDATE_PROPERTIES       1U               /* Number of DUPM properties required by CDVR cache. */
#define DP_CDVR_CACHE_INVALID_NUM_PROVISION_INFO       0U               /* Invalid value for Number provision informations. */
#define DP_CDVR_CACHE_INVALID_JSON_RESP_LENGTH         0U               /* Invalid value for JSON response length. */
#define DP_CDVR_CACHE_INVALID_PAGE_RETRY_TIME          0U               /* Invalid Page retry timer delay of CDVR Cache in miliseconds. */
#define DP_CDVR_CACHE_INVALID_NUMBER_OF_RETRIES        0U               /* Invalid number of PPSC request retries for CDVR Caching. */

#define CDVR_CACHE_CHECK_REQ_TRIGGER_MASK(trigger_mask)    (CDVR_CACHE_TRIGGER_MASK_NETWORK_CONNECTIVITY & \
                                                            trigger_mask)   /* Check Request Trigger mask for CDVR cache. */

#define CDVR_CACHE_CLEAR_TRIGGER_MASK(trig_mask, clr_mask)   trig_mask &= (~clr_mask)
                                                        /* Check Trigger mask for CDVR cache. */
/*
* Group7 content properties :
* Id
* instanceId
* channel
* eventId
* seriesId
*/
#define DP_CDVR_CACHE_PSET_GROUP7                      "Group7"
#define DP_CDVR_CACHE_PSET_SERVICE_GROUP1              "ServiceGroup1"


static PPSC_API_REQUEST_HANDLE  f_cdvr_cache_ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
static CDVR_CACHE_STATUS        f_cdvr_cache_status = CDVR_CACHE_STATUS_UNDEF;
static uint32_t                 f_cdvr_cache_req_offset = 0;
static uint32_t                 f_cdvr_cache_total;
static uint32_t                 f_cdvr_cache_request_limit;
static ULONG                    f_cdvr_cache_timer_id = INVALID_TIMER_ID;
static CDVR_CACHE_TRIGGER_MASK  f_cdvr_cache_trigger_mask = CDVR_CACHE_TRIGGER_MASK_START;
static ULONG                    f_cdvr_cache_num_retries = 0;
static ULONG                    f_cdvr_cache_pps_user_tag = 0;
static uint32_t                 f_cdvr_cache_retry_time = DP_CDVR_CACHE_INVALID_PAGE_RETRY_TIME;
static uint32_t                 f_cdvr_cache_max_num_retries = DP_CDVR_CACHE_INVALID_NUMBER_OF_RETRIES;

/*********** Prototype **************/
static SYSTEM_STATUS ReadCDVRCacheSettings(void);
static PPSC_API_STATUS CDVRCache_PPSCReqResponseCb(PPSC_API_RESPONSE *response);
static void CDVRCache_CacheTimerCb(ULONG timer_id, TAG user_data);
static SYSTEM_STATUS CDVRCache_RequestCachePage(uint8_t  *page_url);
static SYSTEM_STATUS SetCDVRCacheRetryPageTimer(void);
static void CDVRCache_DUPMPropertyListener(DUPM_API_PROPERTY_INFO *property_update);
static SYSTEM_STATUS CDVRCache_StopCDVRCaching(CDVR_CACHE_STOP_REASON stop_reason);
static SYSTEM_STATUS CDVRCache_CheckAndResumeCaching(CDVR_CACHE_TRIGGER_MASK trigger_mask);
static SYSTEM_STATUS SetCachePageRequestParams(PPSC_API_QUERY_PLANNER_MODE query_mode,
                                               uint8_t                     *page_url);
static SYSTEM_STATUS ParseResponseAndUpdateToDB(PPSC_API_JSON_RESPONSE *json_response);

/************** Funtion implementations ****************/
/******************************************************************************
*  Function Name : CDVRCache_PPSCReqResponseCb
******************************************************************************/
/*!
*  \brief         This callback function will be invoked from PPSC for providing
*                 response to executed PPSC request.
*
*  \param[in]     response     : Reference of response payload.
*
*  \return        PPSC_API_STATUS_OK
******************************************************************************/
static PPSC_API_STATUS CDVRCache_PPSCReqResponseCb(PPSC_API_RESPONSE *response)
{
    SYSTEM_STATUS           sys_status = DP_API_STATUS_NOT_OK;
    PPSC_API_RESPONSE       pps_response;
    PPSC_API_ERROR_INFO     *error_info = NULL;
    PPSC_API_JSON_RESPONSE  *json_resp = NULL;

    PVR_DECLARE_FUNCTION(("CDVRCache_PPSCReqResponseCb"));
    PVR_LOG_FN_ENTRY();

    if (NULL != response)
    {
        memcpy((PPSC_API_RESPONSE *)&pps_response, response, sizeof(PPSC_API_RESPONSE));
        if (PPSC_API_STATUS_OK != response->status)
        {
            pps_response.response_info.error_info = NULL;
            error_info = (PPSC_API_ERROR_INFO *)PVRMalloc(sizeof(PPSC_API_ERROR_INFO));
            if (NULL != error_info)
            {
                memcpy(error_info, response->response_info.error_info, sizeof(PPSC_API_ERROR_INFO));
                pps_response.response_info.error_info = error_info;
            }
        }
        else
        {
            pps_response.response_info.json_resp = NULL;
            json_resp = (PPSC_API_JSON_RESPONSE *)PVRMalloc(sizeof(PPSC_API_JSON_RESPONSE));
            if (NULL != json_resp)
            {
                memcpy(json_resp, response->response_info.json_resp, sizeof(PPSC_API_JSON_RESPONSE));
                pps_response.response_info.json_resp = json_resp;
            }
        }

        sys_status = PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_PROCESS_CDVR_CACHE_PPS_RESPONSE,
                                            (void *)&pps_response,
                                            sizeof(PPSC_API_RESPONSE));

        if (DP_API_STATUS_OK != sys_status)
        {
            PVR_LOG_ERROR(("PVR_PostEventToPVRTask failed with 0x%08X", sys_status));
            if (NULL != error_info)
            {
                PVRFree(error_info);
                error_info = NULL;
            }

            if (NULL != json_resp)
            {
                (void)PVRFree(json_resp);
                json_resp = NULL;
            }
        }
    }
    else
    {
        PVR_LOG_ERROR(("Response is NULL"));
    }

    PVR_LOG_FN_EXIT(PPSC_API_STATUS_OK);
    return PPSC_API_STATUS_OK;
}

/******************************************************************************
*  Function Name : CDVRCache_CacheTimerCb
******************************************************************************/
/*!
*  \brief         This callback function will be invoked from CORE RTC module
*                 to notify timer timeout.
*
*  \param[in]     timer_id     : Id of timer.
*  \param[in]     user_data    : User data provided while setting timer.
*
*  \return        PPSC_API_STATUS_OK
******************************************************************************/
static void CDVRCache_CacheTimerCb(ULONG timer_id, TAG user_data)
{
    SYSTEM_STATUS                      sys_status = DP_API_STATUS_NOT_OK;
    CDVR_CACHE_TIMER_TIMEOUT_PAYLOAD   timeout_payload;

    PVR_DECLARE_FUNCTION(("CDVRCache_CacheTimerCb"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO2(("timer id 0x%x user data 0x%x", timer_id, user_data));

    timeout_payload.timer_id = timer_id;
    timeout_payload.user_data = user_data;

    sys_status = PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_CDVR_CACHING_TIMER_TIMEOUT,
                                        (void *)&timeout_payload,
                                        sizeof(CDVR_CACHE_TIMER_TIMEOUT_PAYLOAD));

    if (DP_API_STATUS_OK != sys_status)
    {
        PVR_LOG_ERROR(("PVR_PostEventToPVRTask failed with 0x%08X", sys_status));
    }

    PVR_LOG_FN_EXIT(sys_status);
    return;
}

/******************************************************************************
*
*  Function Name : CDVRCache_DUPMPropertyListener
*
******************************************************************************/
/*!
*  \brief         This Listener function called from DUPM will invoke timer for
*                 for triggering CDVR Caching.
*
*  \param[in]     property_update - Reference to DUPM property information.
*
*  \return        None
*
******************************************************************************/
static void CDVRCache_DUPMPropertyListener(DUPM_API_PROPERTY_INFO *property_update)
{
    SYSTEM_STATUS                   sys_status = DP_API_STATUS_NOT_OK;
    DUPM_API_PROVISION_INFO_LIST    *p_prov_info_list = NULL;
    uint8_t                         prov_indx = 0U;
    bool                            posting_required = false;
    SYSTEM_STATUS                   connectivity_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("CDVRCache_DUPMPropertyListener"));
    PVR_LOG_FN_ENTRY();

    if ((NULL != property_update) &&
        (DUPM_API_PROPERTY_PROVISIONING_INFO == property_update->type))
    {
        p_prov_info_list = property_update->property_data.provisioning_info_list;

        if (DUPM_API_PROPERTY_STATUS_OK == property_update->prop_status)
        {
            if ((NULL != p_prov_info_list) &&
                (DP_CDVR_CACHE_INVALID_NUM_PROVISION_INFO != p_prov_info_list->num_of_prov_info) &&
                (NULL != p_prov_info_list->prov_info))
            {
                for (prov_indx = 0; prov_indx < p_prov_info_list->num_of_prov_info; prov_indx++)
                {
                    if (DUPM_API_PROVISION_INFO_TYPE_HOUSEHOLD_ID == p_prov_info_list->prov_info[prov_indx].provision_info_type)
                    {
                        posting_required = true;

                        connectivity_status = DP_API_STATUS_OK;
                        /* Setting index to number of provision informations to
                           break out of 'for' loop*/
                        prov_indx = p_prov_info_list->num_of_prov_info;
                    }
                }
            }
        }
        else
        {
            posting_required = true;
            connectivity_status = DP_API_STATUS_NOT_OK;
        }

        if (posting_required)
        {
            sys_status = PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_CDVR_CACHE_CONNECTIVITY_STATUS,
                                               (void *)&connectivity_status,
                                               sizeof(SYSTEM_STATUS));

            if (DP_API_STATUS_OK != sys_status)
            {
                PVR_LOG_ERROR(("PVR_PostEventToPVRTask failed with 0x%08X", sys_status));
            }
        }
    }

    PVR_LOG_FN_EXIT(sys_status);
}


/******************************************************************************
 *  Function Name : ReadCDVRCacheSettings
 *****************************************************************************/
 /*!
 *  \brief          Reads CDVR Cache setting from "db_pvr.cfg"
 *
 *  \param          None
 *
 *  \return         Returns SYSTEM_STATUS.
 *
 *****************************************************************************/
static SYSTEM_STATUS ReadCDVRCacheSettings(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS       read_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMCONFIG_HANDLE cfg_handle;

    PVR_DECLARE_FUNCTION(("ReadCDVRCacheSettings"));
    PVR_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((read_status = SYSTEMCONFIG_OpenFile((char *)PVR_CONFIG_FILE, &cfg_handle))))
    {
        PVR_LOG_FATAL(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
            PVR_CONFIG_FILE, read_status));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                              CDVR_CACHE_SETTINGS,
                                                              CDVR_CACHE_MAX_TOTAL_RESULTS,
                                                              &f_cdvr_cache_total)))
        {
            PVR_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue for '%s' failed",
                CDVR_CACHE_MAX_TOTAL_RESULTS));
            f_cdvr_cache_total = DP_CDVR_CACHE_DEFAULT_MAX_CACHE_ITEMS;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                              CDVR_CACHE_SETTINGS,
                                                              CDVR_CACHE_REQUEST_ITEM_LIMIT,
                                                              &f_cdvr_cache_request_limit)))
        {
            PVR_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue for '%s' failed",
                                                            CDVR_CACHE_REQUEST_ITEM_LIMIT));
            f_cdvr_cache_request_limit = DP_CDVR_CACHE_DEFAULT_QUERY_ITEM_LIMIT;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                              CDVR_CACHE_SETTINGS,
                                                              CDVR_CACHE_RETRY_TIMEOUT,
                                                              &f_cdvr_cache_retry_time)))
        {
            PVR_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue for '%s' failed",
                                                            CDVR_CACHE_RETRY_TIMEOUT));
            f_cdvr_cache_retry_time = DP_CDVR_CACHE_DEFAULT_PAGE_RETRY_TIME;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                              CDVR_CACHE_SETTINGS,
                                                              CDVR_CACHE_MAX_NUM_RETRIES,
                                                              &f_cdvr_cache_max_num_retries)))
        {
            PVR_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue for '%s' failed",
                                                            CDVR_CACHE_MAX_NUM_RETRIES));
            f_cdvr_cache_max_num_retries = DP_CDVR_CACHE_DEFAULT_MAX_NUMBER_OF_RETRIES;
        }

        if (!SYSTEM_STATUS_IS_OK((read_status = SYSTEMCONFIG_CloseFile(cfg_handle))))
        {
            PVR_LOG_FATAL(("SYSTEMCONFIG_CloseFile(cfg_handle: 0x%08x) failed", cfg_handle));
        }
    }

    if (SYSTEM_STATUS_IS_OK(read_status))
    {
        return_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : SetCDVRCacheRetryPageTimer
 *****************************************************************************/
 /*!
 *  \brief          Sets retry timer for requesting PPSC Query page.
 *
 *  \param          None
 *
 *  \return         Returns SYSTEM_STATUS.
 *
 *****************************************************************************/
static SYSTEM_STATUS SetCDVRCacheRetryPageTimer(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION(("SetCDVRCacheRetryPageTimer"));
    PVR_LOG_FN_ENTRY();

    if (f_cdvr_cache_num_retries <= f_cdvr_cache_max_num_retries)
    {
        if ((DP_CDVR_CACHE_INVALID_PAGE_RETRY_TIME != f_cdvr_cache_retry_time) &&
            (OK != SetTimerCallbackWithUserData(f_cdvr_cache_retry_time,
                                               (TAG)CDVR_CACHE_TIMER_TYPE_RETRY_PAGE,
                                               CDVRCache_CacheTimerCb,
                                               &f_cdvr_cache_timer_id)))
        {
            PVR_LOG_ERROR(("Failed to set retry page timer"));
            return_status = DP_API_STATUS_NOT_OK;
        }
    }
    else if (CDVR_CACHE_TRIGGER_MASK_RETRY & f_cdvr_cache_trigger_mask)
    {
        /* Reset num retries and retry mask so that next time if other trigger mask
           is updated again, caching can be resumed. */
        CDVR_CACHE_CLEAR_TRIGGER_MASK(f_cdvr_cache_trigger_mask, CDVR_CACHE_TRIGGER_MASK_RETRY);
        if (PPSC_API_INVALID_REQUEST_HANDLE != f_cdvr_cache_ppsc_req_hdl)
        {
            (void)PPSC_API_DestroyRequest(f_cdvr_cache_ppsc_req_hdl);
            f_cdvr_cache_ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
        }
        f_cdvr_cache_num_retries = 0;
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : CDVRCache_InitCloudDVRCache
******************************************************************************/
/*!
*  \brief         This function will initialise Cloud DVR cache by initializing
*                 PPSC, registering with PPSC for config updates and also 
*                 registering with netutils for IP status of Interface type.
*
*  \param[in]     None
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to intialise
*                 DP_API_STATUS_OK      - Successfully initialised.
******************************************************************************/
SYSTEM_STATUS CDVRCache_InitCloudDVRCache(void)
{
    SYSTEM_STATUS                       return_status = DP_API_STATUS_NOT_OK;
    PPSC_API_STATUS                     ppsc_status = PPSC_API_STATUS_NOT_OK;
    DUPM_API_STATUS                     dupm_status = DUPM_API_STATUS_OK;
    DUPM_API_PROPERTY                   dupm_listener_prop = DUPM_API_PROPERTY_PROVISIONING_INFO;

    PVR_DECLARE_FUNCTION(("CDVRCache_InitCloudDVRCache"));
    PVR_LOG_FN_ENTRY();

    if (DP_API_STATUS_OK != (return_status = ReadCDVRCacheSettings()))
    {
        PVR_LOG_FATAL(("ReadCDVRCacheSettings failed with 0x%08X", return_status));
    }
    else if (PPSC_API_STATUS_OK != (ppsc_status = PPSC_API_Init()))
    {
        PVR_LOG_FATAL(("PPSC_API_Init failed with 0x%08X", ppsc_status));
    }
    else if (DUPM_API_STATUS_OK != (dupm_status = DUPM_API_RegisterPropertyUpdateListener(
                                                                            DP_CDVR_CACHE_NUM_DUPM_UPDATE_PROPERTIES,
                                                                            &dupm_listener_prop,
                                                                            CDVRCache_DUPMPropertyListener)))
    {
        PVR_LOG_FATAL(("DUPM_API_RegisterPropertyUpdateListener failed with 0x%08X", dupm_status));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : CDVRCache_CheckAndResumeCaching
******************************************************************************/
/*!
*  \brief         This function will update CDVR cache trigger mask, check for
*                 either starting/resuming caching.
*
*  \param[in]     trigger_mask - 
*
*  \return        DP_API_STATUS_NOT_OK  - incase of failure
*                 DP_API_STATUS_OK      - successful
******************************************************************************/
static SYSTEM_STATUS CDVRCache_CheckAndResumeCaching(CDVR_CACHE_TRIGGER_MASK trigger_mask)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("CDVRCache_CheckAndResumeCaching"));
    PVR_LOG_FN_ENTRY();

    PVR_LOG_INFO1(("Cache trigger mask set 0x%x", trigger_mask));

    f_cdvr_cache_trigger_mask |= trigger_mask;

    if ((CDVR_CACHE_STATUS_COMPLETED != f_cdvr_cache_status) &&
        CDVR_CACHE_CHECK_REQ_TRIGGER_MASK(f_cdvr_cache_trigger_mask) &&
        (f_cdvr_cache_total > f_cdvr_cache_req_offset))
    {
        return_status = CDVRCache_RequestCachePage(NULL);

        if (CDVR_CACHE_TRIGGER_MASK_RETRY == trigger_mask)
        {
            f_cdvr_cache_num_retries++;
        }

        if (DP_API_STATUS_OK != return_status)
        {
            f_cdvr_cache_status = CDVR_CACHE_STATUS_FAILED;
            if (OK != SetCDVRCacheRetryPageTimer())
            {
                PVR_LOG_ERROR(("Failed to set retry page timer"));
            }
        }
        else
        {
            f_cdvr_cache_status = CDVR_CACHE_STATUS_INPROGRESS;
        }
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : ParseResponseAndUpdateToDB
******************************************************************************/
/*!
*  \brief         This function will parse PPSC response and update PVR DB
*                 with processed CDVR results.
*
*  \param[in]     pps_response - Reference to PPS JSON response.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to process
*                 DP_API_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS ParseResponseAndUpdateToDB(PPSC_API_JSON_RESPONSE *json_response)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    uint32_t        item_count = 0;
    uint32_t        total = 0;
    uint8_t         *next_page_uri = NULL;
    uint8_t         *prev_page_uri = NULL;
    uint32_t        req_items = 0;
#ifdef DP_JSON_PERFORMANCE_DEBUG
    struct timeval  startTime = {0}, endTime = {0};
#endif

    PVR_DECLARE_FUNCTION(("ParseResponseAndUpdateToDB"));
    PVR_LOG_FN_ENTRY();

    return_status = JSON_GetTotalAndPageURI(json_response->json_body,
                                            json_response->json_length,
                                            &total,
                                            &item_count,
                                            &next_page_uri,
                                            &prev_page_uri);
    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        /* Limiting Total items to be stored in database */
        if (f_cdvr_cache_total > total)
        {
            f_cdvr_cache_total = total;
        }
        req_items = f_cdvr_cache_total - f_cdvr_cache_req_offset;
        item_count = (req_items > item_count) ? item_count : req_items;
#ifdef DP_JSON_PERFORMANCE_DEBUG
        JSON_BASE_GetTime(&startTime);
#endif
        return_status = JSON_ParseCatalogItem(json_response->json_body,
                                              json_response->json_length,
                                              NULL,
                                              JSON_PARSE_InsertCatalogItemToPlannerDB,
                                              &item_count);
#ifdef DP_JSON_PERFORMANCE_DEBUG
        JSON_BASE_GetTime(&endTime);
        PVR_LOG_INFO1(("Time required in usec for parsing and storing in Cache DB = [%ld]", JSON_BASE_UtilDiffTime(&endTime,&startTime)));
#endif

        if (SYSTEM_STATUS_IS_OK(return_status))
        {
            f_cdvr_cache_req_offset += item_count;
        
            if (f_cdvr_cache_req_offset < f_cdvr_cache_total)
            {
                return_status = CDVRCache_RequestCachePage(next_page_uri);
            }
            else
            {
                f_cdvr_cache_status = CDVR_CACHE_STATUS_COMPLETED;
                (void)PPSC_API_DestroyRequest(f_cdvr_cache_ppsc_req_hdl);
                f_cdvr_cache_ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
            }
        }
    }

    if (NULL != next_page_uri)
    {
        PVRFree(next_page_uri);
        next_page_uri = NULL;
    }

    if (NULL != prev_page_uri)
    {
        (void)PVRFree(prev_page_uri);
        prev_page_uri = NULL;
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}


/******************************************************************************
*  Function Name : CDVRCache_ProcessPPSResponse
******************************************************************************/
/*!
*  \brief         This function will process PPSC response and update PVR DB
*                 with processed CDVR results.
*
*  \param[in]     pps_response - Reference to PPS response.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to process
*                 DP_API_STATUS_OK      - Processed successfully.
******************************************************************************/
SYSTEM_STATUS CDVRCache_ProcessPPSResponse(PPSC_API_RESPONSE *pps_response)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION(("CDVRCache_ProcessPPSResponse"));
    PVR_LOG_FN_ENTRY();

    if ((f_cdvr_cache_status == CDVR_CACHE_STATUS_INPROGRESS) &&
        ((PPSC_TAG)f_cdvr_cache_pps_user_tag == pps_response->user_data))
    {
        if (INVALID_TIMER_ID != f_cdvr_cache_timer_id)
        {
            (void)CancelAlarmWithUserData(f_cdvr_cache_timer_id);
            f_cdvr_cache_timer_id = INVALID_TIMER_ID;
        }

        PVR_LOG_INFO1(("PPS response status 0x%08X", pps_response->status));

        if (PPSC_API_STATUS_OK == pps_response->status)
        {
            if ((NULL != pps_response->response_info.json_resp) && 
                (NULL != pps_response->response_info.json_resp->json_body) &&
                (DP_CDVR_CACHE_INVALID_JSON_RESP_LENGTH != pps_response->response_info.json_resp->json_length))
            {
                /* Reset Number of retries as response is received and processed. */
                if (CDVR_CACHE_TRIGGER_MASK_RETRY & f_cdvr_cache_trigger_mask)
                {
                    CDVR_CACHE_CLEAR_TRIGGER_MASK(f_cdvr_cache_trigger_mask, CDVR_CACHE_TRIGGER_MASK_RETRY);
                    f_cdvr_cache_num_retries = 0;
                }

                return_status = ParseResponseAndUpdateToDB(pps_response->response_info.json_resp);

                if (!SYSTEM_STATUS_IS_OK(return_status))
                {
                    return_status = SetCDVRCacheRetryPageTimer();
                    f_cdvr_cache_status = CDVR_CACHE_STATUS_FAILED;
                }
            }
        }
        else
        {
            if ((NULL != pps_response->response_info.error_info) &&
                ((PPSC_API_ERROR_STATUS_COMMUNICATION_ERROR == pps_response->response_info.error_info->error_status) ||
                 (PPSC_API_ERROR_STATUS_SERVICE_UNAVAILABLE == pps_response->response_info.error_info->error_status) ||
                 (PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR == pps_response->response_info.error_info->error_status) ||
                 (PPSC_API_ERROR_STATUS_TRANSACTION_TIMEOUT == pps_response->response_info.error_info->error_status)))
            {
                return_status = SetCDVRCacheRetryPageTimer();
                f_cdvr_cache_status = CDVR_CACHE_STATUS_REQUEST_TIMEDOUT;
            }
            else
            {
                f_cdvr_cache_status = CDVR_CACHE_STATUS_FAILED;
                (void)PPSC_API_DestroyRequest(f_cdvr_cache_ppsc_req_hdl);
                f_cdvr_cache_ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
            }
        }
    }
    else
    {
        PVR_LOG_ERROR(("Cache status 0x%x cache_pps_tag 0x%x resp_user_tag 0x%x",
                                                               f_cdvr_cache_status,
                                                               f_cdvr_cache_pps_user_tag,
                                                               pps_response->user_data));
    }

    /* Free allocated resources. */
    if ((PPSC_API_STATUS_OK == pps_response->status) &&
        (NULL != pps_response->response_info.json_resp))
    {
        (void)PPSC_API_DestroyJSONResponse(pps_response->response_info.json_resp->json_body);
        PVRFree(pps_response->response_info.json_resp);
    }
    else if ((PPSC_API_STATUS_OK != pps_response->status) &&
             (NULL != pps_response->response_info.error_info))
    {
        PVRFree(pps_response->response_info.error_info);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : CDVRCache_StopCDVRCaching
******************************************************************************/
/*!
*  \brief         This function will stop ongoing CDVR caching based on provided
*                 stop reason.
*
*  \param[in]     stop_reason - Reason for stop caching.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to stop caching
*                 DP_API_STATUS_OK      - Caching is stopped.
******************************************************************************/
static SYSTEM_STATUS CDVRCache_StopCDVRCaching(CDVR_CACHE_STOP_REASON stop_reason)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION(("CDVRCache_StopCDVRCaching"));
    PVR_LOG_FN_ENTRY();

    if (CDVR_CACHE_STOP_REASON_NETWORK_CONNECTIVITY_ERROR == stop_reason)
    {
        if (CDVR_CACHE_STATUS_INPROGRESS == f_cdvr_cache_status)
        {
            if (INVALID_TIMER_ID != f_cdvr_cache_timer_id)
            {
                (void)CancelAlarmWithUserData(f_cdvr_cache_timer_id);
                f_cdvr_cache_timer_id = INVALID_TIMER_ID;
            }
            f_cdvr_cache_status = CDVR_CACHE_STATUS_INTERRUPTED;
        }
        CDVR_CACHE_CLEAR_TRIGGER_MASK(f_cdvr_cache_trigger_mask, CDVR_CACHE_TRIGGER_MASK_NETWORK_CONNECTIVITY);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : CDVRCache_RequestCachePage
******************************************************************************/
/*!
*  \brief         This function will create new PPSC request(initial mode), set
*                 filter params and perform request to get initial CDVR cache page.
*
*  \param[in]     page_url -   Page URL string
*
*  \return        DP_API_STATUS_NOT_OK  - Request failed
*                 DP_API_STATUS_OK      - Request is successful.
******************************************************************************/
static SYSTEM_STATUS CDVRCache_RequestCachePage(uint8_t  *page_url)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    PPSC_API_STATUS                 ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_QUERY_PLANNER_MODE     query_mode = PPSC_API_QUERY_PLANNER_MODE_PAGED;

    PVR_DECLARE_FUNCTION(("CDVRCache_RequestCachePage"));
    PVR_LOG_FN_ENTRY();

    if (PPSC_API_INVALID_REQUEST_HANDLE == f_cdvr_cache_ppsc_req_hdl)
    {
        ppsc_status = PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS,
                                             &f_cdvr_cache_ppsc_req_hdl);

        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            query_mode = PPSC_API_QUERY_PLANNER_MODE_INITIAL;
        }
        else
        {
            PVR_LOG_ERROR(("PPSC_API_CreateRequest failed with 0x%08X", ppsc_status));
        }
    }

    if (PPSC_API_INVALID_REQUEST_HANDLE != f_cdvr_cache_ppsc_req_hdl)
    {
        return_status = SetCachePageRequestParams(query_mode, page_url);

        if (DP_API_STATUS_OK == return_status)
        {
            ppsc_status = PPSC_API_PerformRequest(f_cdvr_cache_ppsc_req_hdl,
                                                  (PPSC_TAG)(++f_cdvr_cache_pps_user_tag),
                                                  CDVRCache_PPSCReqResponseCb);

            if (PPSC_API_STATUS_OK != ppsc_status)
            {
                PVR_LOG_ERROR(("PPSC_API_PerformRequest failed with 0x%08X", ppsc_status));
                return_status = DP_API_STATUS_NOT_OK;
            }
            else
            {
                PVR_LOG_INFO2(("Cache page request successful"));
            }
        }
        else
        {
            PVR_LOG_ERROR(("Set params failed with 0x%08X", return_status));
        }

        if ((DP_API_STATUS_OK != return_status) &&
            (PPSC_API_QUERY_PLANNER_MODE_INITIAL == query_mode))
        {
            (void)PPSC_API_DestroyRequest(f_cdvr_cache_ppsc_req_hdl);
            f_cdvr_cache_ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;
        }
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : CDVRCache_TimerTimeout
******************************************************************************/
/*!
*  \brief         This function will handle CDVR caching timer timeout payload.
*
*  \param[in]     timeout_payload -     CDVR Cache Timer timeout payload
*
*  \return        DP_API_STATUS_NOT_OK  - handling failed
*                 DP_API_STATUS_OK      - handling is successful.
******************************************************************************/
SYSTEM_STATUS CDVRCache_TimerTimeout(CDVR_CACHE_TIMER_TIMEOUT_PAYLOAD *timeout_payload)
{
    SYSTEM_STATUS            return_status = DP_API_STATUS_NOT_OK;

    PVR_DECLARE_FUNCTION(("CDVRCache_TimerTimeout"));
    PVR_LOG_FN_ENTRY();

    if (timeout_payload->timer_id == f_cdvr_cache_timer_id)
    {
        if (CDVR_CACHE_TIMER_TYPE_RETRY_PAGE == (CDVR_CACHE_TIMER_TYPE)timeout_payload->user_data)
        {
            return_status = CDVRCache_CheckAndResumeCaching(CDVR_CACHE_TRIGGER_MASK_RETRY);
        }
        else if (CDVR_CACHE_TIMER_TYPE_START_CACHE == (CDVR_CACHE_TIMER_TYPE)timeout_payload->user_data)
        {
            return_status = CDVRCache_CheckAndResumeCaching(CDVR_CACHE_TRIGGER_MASK_NETWORK_CONNECTIVITY);
        }
        else
        {
            PVR_LOG_ERROR(("Invalid Timer type 0x%x", timeout_payload->user_data));
        }
        f_cdvr_cache_timer_id = INVALID_TIMER_ID;
    }
    else
    {
        PVR_LOG_ERROR(("Invalid Timer id 0x%x cache timer id 0x%x", timeout_payload->timer_id, f_cdvr_cache_timer_id));
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : CDVRCache_ConnectivityStatusUpdate
******************************************************************************/
/*!
*  \brief         This function will handle Network Connectivity Update by setting timer
*                 for starting CDVR caching if not started and update status is OK.
*                 If update status is other than OK then caching will be stopped.
*
*  \param[in]     config_status -     STATUS of PPS Config
*
*  \return        DP_API_STATUS_NOT_OK  - handling failed
*                 DP_API_STATUS_OK      - handling is successful.
******************************************************************************/
SYSTEM_STATUS CDVRCache_ConnectivityStatusUpdate(SYSTEM_STATUS connectivity_status)
{
    SYSTEM_STATUS    return_status = DP_API_STATUS_OK;

    PVR_DECLARE_FUNCTION(("CDVRCache_PPSConfigUpdate"));
    PVR_LOG_FN_ENTRY();

    if (DP_API_STATUS_OK == connectivity_status)
    {
        /* If Caching is not started. */
        if (CDVR_CACHE_STATUS_UNDEF >= f_cdvr_cache_status)
        {
            if (OK != SetTimerCallbackWithUserData(DP_CDVR_CACHE_CDVR_CACHE_START_TIME,
                                                   (TAG)CDVR_CACHE_TIMER_TYPE_START_CACHE,
                                                   CDVRCache_CacheTimerCb,
                                                   &f_cdvr_cache_timer_id))
            {
                PVR_LOG_ERROR(("SetTimerCallbackWithUserData failed"));
                return_status = DP_API_STATUS_NOT_OK;
            }
        }
        else if(CDVR_CACHE_STATUS_COMPLETED != f_cdvr_cache_status)
        {
            return_status = CDVRCache_CheckAndResumeCaching(CDVR_CACHE_TRIGGER_MASK_NETWORK_CONNECTIVITY);
        }
    }
    else
    {
        return_status = CDVRCache_StopCDVRCaching(CDVR_CACHE_STOP_REASON_NETWORK_CONNECTIVITY_ERROR);
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : SetCachePageRequestParams
******************************************************************************/
/*!
 *  \brief        This function will set filter params for CDVR cache page.
*
*  \param[in]     query_mode - PPSC Planner query mode
*  \param[in]     page_url -   Page URL string
*
*  \return        DP_API_STATUS_NOT_OK  - Request failed
*                 DP_API_STATUS_OK      - Request is successful.
******************************************************************************/
static SYSTEM_STATUS SetCachePageRequestParams(PPSC_API_QUERY_PLANNER_MODE query_mode,
                                               uint8_t                     *page_url)
{
    PPSC_API_REQUEST_PARAM          request_params[DP_CDVR_CACHE_NUM_PPSC_REQ_PARAMS];
    PPSC_API_REQUEST_PARAMETERS     req_params;
    PPSC_API_QUERY_PLANNER_REQUEST  planner_req;
    PPSC_API_LIST_SORT_CRITERIA     sort_criteria;
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   sys_status = SYSTEMSTRING_STATUS_FAILED;
    PPSC_API_STATUS                 ppsc_status = PPSC_API_STATUS_NOT_OK;
    SYSTEMSTRING_Handle             url_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                        num_req_params = 0;
    uint32_t                        item_limit = 0;
    uint32_t                        req_items = 0;
    SYSTEMSTRING_Handle             pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle             pset_channel_str_hdl = SYSTEMSTRING_NULL_HANDLE;


    PVR_DECLARE_FUNCTION(("SetCachePageRequestParams"));
    PVR_LOG_FN_ENTRY();

    memset(&req_params, 0x0U, sizeof(PPSC_API_REQUEST_PARAMETERS));
    memset(&planner_req, 0x0U, sizeof(PPSC_API_QUERY_PLANNER_REQUEST));

    req_params.request_type = PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS;
    req_params.request.query_planner_request = (PPSC_API_QUERY_PLANNER_REQUEST *)&planner_req;

    if ((PPSC_API_QUERY_PLANNER_MODE_PAGED == query_mode) &&
        (NULL != page_url))
    {
        sys_status = SYSTEMSTRING_Create(page_url,
                                         strlen((char *)page_url),
                                         SYSTEMSTRING_ENCODING_UTF8,
                                         SYSTEMLANG_ANY,
                                         true, &(url_str_hdl));

        /* If page URL is available, set this parameter instead of setting offset and limit */
        if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
            (SYSTEMSTRING_NULL_HANDLE != url_str_hdl))
        {
            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL;
            request_params[num_req_params].param.query_item_page_url = url_str_hdl;
            num_req_params++;
        }
        else
        {
            PVR_LOG_ERROR(("Page URL system string creation failed with 0x%08X", sys_status));
        }
    }
    else
    {
        if (PPSC_API_QUERY_PLANNER_MODE_INITIAL == query_mode)
        {
            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE;
            request_params[num_req_params].param.catalog_item_type = PPSC_API_CATALOG_ITEM_TYPE_LINEAR_RECORDING;
            num_req_params++;

            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE;
            request_params[num_req_params].param.catalog_item_state = (PPSC_API_CATALOG_ITEM_STATE_BOOKED | PPSC_API_CATALOG_ITEM_STATE_RECORDING);
            num_req_params++;

            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA;
            request_params[num_req_params].param.include_metadata = true;
            num_req_params++;

            request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_QUERY_ITEM_TOTAL;
            request_params[num_req_params].param.query_item_total = true;
            num_req_params++;

            sys_status = SYSTEMSTRING_Create(DP_CDVR_CACHE_PSET_GROUP7,
                                             strlen((char *)DP_CDVR_CACHE_PSET_GROUP7),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             SYSTEMLANG_ANY,
                                             true, &(pset_str_hdl));

            if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
                (SYSTEMSTRING_NULL_HANDLE != pset_str_hdl))
            {
                request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP;
                request_params[num_req_params].param.pset_string = pset_str_hdl;
                num_req_params++;
            }

            sys_status = SYSTEMSTRING_Create(DP_CDVR_CACHE_PSET_SERVICE_GROUP1,
                                             strlen((char *)DP_CDVR_CACHE_PSET_SERVICE_GROUP1),
                                             SYSTEMSTRING_ENCODING_UTF8,
                                             SYSTEMLANG_ANY,
                                             true, &(pset_channel_str_hdl));

            if ((SYSTEMSTRING_STATUS_OK == sys_status) &&
                (SYSTEMSTRING_NULL_HANDLE != pset_channel_str_hdl))
            {
                request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP;
                request_params[num_req_params].param.pset_channel_string = pset_channel_str_hdl;
                num_req_params++;
            }
        }

        req_items = f_cdvr_cache_total - f_cdvr_cache_req_offset;
        item_limit = (req_items > f_cdvr_cache_request_limit) ? f_cdvr_cache_request_limit : req_items;

        PVR_LOG_INFO2(("Count %lu offset %lu", item_limit, f_cdvr_cache_req_offset));

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT;
        request_params[num_req_params].param.query_item_limit = item_limit;
        num_req_params++;

        request_params[num_req_params].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET;
        request_params[num_req_params].param.query_item_offset = f_cdvr_cache_req_offset;
        num_req_params++;
    }

    if ((DP_CDVR_CACHE_INVALID_NUM_PPSC_REQ_PARAMS != num_req_params) &&
        (DP_CDVR_CACHE_NUM_PPSC_REQ_PARAMS >= num_req_params))
    {
        planner_req.query_mode = query_mode;

        if (PPSC_API_QUERY_PLANNER_MODE_INITIAL == query_mode)
        {
            memset(&sort_criteria, 0x0U, sizeof(PPSC_API_LIST_SORT_CRITERIA));
            sort_criteria.sort_type = PPSC_API_LIST_SORT_TYPE_START_TIME;
            sort_criteria.sort_order = PPSC_API_LIST_SORT_ORDER_ASCENDING;

            planner_req.query.initial.sort_param.sort_criterias = &sort_criteria;
            planner_req.query.initial.sort_param.num_sort_criterias = DP_CDVR_CACHE_NUM_PPSC_SORT_CRTIERIA;
            planner_req.query.initial.query_params = (PPSC_API_REQUEST_PARAM *)&request_params;
            planner_req.query.initial.num_query_params = num_req_params;
        }
        else
        {
            planner_req.query.paged.query_params = (PPSC_API_REQUEST_PARAM *)&request_params;
            planner_req.query.paged.num_query_params = num_req_params;
        }

        ppsc_status = PPSC_API_SetRequestParameters(f_cdvr_cache_ppsc_req_hdl,
                                                    &req_params);

        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            return_status = DP_API_STATUS_OK;
        }
        else
        {
            PVR_LOG_ERROR(("PPSC_API_SetRequestParameters failed with 0x%08X", ppsc_status));
        }
    }

    if (SYSTEMSTRING_NULL_HANDLE != url_str_hdl)
    {
        SYSTEMSTRING_Destroy(url_str_hdl);
        url_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }

    if (SYSTEMSTRING_NULL_HANDLE != pset_str_hdl)
    {
        SYSTEMSTRING_Destroy(pset_str_hdl);
        pset_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }
    if (SYSTEMSTRING_NULL_HANDLE != pset_channel_str_hdl)
    {
        SYSTEMSTRING_Destroy(pset_channel_str_hdl);
        pset_channel_str_hdl = SYSTEMSTRING_NULL_HANDLE;
    }

    PVR_LOG_FN_EXIT(return_status);
    return return_status;
}

