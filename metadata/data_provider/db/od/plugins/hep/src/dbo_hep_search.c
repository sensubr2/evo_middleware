/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_hep_search_handler.c
 *  \brief Interfaces exposed from hep-Plugin to On-Demand Manager module.
 *
 *  This is the interface to OD-Manager to initialize and use the functionality
 *  exposed from HEP-Plugin.
 *  \author Amit Katyal
 *
 */
/**
* include files
*/
#include "type.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "sqlite3.h"
#include "dp_api.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
/* data provider include */
#include "dp_db_search.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_search.h"
/* HEPC include */
#include "cmdc_hep_api.h"
#include "cmdc_hep_api_common.h"
#include "cmdc_hep_device_config.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_property.h"
#include "cmdc_hep_response_property.h"
/* plugin include */
#include "dbo_hep_log.h"
#include "dbo_hep_search_handler.h"
#include "dbo_db_conn_pool.h"


/* defines */
#ifndef GSA_PURCHASE_HISTORY_PAGE_SIZE
#define GSA_PURCHASE_HISTORY_PAGE_SIZE             (30)
#endif /* GSA_PURCHASE_HISTORY_PAGE_SIZE */
#define PURCHASE_HISTORY_DATA_UNAVAILABLE_ERROR_ID (5)
#define MAX_ASSET_TITLE_LEN                        (500)
#define DBO_HEP_QUERY_SIZE                         (1024)
#define INVALID_ERROR_ID                           (0xFFFFFFFF)
/* Delete Db Queries */
#define DBO_HEP_DELETE_ALL_RECORDS(query_string, table_name) \
                         sprintf(query_string, "DELETE FROM %s;", table_name)
#define IS_FILTER_SET(high_mask, low_mask, filter)   (\
                        ((FILTER_MASK(high_mask, low_mask) & filter) == filter) \
                        )

/* extern */
extern DBO_HEP_PLUGIN_INFO f_hep_plugin_info;
/* hep context handle */
extern SYSTEMITC_API_QUEUE g_dbo_hep_queue_handle;
/* typedef */
typedef struct _dp_purchase_history_record
{
    /* Purchase history record */
    uint32_t purchase_date;
    uint32_t expiry_date;
    uint8_t  asset_title [EPGE_NV_MAX_EVENT_NAME_SIZE+1];
    uint8_t  price[EPGE_MAX_PRICE_STRING_LENGTH+1];
} DP_PURCAHSE_HISTORY_RECORD;

typedef struct dbo_hep_search_req_timeout_
{
    /* search timeout payload */
    DBO_SEARCH_PLUGIN_INFO     *plugin_info;
    SYSTEMALARM_ALARM_HANDLE    alarm_hndl;
} DBO_HEP_SEARCH_REQ_TIMEOUT;

/*This structure contains info corresponding to HEP response*/
typedef struct dbo_hep_req_response_info_
{
    SYSTEM_STATUS                   status;
    CMDC_HEP_API_RequestHandle_t    request_handle;
    CMDC_HEP_API_RetrievalType_t    response_type;
    CMDC_HEP_API_UserTag_t          user_tag;
    CMDC_HEP_API_ObjectHandle_t     response_handle;
    CMDC_HEP_API_ErrorResponse_t    error_response;
} DBO_HEP_REQ_RESPONSE_INFO;

/* static functions */
static SYSTEM_STATUS UpdateDeviceInfo(DBO_SEARCH_REQ_SESSION *session_info);
static void DBO_HEP_ProcessHEPResponse(void *payload);
static SYSTEM_STATUS ParseHepResponseAndUpdateDB(DBO_HEP_REQ_RESPONSE_INFO *hep_response, uint32_t num_of_records,
                                                 DBO_SEARCH_PLUGIN_INFO *plugin_info);
