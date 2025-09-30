/*******************************************************************************
 *           Copyright (c) 2014       : CISCO Systems                          *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in CISCO Systems.                  *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_autocomplete.c
 *  \brief CMDC Plugin which handles search response.
 *
 *  Responsible for parsing autocomplete response received from CMDC-C, and inserting
 *  the data to autocomplete table.
 *
 *  \author Dilip Kumar
 *  \see dbo_cmdc_autocomplete.h, dbo_cmdc_db.h
 *
 */
/**
 * include files
 */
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

#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"


#include "dp_api.h"
#include "dp_db_search.h"
#include "dbo_cmdc_log.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cmdc_db.h"
#include "dbo_cmdc_task.h"
#include "dbo_cmdc_search.h"
#include "dbo_cmdc_grid_list.h"
#include "db_client_api.h"
#include "event_db.h"
#include "db_util.h"
#include "dp_internal.h"
#include "dbo_cfg.h"
#include "dp_db_autocomplete.h"
#include "dbo_db_conn_pool.h"
#include "dbo_cmdc_memdbg.h"


#define DBO_CMDC_NEXT_CHAR_MAX_LEN      (4U)


void DBO_CMDC_AutoCompleteResponseCb(CMDC_API_Notify_Response_t  *response);
static void DBO_CMDC_ProcessCMDCAutocompleteResponse(void   *handler_param);
static SYSTEM_STATUS DBO_CMDC_ProcessAutocompleteResponse(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    );

static SYSTEM_STATUS PushAutocompleteResultstoDB(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    );

static SYSTEM_STATUS ExtractAndInsertCMDCACResultsToDB(
                                                    CMDC_API_Object_Handle  obj_handle,
                                                    uint32_t                property_id,
                                                    DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                                    uint32_t                num_elems_req
                                                    );

static SYSTEM_STATUS InsertAutocompleteResultInDB(
                                        CMDC_API_Object_Handle      content_obj_hndl,
                                        DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                        uint32_t                    object_indx,
                                        uint32_t                    num_of_text_prop_id,
                                        uint32_t                    text_property_id
                                        );

