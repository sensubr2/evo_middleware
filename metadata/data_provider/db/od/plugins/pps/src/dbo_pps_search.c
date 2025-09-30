/*****************************************************************************
*  Copyright (c) 2015  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DBO_PPS
*  File Name         : dbo_pps_search.c
*  Author            : Dilip K
*  Originated        :
*
*  Description       : Responsible for parsing search response received from PPS-C, and inserting
*                      the data to search table.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#include <stdlib.h>
#include<stdio.h>
#include<string.h>
#include <nds/xstd.h>
#ifdef DP_JSON_PERFORMANCE_DEBUG
#include <sys/time.h>
#endif
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apirtc.h"

/* API Includes */
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

/* AppEngine specific headers */
#include "xtv1_037.h"
#include "appbase.h"

/* Internal Includes */
#include "sqlite3.h"
#include "cdbcomn.h"
#include "cdbconfig.h"

#include "dp_api.h"
#include "dp_db_search.h"
#include "dbo_pps_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "db_client_api.h"
#include "dbo_pps_task.h"
#include "dbo_pps_search.h"
#include "dbo_pps_db.h"
#include "pkn_query.h"

#include "dbo_pps_search.h"

#include "event_db.h"
#include "db_util.h"
#include "dbo_cfg.h"
#include "dp_internal.h"

#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parse_catalogitem.h"
#include "pvr_parse_catalog_item_util.h"

#include "ppsc_api.h"
#include "pvr_internal.h"

#include "lpsapi_common.h"
#include "dbo_db_conn_pool.h"


/**
 * defines
 */

/* Maximum Title length for PPS Catalog items. */
#ifdef DBO_CONFIG_MAX_EVENT_TITLE_LENGTH
#define DBO_PPS_MAX_TITLE_LEN          (DBO_CONFIG_MAX_EVENT_TITLE_LENGTH + 1)
#else /* !DBO_CONFIG_MAX_EVENT_TITLE_LENGTH */
#define DBO_PPS_MAX_TITLE_LEN          (52)
#endif /* DBO_CONFIG_MAX_EVENT_TITLE_LENGTH */

#define DBO_PPS_INVALID_JSON_RESP_LENGTH            (0)     /* Invalid JSON response length. */
#define DBO_PPS_NUM_GENRE_SUBGENRE_PARAMS           (2)     /* Number of Genre Subgenre scan parameters in 'G~S' string format. */
#define DBO_PPS_NUM_DURATION_SCAN_PARAMS            (3)     /* Number of Duration scan parameters in duration string format. */
#define DBO_PPS_NUM_SERIES_ID_SCAN_PARAMS           (1)     /* Number of series id scan parameters in series id string format. */
#define DBO_PPS_MAX_CONTENT_GENRE_STR_LENGTH        (6)     /* Maximum content genre string length. */
#define DBO_PPS_MAX_SERIES_ID_STR_LENGTH            (32)    /* Maximum catalog item Series ID string length. */
#define DBO_PPS_MAX_TIME_PROPERTY_STR_LENGTH        (64)    /* Maximum Time property string length. */
#define DBO_PPS_MAX_DURATION_PROPERTY_STR_LENGTH    (64)    /* Maximum duration property string length. */
#define DBO_PPS_INVALID_LAST_PLAY_POSTITION         (0)     /* Invalid last play position of catalog item. */
#define DBO_PPS_MAX_SERVICE_TRIPLET_STR_LENGTH      (64)    /* Maximum Service triplet string length. */
#define DBO_PPS_MILLISECS_PER_SEC                   (1000)  /* Number of Milliseconds in a second. */
#define DBO_PPS_BUFFER_LEN                          (256)   /* Buffer length for string conversion. */

/**
 * typedefs
 */
/*******************************************************************************
 *
 *  Function prototype : DBO_PPS_BIND_CATALOG_ITEM_PROP_HDLR
 *  \brief         This function will bind Catalog item properties after
 *                 parsing PPSC booking type for inserting the item into
 *                 global search database.
 *
 *  \param         [in]json - PPS response.
 *                 [in]catalogItem - Json Catalog item details.
 *                 [in]plugin_int_info - Plugin internal info.
 *
 *  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
 *                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
typedef SYSTEM_STATUS (*DBO_PPS_BIND_CATALOG_ITEM_PROP_HDLR)(
                                           uint8_t                     *json,
                                           JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                           DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                            );

/**
 * static Functions
 */