static BOOLEAN IsFreeCacheBlockAvailalbe(DBO_HEP_SEARCH_INFO *hep_search_info);
static SYSTEM_STATUS FreeCacheBlock(DBO_HEP_SEARCH_INFO *hep_search_info,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static SYSTEM_STATUS GetAssetTitle(SYSTEMSTRING_Handle billing_record, uint32_t buffer_length, uint8_t *asset_name);
static SYSTEM_STATUS UpdatePurchaseHistoryFilterAndSortParams(DBO_SEARCH_REQ_SESSION *session_info, DBO_HEP_SEARCH_INFO *hep_search_info);
static void DeleteCacheBlockRecords(DBO_HEP_CACHE_BLOCK *cache_block, DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);
static void DBO_HEP_ProcessSearchTimeout(void *payload);
static void DBO_HEP_AlarmCallback(SYSTEMALARM_ALARM_HANDLE alarm_hndl,
                                  uint32_t user_data_handle);
static SYSTEM_STATUS UpdateResponseCacheBlock(DBO_SEARCH_PLUGIN_INFO *plugin_info);
static DBO_HEP_CACHE_BLOCK *AllocateCacheBlock(DBO_HEP_SEARCH_INFO  *hep_search_info, DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

/* static functions implementation */
/*******************************************************************************
 *
 *  Function Name : DBO_HEP_ProcessSearchTimeout
 *  Description   : This function will be invoked on search timer timeout and will
 *                  notify the client about the search failure.
 *
 *  Parameters    : payload  - search timeout payload
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
static void DBO_HEP_ProcessSearchTimeout(void *payload)
{
    DBO_HEP_SEARCH_REQ_TIMEOUT *timeout_payload = payload;
    DBO_SEARCH_PLUGIN_INFO     *plugin_info     = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL *plugin_int_info = NULL;
    DBO_HEP_SEARCH_INFO        *hep_search_info = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (NULL != timeout_payload)
    {
        plugin_info     = timeout_payload->plugin_info;
        plugin_int_info = &(plugin_info->dbo_plugin_internal);
        hep_search_info = &(plugin_int_info->plugin.hep_search_info);

        if (hep_search_info->alarm_hdl == timeout_payload->alarm_hndl)
        {
            hep_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
            if (DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status)
            {
                DBO_HEP_LOG_INFO1(("DBO_SEARCH_STATUS_TIMEDOUT"));
                plugin_int_info->search_status = DBO_SEARCH_STATUS_TIMEDOUT;
                DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                                    plugin_info);
            }
            else if (DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS == plugin_int_info->retrieval_status)
            {
                DBO_HEP_LOG_INFO1(("DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT"));
                plugin_int_info->retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_TIMEDOUT;
                DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS,
                                                    plugin_info);
            }
        }
        else
        {
            DBO_HEP_LOG_INFO1(("ALARAM HANDLE MISTATCH"));
        }
    }
    DBO_HEP_LOG_FN_EXIT(0);
    return;
}
/*******************************************************************************
 *
 *  Function Name : DBO_HEP_AlarmCallback
 *  Description   : This function will be invoked on search timer timeout and will
 *                  post an event to the process the timeout payload.
 *
 *  Parameters    : alarm_hndl       - alarm handle
 *                  user_data_handle - user data handle
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
static void DBO_HEP_AlarmCallback(SYSTEMALARM_ALARM_HANDLE alarm_hndl,
                                  uint32_t user_data_handle);

                                  static void DBO_HEP_AlarmCallback(SYSTEMALARM_ALARM_HANDLE alarm_hndl,
                                         uint32_t user_data_handle)
{
    DBO_HEP_SEARCH_REQ_TIMEOUT   timeout_payload;
    SYSTEM_STATUS                post_status = SYSTEMITC_NOT_OK;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    plugin_info = (DBO_SEARCH_PLUGIN_INFO *)user_data_handle;
    if (NULL != plugin_info)
    {
        timeout_payload.plugin_info = plugin_info;
        timeout_payload.alarm_hndl  = alarm_hndl;

        post_status = SYSTEMITC_API_PostEvent(&g_dbo_hep_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_HEP_ProcessSearchTimeout,
#else
                                             (uint32_t)DBO_HEP_ProcessSearchTimeout,
#endif
                                             &timeout_payload,
                                             sizeof(DBO_HEP_SEARCH_REQ_TIMEOUT));
        if (SYSTEMITC_OK == post_status)
        {

            DBO_HEP_LOG_INFO1(("Search request timeout event posted, "
                                "plugin_info = 0x%X, session_info = 0x%X",
                                plugin_info,
                                plugin_info->dbo_plugin_internal.session_info));
        }
        else
        {
            DBO_HEP_LOG_FATAL(("Search request timeout event posting failed, "
                                "post_status = 0x%X, plugin_info = 0x%X, session_info = 0x%X",
                                 post_status, plugin_info,
                                 plugin_info->dbo_plugin_internal.session_info));
        }
    }
    DBO_HEP_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : GetAssetTitle
 *  Description   : This function will parse the billing record system string returned
 *                  by CMDC hep client to extract the asset title information.
 *
 *
 *  Parameters    : billing_record   - billing record system string handle
 *                  buffer_length    - o/p buffer length
 *                  asset_name       - o/p buffer
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If success
 ******************************************************************************/
static SYSTEM_STATUS GetAssetTitle(SYSTEMSTRING_Handle billing_record, uint32_t buffer_length, uint8_t *asset_name)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;
    uint8_t enc_string[MAX_ASSET_TITLE_LEN] = {0};
    const uint8_t  *start = NULL;
    const uint8_t  *end   = NULL;
    uint32_t asset_name_len = 0;
    uint32_t actual_str_len = 0;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (billing_record != SYSTEMSTRING_NULL_HANDLE)
    {
        ret_status = DPUTIL_SystemStringGetBytes(billing_record, &enc_string[0], sizeof(enc_string), &actual_str_len);
    }

    if(ret_status == DP_API_STATUS_OK)
    {
        /* Parsing the assetTitle  from Billing Record*/
        if((start = strstr((const char*)enc_string, "<assetTitle>")) != NULL)
        {
            start += strlen("<assetTitle>");
            if((end = strstr((const char*)start, "</assetTitle>")) != NULL)
            {
                asset_name_len = end - start;
                if (buffer_length > asset_name_len )
                {
                    strncpy((const char*)asset_name, start, asset_name_len);
                    asset_name[asset_name_len] = '\0';
                    DBO_HEP_LOG_INFO1(("asset_name [%s]", asset_name));
                }
            }
        }
        else
        {
            DBO_HEP_LOG_ERROR(("Unable to Parse the Billing Record"));
        }

    }
    DBO_HEP_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : UpdateDeviceInfo
 *  Description   : This function will update the device info with CMDC HEP client
 *                  HEP client will forward the same as part of request parameters
 *
 *
 *
 *  Parameters    : session_info   - search session info.
 *
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If success
 ******************************************************************************/
static SYSTEM_STATUS UpdateDeviceInfo(DBO_SEARCH_REQ_SESSION *session_info)
{
    SYSTEM_STATUS system_status = DP_API_STATUS_OK;
    SYSTEM_STATUS sys_string_status;
    SYSTEMSTRING_Handle device_id_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639 lang = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
    CMDC_HEP_API_DeviceInfo_t device_config_params;
    USHORT str_length   = 0;
    uint32_t num_params = 1;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (strlen((char*)session_info->filter.gs_filter.history_filter.device_id) > 0)
    {
        str_length = strlen((char *)session_info->filter.gs_filter.history_filter.device_id);
        sys_string_status = SYSTEMSTRING_CreateLong(session_info->filter.gs_filter.history_filter.device_id,
                                                    str_length, SYSTEMSTRING_ENCODING_UTF8,
                                                    lang, TRUE, &device_id_handle);
        DBO_HEP_LOG_INFO1(("device_id[%s]", session_info->filter.gs_filter.history_filter.device_id));
        if (sys_string_status == SYSTEMSTRING_STATUS_OK)
        {
            device_config_params.num_of_device_values = 1;
            device_config_params.device_property_id   = CMDC_HEP_API_DEVICE_PROPERTY_S_DEVICE_ID;
            device_config_params.device_property_value.str_handles = &device_id_handle;
            if((CMDC_HEP_API_STATUS_OK != CMDC_HEP_API_SetDeviceInfo(num_params, &device_config_params)))
            {
                system_status = DP_API_STATUS_NOT_OK;
            }
            (void)SYSTEMSTRING_Destroy(device_id_handle);
        }
        else
        {
            system_status = DP_API_STATUS_NOT_OK;
        }
    }
    DBO_HEP_LOG_FN_EXIT(system_status);
    return (system_status);
}

/*******************************************************************************
 *
 *  Function Name : DeleteCacheBlockRecords
 *  Description   : This function will delete all the purchase history records
 *                  from the database.
 *
 *  Parameters    : cache_block     - cache block to be freed
 *                  plugin_int_info - plugin info.
 *
 *  Changes       :
 *  Returns       : STATUS - NONE
 *
 ******************************************************************************/
static void DeleteCacheBlockRecords(DBO_HEP_CACHE_BLOCK *cache_block, DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    session_info = plugin_int_info->session_info;

    /* Deleting the records */
    if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl, 
                        DBO_PLUGIN_TYPE_HEP, 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_HEP, cache_block->start_indx), 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_HEP, cache_block->end_indx)))
    {
            DBO_HEP_LOG_ERROR(("DBO_DeletePluginRecords failed"));
    }

    cache_block->start_indx    = 0;
    cache_block->end_indx      = 0;
    cache_block->prev_page_num = 0;
    cache_block->next_page_num = 0;
    cache_block->attribute  = DBO_PLUGIN_CACHE_ATTRIB_FREE;

    DBO_HEP_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : FreeCacheBlock
 *  Description   : This function will delete the specified cache block records
 *                  from the database.
 *
 *  Parameters    : hep_search_info - hep plugin search session info
 *                  plugin_int_info - plugin info.
 *
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If success
 *
 ******************************************************************************/