static SYSTEM_STATUS InsertNextCharactersInDB(
                                        CMDC_API_Object_Handle      suggestion_obj_hndl,
                                        DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                        );


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_AutoCompleteResponseCb
 *  Description   : This is the callback registered with CMDC-C for AUTOCOMPLETE
 *                  functionality. This function copies basic data
 *                  (like CMDC-C response-handle, error_data etc.) from response,
 *                  and posts an event to Plugin task. Actual processing or
 *                  retrieval of the data is done from Plugin context.
 *  Parameters    : [in]response - CMDC-C response structure
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void DBO_CMDC_AutoCompleteResponseCb(CMDC_API_Notify_Response_t  *response)
{
    SYSTEM_STATUS               itc_status = SYSTEMITC_NOT_OK;
    DBO_CMDC_REQ_RESPONSE_INFO  response_info = {{0}};

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != response)
    {
        memcpy(&(response_info.response),
               response,
               sizeof(CMDC_API_Notify_Response_t));

        if(NULL != response->error_response)
        {
            memcpy(&(response_info.error_info),
                   response->error_response,
                   sizeof(CMDC_API_Error_Response_t));
        }

        itc_status = SYSTEMITC_API_PostEvent(&g_dbo_cmdc_queue_handle,
#ifdef ENABLE_LP64_SUPPORT
                                             (uintptr_t)DBO_CMDC_ProcessCMDCAutocompleteResponse,
#else
                                             (uint32_t)DBO_CMDC_ProcessCMDCAutocompleteResponse,
#endif
                                             &response_info,
                                             sizeof(DBO_CMDC_REQ_RESPONSE_INFO));
        if(SYSTEMITC_OK == itc_status)
        {
            DBO_CMDC_LOG_INFO1(("cmdc response event posted, "
                                "plugin_info = 0x%X",
                                response->user_tag));
        }
        else
        {
            DBO_CMDC_LOG_FATAL(("cmdc response event posting failed, "
                                "plugin_info = 0x%X, itc_status = 0x%X",
                                response->user_tag, itc_status));
        }
    }

    DBO_CMDC_LOG_FN_EXIT(0U);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessCMDCAutocompleteResponse
 *  Description   : This function handler will process CMDC response based on
 *                  response type and destroy CMDC response.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void DBO_CMDC_ProcessCMDCAutocompleteResponse(void   *handler_param)
{
    DBO_CMDC_SEARCH_INFO        *cmdc_search_info = NULL;
    DBO_SEARCH_PLUGIN_INFO      *plugin_info = NULL;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;
    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info = handler_param;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    if(NULL != cmdc_resp_info)
    {
        plugin_info = (DBO_SEARCH_PLUGIN_INFO *)(cmdc_resp_info->response.user_tag);
        plugin_int_info = &(plugin_info->dbo_plugin_internal);
        cmdc_search_info = &(plugin_int_info->plugin.cmdc_search_info);

        /* Either search should be in progress or retrieval in progress. */
        if((DBO_SEARCH_STATUS_IN_PROGRESS == plugin_int_info->search_status) &&
           (cmdc_search_info->cmdc_request_handle == cmdc_resp_info->response.request_handle)
          )
        {
            /* Cancel alarm if it is active. */
            if(SYSTEMALARM_HANDLE_ILLEGAL != cmdc_search_info->alarm_hdl)
            {
                (void)SYSTEMALARM_Cancel(cmdc_search_info->alarm_hdl);
                cmdc_search_info->alarm_hdl = SYSTEMALARM_HANDLE_ILLEGAL;
            }

            DBO_CMDC_ProcessAutocompleteResponse(cmdc_resp_info,
                                                 plugin_info);
        }
        else
        {
            DBO_CMDC_LOG_ERROR(("srch_status %d retrv_status %d resp_req_hdl 0x%x", plugin_int_info->search_status,
                                                      plugin_int_info->retrieval_status,
                                                      cmdc_resp_info->response.request_handle));
        }

        CMDC_API_Destroy_Response(g_dbo_cmdc_client_hndl,
                                  cmdc_resp_info->response.response_handle);
    }

    DBO_CMDC_LOG_FN_EXIT(0U);
    return;
}


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_ProcessAutocompleteResponse
 *  Description   : This is the handler for AUTOCOMPLETE responses.
 *                  Response received from CMDC-C will be taken for further
 *                  processing(retrieval of the data and insertion data into
 *                  AUTOCOMPLETE database).
 *  Parameters    : [in]cmdc_resp_info - copied CMDC-C response information.
 *                  [in]plugin_info - pointer to CMDC-Plugin data structures.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when able to process AUTOCOMPLETE response
 *                  succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS DBO_CMDC_ProcessAutocompleteResponse(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    )
{
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    plugin_int_info = &(plugin_info->dbo_plugin_internal);

    DBO_CMDC_LOG_INFO1(("CMDC response status = 0x%X, total results = %d",
                        cmdc_resp_info->response.status,
                        cmdc_resp_info->response.total));

    if(CMDC_API_STATUS_OK == cmdc_resp_info->response.status)
    {
        plugin_int_info->search_status = DBO_SEARCH_STATUS_SUCCESS;
        PushAutocompleteResultstoDB(cmdc_resp_info,
                                    plugin_info);
    }
    else
    {
        DBO_CMDC_LOG_ERROR(("CMDC errorId = %d, errorSource = %d",
                            cmdc_resp_info->error_info.errorId,
                            cmdc_resp_info->error_info.errorSource));

        if(CMDC_API_ERROR_ID_DATA_UNAVAILABLE == cmdc_resp_info->error_info.errorId)
        {
            plugin_int_info->total_available_results = 0U;
            plugin_int_info->search_status = DBO_SEARCH_STATUS_SUCCESS;
        }
        else
        {
            plugin_int_info->total_available_results = 0U;
            plugin_int_info->search_status = DBO_SEARCH_STATUS_FAILED;
        }
    }

    DBO_SearchPluginAsyncNotifyCallback(DBO_SEARCH_PLUGIN_ASYNC_EVENT_SEARCH_STATUS,
                                        plugin_info);

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : PushAutocompleteResultstoDB
 *  Description   : This function retrieves AUTOCOMPLETE results(their
 *                  properties) from CMDC-C, and inserts into database created
 *                  earlier.
 *  Parameters    : [in]cmdc_resp_info - copied CMDC-C response information.
 *                  [in]plugin_info - pointer to CMDC-Plugin data structures.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - When able to insert AUTOCOMPLETE results
 *                  succesfully.
 *                  DP_API_STATUS_NOT_OK - otherwise
 *
 *  TODO          : Error handling needed
 ******************************************************************************/
static SYSTEM_STATUS PushAutocompleteResultstoDB(
                                    DBO_CMDC_REQ_RESPONSE_INFO  *cmdc_resp_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                    )
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    uint32_t                num_results_acquired = 0U;
    uint32_t                num_req_objects = 0U;
    uint32_t                property_id = 0U;
    uint32_t                property_obj_id = 0U;
    CMDC_API_Object_Handle  object_hndl = CMDC_API_INVALID_HANDLE;
    CMDC_API_Object_Handle  suggestion_hndl = CMDC_API_INVALID_HANDLE;
    DBO_SEARCH_REQ_SESSION  *session_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    session_info = plugin_info->dbo_plugin_internal.session_info;
    object_hndl = cmdc_resp_info->response.response_handle;

    if(GSA_AUTOCOMPLETE_TYPE_INCREMENTAL == session_info->filter.as_filter.ac_filter.search_type)
    {
        /* set property id for incremental suggestion*/
        property_id = CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE;

         /* set the required property for content incremental search */
        property_obj_id = CMDC_API_PROPERTY_FACET_OBJECT;
    }
    else
    {
        /* set property id for normal suggestion */
        property_id = CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD;

        /*set the required property for content suggestion search */
        property_obj_id = CMDC_API_PROPERTY_SUGGESTION_OBJECT;
    }

    num_req_objects = 1U;
    CMDC_API_Get_PropertyObject(object_hndl,
                                                  property_obj_id,
                                                  0U,
                                                  &num_req_objects,
                                                  &suggestion_hndl);

    /* Get the number of contents present in response */
    CMDC_API_Get_PropertyCount(suggestion_hndl,
                               property_id,
                               &num_results_acquired);

    if((0U != session_info->filter.as_filter.ac_filter.max_no_results) &&
       (num_results_acquired > session_info->filter.as_filter.ac_filter.max_no_results)
      )
    {
        num_results_acquired = session_info->filter.as_filter.ac_filter.max_no_results;
        DBO_CMDC_LOG_INFO1(("Limiting total available results as configured max_results = %u",
                            session_info->filter.as_filter.ac_filter.max_no_results));
    }

    ret_status = ExtractAndInsertCMDCACResultsToDB(suggestion_hndl,
                                                   property_id,
                                                   plugin_info,
                                                   num_results_acquired);

    if(DP_API_STATUS_OK == ret_status)
    {
        plugin_info->dbo_plugin_internal.total_available_results = num_results_acquired;
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : ExtractAndInsertCMDCACResultsToDB
 *  Description   : This function extracts all properties of Autocomplete result
 *                  list and inserts required number of results into the database.
 *  Parameters    : [in]obj_handle - object handle of 'Autocomplete result set.
 *                  [in]property_id - propertyId of the autocomplete result set.
 *                  [in]plugin_info - pointer to plugin data struct.
 *                  [in]num_elems_req - number of contents to be inserted.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to insert the content into DB.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS ExtractAndInsertCMDCACResultsToDB(
                                                    CMDC_API_Object_Handle  obj_handle,
                                                    uint32_t                property_id,
                                                    DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                                    uint32_t                num_elems_req
                                                    )
{
    uint32_t                    obj_indx = 0U;
    uint32_t                    num_loc_objects = 0U;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS               cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle      content_hdl = CMDC_API_INVALID_HANDLE;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;
    uint32_t                    num_of_text_prop_id = 0U;
    uint32_t                    text_property_id = 0U;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    plugin_int_info = &(plugin_info->dbo_plugin_internal);
    session_info = (DBO_SEARCH_REQ_SESSION *)(plugin_int_info->session_info);

    if(CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE == property_id)
    {
         /* set the required property for content incremental search */
        num_of_text_prop_id = CMDC_API_PROPERTY_TEXT_FACET_VALUE_I_NUM_OF_TEXT;
        text_property_id = CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT;
    }
    else
    {
        /*set the required property for content suggestion search */
        num_of_text_prop_id = CMDC_API_PROPERTY_KEYWORD_I_VALUE;
        text_property_id = CMDC_API_PROPERTY_KEYWORD_S_KEY;
    }

    ret_status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                              DBO_CONNMGR_DB_CLIENT_CMDC_PLUGIN,
                                              DBO_CONNMGR_STMT_TYPE_INSERT_SUGGESTIONS,
                                              &(plugin_int_info->db_context),
                                              &(plugin_int_info->insert_prep_stmt_handle)
                                             );

    while((obj_indx < num_elems_req) &&
          (DP_API_STATUS_OK == ret_status)
         )
    {
        num_loc_objects = 1U;
        content_hdl = CMDC_API_INVALID_HANDLE;
        cmdc_status = CMDC_API_Get_PropertyObject(obj_handle,
                                                  property_id,
                                                  obj_indx,
                                                  &num_loc_objects,
                                                  &content_hdl);
        if(CMDC_API_STATUS_OK != cmdc_status)
        {
            DBO_CMDC_LOG_ERROR(("Failed to get content handle for indx %lu", obj_indx));
            break;
        }

        ret_status = InsertAutocompleteResultInDB(content_hdl,
                                                  plugin_info,
                                                  obj_indx,
                                                  num_of_text_prop_id,
                                                  text_property_id);
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_CMDC_LOG_ERROR(("Insert Failed"));
            break;
        }

        ++obj_indx;
    }

    DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl,
                                     plugin_int_info->insert_prep_stmt_handle
                                    );
    plugin_int_info->insert_prep_stmt_handle = NULL;
    plugin_int_info->db_context = NULL;
    plugin_int_info->retrieved_count = num_elems_req;

    if((DP_API_STATUS_OK == ret_status) &&
       (TRUE == session_info->filter.as_filter.ac_filter.enable_next_char))
    {
        InsertNextCharactersInDB(obj_handle, plugin_info);
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : InsertAutocompleteResultInDB
 *  Description   : This function extracts all properties of a Autocomplete result
 *                  and is inserted into the database. Row Id of the result index.
 *  Parameters    : [in]result_obj_hndl - object handle of autocomplete result.
 *                  [in]plugin_info - pointer to plugin info.
 *                  [in]object_indx - index number of the result.
 *                  [in]num_of_text_prop_id - Property id of Num text instances.
 *                  [in]text_property_id - Property id of Text.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to insert the result into DB.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS InsertAutocompleteResultInDB(
                                        CMDC_API_Object_Handle      result_obj_hndl,
                                        DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                        uint32_t                    object_indx,
                                        uint32_t                    num_of_text_prop_id,
                                        uint32_t                    text_property_id
                                        )
{
    uint8_t                     result_str[EPGE_NV_MAX_EVENT_NAME_SIZE+1] = {0};
    ULONG                       result_strlen = 0U;
    SYSTEMSTRING_Handle         result_sysstr = SYSTEMSTRING_NULL_HANDLE;
    int                         sqlite_status = SQLITE_ERROR;
    uint32_t                    num_result_elems = 1U;
    uint32_t                    num_instances = 0U;
    SYSTEM_STATUS               ret_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    do
    {
        plugin_int_info = &(plugin_info->dbo_plugin_internal);

        (void)DP_SQLITE3_RESET(plugin_int_info->insert_prep_stmt_handle);
        (void)DP_SQLITE3_CLEAR_BINDINGS(plugin_int_info->insert_prep_stmt_handle);

        CMDC_API_Create_PropertyString(result_obj_hndl,
                                       text_property_id,
                                       0U,
                                       &num_result_elems,
                                       &result_sysstr);

		ret_status = DPUTIL_SystemStringGetBytes(result_sysstr,
												 result_str,
												 EPGE_NV_MAX_EVENT_NAME_SIZE,
												 &result_strlen);

        if((DP_API_STATUS_OK == ret_status) &&
           (result_strlen > 0U)
          )
        {
            sqlite_status = sqlite3_bind_text(plugin_int_info->insert_prep_stmt_handle,
                                              DP_DB_AUTOCOMPLETE_INSERT_BIND_RESULT_STRING,
                                              (char *)result_str,
                                              (int)result_strlen,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
                break;
            }
        }

        num_result_elems = 1U;
        CMDC_API_Get_PropertyInt(result_obj_hndl,
                                 num_of_text_prop_id,
                                 0U,
                                 &num_result_elems,
                                 &num_instances);

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_AUTOCOMPLETE_INSERT_BIND_NUM_INSTANCES,
                                         (int)num_instances);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed for source property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_AUTOCOMPLETE_INSERT_BIND_ROW_INDX,
                                         DB_SEARCH_ROW_INDEX(DBO_PLUGIN_TYPE_CMDC, (object_indx+1)));
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed for row index property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_bind_int(plugin_int_info->insert_prep_stmt_handle,
                                         DP_DB_AUTOCOMPLETE_INSERT_BIND_CONTENT_TYPE,
                                         plugin_info->content_type);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed for Content type property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_step(plugin_int_info->insert_prep_stmt_handle);
        if(SQLITE_DONE != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_step failed, sqlite_status = %d",
                                sqlite_status));
            break;
        }

        ret_status = DP_API_STATUS_OK;
    }while(FALSE);

    if(SYSTEMSTRING_NULL_HANDLE != result_sysstr)
    {
        SYSTEMSTRING_Destroy(result_sysstr);
    }

    DBO_CMDC_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : InsertNextCharactersInDB
 *  Description   : This function extracts Next characters from Suggestion object
 *                  and is inserted into the database.
 *  Parameters    : [in]content_obj_hndl - object handle of autocomplete result.
 *                  [in]object_indx - pointer to plugin info.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to insert the Character into DB.
 *                  DP_API_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static SYSTEM_STATUS InsertNextCharactersInDB(
                                        CMDC_API_Object_Handle      suggestion_obj_hndl,
                                        DBO_SEARCH_PLUGIN_INFO      *plugin_info
                                        )
{
    uint8_t                     char_str[DBO_CMDC_NEXT_CHAR_MAX_LEN] = {0};
    ULONG                       char_strlen = 0U;
    SYSTEMSTRING_Handle         char_sysstr = SYSTEMSTRING_NULL_HANDLE;
    int                         char_indx = 0U;
    int                         sqlite_status = SQLITE_ERROR;
    uint32_t                    num_result_elems = 1U;
    uint32_t                    num_chars = 0U;
    sqlite3                     *db_context = NULL;
    sqlite3_stmt                *nextchar_stmt = NULL;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    DBO_SEARCH_REQ_SESSION      *session_info = NULL;

    DBO_CMDC_DECLARE_FUNCTION(__FUNCTION__);
    DBO_CMDC_LOG_FN_ENTRY();

    session_info = (DBO_SEARCH_REQ_SESSION *)(plugin_info->dbo_plugin_internal.session_info);

    CMDC_API_Get_PropertyCount(suggestion_obj_hndl,
                               CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
                               &num_chars);
    if(0U < num_chars)
    {
        int_status = DBO_CONNMGR_GetWritePrepStmt(session_info->db_connmgr_hndl,
                                                  DBO_CONNMGR_DB_CLIENT_CMDC_PLUGIN,
                                                  DBO_CONNMGR_STMT_TYPE_INSERT_NEXTCHARS,
                                                  &db_context,
                                                  &nextchar_stmt
                                                 );
    }

    while((char_indx < num_chars) &&
          (DP_API_STATUS_OK == int_status)
         )
    {
        (void)DP_SQLITE3_RESET(nextchar_stmt);
        (void)DP_SQLITE3_CLEAR_BINDINGS(nextchar_stmt);

        num_result_elems = 1U;
        char_sysstr = SYSTEMSTRING_NULL_HANDLE;
        memset(char_str, 0x0U, DBO_CMDC_NEXT_CHAR_MAX_LEN);

        CMDC_API_Create_PropertyString(suggestion_obj_hndl,
                                       CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS,
                                       0U,
                                       &num_result_elems,
                                       &char_sysstr);

        if(SYSTEMSTRING_NULL_HANDLE != char_sysstr)
        {

            int_status = DBO_CMDC_SystemStringGetBytes(char_sysstr,
                                                       char_str,
                                                       DBO_CMDC_NEXT_CHAR_MAX_LEN - 1,
                                                       &char_strlen);
            SYSTEMSTRING_Destroy(char_sysstr);
        }

        if((DP_API_STATUS_OK == int_status) &&
           (char_strlen > 0U)
          )
        {
            sqlite_status = sqlite3_bind_text(nextchar_stmt,
                                              DP_DB_NEXT_CHAR_INSERT_BIND_NEXT_CHAR,
                                              (char *)char_str,
                                              (int)char_strlen,
                                              SQLITE_TRANSIENT);
            if(SQLITE_OK != sqlite_status)
            {
                DBO_CMDC_LOG_ERROR(("sqlite3_bind_text failed, sqlite_status = %d",
                                     sqlite_status));
                break;
            }
        }

        sqlite_status = sqlite3_bind_int(nextchar_stmt,
                                         DP_DB_NEXT_CHAR_INSERT_BIND_ROW_INDX,
                                         char_indx+1);
        if(SQLITE_OK != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_bind_int failed for row index property, "
                                "sqlite_status = %d", sqlite_status));
            break;
        }

        sqlite_status = sqlite3_step(nextchar_stmt);
        if(SQLITE_DONE != sqlite_status)
        {
            DBO_CMDC_LOG_ERROR(("sqlite3_step failed, sqlite_status = %d",
                                sqlite_status));
            break;
        }

        ++char_indx;
    }

    DBO_CONNMGR_ReleaseWritePrepStmt(session_info->db_connmgr_hndl,
                                     nextchar_stmt
                                    );
    nextchar_stmt = NULL;
    db_context = NULL;

    DBO_CMDC_LOG_FN_EXIT(DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