static SYSTEM_STATUS BindCatalogItemContentIdentifier(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemTitle(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemChannelName(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemChannelNumber(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemGenreSubGenre(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemParentalRating(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemProductionYear(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemStarRating(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemEventLocator(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemIsViewed(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemStatus(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemBookingType(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS BindCatalogItemScheduleStartTime(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemSeriesIDAndIsSeries(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemResultAttrib(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemIsLocked(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemRecordStartTime(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemBookingDuration(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemRecordDuration(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemTime(
                                       uint8_t                     *json,
                                       JSON_STRING_OBJECT   *time,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                       DP_DB_SEARCH_INSERT_BIND    catalog_item_type);

static SYSTEM_STATUS BindCatalogItemDuration(
                                       uint8_t                     *json,
                                       JSON_STRING_OBJECT   *duration_object,
                                       DP_DB_GRID_INSERT_BIND catalog_item_type,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemRecordReasonCode(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS BindCatalogItemProperties(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

static SYSTEM_STATUS SetSearchReqAlarm(DBO_SEARCH_PLUGIN_INFO   *plugin_info);

static void DBO_PPS_AlarmCallback(SYSTEMALARM_ALARM_HANDLE    alarm_hndl,
                                   uint32_t                    user_data_handle);

static void DBO_PPS_ProcessSearchTimeout(void  *handler_param);

static PPSC_API_STATUS DBO_PPS_ReqResponseCb(PPSC_API_RESPONSE *response);

static void DBO_PPS_ProcessPPSResponse(void   *handler_param);

static SYSTEM_STATUS DBO_PPS_InsertCatalogItemToDB(uint8_t         *json,
                                            void            *object,
                                            void            *user_data);

static XTV_BOOKING_TYPE DBO_PPS_MapBookingType(uint8_t *type_str,
                                               uint8_t *booking_type_str,
                                               uint8_t *recurrence_str,
                                               JSON_CATALOG_ITEM_DETAILS *catalogItem);

static void DBO_PPS_MapRecordAndContentStatus(uint8_t                       *item_state_str,
                                              JSON_CATALOG_ITEM_DETAILS     *catalogItem,
                                              XTV_EVENT_RECORD_STATUS       *record_status,
                                              GSA_DVR_CONTENT_STATUS        *content_status);

static SYSTEM_STATUS UpdateResponseCacheBlock(
                                uint32_t                    start_indx,
                                uint32_t                    end_indx,
                                uint8_t                     *next_page_url,
                                uint8_t                     *prev_page_url,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               );

static SYSTEM_STATUS ExpandResponseCacheBlock(
                                    uint32_t                start_indx,
                                    uint32_t                end_indx,
                                    uint8_t                 *next_page_url,
                                    uint8_t                 *prev_page_url,
                                    DBO_PPS_CACHE_BLOCK     *cache_block
                                   );

static DBO_PPS_CACHE_BLOCK *AllocateCacheBlock(
                                    DBO_PPS_SEARCH_INFO         *pps_search_info,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    );

static void DeleteCacheBlockRecords(
                                DBO_PPS_CACHE_BLOCK         *cache_block,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                );

static void MapPPSCErrorStatusToRecordReasonCode(
                                            PPSC_API_ERROR_STATUS error_status,
                                            uint32_t *record_reason_code);

static SYSTEM_STATUS AppendUTF8Prefix(uint8_t                 *json,
                                      JSON_STRING_OBJECT      *str_obj,
                                      uint32_t                *out_len,
                                      UBYTE                   *out_string);

/**
 * static variables
 */

static DBO_PPS_BIND_CATALOG_ITEM_PROP_HDLR f_dbo_pps_ctlg_item_bind_hdlr_list[] = {
                                                    BindCatalogItemContentIdentifier,
                                                    BindCatalogItemTitle,
                                                    BindCatalogItemChannelName,
                                                    BindCatalogItemChannelNumber,
                                                    BindCatalogItemGenreSubGenre,
                                                    BindCatalogItemParentalRating,
                                                    BindCatalogItemProductionYear,
                                                    BindCatalogItemStarRating,
                                                    BindCatalogItemBookingDuration,
                                                    BindCatalogItemEventLocator,
                                                    BindCatalogItemIsViewed,
                                                    BindCatalogItemStatus,
                                                    BindCatalogItemBookingType,
                                                    BindCatalogItemScheduleStartTime,
                                                    BindCatalogItemSeriesIDAndIsSeries,
                                                    BindCatalogItemResultAttrib,
                                                    BindCatalogItemIsLocked,
                                                    BindCatalogItemRecordStartTime,
                                                    BindCatalogItemRecordDuration,
                                                    BindCatalogItemRecordReasonCode,
                                                    NULL
                                                    };

static ULONG                    f_dbo_pps_user_tag = 0;

/* Function Definitions */
/*******************************************************************************
 *
 *  Function Name : AppendUTF8Prefix
 *  Description   : This function will append UTF8 prefix based on DB string format configuration
 *
 *  Parameters    : json[IN] - PPS response.
 *                  str_obj[IN] - JSON string to be prefixed
 *                  out_len[IN/OUT] - Max buffer length as input,string length copied is out
 *                  out_string[OUT] - output_string
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if successfull.
 *                  DP_API_STATUS_NOT_OK - if failed.
 *
 ******************************************************************************/
static SYSTEM_STATUS AppendUTF8Prefix(uint8_t                 *json,
                                      JSON_STRING_OBJECT      *str_obj,
                                      uint32_t                *out_len,
                                      UBYTE                   *out_string)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_OK;
    uint32_t               l_length = *out_len;
    uint8_t                language_code_size = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    memset(out_string, 0x00, l_length);

#ifndef FEATURE_VWS_SUPPORT
        out_string[0] = DP_UTF8_PREFIX;
        language_code_size = 1U;
        l_length -= language_code_size;
#endif

    return_status = JSON_PARSER_UTIL_API_CopyEscapedString( json,
                                                            str_obj,
                                                            (uint8_t *)(out_string + language_code_size),
                                                            &l_length);
    *out_len = l_length + language_code_size;

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_PerformPPSRequest
 *  Description   : This function will create PPSC request, set filter parameters
 *                  with PPSC and execute the PPSC request.
 *
 *  Parameters    : session_info[IN] - Reference to DBO session info.
 *                  plugin_info[IN] - Reference to Plugin info.
 *                  pps_search_info[IN] - Reference to PPS search info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the alarm is set successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the alarm.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_PPS_PerformPPSRequest(
                                    DBO_SEARCH_REQ_SESSION      *session_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                    DBO_PPS_SEARCH_INFO         *pps_search_info
                                    )
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    PPSC_API_STATUS                 ppsc_status = PPSC_API_STATUS_NOT_OK;
    PPSC_API_REQUEST_HANDLE         ppsc_req_hdl = PPSC_API_INVALID_REQUEST_HANDLE;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((NULL != session_info) && (NULL != plugin_info) && (NULL != pps_search_info))
    {
        ppsc_status = PPSC_API_CreateRequest(pps_search_info->request_type,
                                             &ppsc_req_hdl);

        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            pps_search_info->pps_request_handle = ppsc_req_hdl;

            return_status = DBO_PPS_SetFilterSortParameters(
                                                &(session_info->filter.gs_filter),
                                                &(session_info->sort_criteria),
                                                pps_search_info
                                                );

            if (DP_API_STATUS_OK == return_status)
            {
                pps_search_info->user_tag = (PPSC_TAG)(++f_dbo_pps_user_tag);

                ppsc_status = PPSC_API_PerformRequest(ppsc_req_hdl,
                                                      pps_search_info->user_tag,
                                                      DBO_PPS_ReqResponseCb);
                if (PPSC_API_STATUS_OK != ppsc_status)
                {
                    DBO_PPS_LOG_ERROR(("PPSC_API_PerformRequest failed with 0x%08X", ppsc_status));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    pps_search_info->resp_count = 0;
                    pps_search_info->request_indx = 0;
                    DBO_PPS_LOG_INFO2(("Cache page request sent successful with usertag = %lu",f_dbo_pps_user_tag));
                    pps_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
                    SetSearchReqAlarm(plugin_info);
                }
            }
        }
        else
        {
            DBO_PPS_LOG_ERROR(("PPSC_API_CreateRequest failed with 0x%08X", ppsc_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : SetSearchReqAlarm
 *  Description   : This function will set alarm for search request with specific
 *                  timeout and alarm handle will be updated to plugin info.
 *
 *  Parameters    : plugin_info[IN] - Reference to Plugin info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if the alarm is set successfully.
 *                  DP_API_STATUS_NOT_OK - if failed to set the alarm.
 *
 ******************************************************************************/
static SYSTEM_STATUS SetSearchReqAlarm(DBO_SEARCH_PLUGIN_INFO   *plugin_info)
{
    USHORT                      timeout = 0U;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               sysalarm_status = SYSTEMALARM_STATUS_FAILED;
    DBO_PPS_SEARCH_INFO         *pps_search_info = NULL;
    SYSTEMALARM_ALARM_INFO      alarm_info = {{{0}}};
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    SYSTEMALARM_ALARM_HANDLE    alarm_hndl = SYSTEMALARM_HANDLE_ILLEGAL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;
    timeout = session_info->filter.gs_filter.timeout;
    pps_search_info = &(plugin_info->dbo_plugin_internal.plugin.pps_search_info);

    if (SYSTEMALARM_HANDLE_ILLEGAL != pps_search_info->alarm_hdl)
    {
        (void)SYSTEMALARM_Cancel(pps_search_info->alarm_hdl);
        pps_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    if (0U != timeout)
    {
        alarm_info.is_absolute = (bool)FALSE;
        alarm_info.alarm_data.rel_info.is_repeating = (bool)FALSE;
        alarm_info.alarm_data.rel_info.timeout = timeout;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)plugin_info;
        alarm_info.alarm_data.rel_info.callback = DBO_PPS_AlarmCallback;

        sysalarm_status = SYSTEMALARM_Set(&alarm_info,
                                          &alarm_hndl);
        if (SYSTEMALARM_STATUS_OK == sysalarm_status)
        {
            pps_search_info->alarm_hdl = alarm_hndl;
            ret_status = DP_API_STATUS_OK;
            DBO_PPS_LOG_INFO1(("Search timer triggered, session_info = 0x%X, "
                                "timeout = %umsec, alarm_hndl = 0x%X",
                                session_info, timeout, alarm_hndl));
        }
        else
        {
            DBO_PPS_LOG_ERROR(("SYSTEMALARM_Set failed, status = 0x%X, "
                                "session_info = 0x%X, timeout = %umsec",
                                sysalarm_status, session_info, timeout));
        }
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
        DBO_PPS_LOG_WARN(("Indefinate timeout for search, session_info = 0x%X",
                            session_info));
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_AlarmCallback
 *  Description   : This is the callback that gets invoked when search/retrieval
 *                  request times-out. In this callback we just post an event
 *                  to DBO Plugin task. Based on the state the search session is
 *                  corresponding action is taken by handler.
 *  Parameters    : [in]alarm_hndl - alarm handle
 *                  [in]user_data_handle - user data given at the time of setting
 *                  the alarm.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void DBO_PPS_AlarmCallback(SYSTEMALARM_ALARM_HANDLE    alarm_hndl,
                            uint32_t                    user_data_handle)
{
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    DBO_PPS_SEARCH_REQ_TIMEOUT  timeout_info = {0};

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    plugin_info = (DBO_SEARCH_PLUGIN_INFO *)user_data_handle;
    if (NULL != plugin_info)
    {
        timeout_info.plugin_info = plugin_info;
        timeout_info.alarm_hndl = alarm_hndl;

        itc_status = SYSTEMITC_API_PostEvent(&g_dbo_pps_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_PPS_ProcessSearchTimeout,
#else
                                             (uint32_t)DBO_PPS_ProcessSearchTimeout,
#endif
                                             &timeout_info,
                                             sizeof(DBO_PPS_SEARCH_REQ_TIMEOUT));
        if (SYSTEMITC_OK == itc_status)
        {
            DBO_PPS_LOG_INFO1(("Search request timeout event posted, "
                                "plugin_info = 0x%X, session_info = 0x%X",
                                plugin_info,
                                plugin_info->dbo_plugin_internal.session_info));
        }
        else
        {
            DBO_PPS_LOG_FATAL(("Search request timeout event posting failed, "
                                "itc_status = 0x%X, plugin_info = 0x%X, session_info = 0x%X",
                                 itc_status, plugin_info,
                                 plugin_info->dbo_plugin_internal.session_info));
        }
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ProcessSearchTimeout
 *  Description   : This function handler will process search timeout scenario
 *                  by cancelling current request and providing the timeout status
 *                  to DBO callback interface.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void DBO_PPS_ProcessSearchTimeout(void  *handler_param)
{
    bool                        is_cancel_req_required = true;
    DBO_PPS_SEARCH_INFO         *search_info = NULL;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;
    DBO_PPS_SEARCH_REQ_TIMEOUT  *payload = handler_param;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (NULL != payload)
    {
        plugin_info = payload->plugin_info;
        plugin_int_info = &(plugin_info->dbo_plugin_internal);
        search_info = &(plugin_int_info->plugin.pps_search_info);

        /** There might be some delay in processing timeout callback
         * (e.g. timeout event piggy-backed in DBO PPS Task queue),
         * to avoid race conditions better to check validity of handles.
         */
        if (search_info->alarm_hdl == payload->alarm_hndl)
        {
            search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;

            if (DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
            {
                plugin_int_info->search_status = DBO_SEARCH_STATUS_TIMEDOUT;
                DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                                    plugin_info);
            }
            else if (DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_int_info->retrieval_status)
            {
                plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT;
                DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                                    plugin_info);
            }
            else
            {
                is_cancel_req_required = false;
            }

            if ((is_cancel_req_required) &&
                (PPSC_API_INVALID_REQUEST_HANDLE != search_info->pps_request_handle))
            {
                DBO_PPS_LOG_INFO1(("Cancelling on-going PPS request, hndl = 0x%X, "
                                    "session_info = 0x%X",
                                    search_info->pps_request_handle, search_info));
                PPSC_API_CancelRequest(search_info->pps_request_handle);
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_PPS_ReqResponseCb
 *  Description   : This is the callback registered with PPSC-C. This function copies
 *                  basic data (like PPSC-C json response info, error_data etc.)
 *                  from response, and posts an event to Plugin task. Actual
 *                  processing or retrieval of the data is done from Plugin context.
 *
 *  Parameters    : [in]response - PPSC response structure
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static PPSC_API_STATUS DBO_PPS_ReqResponseCb(PPSC_API_RESPONSE *response)
{
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    PPSC_API_STATUS             return_status = PPSC_API_STATUS_NOT_OK;
    DBO_PPS_REQ_RESPONSE_INFO   response_info = {0};

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (NULL != response)
    {
        response_info.request_handle = response->request_handle;
        response_info.request_type = response->request_type;
        response_info.status = response->status;
        response_info.user_data = response->user_data;

        if ((PPSC_API_STATUS_OK == response->status) &&
            (NULL != response->response_info.json_resp))
        {
            response_info.info.json_resp.json_body = response->response_info.json_resp->json_body;
            response_info.info.json_resp.json_length = response->response_info.json_resp->json_length;
        }
        else if ((PPSC_API_STATUS_OK != response->status) &&
                 (NULL != response->response_info.error_info))
        {
            response_info.info.error_info.error_status = response->response_info.error_info->error_status;
        }

        itc_status = SYSTEMITC_API_PostEvent(&g_dbo_pps_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_PPS_ProcessPPSResponse,
#else
                                             (uint32_t)DBO_PPS_ProcessPPSResponse,
#endif
                                             &response_info,
                                             sizeof(DBO_PPS_REQ_RESPONSE_INFO));
        if (SYSTEMITC_OK == itc_status)
        {
            return_status = PPSC_API_STATUS_OK;
            DBO_PPS_LOG_INFO1(("PPSC response event posted, "
                               "plugin_info = 0x%X",
                               response->user_data));
        }
        else
        {
            DBO_PPS_LOG_FATAL(("PPSC response event posting failed, "
                               "plugin_info = 0x%X, itc_status = 0x%X",
                               response->user_data, itc_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : BindCatalogItemContentIdentifier
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item URI for inserting item
*                 into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemContentIdentifier(
                                           uint8_t                     *json,
                                           JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                           DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    STATUS                 cu_status = NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;
    CU_PPS_CONTENT_REF     content_ref = {NULL};
    uint8_t                content_uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    uint8_t                content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    unsigned long          program_id = DBP_INVALID_PROGRAM_ID;
    uint32_t               str_len = 0U;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (catalogItem->uri.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        MEMSET_TO_ZERO(content_uri, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
        str_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(catalogItem->uri),
                                                    content_uri,
                                                    &str_len);

        if (SYSTEM_STATUS_OK == l_status)
        {
            /*program_id is not required in case of search and is not generated as of now*/
            content_ref.prog_id_ref = (unsigned long *)&program_id;
            content_ref.uri = (unsigned char *)&content_uri;

            cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_PPS,
                                                   CU_CONTENT_TYPE_PVR,
                                                  (void *)&content_ref, content_identifier,
                                                  MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (OK == cu_status)
            {
                sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                                  DP_DB_SEARCH_INSERT_BIND_CONTENT_IDENTIFIER,
                                                  (char *)content_identifier,
                                                  (int)strlen((const char *)content_identifier),
                                                  SQLITE_TRANSIENT);
                if (SQLITE_OK == sqlite_status)
                {
                    return_status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                         sqlite_status));
                }
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : BindCatalogItemTitle
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Title for inserting item
*                 into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemTitle(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;
    uint32_t               title_len = catalogItem->content.title.length;
    UBYTE                  *l_title = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (title_len > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        title_len = DBO_PPS_MAX_TITLE_LEN;
        l_title = DP_Malloc(title_len);
        if (NULL != l_title)
        {
            AppendUTF8Prefix(json, &(catalogItem->content.title), &title_len, l_title);
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_TITLE,
                                              l_title,
                                              title_len,
                                              SQLITE_TRANSIENT);
            if (SQLITE_OK == sqlite_status)
            {
                return_status = SYSTEM_STATUS_OK;
            }
            else
            {
                DBO_PPS_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
            }
            DP_Free(l_title);
        }
        else
        {
            DBO_PPS_LOG_ERROR(("DP_Malloc() for title failed"));
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : BindCatalogItemChannelName
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Channel name for inserting
*                 the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemChannelName(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;
    uint32_t               channel_name_len = catalogItem->channel.name.length;
    UBYTE                  *l_channel_name = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (channel_name_len > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        channel_name_len = DBO_PPS_BUFFER_LEN;
        l_channel_name = DP_Malloc(channel_name_len);
        if (NULL != l_channel_name)
        {
            AppendUTF8Prefix(json, &(catalogItem->channel.name), &channel_name_len, l_channel_name);
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_SEARCH_INSERT_BIND_CHANNEL_NAME,
                                              l_channel_name,
                                              channel_name_len,
                                              SQLITE_TRANSIENT);
            if (SQLITE_OK == sqlite_status)
            {
                return_status = SYSTEM_STATUS_OK;
            }
            else
            {
                DBO_PPS_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
            }
            DP_Free(l_channel_name);
        }
        else
        {
            DBO_PPS_LOG_ERROR(("DP_Malloc() failed for channel name"));
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : BindCatalogItemChannelNumber
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Channel number for
*                 inserting the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemChannelNumber(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_UNUSED_VARIABLE(json);

    if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->channel.logical_channel_number)))
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_CHANNEL_NO,
                                         (int)xint64_t_low(&(catalogItem->channel.logical_channel_number)));
        if (SQLITE_OK == sqlite_status)
        {
            return_status = SYSTEM_STATUS_OK;
        }
        else
        {
            DBO_PPS_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                             sqlite_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : BindCatalogItemGenreSubGenre
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item genre and subgenre, extracted
*                 from content details for inserting the item into global search
*                 database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemGenreSubGenre(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;
    ULONG                  num_params_scanned = 0U;
    UBYTE                  content_genre_str[DBO_PPS_MAX_CONTENT_GENRE_STR_LENGTH+1] = {0U};
    int                    main_genre  = 0U;
    int                    sub_genre  = 0U;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_NOT_OK;
    uint32_t               str_len = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((catalogItem->content.num_genres > JSON_CTLGITEM_INVALID_ARRAY_LENGTH) &&
        (catalogItem->content.genres[0].length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (catalogItem->content.genres[0].length <= DBO_PPS_MAX_CONTENT_GENRE_STR_LENGTH))
    {

        str_len = DBO_PPS_MAX_CONTENT_GENRE_STR_LENGTH+1;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(catalogItem->content.genres[0]),
                                                    content_genre_str,
                                                    &str_len);

        if (SYSTEM_STATUS_OK == l_status)
        {
            num_params_scanned = sscanf((char *)content_genre_str,
                                        "%X~%X",
                                        &main_genre,
                                        &sub_genre);

            if (DBO_PPS_NUM_GENRE_SUBGENRE_PARAMS != num_params_scanned)
            {
                DBO_PPS_LOG_ERROR(("Error while retrieving genre"));
            }
            else
            {
                sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                                 DP_DB_SEARCH_INSERT_BIND_GENRE,
                                                 (int)main_genre);
                if (SQLITE_OK != sqlite_status)
                {
                    DBO_PPS_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                         sqlite_status));
                }
                else
                {
                    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                                     DP_DB_SEARCH_INSERT_BIND_SUB_GENRE,
                                                     (int)sub_genre);
                    if (SQLITE_OK != sqlite_status)
                    {
                        DBO_PPS_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                                             sqlite_status));
                    }
                }
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemParentalRating
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item parental rating, extracted
*                 from content details for inserting the item into global search
*                 database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemParentalRating(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_UNUSED_VARIABLE(json);

    if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->content.parental_details.rating)))
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_PARENTAL_RATING,
                                         (int)xint64_t_low(&(catalogItem->content.parental_details.rating)));
        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("Parental rating bind failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemProductionYear
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item production year(content),
*                 for inserting the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemProductionYear(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_UNUSED_VARIABLE(json);

    if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->content.production_year)))
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_PRODUCTION_YEAR,
                                         (int)xint64_t_low(&(catalogItem->content.production_year)));

        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("production year bind failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemStarRating
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item star rating(content),
*                 for inserting the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemStarRating(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_UNUSED_VARIABLE(json);

    if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->content.star_rating)))
    {
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_STAR_RATING,
                                         (int)xint64_t_low(&(catalogItem->content.star_rating)));

        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("star rating bind failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemBookingDuration
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item booking duration after
*                 conversion, PPSC format to milliseconds for inserting the item
*                 into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemBookingDuration(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    return BindCatalogItemDuration(json, &(catalogItem->booking_duration),
                                   DP_DB_SEARCH_INSERT_BIND_DURATION, plugin_int_info);
}

/******************************************************************************
*  Function Name : BindCatalogItemRecordDuration
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item recording duration after
*                 conversion, PPSC format to milliseconds for inserting the item
*                 into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemRecordDuration(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    return BindCatalogItemDuration(json, &(catalogItem->duration),
                                   DP_DB_SEARCH_INSERT_BIND_RECORD_DURATION,
                                   plugin_int_info);
}

/******************************************************************************
*  Function Name : BindCatalogItemDuration
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item duration after conversion,
*                 PPSC format to milliseconds for inserting the item into global
*                 search database.
*
*  \param         [in]json - PPS response.
*                 [in]duration_object - Duration object from Jason Catalog item
*                 [in]catalog_item_type - item type to be updated in the catalog
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemDuration(
                                       uint8_t                     *json,
                                       JSON_STRING_OBJECT   *duration_object,
                                       DP_DB_GRID_INSERT_BIND catalog_item_type,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;
    uint8_t                duration_str[DBO_PPS_MAX_DURATION_PROPERTY_STR_LENGTH] = {0};
    ULONG                  num_params_scanned = 0U;
    uint32_t               duration = 0;
    uint32_t               dur_hours = 0;
    uint32_t               dur_mins = 0;
    uint32_t               dur_seconds = 0;
    uint32_t               str_len = 0U;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((duration_object->length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (duration_object->length <= DBO_PPS_MAX_DURATION_PROPERTY_STR_LENGTH))
    {
        str_len = DBO_PPS_MAX_DURATION_PROPERTY_STR_LENGTH;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    duration_object,
                                                    duration_str,
                                                    &str_len);

        if (SYSTEM_STATUS_OK == l_status)
        {
            num_params_scanned = sscanf((char *)duration_str,
                                         JSON_CTLGITEM_PPSC_DURATION_SCAN_STRING,
                                         &(dur_hours),
                                         &(dur_mins),
                                         &(dur_seconds));

            if (DBO_PPS_NUM_DURATION_SCAN_PARAMS != num_params_scanned)
            {
                DBO_PPS_LOG_ERROR(("Error while retrieving duration"));
            }
            else
            {
                duration = dur_hours * SECONDS_PER_HOUR + dur_mins * SECONDS_PER_MINUTE + dur_seconds;

                /* Duration should be in milliseconds. */
                duration = duration * DBO_PPS_MILLISECS_PER_SEC;

                sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                                 catalog_item_type,
                                                 (int)duration);

                if (SQLITE_OK == sqlite_status)
                {
                    return_status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("duration bind failed, sqlite_status = %d",
                                         sqlite_status));
                }
            }
        }
    }
    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : BindCatalogItemRecordReasonCode
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item record reason code after
*                 conversion, HTTP error code to record reason code for inserting
*                 the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemRecordReasonCode(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    uint8_t                 http_error_code[PPSC_API_MAX_HTTP_ERROR_CODE_LEN + 1] = {0};
    uint32_t                error_code_len = 0;
    PPSC_API_ERROR_STATUS   error_status = PPSC_API_ERROR_STATUS_UNDEF;
    SYSTEM_STATUS           return_status = SYSTEM_STATUS_NOT_OK;
    int                     sqlite_status = SQLITE_ERROR;
    uint32_t                record_reason_code = E_XREC_ERR_REASON_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (catalogItem->error_code.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        error_code_len = PPSC_API_MAX_HTTP_ERROR_CODE_LEN;
        if (SYSTEM_STATUS_OK == JSON_PARSER_UTIL_API_CopyEscapedString(
                                                                    json,
                                                                    &(catalogItem->error_code),
                                                                    http_error_code,
                                                                    &error_code_len))
        {
            DBO_PPS_LOG_INFO1(("HTTP Error Code = [%s]", http_error_code));

            if(PPSC_API_STATUS_OK ==
                PPSC_API_ConvertHttpErrorCodeToPPSCErrorStatus(http_error_code, &error_status))
            {
                MapPPSCErrorStatusToRecordReasonCode(error_status, &record_reason_code);
                sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                                 DP_DB_SEARCH_INSERT_BIND_RECORD_REASON_CODE,
                                                 (int)record_reason_code);
            }
        }
    }

    if (SQLITE_OK == sqlite_status)
    {
        return_status = SYSTEM_STATUS_OK;
    }
    else
    {
        DBO_PPS_LOG_ERROR(("record reason code bind failed, sqlite_status = %d",
                             sqlite_status));
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : MapPPSCErrorStatusToRecordReasonCode
******************************************************************************/
/*!
*  \brief         This function will map error status obtained from PPS response to XTV equivalent.
*
*  \param         [in]error_status - PPS error status.
*                 [out]record_reason_code - Record reason code
*
******************************************************************************/
static void MapPPSCErrorStatusToRecordReasonCode(
                                            PPSC_API_ERROR_STATUS error_status,
                                            uint32_t *record_reason_code)
{
    switch(error_status)
    {
        case PPSC_API_ERROR_STATUS_INTERNAL_ERROR:
            *record_reason_code = E_XREC_ERR_IP_HTTP_INTERNAL_ERROR;
            break;
        case PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR :
            *record_reason_code = E_XREC_ERR_IP_SERVER_ERROR;
            break;
        case PPSC_API_ERROR_STATUS_BAD_REQUEST :
            *record_reason_code = E_XREC_ERR_IP_HTTP_BAD_REQUEST;
            break;
        case PPSC_API_ERROR_STATUS_DISK_SPACE_CONFLICT_DETECTED:
            *record_reason_code = E_XREC_ERR_REASON_NO_DISK;
            break;
        case PPSC_API_ERROR_STATUS_TUNER_CONFLICT_DETECTED:
            *record_reason_code = E_XREC_ERR_REASON_TUNER_NOT_RELEASED;
            break;
        case PPSC_API_ERROR_STATUS_PVR_CONFLICTS:
            *record_reason_code = E_XREC_WARN_REASON_CONFLICT;
            break;
        default :
            *record_reason_code = E_XREC_ERR_REASON_UNKNOWN;
            break;
    }
}

/******************************************************************************
*  Function Name : BindCatalogItemSeriesIDAndIsSeries
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item series id and is series
*                 properties for inserting the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemSeriesIDAndIsSeries(
                                               uint8_t                     *json,
                                               JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                               DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;
    uint8_t                series_id_str[DBO_PPS_MAX_SERIES_ID_STR_LENGTH + 1] = {0};
    uint32_t               series_id = INVALID_SERIES_ID;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_NOT_OK;
    uint32_t               str_len = 0U;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((catalogItem->series_id.length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (catalogItem->series_id.length <= DBO_PPS_MAX_SERIES_ID_STR_LENGTH))
    {
        str_len = DBO_PPS_MAX_SERIES_ID_STR_LENGTH;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(catalogItem->series_id),
                                                    series_id_str,
                                                    &str_len);

        DBO_PPS_LOG_INFO1(("Series ID string from PPS is %s", series_id_str));

        /* Series ID is expected without any prefix, if there is any prefix,
             it needs to be looked at HC cfg in UHE */
        if (DBO_PPS_NUM_SERIES_ID_SCAN_PARAMS !=
                            sscanf((char *)series_id_str,
                                    JSON_CTLGITEM_PPSC_SERIES_ID_SCAN_STRING,
                                    &series_id))
        {
            DBO_PPS_LOG_ERROR(("Error while retrieving series id"));
        }
        else
        {
            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_SEARCH_INSERT_BIND_SERIES_ID,
                                             (int)series_id);
        }

        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("series id bind failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemResultAttrib
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Result attributes after
*                 extracting from content for inserting the item into global
*                 search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemResultAttrib(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                     sqlite_status = SQLITE_ERROR;
    ULONG                   result_attrib = 0U;
    uint32_t                length = 0U;
    uint8_t                 *video_format_str = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    /* Adult Flag */
    if (JPU_API_BOOLEAN_TRUE == catalogItem->content.adult)
    {
        result_attrib |= GSA_RESULT_ATTRIB_IS_ADULT;
    }

    /* Catch Up Flag */
    if (JPU_API_BOOLEAN_TRUE == catalogItem->content.catch_up)
    {
        result_attrib |= GSA_RESULT_ATTRIB_IS_CATCHUP;
    }

    length = catalogItem->content.video_format.length;

    /* video stream definition flag */
    if (length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        video_format_str = &json[catalogItem->content.video_format.start_index];

        if (!MEMORY_COMPARE(video_format_str,DBO_PPS_SD_VIDEO_FORMAT_STRING, length))
        {
            result_attrib |= GSA_RESULT_ATTRIB_SD;
        }
        else if (!MEMORY_COMPARE(video_format_str,DBO_PPS_HD_VIDEO_FORMAT_STRING, length))
        {
            result_attrib |= GSA_RESULT_ATTRIB_HD;
        }
        else if (!MEMORY_COMPARE(video_format_str,DBO_PPS_3D_VIDEO_FORMAT_STRING, length))
        {
            result_attrib |= GSA_RESULT_ATTRIB_3D;
        }
        else /* default: */
        {
            DBO_PPS_LOG_ERROR(("Invalid video resolution"));
        }
    }

    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                     DP_DB_SEARCH_INSERT_BIND_RESULT_ATTRIB,
                                     (int)result_attrib);
    if (SQLITE_OK != sqlite_status)
    {
        DBO_PPS_LOG_ERROR(("sqlite3_bind_int failed, sqlite_status = %d",
                            sqlite_status));
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemIsLocked
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Is locked property based
*                 on the item  isLocked property for inserting the item into
*                 global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemIsLocked(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;
    BOOLEAN                is_locked = FALSE;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_UNUSED_VARIABLE(json);

    if (JPU_API_BOOLEAN_TRUE == catalogItem->keep)
    {
        is_locked = TRUE;
    }

    sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                     DP_DB_SEARCH_INSERT_BIND_IS_RESIDENT,
                                     is_locked);

    if (SQLITE_OK != sqlite_status)
    {
        DBO_PPS_LOG_ERROR(("is_locked bind failed, sqlite_status = %d",
                             sqlite_status));
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemScheduleStartTime
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item scheduled start time
*                 after parsing PPSC formatted time string for inserting the
*                 item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemScheduleStartTime(
                                               uint8_t                     *json,
                                               JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                               DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    return BindCatalogItemTime(json, &(catalogItem->booking_start_time), plugin_int_info,
                               DP_DB_SEARCH_INSERT_BIND_BROADCAST_DATE_TIME);
}

/******************************************************************************
*  Function Name : BindCatalogItemRecordStartTime
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item record start time
*                 after parsing PPSC formatted time string for inserting the
*                 item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemRecordStartTime(
                                               uint8_t                     *json,
                                               JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                               DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    return BindCatalogItemTime(json, &(catalogItem->start_time), plugin_int_info,
                               DP_DB_SEARCH_INSERT_BIND_RECORD_TIME);
}

/******************************************************************************
*  Function Name : BindCatalogItemTime
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item based on Catalog item type
*                 after parsing PPSC formatted time string for inserting the
*                 item into global search database based on the catalog item
*                 type passed.
*
*  \param         [in]json - PPS response.
*                 [in]time_object - Time object to be updated into the DB.
*                 [in]plugin_int_info - Plugin internal info.
*                 [in]catalog_item_type - Catalog item type
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemTime(
                                       uint8_t                     *json,
                                       JSON_STRING_OBJECT   *time_object,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                       DP_DB_SEARCH_INSERT_BIND    catalog_item_type)
{
    SYSTEM_STATUS               return_status = SYSTEM_STATUS_NOT_OK;
    int                         sqlite_status = SQLITE_ERROR;
    uint8_t                     time_str[DBO_PPS_MAX_TIME_PROPERTY_STR_LENGTH+1] = {0};
    uint32_t                    year = 0;
    uint32_t                    month = 0;
    uint32_t                    day = 0;
    uint32_t                    hour = 0;
    uint32_t                    minute = 0;
    uint32_t                    second = 0;
    SYSTEMTIME_CLOCK_CALENDAR   clock_calendar = {0};
    SYSTEMTIME_TIMEDATE         sys_time = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEM_STATUS               systime_status = SYSTEMTIME_STATUS_FAILED;
    uint32_t                    str_len = 0U;
    SYSTEM_STATUS               l_status = SYSTEM_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((time_object->length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (time_object->length <= DBO_PPS_MAX_TIME_PROPERTY_STR_LENGTH))
    {
        str_len = DBO_PPS_MAX_TIME_PROPERTY_STR_LENGTH+1;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    time_object,
                                                    time_str,
                                                    &str_len);

        if (SYSTEM_STATUS_OK == l_status)
        {
            sscanf((char *)time_str, JSON_CTLGITEM_PPSC_TIME_SCAN_STRING,
                            &year,
                            &month,
                            &day,
                            &hour,
                            &minute,
                            &second);

            clock_calendar.year = year;
            clock_calendar.month = month;
            clock_calendar.day = day;
            clock_calendar.hour = hour;
            clock_calendar.minute = minute;
            clock_calendar.second = second;

            systime_status = SYSTEMTIME_ConvertClockCalendarToTimeDate(&clock_calendar, &sys_time);

            if (SYSTEMTIME_STATUS_OK == systime_status)
            {
                sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                                 catalog_item_type,
                                                 sys_time);
                if (SQLITE_OK == sqlite_status)
                {
                    return_status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("Is series bind failed, sqlite_status = %d",
                                         sqlite_status));
                }
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;

}

/******************************************************************************
*  Function Name : BindCatalogItemBookingType
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item booking type after
*                 parsing PPSC booking type for inserting the item into
*                 global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemBookingType(
                                               uint8_t                     *json,
                                               JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                               DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;
    XTV_BOOKING_TYPE       booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    uint8_t                *type_str = NULL;
    uint8_t                *booking_type_str = NULL;
    uint8_t                *recurrence_str = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((catalogItem->type.length > JSON_CTLGITEM_INVALID_STRING_LENGTH) &&
        (catalogItem->booking_type.length > JSON_CTLGITEM_INVALID_STRING_LENGTH))
    {
        type_str = &json[catalogItem->type.start_index];
        booking_type_str = &json[catalogItem->booking_type.start_index];
        recurrence_str = &json[catalogItem->recurrence.start_index];

        booking_type = DBO_PPS_MapBookingType(type_str, booking_type_str, recurrence_str, catalogItem);

        if (XTV_BOOKING_TYPE_UNKNOWN != booking_type)
        {
            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_SEARCH_INSERT_BIND_BOOKING_TYPE,
                                             booking_type);
            if (SQLITE_OK == sqlite_status)
            {
                return_status = SYSTEM_STATUS_OK;
            }
            else
            {
                DBO_PPS_LOG_ERROR(("Booking type bind failed, sqlite_status = %d",
                                     sqlite_status));
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DBO_PPS_MapBookingType
******************************************************************************/
/*!
*  \brief         This function will map booking type obtained from PPS response to XTV equivalent.
*
*  \param         [in]type_str - PPS response string.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        XTV_BOOKING_TYPE  - XTV equivalent booking type
******************************************************************************/
static XTV_BOOKING_TYPE DBO_PPS_MapBookingType(uint8_t *type_str,
                                               uint8_t *booking_type_str,
                                               uint8_t *recurrence_str,
                                               JSON_CATALOG_ITEM_DETAILS *catalogItem)
{
    XTV_BOOKING_TYPE       booking_type = XTV_BOOKING_TYPE_UNKNOWN;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_LINEAR_RECORDING, catalogItem->type.length)) ||
        (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length)))
    {
        if (!MEMORY_COMPARE(booking_type_str,JSON_CTLGITEM_PPSC_BOOKING_TYPE_EVENT, catalogItem->booking_type.length))
        {
            if ((!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_RECURRENCE, catalogItem->type.length)) ||
                (!MEMORY_COMPARE(recurrence_str,JSON_CTLGITEM_PPSC_RECURRENCE_SERIES, catalogItem->recurrence.length)))
            {
                booking_type = XTV_BOOKING_TYPE_SERIES;
            }
            else
            {
                booking_type = XTV_BOOKING_TYPE_SCHEDULE_RECORD;
            }
        }
        else if (!MEMORY_COMPARE(booking_type_str,JSON_CTLGITEM_PPSC_BOOKING_TYPE_TIME, catalogItem->booking_type.length))
        {
            booking_type = XTV_BOOKING_TYPE_MANUAL_RECORD;
        }
    }
    else if (!MEMORY_COMPARE(type_str,JSON_CTLGITEM_PPSC_TYPE_REMINDER, catalogItem->type.length))
    {
        booking_type = XTV_BOOKING_TYPE_SCHEDULE_REMIND;
    }
    else
    {
        DBO_PPS_LOG_ERROR(("Invalid booking type string"));
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return booking_type;
}

/******************************************************************************
*  Function Name : BindCatalogItemStatus
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item status after parsing PPSC
*                 item state for inserting the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemStatus(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS               return_status = SYSTEM_STATUS_NOT_OK;
    int                         sqlite_status = SQLITE_ERROR;
    uint8_t                     *item_state_str = NULL;
    XTV_EVENT_RECORD_STATUS     record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;
    GSA_DVR_CONTENT_STATUS      content_status = GSA_DVR_CONTENT_STATUS_UNDEF;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (catalogItem->state.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        item_state_str = &json[catalogItem->state.start_index];

        DBO_PPS_MapRecordAndContentStatus(item_state_str,
                                          catalogItem,
                                          &record_status,
                                          &content_status);

        if (XTV_EVENT_RECORD_STATUS_UNKNOWN != record_status)
        {
            sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                             DP_DB_SEARCH_INSERT_BIND_RECORD_STATUS,
                                             (int)record_status);
            if (SQLITE_OK == sqlite_status)
            {
                sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                                 DP_DB_SEARCH_INSERT_BIND_CONTENT_STATUS,
                                                 (int)content_status);
                if (SQLITE_OK == sqlite_status)
                {
                    return_status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("content status bind failed, sqlite_status = %d",
                                         sqlite_status));
                }
            }
            else
            {
                DBO_PPS_LOG_ERROR(("Record status bind failed, sqlite_status = %d",
                                     sqlite_status));
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DBO_PPS_MapRecordAndContentStatus
******************************************************************************/
/*!
*  \brief         This function will map booking type obtained from PPS response to XTV equivalent.
*
*  \param         [in]item_state_str - PPS response string.
*                 [in]catalogItem - Json Catalog item details.
*                 [out]record_status - record status.
*                 [out]content_status - content status.
*
*  \return          void
******************************************************************************/
static void DBO_PPS_MapRecordAndContentStatus(uint8_t                       *item_state_str,
                                              JSON_CATALOG_ITEM_DETAILS     *catalogItem,
                                              XTV_EVENT_RECORD_STATUS       *record_status,
                                              GSA_DVR_CONTENT_STATUS        *content_status)
{
    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    /* Recording states are only handled. */
    if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_BOOKED, catalogItem->state.length))
    {
        *record_status = XTV_EVENT_RECORD_STATUS_RECORD;
        *content_status = GSA_DVR_CONTENT_STATUS_NO_CONTENT;
    }
    else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_RECORDING, catalogItem->state.length))
    {
        *record_status = XTV_EVENT_RECORD_STATUS_RECORDING;
        *content_status = GSA_DVR_CONTENT_STATUS_PARTIAL_CONTENT;
    }
    else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_RECORDED, catalogItem->state.length))
    {
        *record_status = XTV_EVENT_RECORD_STATUS_RECORDED;
        *content_status = GSA_DVR_CONTENT_STATUS_ALL_CONTENT;
    }
    else if (!MEMORY_COMPARE(item_state_str,JSON_CTLGITEM_PPSC_ITEM_STATE_FAILED, catalogItem->state.length))
    {
        *record_status = XTV_EVENT_RECORD_STATUS_FAILED;
        *content_status = GSA_DVR_CONTENT_STATUS_NO_CONTENT;
    }
    else
    {
        *record_status = XTV_EVENT_RECORD_STATUS_UNKNOWN;
        *content_status = GSA_DVR_CONTENT_STATUS_UNDEF;
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}


/******************************************************************************
*  Function Name : BindCatalogItemIsViewed
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Is viewed property based
*                 on the item  last play position for inserting the item into
*                 global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemIsViewed(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    int                    sqlite_status = SQLITE_ERROR;
    BOOLEAN                is_viewed = FALSE;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    DBO_PPS_UNUSED_VARIABLE(json);

    if (JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->viewed.last_position)))
    {
        if (DBO_PPS_INVALID_LAST_PLAY_POSTITION != xint64_t_low(&(catalogItem->viewed.last_position)))
        {
            is_viewed = TRUE;
        }
        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_IS_VIEWED,
                                         is_viewed);

        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("is viewed bind failed, sqlite_status = %d",
                                 sqlite_status));
        }
    }

    DBO_PPS_LOG_FN_EXIT(SYSTEM_STATUS_OK);
    return SYSTEM_STATUS_OK;
}

/******************************************************************************
*  Function Name : BindCatalogItemEventLocator
******************************************************************************/
/*!
*  \brief         This function will bind Catalog item Event locator after
*                 processing service triplet and content event id for inserting
*                 the item into global search database.
*
*  \param         [in]json - PPS response.
*                 [in]catalogItem - Json Catalog item details.
*                 [in]plugin_int_info - Plugin internal info.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS BindCatalogItemEventLocator(
                                           uint8_t                     *json,
                                           JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                           DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS          return_status = SYSTEM_STATUS_NOT_OK;
    int                    sqlite_status = SQLITE_ERROR;
    uint8_t                service_triplet_str[DBO_PPS_MAX_SERVICE_TRIPLET_STR_LENGTH+1] = {0};
    JSON_STRING_OBJECT     *service_obj = &(catalogItem->content.channel_details);
    DVB_EVENT_REF          event_ref;
    sqlite3_int64          event_locator = 0;
    uint32_t               str_len = 0U;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    /* DVB Event reference */
    if ((JSON_PARSER_UTIL_INVALID_INT != xint64_t_low(&(catalogItem->content.event_id))) &&
        (service_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH))
    {
        str_len = DBO_PPS_MAX_SERVICE_TRIPLET_STR_LENGTH+1;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    service_obj,
                                                    service_triplet_str,
                                                    &str_len);

        if (SYSTEM_STATUS_OK == l_status)
        {
            if (JSON_CTLGITEM_MAX_CHANNEL_SCAN_PROPERTIES != sscanf((char *)service_triplet_str, "dvb://%hx.%hx.%hx",
                                                                        &(event_ref.original_network_id),
                                                                        &(event_ref.transport_stream_id),
                                                                        &(event_ref.service_id)))
            {
                DBO_PPS_LOG_ERROR(("Failed to get Content channel details"));
            }
            else
            {
                event_ref.event_id = (USHORT)xint64_t_low(&(catalogItem->content.event_id));
                DBO_PPS_LOG_INFO1(("Event Ref = [%u:%u:%u:%u]",
                                                 event_ref.event_id,
                                                 event_ref.service_id,
                                                 event_ref.transport_stream_id,
                                                 event_ref.original_network_id));

                event_locator = DP_CREATE_EVENT_LOCATOR(event_ref.original_network_id,
                                                        event_ref.transport_stream_id,
                                                        event_ref.service_id,
                                                        event_ref.event_id);

                sqlite_status = sqlite3_bind_int64(plugin_int_info->insert_prep_stmt_handle,
                                                   DP_DB_SEARCH_INSERT_BIND_EVENT_LOCATOR,
                                                   event_locator);

                if (SQLITE_OK == sqlite_status)
                {
                    return_status = SYSTEM_STATUS_OK;
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("event locator bind failed, sqlite_status = %d",
                                         sqlite_status));
                }
            }
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/*******************************************************************************
 *
 *  Function Name : BindCatalogItemProperties
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various Catalog item
 *                  properties. Failure to retrieve one property will break the
 *                  chain, but currently all functions are returing SUCCESS
 *                  status even though they failed to retrieve a property.
 *                  It is the responsibility of the application in deciding the
 *                  behaviour if they encounter any missing propertie(s).
 *
 *  Parameters    : [in]json - PPS response.
 *                  [in]catalogItem - Json Catalog item details.
 *                  [in]plugin_int_info - Plugin internal info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
static SYSTEM_STATUS BindCatalogItemProperties(
                                       uint8_t                     *json,
                                       JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                       DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS                        ret_status = DP_API_STATUS_NOT_OK;
    DBO_PPS_BIND_CATALOG_ITEM_PROP_HDLR  *resp_chain = f_dbo_pps_ctlg_item_bind_hdlr_list;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    while(NULL != *resp_chain)
    {
        ret_status = (*resp_chain++)(json,
                                     catalogItem,
                                     plugin_int_info);
        if (!SYSTEM_STATUS_IS_OK(ret_status))
        {
            break;
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : DBO_PPS_InsertCatalogItemToDB
******************************************************************************/
/*!
*  \brief         This function will insert parsed catalog items to Planner DB
*                 by mapping strings to appropriate enums/locators.
*
*  \param         [in]json - PPS response.
*                 [in]object - Json Catalog item details.
*
*  \return        SYSTEM_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS DBO_PPS_InsertCatalogItemToDB(uint8_t         *json,
                                            void            *object,
                                            void            *user_data)
{
    JSON_CATALOG_ITEM_DETAILS   *catalogItem = (JSON_CATALOG_ITEM_DETAILS *)object;
    int                         sqlite_status = SQLITE_ERROR;
    uint32_t                    row_indx = 0U;
    SYSTEM_STATUS               return_status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS               bind_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = (DBO_SEARCH_PLUGIN_INFO *)user_data;
    DBO_SEARCH_PLUGIN_INTERNAL  *p_dbo_internal = NULL;
    DBO_PPS_SEARCH_INFO         *pps_search_info = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    do
    {
        p_dbo_internal = &(plugin_info->dbo_plugin_internal);
        pps_search_info = &(p_dbo_internal->plugin.pps_search_info);

        (void)DP_SQLITE3_RESET(p_dbo_internal->insert_prep_stmt_handle);
        (void)DP_SQLITE3_CLEAR_BINDINGS(p_dbo_internal->insert_prep_stmt_handle);

        /* Content Type */
        sqlite_status = sqlite3_bind_int(p_dbo_internal->insert_prep_stmt_handle,
                                         DP_DB_SEARCH_INSERT_BIND_CONTENT_TYPE,
                                         (int)DBO_CONTENT_TYPE_PPS_PVR);

        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("sqlite3_bind_int failed for source property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        row_indx = pps_search_info->request_indx + pps_search_info->resp_count;

        DBO_PPS_LOG_INFO1(("row_indx = %lu", row_indx));

        sqlite_status = sqlite3_bind_int(p_dbo_internal->insert_prep_stmt_handle,
                                        DP_DB_SEARCH_INSERT_BIND_ROW_INDX,
                                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPS, ((int)row_indx)));

        if (SQLITE_OK != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("sqlite3_bind_int failed for row index property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        bind_status = BindCatalogItemProperties(json, catalogItem,
                                               p_dbo_internal);

        sqlite_status = sqlite3_step(p_dbo_internal->insert_prep_stmt_handle);
        if (SQLITE_DONE != sqlite_status)
        {
            DBO_PPS_LOG_ERROR(("sqlite3_step failed, sqlite_status = %d",
                                sqlite_status));
            break;
        }

        (pps_search_info->resp_count)++;
        return_status = DP_API_STATUS_OK;
    }while(FALSE);

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DeleteCacheBlockRecords
******************************************************************************/
/*!
*  \brief         This function will delete cache block records from database
*                 and cache block information.
*
*  \param         [in]cache_block - Reference to Cache block.
*                 [in]plugin_int_info - Plugin Internal information.
*
*  \return        None
******************************************************************************/
static void DeleteCacheBlockRecords(
                                DBO_PPS_CACHE_BLOCK         *cache_block,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                )
{
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    session_info = plugin_int_info->session_info;

    /* Deleting the records */
    if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl, 
                        DBO_PLUGIN_TYPE_PPS, 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPS, cache_block->start_indx), 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPS, cache_block->end_indx)))
    {
            DBO_PPS_LOG_ERROR(("DBO_DeletePluginRecords failed"));
    }

    if (SYSTEMSTRING_NULL_HANDLE != cache_block->next_page_url)
    {
        SYSTEMSTRING_Destroy(cache_block->next_page_url);
        cache_block->next_page_url = SYSTEMSTRING_NULL_HANDLE;
    }

    if (SYSTEMSTRING_NULL_HANDLE != cache_block->prev_page_url)
    {
        SYSTEMSTRING_Destroy(cache_block->prev_page_url);
        cache_block->prev_page_url = SYSTEMSTRING_NULL_HANDLE;
    }

    cache_block->attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}

/******************************************************************************
*  Function Name : DBO_PPS_DeleteAllCacheBlockRecords
******************************************************************************/
/*!
*  \brief         This function will delete all cache block records from database
*                 and cache blocks information.
*
*  \param         [in]plugin_int_info - Plugin Internal information.
*
*  \return        None
******************************************************************************/
void DBO_PPS_DeleteAllCacheBlockRecords(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    DBO_PPS_CACHE_BLOCK         *cache_block = NULL;
    uint32_t                    block_indx = 0;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    cache_block = &(plugin_int_info->plugin.pps_search_info.cache_block[0]);

    session_info = plugin_int_info->session_info;

    /* Deleting the records from 0x20000000 to 0x2FFFFFFF */
    if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl, 
                        DBO_PLUGIN_TYPE_PPS, 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPS, 0), 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_PPS, PLUGIN_MAX_RESULTS)))
    {
            DBO_PPS_LOG_ERROR(("DBO_DeletePluginRecords failed"));
    }

    while (block_indx < DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS)
    {
        if (cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
        {
            if(SYSTEMSTRING_NULL_HANDLE != cache_block->prev_page_url)
            {
                SYSTEMSTRING_Destroy(cache_block->prev_page_url);
                cache_block->prev_page_url = SYSTEMSTRING_NULL_HANDLE;
            }

            if(SYSTEMSTRING_NULL_HANDLE != cache_block->next_page_url)
            {
                SYSTEMSTRING_Destroy(cache_block->next_page_url);
                cache_block->next_page_url = SYSTEMSTRING_NULL_HANDLE;
            }
            cache_block->attribute = DBO_PLUGIN_CACHE_ATTRIB_FREE;
        }

        ++block_indx;
        ++cache_block;
    }

    DBO_PPS_LOG_FN_EXIT(0);
    return;
}


/******************************************************************************
*  Function Name : AllocateCacheBlock
******************************************************************************/
/*!
*  \brief         This function will allocate cache block record (unlocked block)
*                 from cache block list.
*
*  \param         [in]pps_search_info - PPS search information.
*                 [in]plugin_int_info - Plugin Internal information.
*
*  \return        DBO_PPS_CACHE_BLOCK * - Cache block reference if successful
*                 NULL                  - NULL on failure
******************************************************************************/
static DBO_PPS_CACHE_BLOCK *AllocateCacheBlock(
                                    DBO_PPS_SEARCH_INFO         *pps_search_info,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    uint32_t               indx = 0U;
    DBO_PPS_CACHE_BLOCK    *cache_block = NULL;
    DBO_PPS_CACHE_BLOCK    *free_cache_block = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    cache_block = pps_search_info->cache_block;

    while (indx < DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS)
    {
        DBO_PPS_LOG_INFO1(("cache_block[%d] - attribute = 0x%X",
                            indx, cache_block->attribute));

        if (!(cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_LOCKED))
        {
            if (cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
            {
                DeleteCacheBlockRecords(cache_block,
                                        plugin_int_info
                                       );
            }
            free_cache_block = cache_block;
            break;
        }
        ++cache_block;
        ++indx;
    }

    DBO_PPS_LOG_FN_EXIT(free_cache_block);
    return free_cache_block;
}

/******************************************************************************
*  Function Name : ExpandResponseCacheBlock
******************************************************************************/
/*!
*  \brief         This function will expand cache block record either in left
*                 or right side based on cache indexes,new start and end indexes.
*
*  \param         [in]start_indx - Updated Start index.
*                 [in]end_indx - Updated End index.
*                 [in]next_page_url - URL of next page to be stored.
*                 [in]prev_page_url - URL of previous page to be stored.
*                 [in]cache_block - Cache block information.
*
*  \return        DP_API_STATUS_OK       - if expansion succeeds
*                 DP_API_STATUS_NOT_OK   - if expansion fails
******************************************************************************/
static SYSTEM_STATUS ExpandResponseCacheBlock(
                                    uint32_t                start_indx,
                                    uint32_t                end_indx,
                                    uint8_t                 *next_page_url,
                                    uint8_t                 *prev_page_url,
                                    DBO_PPS_CACHE_BLOCK     *cache_block
                                   )
{
    uint32_t        indx = 0U;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    while (indx < DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS)
    {
        if (cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
        {
            /* check if we can grow right side */
            if ((start_indx - cache_block->end_indx) == 1)
            {
                if (SYSTEMSTRING_NULL_HANDLE != cache_block->next_page_url)
                {
                    SYSTEMSTRING_Destroy(cache_block->next_page_url);
                    cache_block->next_page_url = SYSTEMSTRING_NULL_HANDLE;
                }

                if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create(next_page_url,
                                                                  strlen((const char *)next_page_url),
                                                                  SYSTEMSTRING_ENCODING_UTF8,
                                                                  SYSTEMLANG_ANY,
                                                                  true,
                                                                  &(cache_block->next_page_url)))
                {
                    DBO_PPS_LOG_ERROR(("Failed to create sys_string for next page uri"));
                }
                else
                {
                    cache_block->end_indx = end_indx;
                    ret_status = DP_API_STATUS_OK;
                    DBO_PPS_LOG_INFO1(("cache_block[%d] - expanded right side, "
                                        "start_indx = %d, end_indx = %d",
                                        indx, cache_block->start_indx, cache_block->end_indx));
                }
                break;
            }
            /* check if we can grow left side */
            else if ((cache_block->start_indx - end_indx) == 1)
            {
                if (SYSTEMSTRING_NULL_HANDLE != cache_block->prev_page_url)
                {
                    SYSTEMSTRING_Destroy(cache_block->prev_page_url);
                    cache_block->prev_page_url = SYSTEMSTRING_NULL_HANDLE;
                }

                if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create(prev_page_url,
                                                                  strlen((const char *)prev_page_url),
                                                                  SYSTEMSTRING_ENCODING_UTF8,
                                                                  SYSTEMLANG_ANY,
                                                                  true,
                                                                  &(cache_block->prev_page_url)))
                {
                    DBO_PPS_LOG_ERROR(("Failed to create sys_string for prev page uri"));
                }
                else

                {
                    cache_block->start_indx = start_indx;
                    ret_status = DP_API_STATUS_OK;
                    DBO_PPS_LOG_INFO1(("cache_block[%d] - expanded left side, "
                                        "start_indx = %d, end_indx = %d",
                                        indx, cache_block->start_indx, cache_block->end_indx));
                }
                break;
            }
            else
            {
                /* we can't grow the cache with holes */
            }
        }

        ++cache_block;
        ++indx;
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : UpdateResponseCacheBlock
******************************************************************************/
/*!
*  \brief         This function will allocate and update response cache block
*                 or expand existing cache block with indices and URLs for next
*                 and previous pages.
*
*  \param         [in]start_indx - Updated Start index.
*                 [in]end_indx - Updated End index.
*                 [in]next_page_url - URL of next page to be stored.
*                 [in]prev_page_url - URL of previous page to be stored.
*                 [in]plugin_int_info - Plugin internal information.
*
*  \return        DP_API_STATUS_OK       - if expansion succeeds
*                 DP_API_STATUS_NOT_OK   - if expansion fails
******************************************************************************/
static SYSTEM_STATUS UpdateResponseCacheBlock(
                                uint32_t                    start_indx,
                                uint32_t                    end_indx,
                                uint8_t                     *next_page_url,
                                uint8_t                     *prev_page_url,
                                DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                               )
{
    SYSTEM_STATUS          ret_status = DP_API_STATUS_NOT_OK;
    DBO_PPS_CACHE_BLOCK    *cache_block = NULL;
    DBO_PPS_SEARCH_INFO    *pps_search_info = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    pps_search_info = &(plugin_int_info->plugin.pps_search_info);

    cache_block = AllocateCacheBlock(pps_search_info,
                                     plugin_int_info);

    if (NULL == cache_block)
    {
        ret_status = ExpandResponseCacheBlock(start_indx,
                                              end_indx,
                                              next_page_url,
                                              prev_page_url,
                                              pps_search_info->cache_block);
    }
    else
    {
        cache_block->next_page_url = SYSTEMSTRING_NULL_HANDLE;
        cache_block->prev_page_url = SYSTEMSTRING_NULL_HANDLE;

        if ((NULL != next_page_url) &&
            (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create(next_page_url,
                                                          strlen((const char *)next_page_url),
                                                          SYSTEMSTRING_ENCODING_UTF8,
                                                          SYSTEMLANG_ANY,
                                                          true,
                                                           &(cache_block->next_page_url))))
        {
            DBO_PPS_LOG_ERROR(("Failed to create sys_string for next page uri"));
        }
        else if ((NULL != prev_page_url) &&
                 (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create(prev_page_url,
                                                          strlen((const char *)prev_page_url),
                                                          SYSTEMSTRING_ENCODING_UTF8,
                                                          SYSTEMLANG_ANY,
                                                          true,
                                                               &(cache_block->prev_page_url))))
        {
            DBO_PPS_LOG_ERROR(("Failed to create sys_string for prev page uri"));
        }
        else
        {
            cache_block->start_indx = start_indx;
            cache_block->end_indx = end_indx;

            cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
            cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED;

            ret_status = DP_API_STATUS_OK;
            DBO_PPS_LOG_INFO1(("Updated free cache-block, start_indx = %d, "
                                "end_indx = %d", start_indx, end_indx));
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : ParseAndPopulateCatalogQueryResults
******************************************************************************/
/*!
*  \brief         This function will parse PPS response header and body and
*                 insert catalog query items into Global search database.
*
*  \param         [in]plugin_info - PPS plugin info.
*                 [in]json_response  - PPS JSON response to be parsed.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS ParseAndPopulateCatalogQueryResults(DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                                         PPSC_API_JSON_RESPONSE      *json_response)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   parse_status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS                   int_status = DP_API_STATUS_NOT_OK;
    uint32_t                        item_count = 0;
    uint32_t                        total = 0;
    uint8_t                         *next_page_uri = NULL;
    uint8_t                         *prev_page_uri = NULL;
    uint32_t                        request_indx = 0U;
#ifdef DP_JSON_PERFORMANCE_DEBUG
    struct timeval  startTime = {0}, endTime = {0};
#endif
    DBO_SEARCH_REQ_SESSION          *session_info = plugin_info->dbo_plugin_internal.session_info;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    parse_status = JSON_GetTotalAndPageURI(json_response->json_body,
                                           json_response->json_length,
                                           &total,
                                           &item_count,
                                           &next_page_uri,
                                           &prev_page_uri);

    if (SYSTEM_STATUS_IS_OK(parse_status))
    {
        /** Update total available results only when search is in-progress.
         * There might be chance that total count gets modified during retrieval.
         * Updating the results during retrieval might distrub all session structures.
         */
        if(DBO_SEARCH_STATUS_IN_PROGRESS == plugin_info->dbo_plugin_internal.search_status)
        {
            if((0U != session_info->filter.gs_filter.max_events) &&
               (total > session_info->filter.gs_filter.max_events)
              )
            {
                total = session_info->filter.gs_filter.max_events;
                DBO_PPS_LOG_INFO1(("Limiting total available results as configured max_results = %u",
                                   session_info->filter.gs_filter.max_events));
            }
            plugin_info->dbo_plugin_internal.total_available_results = total;
        }

        int_status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                                  DBO_CONNMGR_DB_CLIENT_PPSC_PLUGIN,
                                                  DBO_CONNMGR_STMT_TYPE_INSERT_SEARCH_RESULTS,
                                                  &(plugin_info->dbo_plugin_internal.db_context),
                                                  &(plugin_info->dbo_plugin_internal.insert_prep_stmt_handle)
                                                 );
        if(DP_API_STATUS_OK == int_status)
        {
            parse_status = JSON_ParseCatalogItem(json_response->json_body,
                                                 json_response->json_length,
                                                 plugin_info,
                                                 DBO_PPS_InsertCatalogItemToDB,
                                                 &item_count);

            if (SYSTEM_STATUS_IS_OK(parse_status))
            {
                request_indx = plugin_info->dbo_plugin_internal.plugin.pps_search_info.request_indx;
#ifdef DP_JSON_PERFORMANCE_DEBUG
                JSON_BASE_GetTime(&startTime);
#endif
                (void)UpdateResponseCacheBlock(request_indx,
                                               request_indx + item_count-1,
                                               next_page_uri,
                                               prev_page_uri,
                                               &(plugin_info->dbo_plugin_internal));
                return_status = DP_API_STATUS_OK;
#ifdef DP_JSON_PERFORMANCE_DEBUG
                JSON_BASE_GetTime(&endTime);
                DBO_PPS_LOG_INFO1(("Time required in usec for parsing and storing it in temp DB = [%ld]", JSON_BASE_UtilDiffTime(&endTime,&startTime)));
#endif
            }

            DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl,
                                             plugin_info->dbo_plugin_internal.insert_prep_stmt_handle
                                            );
            plugin_info->dbo_plugin_internal.insert_prep_stmt_handle = NULL;
            plugin_info->dbo_plugin_internal.db_context = NULL;
        }
        else
        {
            DBO_PPS_LOG_ERROR(("DBO_CONNMGR_GetWritePrepStmt failed, status = 0x%X",
                               int_status));
        }
    }

    if (NULL != next_page_uri)
    {
        (void)PVRFree(next_page_uri);
        next_page_uri = NULL;
    }

    if (NULL != prev_page_uri)
    {
        (void)PVRFree(prev_page_uri);
        prev_page_uri = NULL;
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : ParseAndPopulateCatalogItem
******************************************************************************/
/*!
*  \brief         This function will parse PPS response header and body and
*                 insert catalog item(Metadata query result) into Global search database.
*
*  \param         [in]plugin_info - PPS plugin info.
*                 [in]json_response  - PPS JSON response to be parsed.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS ParseAndPopulateCatalogItem(DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                                 PPSC_API_JSON_RESPONSE      *json_response)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS                   parse_status = SYSTEM_STATUS_NOT_OK;
    uint32_t                        item_count = 0;
    uint32_t                        request_indx = 0U;
    DBO_SEARCH_REQ_SESSION          *session_info = plugin_info->dbo_plugin_internal.session_info;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if(DP_API_STATUS_OK == DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                              DBO_CONNMGR_DB_CLIENT_PPSC_PLUGIN,
                                              DBO_CONNMGR_STMT_TYPE_INSERT_SEARCH_RESULTS,
                                              &(plugin_info->dbo_plugin_internal.db_context),
                                              &(plugin_info->dbo_plugin_internal.insert_prep_stmt_handle)
                                             ))
    {
        plugin_info->dbo_plugin_internal.total_available_results = 1;

        parse_status = JSON_ParseMDMCatalogItem(json_response->json_body,
                                                json_response->json_length,
                                                plugin_info,
                                                DBO_PPS_InsertCatalogItemToDB,
                                                &item_count);

        DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl,
                                         plugin_info->dbo_plugin_internal.insert_prep_stmt_handle);
        plugin_info->dbo_plugin_internal.insert_prep_stmt_handle = NULL;
        plugin_info->dbo_plugin_internal.db_context = NULL;

        if (SYSTEM_STATUS_IS_OK(parse_status))
        {
            request_indx = plugin_info->dbo_plugin_internal.plugin.pps_search_info.request_indx;

            (void)UpdateResponseCacheBlock(request_indx,
                                           request_indx,
                                           NULL,
                                           NULL,
                                           &(plugin_info->dbo_plugin_internal));
            return_status = DP_API_STATUS_OK;
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : ParseResponseAndInsertResults
******************************************************************************/
/*!
*  \brief         This function will parse PPS response header and body and
*                 insert catalog items into Global search database.
*
*  \param         [in]plugin_info - PPS plugin info.
*                 [in]json_response  - PPS JSON response to be parsed.
*
*  \return        DP_API_STATUS_NOT_OK  - Failed to process
*                 SYSTEM_STATUS_OK      - Processed successfully.
******************************************************************************/
static SYSTEM_STATUS ParseResponseAndInsertResults(DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                                   PPSC_API_JSON_RESPONSE      *json_response)
{
    SYSTEM_STATUS                   return_status = DP_API_STATUS_NOT_OK;
    DBO_PPS_SEARCH_INFO             *pps_search_info = NULL;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if ((NULL != json_response->json_body) &&
        (DBO_PPS_INVALID_JSON_RESP_LENGTH != json_response->json_length))
    {
        pps_search_info = &(plugin_info->dbo_plugin_internal.plugin.pps_search_info);

        if (PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS == pps_search_info->request_type)
        {
            return_status = ParseAndPopulateCatalogQueryResults(plugin_info, json_response);
        }
        else
        {
            return_status = ParseAndPopulateCatalogItem(plugin_info, json_response);
        }
    }

    DBO_PPS_LOG_FN_EXIT(return_status);
    return return_status;
}

/******************************************************************************
*  Function Name : DBO_PPS_ProcessPPSResponse
******************************************************************************/
/*!
*  \brief         This function handler will process PPS response based on
*                 response status and destroy PPS response.
*
*  \param         [in]handler_param - Payload or Parameter of Handler.
*
*  \return        None
******************************************************************************/
static void DBO_PPS_ProcessPPSResponse(void   *handler_param)
{
    DBO_SEARCH_PLUGIN_INFO          *plugin_info = NULL;
    DBO_PPS_REQ_RESPONSE_INFO       *resp_info = handler_param;
    SYSTEM_STATUS                   int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INTERNAL      *plugin_int_info = NULL;
    DBO_PPS_SEARCH_INFO             *pps_search_info = NULL;
    DBO_SEARCH_PLUGIN_ASYNC_EVENT   srch_event_type;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    if (NULL != resp_info)
    {
        DBO_PPS_GetPPSPluginInfo(resp_info->request_handle,
                                 &plugin_info);

        /* Either search should be in progress or retrieval in progress. */
        if (NULL != plugin_info)
        {
            plugin_int_info = &(plugin_info->dbo_plugin_internal);
            pps_search_info = &(plugin_int_info->plugin.pps_search_info);

            if (((DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status) ||
                 (DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_int_info->retrieval_status)) &&
                (pps_search_info->pps_request_handle == resp_info->request_handle) &&
                (pps_search_info->user_tag == resp_info->user_data))
            {
                /* Cancel alarm if it is active. */
                if (SYSTEMALARM_HANDLE_ILLEGAL != plugin_info->dbo_plugin_internal.plugin.pps_search_info.alarm_hdl)
                {
                    (void)SYSTEMALARM_Cancel(plugin_info->dbo_plugin_internal.plugin.pps_search_info.alarm_hdl);
                    plugin_info->dbo_plugin_internal.plugin.pps_search_info.alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
                }

                if (PPSC_API_STATUS_OK == resp_info->status)
                {
                    int_status = ParseResponseAndInsertResults(plugin_info, &(resp_info->info.json_resp));
                }
                else
                {
                    DBO_PPS_LOG_ERROR(("PPSC response failed.Status = 0X%x",resp_info->status));
                }

                if (DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
                {
                    srch_event_type = DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS;
                    if (DP_API_STATUS_OK == int_status)
                    {
                        plugin_info->dbo_plugin_internal.search_status = DBO_SEARCH_STATUS_SUCCESS;
                    }
                    else
                    {
                        plugin_info->dbo_plugin_internal.search_status = DBO_SEARCH_STATUS_FAILED;
                        plugin_info->dbo_plugin_internal.total_available_results = 0U;
                    }
                }
                else  /* Retrieval */
                {
                    srch_event_type = DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS;
                    if (DP_API_STATUS_OK == int_status)
                    {
                        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
                        plugin_int_info->retrieved_count = plugin_int_info->nb_elem;
                    }
                    else
                    {
                        plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
                        plugin_int_info->retrieved_count = 0;
                    }
                }

                DBO_SearchPluginAsyncNotifyCallback(srch_event_type,
                                                    plugin_info);
            }
            else
            {
                DBO_PPS_LOG_ERROR(("srch_status %d retrv_status %d req_hdl 0x%x", plugin_int_info->search_status,
                                                          plugin_int_info->retrieval_status,
                                                          resp_info->request_handle));
            }
        }

        if ((PPSC_API_STATUS_OK == resp_info->status) &&
            (NULL != resp_info->info.json_resp.json_body))
        {
            (void)PPSC_API_DestroyJSONResponse(resp_info->info.json_resp.json_body);
            resp_info->info.json_resp.json_body = NULL;
        }
    }

    DBO_PPS_LOG_FN_EXIT(0U);
    return;
}

/******************************************************************************
*  Function Name : DBO_PPS_GetPaginationParamsforRequestIndices
******************************************************************************/
/*!
*  \brief         This function will get pagination parameters like URL and
*                 expected result index based on request indices, cache blocks
*                 indices and window size.
*
*  \param         [in]req_start_indx - Request Start index.
*                 [in]req_end_indx - Request End index.
*                 [in]plugin_int_info - Plugin internal information.
*                 [in]pagination_params - Parameters for pagination.
*
*  \return        DP_API_STATUS_OK       - if able to get the params
*                 DP_API_STATUS_NOT_OK   - if failed to get the params
******************************************************************************/
SYSTEM_STATUS DBO_PPS_GetPaginationParamsforRequestIndices(
                                    uint32_t                    req_start_indx,
                                    uint32_t                    req_end_indx,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_PPS_PAGINATION_PARAMS   *pagination_params
                                    )
{
    DBO_PPS_PAGINATION_PARAMS   paging_params[DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS];
    DBO_PPS_SEARCH_INFO         *pps_search_info = NULL;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    DBO_PPS_CACHE_BLOCK         *cache_block = NULL;
    uint32_t                    indx = 0U;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    uint32_t                    num_req_elems = 0;
    uint32_t                    num_matched_results = 0;
    uint32_t                    pps_req_count = 0;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    pps_search_info = &(plugin_int_info->plugin.pps_search_info);
    session_info = plugin_int_info->session_info;
    cache_block = pps_search_info->cache_block;

    DBO_PPS_LOG_INFO1(("req_start_indx = %lu req_end_indx = %lu", req_start_indx, req_end_indx));

    num_req_elems = (req_end_indx - req_start_indx) + 1;

    pps_req_count = DBO_PPS_GetInitialRequestCount(&(session_info->filter.gs_filter));

    if (pps_req_count >= num_req_elems)
    {
        pagination_params->page_url = SYSTEMSTRING_NULL_HANDLE;
        pagination_params->expected_result_indx = 0;
        pagination_params->count = 0;

        while (indx < DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS)
        {
            paging_params[indx].page_url = SYSTEMSTRING_NULL_HANDLE;
            paging_params[indx].expected_result_indx = 0;
            paging_params[indx].count = 0;
            indx++;
        }

        for (indx = 0;indx<DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS;indx++,cache_block++)
        {
            DBO_PPS_LOG_INFO1(("cache_block[%d] - attribute = 0x%X, start_indx = %d"
                                ", end_indx = %d", indx, cache_block->attribute,
                                cache_block->start_indx, cache_block->end_indx));

            if (cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
            {
                if ((req_start_indx >= cache_block->start_indx) &&
                    (req_end_indx <= cache_block->end_indx))
                {
                    DBO_PPS_LOG_INFO2(("Cache will suffice the request"));
                    num_matched_results = num_req_elems;
                }
                else if ((req_start_indx < cache_block->start_indx) &&
                         ((req_end_indx == (cache_block->start_indx-1)) ||
                          (req_end_indx >= cache_block->start_indx)))
                {
                    paging_params[indx].page_url = cache_block->prev_page_url;

                    if (req_end_indx >= cache_block->start_indx)
                    {
                        cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
                        num_matched_results += (req_end_indx - cache_block->start_indx + 1);
                    }

                    if (pps_req_count <= cache_block->start_indx)
                    {
                        paging_params[indx].expected_result_indx = cache_block->start_indx - pps_req_count;
                    }
                }
                else if ((req_start_indx >= cache_block->start_indx) &&
                         ((req_start_indx == (cache_block->end_indx+1)) ||
                          (req_start_indx <= cache_block->end_indx)))
                {
                    if (req_start_indx <= cache_block->end_indx)
                    {
                        cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
                        num_matched_results += (cache_block->end_indx - req_start_indx + 1);
                    }
                    paging_params[indx].page_url = cache_block->next_page_url;
                    paging_params[indx].expected_result_indx = (cache_block->end_indx + 1);
                }

                if (num_matched_results == num_req_elems)
                {
                    ret_status = DP_API_STATUS_OK;
                    break;
                }
            }
        }

        if (num_matched_results != num_req_elems)
        {
            for (indx = 0;indx<DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS;indx++)
            {
                if (paging_params[indx].page_url != SYSTEMSTRING_NULL_HANDLE)
                {
                    pagination_params->page_url = paging_params[indx].page_url;
                    pagination_params->expected_result_indx = paging_params[indx].expected_result_indx;
                    ret_status = DP_API_STATUS_OK;
                    break;
                }
            }

            /* If none of the cache blocks matches */
            if (indx >= DBO_PPS_MAX_NUM_OF_CACHE_BLOCKS)
            {
                pagination_params->expected_result_indx = req_start_indx;
                pagination_params->count = pps_req_count;

                /* Delete unmatched cache blocks as some cache results may
                   overlap with requested elements. */
                DBO_PPS_DeleteAllCacheBlockRecords(plugin_int_info);
                ret_status = DP_API_STATUS_OK;
            }
        }
    }
    else
    {
        DBO_PPS_LOG_ERROR(("PPS req count[%d] less than required count [%d]", pps_req_count, num_req_elems));
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
*  Function Name : DBO_PPS_MakeOnDemandPaginationQuery
******************************************************************************/
/*!
*  \brief         This function will initiate on demand query based on URL
*                 pagination parameter and set alarm.
*
*  \param         [in]plugin_info       - Plugin information
*                 [in]pps_search_info   - PPS Search related information.
*                 [in]pagination_params - Parameters for pagination.
*
*  \return        DP_API_STATUS_OK       - if request is initiated successfully
*                 DP_API_STATUS_NOT_OK   - if failed to initiate request
******************************************************************************/
SYSTEM_STATUS DBO_PPS_MakeOnDemandPaginationQuery(
                                    DBO_SEARCH_PLUGIN_INFO     *plugin_info,
                                    DBO_PPS_SEARCH_INFO        *pps_search_info,
                                    DBO_PPS_PAGINATION_PARAMS  *pagination_params
                                    )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    PPSC_API_STATUS             ppsc_status = PPSC_API_STATUS_NOT_OK;

    DBO_PPS_DECLARE_FUNCTION(__FUNCTION__);
    DBO_PPS_LOG_FN_ENTRY();

    ret_status = DBO_PPS_SetPagedFilterParameters(pps_search_info->pps_request_handle,
                                                  pagination_params);

    if (DP_API_STATUS_OK == ret_status)
    {
        pps_search_info->user_tag = (PPSC_TAG)(++f_dbo_pps_user_tag);

        ppsc_status = PPSC_API_PerformRequest(pps_search_info->pps_request_handle,
                                              pps_search_info->user_tag,
                                              DBO_PPS_ReqResponseCb);
        if (PPSC_API_STATUS_OK == ppsc_status)
        {
            SetSearchReqAlarm(plugin_info);
        }
        else
        {
            DBO_PPS_LOG_ERROR(("PPSC_API_PerformRequest failed with 0x%08X", ppsc_status));
            ret_status = DP_API_STATUS_NOT_OK;
        }
    }

    DBO_PPS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