static SYSTEM_STATUS FreeCacheBlock(DBO_HEP_SEARCH_INFO *hep_search_info, DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    uint32_t  indx = 0U;
    DBO_HEP_CACHE_BLOCK   *cache_block = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    cache_block = hep_search_info->cache_block;
    while (indx < DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS)
    {
         DBO_HEP_LOG_INFO1(("cache_block[%d] - attribute = 0x%X", indx, cache_block->attribute));

         if (!(cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_LOCKED))
         {
             if (cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
             {
                DeleteCacheBlockRecords(cache_block, plugin_int_info);
                DBO_HEP_LOG_INFO1(("cache_block after delete [0x%x]", cache_block->attribute));
                status = DP_API_STATUS_OK;
                break;
             }
         }
         ++cache_block;
         ++indx;
    }
    DBO_HEP_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : IsFreeCacheBlockAvailalbe
 *  Description   : This function will check whether free cache block is available
 *                  to store the search response.
 *
 *  Parameters    : hep_search_info - hep plugin search session info
 *
 *  Changes       :
 *  Returns       : BOOLEAN - TRUE  - If cache block available
 *                            FALSE - Otherwise
 *
 ******************************************************************************/
static BOOLEAN IsFreeCacheBlockAvailalbe(DBO_HEP_SEARCH_INFO *hep_search_info)
{
    uint32_t               indx = 0U;
    BOOLEAN                is_free_block_available = FALSE;
    DBO_HEP_CACHE_BLOCK   *cache_block = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    cache_block = hep_search_info->cache_block;
    while (indx < DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS)
    {
         DBO_HEP_LOG_INFO1(("cache_block[%d] - attribute = 0x%X",
                            indx, cache_block->attribute));
         DBO_HEP_LOG_INFO1(("cache_block[%d] - attribute = 0x%X", indx, cache_block->attribute));

         if (cache_block->attribute == DBO_PLUGIN_CACHE_ATTRIB_FREE)
         {
             is_free_block_available = TRUE;
             break;
         }
         ++cache_block;
         ++indx;
    }
    DBO_HEP_LOG_FN_EXIT(is_free_block_available);
    return (is_free_block_available);
}


/*******************************************************************************
 *
 *  Function Name : AllocateCacheBlock
 *  Description   : This function will alloacte the free cache block for storing
 *                  the search response.
 *
 *  Parameters    : hep_search_info - hep plugin search session info
 *                  plugin_int_info - plugin internal info
 *  Changes       :
 *  Returns       : DBO_HEP_CACHE_BLOCK  Cache Block  - Returns the allocated cache
 *                                       block.
 *                                       NULL - Otherwise
 *
 ******************************************************************************/
static DBO_HEP_CACHE_BLOCK *AllocateCacheBlock(
                                    DBO_HEP_SEARCH_INFO         *hep_search_info,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info
                                    )
{
    uint32_t                indx = 0U;
    DBO_HEP_CACHE_BLOCK    *cache_block = NULL;
    DBO_HEP_CACHE_BLOCK    *free_cache_block = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    cache_block = hep_search_info->cache_block;

    while (indx < DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS)
    {
        DBO_HEP_LOG_INFO1(("cache_block[%d] - attribute = 0x%X",
                            indx, cache_block->attribute));

        DBO_HEP_LOG_INFO1(("cache_block[%d] - attribute = 0x%X", indx, cache_block->attribute));
        if (cache_block->attribute == DBO_PLUGIN_CACHE_ATTRIB_FREE)
        {
            free_cache_block = cache_block;
            break;
        }
        ++cache_block;
        ++indx;
    }
    DBO_HEP_LOG_FN_EXIT(free_cache_block);
    return free_cache_block;
}

/*******************************************************************************
 *
 *  Function Name : UpdateResponseCacheBlock
 *  Description   : This function will populate the allocated cache block
 *                  with record start, end index and previous and next page number.
 *
 *  Parameters    : plugin_info     - search session plugin info
 *
 *  Changes       :
 *  Returns       : SYSTEM_STATUS  DP_API_STATUS_NOT_OK  - If failed
 *                                 DP_API_STATUS_OK      - Otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateResponseCacheBlock(DBO_SEARCH_PLUGIN_INFO *plugin_info)
{
    SYSTEM_STATUS           ret_status      = DP_API_STATUS_NOT_OK;
    DBO_HEP_CACHE_BLOCK    *cache_block     = NULL;
    DBO_HEP_SEARCH_INFO    *hep_search_info = NULL;
    DBO_SEARCH_REQ_SESSION *session_info    = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    hep_search_info = &plugin_info->dbo_plugin_internal.plugin.hep_search_info;
    session_info    = (DBO_SEARCH_REQ_SESSION*)plugin_info->dbo_plugin_internal.session_info;

    DBO_HEP_LOG_INFO1(("cache_block 0 status [%d:%d]", hep_search_info->cache_block[0].start_indx, hep_search_info->cache_block[0].end_indx));
    DBO_HEP_LOG_INFO1(("cache_block 1 status [%d:%d]", hep_search_info->cache_block[1].start_indx, hep_search_info->cache_block[1].end_indx));

    cache_block = AllocateCacheBlock(hep_search_info,
                                     &plugin_info->dbo_plugin_internal);
    if (NULL != cache_block)
    {
        DBO_HEP_LOG_INFO1(("valid cache block available"));
        cache_block->start_indx = plugin_info->dbo_plugin_internal.plugin.hep_search_info.request_indx;
        cache_block->end_indx   = (cache_block->start_indx + plugin_info->dbo_plugin_internal.plugin.hep_search_info.resp_count);
        cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED;

        if (0U == cache_block->start_indx)
        {
            cache_block->prev_page_num = 0;
            cache_block->next_page_num = ((cache_block->end_indx/DBO_HEP_GetPageSize(session_info)) + 1);
        }
        else
        {
            cache_block->prev_page_num = ((cache_block->end_indx/DBO_HEP_GetPageSize(session_info)) - 1);
            cache_block->next_page_num = ((cache_block->end_indx/DBO_HEP_GetPageSize(session_info)) + 1);
        }
        DBO_HEP_LOG_INFO1(("cache block start_idx [%d] end_idx[%d]", cache_block->start_indx, cache_block->end_indx));
        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        DBO_HEP_LOG_ERROR(("free cache block not available"));
    }
    DBO_HEP_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *
 *  Function Name : UpdateSearchDatabase
 *  Description   : This function will update the records into the search database
 *
 *
 *  Parameters    : plugin_info      - search session plugin info
 *                  purchase_history - purchase history details.
 *  Changes       :
 *  Returns       : SYSTEM_STATUS  DP_API_STATUS_NOT_OK  - If failed
 *                                 DP_API_STATUS_OK      - Otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS UpdateSearchDatabase(DBO_SEARCH_PLUGIN_INFO *plugin_info,
                                          sqlite3_stmt              *insert_prep_stmt_hndl,
                                          DP_PURCAHSE_HISTORY_RECORD *purchase_history)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    uint32_t  row_indx = 0U;
    int       sqlite_status;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    do
    {
        (void)sqlite3_reset(insert_prep_stmt_hndl);
        (void)sqlite3_clear_bindings(insert_prep_stmt_hndl);

        DBO_HEP_LOG_INFO1(("request_idx[%d]", plugin_info->dbo_plugin_internal.plugin.hep_search_info.request_indx));
        row_indx = plugin_info->dbo_plugin_internal.plugin.hep_search_info.request_indx +
                   plugin_info->dbo_plugin_internal.plugin.hep_search_info.resp_count;

        DBO_HEP_LOG_INFO1(("row_indx[%d]", row_indx));
        /* Content Type */
        sqlite_status = sqlite3_bind_int(insert_prep_stmt_hndl,
                                         DP_DB_SEARCH_INSERT_BIND_CONTENT_TYPE,
                                         (int)DBO_CONTENT_TYPE_HEP_PURCHASE_HISTORY);

        /* Row Index */
        sqlite_status = sqlite3_bind_int(insert_prep_stmt_hndl,
                                        DP_DB_SEARCH_INSERT_BIND_ROW_INDX,
                                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_HEP, ((int)row_indx)));

        /* Purchase date */
        sqlite_status |= sqlite3_bind_int(insert_prep_stmt_hndl,
                                          DP_DB_SEARCH_INSERT_BIND_PURCHASE_DATE,
                                          (int)purchase_history->purchase_date);

        /* Expiry date */
        sqlite_status |= sqlite3_bind_int(insert_prep_stmt_hndl,
                                          DP_DB_SEARCH_INSERT_BIND_EXPIRATION_DATE_TIME,
                                          (int)purchase_history->expiry_date);

        /* Content Name */
        sqlite_status |= sqlite3_bind_text(insert_prep_stmt_hndl,
                                           DP_DB_SEARCH_INSERT_BIND_TITLE,
                                           (char *)&purchase_history->asset_title[0],
                                           strlen((char*)(&purchase_history->asset_title[0])),
                                           SQLITE_TRANSIENT);

        /* Price */
        sqlite_status |= sqlite3_bind_text(insert_prep_stmt_hndl,
                                           DP_DB_SEARCH_INSERT_BIND_PRICE,
                                           (char *)&purchase_history->price[0],
                                           strlen((char*)(&purchase_history->price[0])),
                                           SQLITE_TRANSIENT);

        if (SQLITE_OK != sqlite_status)
        {
            DBO_HEP_LOG_ERROR(("sqlite3_bind:sqlite_status[0x%X]", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_step(insert_prep_stmt_hndl);
        if (SQLITE_DONE != sqlite_status)
        {
            DBO_HEP_LOG_ERROR(("sqlite3_step:sqlite_status[0x%X]", sqlite_status));
            break;
        }
        status = DP_API_STATUS_OK;

    }while(FALSE);

    DBO_HEP_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : ParseHepResponseAndUpdateDB
 *  Description   : This function will parse the Hep response and will update the
 *                  database
 *
 *
 *  Parameters    : hep_response     - hep response
 *                  num_of_records   - number of records
 *                  plugin_info      - search session plugin info.
 *  Changes       :
 *  Returns       : SYSTEM_STATUS  DP_API_STATUS_NOT_OK  - If failed
 *                                 DP_API_STATUS_OK      - Otherwise
 *
 ******************************************************************************/
static SYSTEM_STATUS ParseHepResponseAndUpdateDB(DBO_HEP_REQ_RESPONSE_INFO *hep_response, uint32_t num_of_records,
                                                 DBO_SEARCH_PLUGIN_INFO *plugin_info)
{
    uint16_t loop_idx = 0;
    uint32_t actual_str_len = 0;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS hepc_api_status = CMDC_HEP_API_STATUS_OK;
    CMDC_HEP_API_ObjectHandle_t sub_object_handle    = CMDC_HEP_API_INVALID_HANDLE;
    CMDC_HEP_API_ObjectHandle_t handle_meta_data_obj = CMDC_HEP_API_INVALID_HANDLE;
    uint32_t num_requested_elems = 1;
    SYSTEMSTRING_Handle price_sys_handle         =   SYSTEMSTRING_NULL_HANDLE ;
    SYSTEMSTRING_Handle billingrecord_sys_handle =   SYSTEMSTRING_NULL_HANDLE ;
    SYSTEMSTRING_Handle productname_sys_handle   =   SYSTEMSTRING_NULL_HANDLE ;
    DP_PURCAHSE_HISTORY_RECORD purchase_history;
    sqlite3 *db_context = NULL;
    sqlite3_stmt *insert_prep_stmt_hndl = NULL;
    DBO_SEARCH_REQ_SESSION          *session_info = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    DBO_HEP_LOG_INFO1(("num_of_records[%d]", num_of_records));

    do
    {
        session_info = plugin_info->dbo_plugin_internal.session_info;

        if (!IsFreeCacheBlockAvailalbe(&plugin_info->dbo_plugin_internal.plugin.hep_search_info))
        {
            if (DP_API_STATUS_NOT_OK == FreeCacheBlock(&plugin_info->dbo_plugin_internal.plugin.hep_search_info,
                                                       &plugin_info->dbo_plugin_internal))
            {
                DBO_HEP_LOG_ERROR(("Could not free the cache block"));
                break;
            }
        }

        status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                              DBO_CONNMGR_DB_CLIENT_HEPC_PLUGIN,
                                              DBO_CONNMGR_STMT_TYPE_INSERT_SEARCH_RESULTS,
                                              &db_context,
                                              &insert_prep_stmt_hndl
                                             );
        if(DP_API_STATUS_OK != status)
        {
            hepc_api_status = CMDC_HEP_API_STATUS_FAILED;
            DBO_HEP_LOG_ERROR(("DBO_CONNMGR_GetWritePrepStmt failed, status = 0x%X",
                                status));
        }

        for (;((loop_idx < num_of_records) && (hepc_api_status == CMDC_HEP_API_STATUS_OK)); loop_idx++)
        {
            memset(&purchase_history, 0x00, sizeof(DP_PURCAHSE_HISTORY_RECORD));
            num_requested_elems = 1;
            hepc_api_status = CMDC_HEP_API_Get_PropertyObject(hep_response->response_handle,
                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_OBJECT_PURCHASE_RECORD,
                                        loop_idx,
                                        &num_requested_elems,
                                        &sub_object_handle);
           if ((hepc_api_status == CMDC_HEP_API_STATUS_OK) && (num_requested_elems > 0))
           {
               hepc_api_status |= CMDC_HEP_API_Create_PropertyTime(sub_object_handle,
                                                       CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_SYSTIME_PURCHASE_DATE,
                                                       0,
                                                       &num_requested_elems,
                                                       ((SYSTEMTIME_TIMEDATE*)&purchase_history.purchase_date));
               DBO_HEP_LOG_INFO1(("purchase date[%u]", purchase_history.purchase_date));
               num_requested_elems = 1;
               actual_str_len = 0;
               hepc_api_status |= CMDC_HEP_API_Create_PropertyString(sub_object_handle,
                                                                    CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_PRICE,
                                                                    0,
                                                                    &num_requested_elems,
                                                                   (&price_sys_handle));

              (void)DPUTIL_SystemStringGetBytes(price_sys_handle, &purchase_history.price[0], sizeof(purchase_history.price), &actual_str_len);
               DBO_HEP_LOG_INFO1(("price[%s]", &purchase_history.price[0]));

               num_requested_elems = 1;
               hepc_api_status |= CMDC_HEP_API_Get_PropertyObject(sub_object_handle,
                                                        CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_OBJECT,
                                                        0,
                                                        &num_requested_elems,
                                                        &handle_meta_data_obj);
               if ((hepc_api_status == CMDC_HEP_API_STATUS_OK) && (num_requested_elems > 0))
               {
                   num_requested_elems = 1;
                   hepc_api_status |= CMDC_HEP_API_Create_PropertyTime(handle_meta_data_obj,
                                                         CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_SYSTIME_END_DATE,
                                                         0,
                                                         &num_requested_elems,
                                                         ((SYSTEMTIME_TIMEDATE*)&purchase_history.expiry_date));
                   DBO_HEP_LOG_INFO1(("expiry_date[%u]", purchase_history.expiry_date));
               }

             #ifdef FEATURE_PRODUCT_NAME_FOR_PURCHASEHISTORY
               num_requested_elems = 1;
               actual_str_len = 0;
               hepc_api_status |= CMDC_HEP_API_Create_PropertyString(handle_meta_data_obj,
                                                                    CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_METADATA_S_PRODUCT_NAME,
                                                                    0,
                                                                    &num_requested_elems,
                                                                   (&productname_sys_handle));

               (void)DPUTIL_SystemStringGetBytes(productname_sys_handle, &purchase_history.asset_title[0], sizeof(purchase_history.asset_title), &actual_str_len);
                   DBO_HEP_LOG_INFO1(("productName[%s]", &purchase_history.asset_title[0]));
             #else
               num_requested_elems = 1;
               hepc_api_status |= CMDC_HEP_API_Create_PropertyString(sub_object_handle,
                                                                    CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_RECORD_S_BILLING_RECORD,
                                                                    0,
                                                                    &num_requested_elems,
                                                                    (&billingrecord_sys_handle));

               /* Need to parse the billing Record to get the assetTitle*/
               (void)GetAssetTitle (billingrecord_sys_handle, sizeof(purchase_history.asset_title), &purchase_history.asset_title[0]);
                   DBO_HEP_LOG_INFO1(("billingRecrod:assetTitle[%s]", &purchase_history.asset_title[0]));
             #endif

               if (hepc_api_status == CMDC_HEP_API_STATUS_OK)
               {
                   status = UpdateSearchDatabase(plugin_info, insert_prep_stmt_hndl, &purchase_history);
                   if (status == DP_API_STATUS_OK)
                   {
                       plugin_info->dbo_plugin_internal.plugin.hep_search_info.resp_count++;
                   }
               }
           }

           if (price_sys_handle != SYSTEMSTRING_NULL_HANDLE)
           {
               SYSTEMSTRING_Destroy(price_sys_handle);
           }

           if (billingrecord_sys_handle != SYSTEMSTRING_NULL_HANDLE)
           {
               SYSTEMSTRING_Destroy(billingrecord_sys_handle);
           }
           if (productname_sys_handle != SYSTEMSTRING_NULL_HANDLE)
           {
               SYSTEMSTRING_Destroy(productname_sys_handle);
           }
        }

        DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl,
                                         insert_prep_stmt_hndl
                                        );
        insert_prep_stmt_hndl = NULL;
        db_context = NULL;

        DBO_HEP_LOG_INFO1(("response_count[%u]", plugin_info->dbo_plugin_internal.plugin.hep_search_info.resp_count));
        if (plugin_info->dbo_plugin_internal.plugin.hep_search_info.resp_count > 0)
        {
            /* Update cache block */
            status = UpdateResponseCacheBlock(plugin_info);
        }
    }while(FALSE);

    DBO_HEP_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_ProcessHEPResponse
 *  Description   : This function process the HEP response and populate the search
 *                  database and notify the application that search is completed.
 *
 *  Parameters    : payload[IN] - Search response payload
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
static void DBO_HEP_ProcessHEPResponse(void *payload)
{
    SYSTEM_STATUS dp_status = DP_API_STATUS_NOT_OK;;
    SYSTEM_STATUS hepc_api_status;
    DBO_SEARCH_PLUGIN_INFO    *plugin_info  = f_hep_plugin_info.plugin_info;
    DBO_HEP_REQ_RESPONSE_INFO *hep_response = (DBO_HEP_REQ_RESPONSE_INFO*)payload;
    DBO_SEARCH_PLUGIN_ASYNC_EVENT   srch_event_type;
    uint32_t total_available_results = 0U;
    uint32_t num_elem_required = 1;
    uint32_t results_acquired  = 0U;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if ((NULL != hep_response) && (plugin_info != NULL))
    {
        if (((plugin_info->dbo_plugin_internal.search_status    == DBO_SEARCH_STATUS_IN_PROGRESS) ||
             (plugin_info->dbo_plugin_internal.retrieval_status == DBO_SEARCH_RETRIEVAL_STATUS_IN_PROGRESS))&&
             (plugin_info->dbo_plugin_internal.plugin.hep_search_info.hep_request_handle == hep_response->request_handle) &&
             (plugin_info->dbo_plugin_internal.plugin.hep_search_info.user_tag == hep_response->user_tag))
        {
            DBO_HEP_LOG_INFO1(("response_status[0x%X]", hep_response->status));
            if (SYSTEMALARM_HANDLE_ILLEGAL != plugin_info->dbo_plugin_internal.plugin.hep_search_info.alarm_hdl)
            {
                DBO_HEP_LOG_INFO1(("Cancel Alarm"));
                (void)SYSTEMALARM_Cancel(plugin_info->dbo_plugin_internal.plugin.hep_search_info.alarm_hdl);
                 plugin_info->dbo_plugin_internal.plugin.hep_search_info.alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
            }

            if ((hep_response->status != CMDC_HEP_API_STATUS_OK) &&
                ((hep_response->error_response.error_id == INVALID_ERROR_ID) ||
                (hep_response->error_response.error_id  == PURCHASE_HISTORY_DATA_UNAVAILABLE_ERROR_ID)))
            {
                DBO_HEP_LOG_ERROR(("error_id[%d]", hep_response->error_response.error_id));
            }
            else if (hep_response->status != CMDC_HEP_API_STATUS_OK)
            {
                DBO_HEP_LOG_ERROR(("status[0x%X]", hep_response->status));
                dp_status = DP_API_STATUS_OK;;
            }
            else
            {
                hepc_api_status = CMDC_HEP_API_Get_PropertyInt(hep_response->response_handle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_TOTAL_PURCHASE_RECORDS,
                                            0,
                                            &num_elem_required,
                                            &total_available_results);

                hepc_api_status |= CMDC_HEP_API_Get_PropertyInt(hep_response->response_handle,
                                           CMDC_HEP_API_RESPONSE_PROPERTY_PURCHASE_HISTORY_RESPONSE_I_NUM_PURCHASE_RECORDS,
                                           0,
                                           &num_elem_required,
                                           &results_acquired);
               DBO_HEP_LOG_INFO1(("total_available_results [%u] results_acquired [%u]", total_available_results, results_acquired));
               if ((CMDC_HEP_API_STATUS_OK == hepc_api_status) && (results_acquired > 0))
               {
                   dp_status = ParseHepResponseAndUpdateDB(hep_response, results_acquired, plugin_info);
                   DBO_HEP_LOG_INFO1(("ParseHepResponseAndUpdateDB:: dp_status[0x%X]", dp_status));
               }
            }
            /* Notify Client about search status */
            plugin_info->dbo_plugin_internal.total_available_results = total_available_results;
            if (dp_status == DP_API_STATUS_OK)
            {
                if (plugin_info->dbo_plugin_internal.search_status == DBO_SEARCH_STATUS_IN_PROGRESS)
                {
                    plugin_info->dbo_plugin_internal.search_status = DBO_SEARCH_STATUS_SUCCESS;
                    srch_event_type = DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS;
                }
                else
                {
                    plugin_info->dbo_plugin_internal.retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_SUCCESS;
                    srch_event_type = DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS;
                }
            }
            else
            {
                if (plugin_info->dbo_plugin_internal.search_status == DBO_SEARCH_STATUS_IN_PROGRESS)
                {
                    plugin_info->dbo_plugin_internal.search_status = DBO_SEARCH_STATUS_FAILED;
                    srch_event_type = DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS;
                }
                else
                {
                    plugin_info->dbo_plugin_internal.retrieval_status = DBO_SEARCH_RETRIEVAL_STATUS_FAILED;
                    srch_event_type = DBO_SEARCH_PLUGIN_ASYNC_EVENT_RETRIEVAL_STATUS;
                }
            }
            DBO_HEP_LOG_INFO1(("search_status[%d]:: total_available_results[%d]", plugin_info->dbo_plugin_internal.search_status,
                                plugin_info->dbo_plugin_internal.total_available_results));
            DBO_SearchPluginAsyncNotifyCallback(srch_event_type,
                                                plugin_info);
        }
        CMDC_HEP_API_DestroyResponse(hep_response->response_handle);
    }
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_Plugin_NotifySearchStatus
 *  Description   : This function copy the HEP response handle and posts an even
 *                  to process the search response.
 *
 *  Parameters    : response[IN] - Search response
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
void DBO_HEP_Plugin_NotifySearchStatus(CMDC_HEP_API_NotifyResponse_t *response)
{
    DBO_HEP_REQ_RESPONSE_INFO hep_response;
    SYSTEM_STATUS             post_status;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (NULL != response)
    {
        DBO_HEP_LOG_INFO1(("request_handle  [0x%x]", response->request_handle));
        DBO_HEP_LOG_INFO1(("response_handle [0x%x]", response->response_handle));
        DBO_HEP_LOG_INFO1(("response_type   [0x%x]", response->response_type));
        DBO_HEP_LOG_INFO1(("user_tag        [0x%x]", response->user_tag));
        DBO_HEP_LOG_INFO1(("status          [0x%x]", response->status));

        hep_response.status             = response->status;
        hep_response.request_handle     = response->request_handle;
        hep_response.response_type      = response->response_type;
        hep_response.user_tag           = response->user_tag;

        if (response->status == CMDC_HEP_API_STATUS_OK)
        {
            hep_response.response_handle = response->response_handle;
        }
        else if ((response->status != CMDC_HEP_API_STATUS_OK) &&
                 (NULL != response->error_response))
        {
            hep_response.error_response.error_id = response->error_response->error_id;
        }
        else
        {
            hep_response.error_response.error_id = INVALID_ERROR_ID;
        }
        post_status = SYSTEMITC_API_PostEvent(&g_dbo_hep_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                              (uintptr_t)DBO_HEP_ProcessHEPResponse,
#else
                                              (uint32_t)DBO_HEP_ProcessHEPResponse,
#endif
                                              &hep_response,
                                              sizeof(DBO_HEP_REQ_RESPONSE_INFO));
        if (SYSTEMITC_NOT_OK == post_status)
        {
            DBO_HEP_LOG_ERROR(("Process HEP response Event Posting failed"));
        }
    }
    else
    {
        DBO_HEP_LOG_ERROR(("Invalid response from the Hep client"));
    }
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_SearchResultsInLocalCache
 *  Description   : This function check whether requested records are there in the
 *                  cache.
 *
 *  Parameters    : session_info[IN]      - search session info
 *                  plugin_info[IN]       - plugin info
 *                  result_count[out]     - number of records available in the cache
 *                  request_page_num[out] - page number to be requested, if records are
 *                                          to be fetched on-demand.
 *  Changes       :
 *  Returns       : SYSTEM_STATUS DP_API_STATUS_NOT_OK - If requested records are not there in the cache.
 *                                DP_API_STATUS_OK     - If requested records are there in the cache.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_HEP_SearchResultsInLocalCache(DBO_SEARCH_REQ_SESSION  *session_info, DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                                uint32_t *result_count, uint32_t *request_page_num)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBO_HEP_CACHE_BLOCK *cache_block = NULL;
    uint32_t reterieve_start_idx;
    uint32_t reterieve_end_idx;
    uint32_t request_size = 0;
    uint8_t  loop_idx = 0;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    reterieve_start_idx = plugin_info->dbo_plugin_internal.start_index;
    reterieve_end_idx   = plugin_info->dbo_plugin_internal.start_index + plugin_info->dbo_plugin_internal.nb_elem;

    if (reterieve_end_idx > plugin_info->dbo_plugin_internal.total_available_results)
    {
        reterieve_end_idx = plugin_info->dbo_plugin_internal.total_available_results;
    }

   *result_count     = 0;
   *request_page_num = 0;
    request_size     = reterieve_end_idx - reterieve_start_idx;
    DBO_HEP_LOG_INFO1(("reterieve_start_idx [%u] reterieve_end_idx[%u] request_size[%u]", reterieve_start_idx, reterieve_end_idx, request_size));
    for (;loop_idx < DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS; loop_idx++)
    {
        cache_block = &plugin_info->dbo_plugin_internal.plugin.hep_search_info.cache_block[loop_idx];
        if (cache_block->attribute & DBO_PLUGIN_CACHE_ATTRIB_ALLOCATED)
        {
            DBO_HEP_LOG_INFO1(("cache block [%u] is allocated", loop_idx));
            DBO_HEP_LOG_INFO1(("cache block start_idx [%d] end_idx[%d]", loop_idx));
            if ((reterieve_start_idx >= cache_block->start_indx) &&
                (reterieve_end_idx   <= cache_block->end_indx))
            {
                DBO_HEP_LOG_INFO1(("exact match found"));
                *result_count = request_size;
                break;
            }
            else if ((reterieve_start_idx >= cache_block->start_indx) && /* overlapping case */
                     (reterieve_start_idx <  cache_block->end_indx))
            {
                *result_count += cache_block->end_indx - reterieve_start_idx;
                 cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
                 *request_page_num = cache_block->next_page_num;
                 DBO_HEP_LOG_INFO1(("partial results found ::result_count[%u]", *result_count));
            }
            else if ((reterieve_end_idx  >= cache_block->start_indx) && /* overlapping case */
                     (reterieve_end_idx  <  cache_block->end_indx) )
            {
                *result_count += reterieve_end_idx - cache_block->start_indx;
                 cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
                 *request_page_num = cache_block->prev_page_num;
                 DBO_HEP_LOG_INFO1(("partial results found ::result_count[%u]", *result_count));
            }
            else if (reterieve_start_idx == cache_block->end_indx) /* boundary case */
            {
                cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
                *request_page_num = cache_block->next_page_num;
                DBO_HEP_LOG_INFO1(("boundary match found ::cache_block[%u]", loop_idx));
            }
            else if (reterieve_end_idx == cache_block->start_indx) /* boundary case */
            {
                DBO_HEP_LOG_INFO1(("boundary match found ::cache_block[%u]", loop_idx));
                cache_block->attribute |= DBO_PLUGIN_CACHE_ATTRIB_LOCKED;
                *request_page_num = cache_block->prev_page_num;
            }
        }
    }
    if (*result_count == request_size)
    {
        DBO_HEP_LOG_INFO1(("results found in the cache result_count[%u]", *result_count));
        status = DP_API_STATUS_OK;
    }
    else
    {
        DBO_HEP_LOG_INFO1(("requested_page_number[%u]", *request_page_num));
        DBO_HEP_LOG_INFO1(("results to be queried from the server[%u]", (request_size - *result_count)));
    }
    DBO_HEP_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_DeleteAllCacheBlockRecords
 *  Description   : This function will delete all the records from the temp database
 *                  and will reset the cache block structure.
 *
 *  Parameters    : plugin_int_info[IN] - plugin info
 *
 *  Changes       :
 *  Returns       : STATUS - NONE
 *
 ******************************************************************************/
void DBO_HEP_DeleteAllCacheBlockRecords(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info)
{
    DBO_HEP_CACHE_BLOCK         *cache_block = NULL;
    uint32_t                    block_indx = 0;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    cache_block = &(plugin_int_info->plugin.hep_search_info.cache_block[0]);
    session_info = plugin_int_info->session_info;

    /* Deleting the records from 0x30000000 to 0x3FFFFFFF */
    if (DP_API_STATUS_OK != DBO_DeletePluginRecords((void *)session_info->db_connmgr_hndl, 
                        DBO_PLUGIN_TYPE_HEP, 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_HEP, 0), 
                        DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_HEP, PLUGIN_MAX_RESULTS)))
    {
            DBO_HEP_LOG_ERROR(("DBO_DeletePluginRecords failed"));
    }

    while (block_indx < DBO_HEP_MAX_NUM_OF_CACHE_BLOCKS)
    {
        cache_block->attribute     = DBO_PLUGIN_CACHE_ATTRIB_FREE;
        cache_block->prev_page_num = 0;
        cache_block->next_page_num = 0;
        ++block_indx;
        ++cache_block;
    }

    DBO_HEP_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_GetPageSize
 *  Description   : This function returns the request page size.
 *                  cache.
 *
 *  Parameters    : session_info[IN]      - search session info
 *                                          to be fetched on-demand.
 *  Changes       :
 *  Returns       : uint32_t: request page size
 *
 ******************************************************************************/
uint32_t DBO_HEP_GetPageSize(DBO_SEARCH_REQ_SESSION *session_info)
{
    uint32_t page_size;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (session_info->filter.gs_filter.result_window_size > 0)
    {
        page_size = session_info->filter.gs_filter.result_window_size;
    }
    else
    {
        page_size = GSA_PURCHASE_HISTORY_PAGE_SIZE;
    }
    DBO_HEP_LOG_FN_EXIT(page_size);
    return (page_size);
}

/*******************************************************************************
 *
 *  Function Name : UpdatePurchaseHistoryFilterAndSortParams
 *  Description   : This function will set filter and sort parameters with HEP client.
 *  Parameters    : session_info[IN] - Session info
 *                : hep_search_info  - hep_search_info
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If successful.
 ******************************************************************************/
static SYSTEM_STATUS UpdatePurchaseHistoryFilterAndSortParams(DBO_SEARCH_REQ_SESSION *session_info, DBO_HEP_SEARCH_INFO *hep_search_info)
{
    uint32_t page_size = 0;
    uint32_t page_num  = 0;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS hepc_status   = CMDC_HEP_API_STATUS_FAILED;
    CMDC_HEP_API_Filter_Info_t filter_info;
    CMDC_HEP_API_Sort_Info_t   sort_info;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    system_status = UpdateDeviceInfo(session_info);
    if(system_status == DP_API_STATUS_OK)
    {
        hepc_status   = CMDC_HEP_API_STATUS_OK;
        page_size     = DBO_HEP_GetPageSize(session_info);
        DBO_HEP_LOG_INFO1(("page_size[%u]", page_size));
        if (session_info->filter.gs_filter.history_filter.start_date > 0)
        {
            filter_info.filter_param_id = CMDC_HEP_API_FILTER_SYSTIME_START_DATE;
            filter_info.num_of_values   = 1;
            filter_info.value.int_value = (uint32_t*)(&session_info->filter.gs_filter.history_filter.start_date);
            hepc_status |= CMDC_HEP_API_Set_FilterParam(hep_search_info->hep_request_handle, &filter_info);
        }
        filter_info.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_SIZE;
        filter_info.num_of_values = 1;
        filter_info.value.int_value = &(page_size);
        hepc_status |= CMDC_HEP_API_Set_FilterParam(hep_search_info->hep_request_handle, &filter_info);


        page_num = hep_search_info->request_indx/page_size;
        page_num+=1;
        filter_info.filter_param_id = CMDC_HEP_API_FILTER_I_PAGE_NUM;
        filter_info.num_of_values = 1;
        filter_info.value.int_value = &page_num;

        DBO_HEP_LOG_INFO1(("page number[%u]", page_num));
        hepc_status |= CMDC_HEP_API_Set_FilterParam(hep_search_info->hep_request_handle, &filter_info);
        /* Set sort params */
        sort_info.sort_criteria  = CMDC_HEP_API_SORT_TYPE_PURCHASE_DATE;
        sort_info.sort_direction = session_info->sort_criteria.criteria[0].order_type;
        sort_info.num_of_values = 0;
        hepc_status |= CMDC_HEP_API_Set_SortParam(hep_search_info->hep_request_handle, &sort_info);
    }
    system_status = ((hepc_status == CMDC_HEP_API_STATUS_OK) ? DP_API_STATUS_OK : DP_API_STATUS_NOT_OK);
    DBO_HEP_LOG_FN_EXIT(system_status);
    return (system_status);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_UpdateFilterAndSortParams
 *  Description   : This function will set filter and sort parameters with HEP client.
 *  Parameters    : session_info[IN] - Session info
 *                : hep_search_info  - hep_search_info
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If successful.
 ******************************************************************************/
SYSTEM_STATUS DBO_HEP_UpdateFilterAndSortParams(DBO_SEARCH_REQ_SESSION *session_info, DBO_HEP_SEARCH_INFO *hep_search_info)
{
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    if (IS_FILTER_SET(session_info->filter.gs_filter.filter_mask_hi, session_info->filter.gs_filter.filter_mask_lo,
                      FILTER_MASK_PURCHASE_HISTORY_PARAMS))
    {
        system_status = UpdatePurchaseHistoryFilterAndSortParams(session_info, hep_search_info);
    }
    DBO_HEP_LOG_FN_EXIT(system_status);
    return (system_status);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_ResetPurchaseHistoryFilterParams
 *  Description   : This function will reset filter parameters with HEP client.
 *  Parameters    : hep_search_info  - hep_search_info
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
void DBO_HEP_ResetPurchaseHistoryFilterParams(DBO_HEP_SEARCH_INFO *hep_search_info)
{
    SYSTEM_STATUS hepc_status   = CMDC_HEP_API_STATUS_FAILED;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();


    hepc_status = CMDC_HEP_API_Clear_Filter(hep_search_info->hep_request_handle,
                                CMDC_HEP_API_FILTER_I_PAGE_NUM);

    hepc_status = CMDC_HEP_API_Clear_Filter(hep_search_info->hep_request_handle,
                                CMDC_HEP_API_FILTER_I_PAGE_SIZE);
    DBO_HEP_LOG_FN_EXIT(hepc_status);
}

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_SetSearchReqAlarm
 *  Description   : This function will set the alarm for search request.
 *  Parameters    : plugin_info[IN] - plugin info
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If successful.
 ******************************************************************************/
SYSTEM_STATUS DBO_HEP_SetSearchReqAlarm(DBO_SEARCH_PLUGIN_INFO   *plugin_info)
{
    USHORT                      timeout = 0U;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               sysalarm_status = SYSTEMALARM_STATUS_FAILED;
    DBO_HEP_SEARCH_INFO        *hep_search_info = NULL;
    SYSTEMALARM_ALARM_INFO      alarm_info = {{{0}}};
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;
    SYSTEMALARM_ALARM_HANDLE    alarm_hndl = SYSTEMALARM_HANDLE_ILLEGAL;

    DBO_HEP_DECLARE_FUNCTION(__FUNCTION__);
    DBO_HEP_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;
    timeout = session_info->filter.gs_filter.timeout;
    hep_search_info = &(plugin_info->dbo_plugin_internal.plugin.hep_search_info);

    if (SYSTEMALARM_HANDLE_ILLEGAL != hep_search_info->alarm_hdl)
    {
        (void)SYSTEMALARM_Cancel(hep_search_info->alarm_hdl);
        hep_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
    }

    if (0U != timeout)
    {
        alarm_info.is_absolute = (bool)FALSE;
        alarm_info.alarm_data.rel_info.is_repeating = (bool)FALSE;
        alarm_info.alarm_data.rel_info.timeout   = timeout;
        alarm_info.alarm_data.rel_info.user_data = (uint32_t)plugin_info;
        alarm_info.alarm_data.rel_info.callback  = DBO_HEP_AlarmCallback;
        sysalarm_status = SYSTEMALARM_Set(&alarm_info,
                                          &alarm_hndl);
        if (SYSTEMALARM_STATUS_OK == sysalarm_status)
        {
            hep_search_info->alarm_hdl = alarm_hndl;
            ret_status = DP_API_STATUS_OK;
            DBO_HEP_LOG_INFO1(("Search timer triggered, session_info = 0x%X, "
                                "timeout = %umsec, alarm_hndl = 0x%X",
                                session_info, timeout, alarm_hndl));
        }
        else
        {
            DBO_HEP_LOG_ERROR(("SYSTEMALARM_Set failed, status = 0x%X, "
                                "session_info = 0x%X, timeout = %umsec",
                                sysalarm_status, session_info, timeout));
        }
    }
    else
    {
        ret_status = DP_API_STATUS_OK;
        DBO_HEP_LOG_WARN(("Indefinate timeout for search, session_info = 0x%X",
                            session_info));
    }
    DBO_HEP_LOG_FN_EXIT(ret_status);
    return ret_status;
}
