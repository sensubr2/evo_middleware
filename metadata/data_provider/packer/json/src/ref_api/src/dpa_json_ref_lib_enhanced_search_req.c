/*****************************************************************************
*  Copyright(c) 2016  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref_lib_enhanced_search_req.c
*  Author              : IB-REFugees team
*
*  Description         :
*
******************************************************************************/
#include <stdlib.h>

/* CMCF Includes */
#include "diag_log.h"
#include "system_common.h"

/* Inter module includes */
#include "sqlite3.h"

#include "type.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "locator.h"
#include "content_util.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vws_ref_error.h"

/* LPS includes */
#include "lpsapi_common.h"

/*TODO :: pvr_internal.h should be removed from inclusion list once fetching db field names is formalized*/
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

/* Ref Api Includes */
#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#define MAX_GLOB_CHAR_LEN       6

static SYSTEM_STATUS BindEnhancedSearchItemToCountQueryForPlanner(
                                            sqlite3_stmt *sql_prepared_stmt,
                                            UBYTE* search_string);

static SYSTEM_STATUS BindEnhancedSearchItemToDataQueryForPlanner(
                                            sqlite3_stmt *sql_prepared_stmt,
                                            UBYTE* search_string);

static SYSTEM_STATUS BindSortAndCountToEnhacedSearchQuery(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *sql_prepared_stmt);

static SYSTEM_STATUS BindEnhancedSearchPreparedQueryBasedOnFilterItems(
                                REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                sqlite3_stmt *sql_prepared_stmt);

static SYSTEM_STATUS DPA_JSON_REF_ConvertSearchStringToGlobSearchString(UBYTE* input_string,
                                        UBYTE* output_string, USHORT output_string_max_len);


SYSTEM_STATUS DPA_JSON_REF_HandlePreparedQueryForEnhancedSearchForPlanner(
                                    VWS_JSON_Context_t *json_resp,
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params)
{
    sqlite3_stmt *prepared_stmt = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_HandlePreparedQueryForEnhancedSearchForPlanner"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!ref_lib_req_params || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" DPA_JSON_REF_HandlePreparedQueryForEnhancedSearchForPlanner : Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    if(ref_lib_req_params->query_locator_info.is_total_items_query)
    {
        /* Setting default values for Planner Query */
        ref_lib_req_params->prepare_pvr_signup_info.is_planner_query = FALSE;
        ref_lib_req_params->prepare_pvr_signup_info.is_signup_query = FALSE;
    }
    if (DP_API_STATUS_OK != (status = DPA_JSON_REF_LockAndGetFreeDBHandle(
                                    REF_PVR_SIGNUP_DB_HANDLE,
                                    (void **)&ref_lib_req_params->ref_prep_stmt_handle,
                                    &ref_lib_req_params->ref_db_handle_index)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_JSON_REF_LockAndGetFreeDBHandle HANDLE_INDEX[%d]",
            ref_lib_req_params->ref_db_handle_index));
    }
    else if (REF_IS_HANDLE_NOT_VALID(ref_lib_req_params->ref_db_handle_index))
    {
        /* TODO : Need to handle dynamic query creation */
    }
    else
    {
        if(ref_lib_req_params->query_locator_info.is_total_items_query)
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for total count \n"));
            prepared_stmt =
                ref_lib_req_params->ref_prep_stmt_handle[ref_lib_req_params->ref_db_handle_index].
                    ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_ENHANCED_SEARCH_ITEMS_COUNT];
        }
        else
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,(" Prepared query found for DATA \n"));
            prepared_stmt =
                ref_lib_req_params->ref_prep_stmt_handle[ref_lib_req_params->ref_db_handle_index].
                    ref_pvr_signup_prep_stmt_list[REF_PREP_STMT_IDX_GET_PLANNER_ENHANCED_SEARCH_ITEMS_DATA];
        }
        status = DP_API_STATUS_OK;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(!SYSTEM_STATUS_IS_OK(status =
            BindEnhancedSearchPreparedQueryBasedOnFilterItems(ref_lib_req_params, prepared_stmt)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Bind Opearation failed "));
        }
        else if(!SYSTEM_STATUS_IS_OK(status =
            DPA_JSON_REF_ExecutePlannerSignUpPreparedQuery(ref_lib_req_params, prepared_stmt, json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("SQL Step failed for prepared query"));
        }
    }

    if (DP_API_STATUS_OK != DPA_JSON_REF_ReleaseLockedDBHandle(
                        REF_PVR_SIGNUP_DB_HANDLE, ref_lib_req_params->ref_db_handle_index))
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Failed to release DB handle"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


static SYSTEM_STATUS BindEnhancedSearchPreparedQueryBasedOnFilterItems(
                                            REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                            sqlite3_stmt *sql_prepared_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("BindEnhancedSearchPreparedQueryBasedOnFilterItems"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


        if (!sql_prepared_stmt)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Prepared statement is NULL"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        /* Search item */
        else if(ref_lib_req_params->query_type == DPA_REF_PLANNER_QUERY_TYPE_COUNT)
        {
            if((strnlen_s((const char *)ref_lib_req_params->qsearch_str, DPA_TEMP_STRING_LENGTH_256B)))
            {
                status = BindEnhancedSearchItemToCountQueryForPlanner(sql_prepared_stmt, ref_lib_req_params->qsearch_str);
            }
        }
        else if(ref_lib_req_params->query_type == DPA_REF_PLANNER_QUERY_TYPE_DATA)
        {
            if((strnlen_s((const char *)ref_lib_req_params->qsearch_str, DPA_TEMP_STRING_LENGTH_256B)))
            {
                status = BindEnhancedSearchItemToDataQueryForPlanner(sql_prepared_stmt, ref_lib_req_params->qsearch_str);
            }
            if((status == DP_API_STATUS_OK) && (!ref_lib_req_params->query_locator_info.is_total_items_query))
            {
                    status = BindSortAndCountToEnhacedSearchQuery(
                                ref_lib_req_params, sql_prepared_stmt);
                    DIAG_LOG_INFO(g_dp_diag_segment_id, ("  BindSortAndCountToEnhacedSearchQuery status[%x]    ",status));
            }
        }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS BindSortAndCountToEnhacedSearchQuery(
                                    REF_LIB_REQUEST_PARAMS *ref_lib_req_params,
                                    sqlite3_stmt *sql_prepared_stmt)
{
    UBYTE sort_bind_index = 0;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    DIAG_DECLARE_FUNCTION(("BindSortAndCountToEnhacedSearchQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
        DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_OFFSET,
        ref_lib_req_params->query_locator_info.effective_offset)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_OFFSET : %x ",sql_status));
    }
    else if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
        DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_LIMIT,
        ref_lib_req_params->query_locator_info.effective_limit)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_LIMIT : %x ",sql_status));
    }
    else
    {
            if (ref_lib_req_params->sort_order[0].sort_dir == REF_LIB_SORT_DIR_ASC)
            {
                sort_bind_index = DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_SORT_ASC;
            }
            else if (ref_lib_req_params->sort_order[0].sort_dir == REF_LIB_SORT_DIR_DESC)
            {
                sort_bind_index = DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_SORT_DESC;
            }
            DIAG_LOG_INFO(g_dp_diag_segment_id,
                ("Bind sort : sort_bind_index[%d] sort_bind_value[%d] ",
                 sort_bind_index, ref_lib_req_params->sort_order[0].sort_item));

            if (SQLITE_OK != (sql_status = sqlite3_bind_int(sql_prepared_stmt,
                sort_bind_index, ref_lib_req_params->sort_order[0].sort_item)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Error in Enhanced search Bind sort : status[%x] bind_index[%d] sort_bind_value[%d] ",
                    sql_status, sort_bind_index, ref_lib_req_params->sort_order[0].sort_item));
            }
    }
    if(sql_status == SQLITE_OK)
    {
        status = DP_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


static SYSTEM_STATUS BindEnhancedSearchItemToCountQueryForPlanner(
                                        sqlite3_stmt *sql_prepared_stmt, UBYTE* search_string)
{
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    UBYTE dvb_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE spl_chars_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE *glob_search_string = NULL;
    UBYTE *bind_search_string = NULL;
    USHORT max_strlen = 0;
    NVRAM_GENERAL_SETTINGS  nvram_data = {0};

    DIAG_DECLARE_FUNCTION(("BindEnhancedSearchItemToCountQueryForPlanner"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(search_string != NULL)
    {
        max_strlen = (DPA_TEMP_STRING_LENGTH_256B * MAX_GLOB_CHAR_LEN);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("search string is NUll"));
        return status;
    }

    if(DP_API_STATUS_OK != (status = DPA_JSON_REF_HandleSearchStringSpecialCharacters(search_string,
                                        spl_chars_search_string, DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid parameter"));
    }
    /* Get box language */
    else if(OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("unable to get system settings"));
    }
    else if(!nvram_data.box_language.lang[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("box language not set"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding(&nvram_data.box_language,
                                                                           spl_chars_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B,
                                                                           dvb_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_UTIL_ConvertStringEncoding failed [0x%x] \n",status));
    }
    else if(NULL == (glob_search_string = (UBYTE*)DPA_JSON_Malloc(max_strlen)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for Ref Lib glob_search_string"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_ConvertSearchStringToGlobSearchString(dvb_search_string,
                                                glob_search_string, max_strlen)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in forming the Glob search string"));
    }
    else if(NULL == (bind_search_string = (UBYTE*)DPA_JSON_Malloc(max_strlen)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for Ref Lib bind_search_string"));
    }
    else if((sprintf((char *)bind_search_string, "*%s*", glob_search_string)) < 0)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in forming the search string"));
    }
    else if(SQLITE_OK != (sql_status = sqlite3_bind_text(sql_prepared_stmt,
        DPA_REF_PLANNER_ENHANCED_COUNT_QUERY_INDEX_STRING, (const char *)bind_search_string,
        strnlen_s((const char *)bind_search_string, max_strlen), SQLITE_TRANSIENT)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_TITLE[%x] ",sql_status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    if (NULL != bind_search_string)
    {
        DPA_JSON_Free(bind_search_string);
        bind_search_string = NULL;
    }

    if (NULL != glob_search_string)
    {
        DPA_JSON_Free(glob_search_string);
        glob_search_string = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS DPA_JSON_REF_ConvertSearchStringToGlobSearchString(UBYTE* input_string,
                                        UBYTE* output_string, USHORT output_string_max_len)

{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    USHORT        in_search_index = 0;
    USHORT        out_search_index=0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ConvertSearchStringToGlobSearchString"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /*please note that DIAG_LOG is not printing '%' charecter in the output log*/
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("input [%s] max out length [%d]",input_string,output_string_max_len));
    do
    {
        /*input and output pointers should not be same.*/
        if(input_string == output_string)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid parameter"));
            break;
        }
        memset_s(output_string, output_string_max_len, 0, output_string_max_len);

        for(in_search_index = 0,out_search_index = 0; input_string[in_search_index] != '\0' && out_search_index < output_string_max_len;
                                                      in_search_index++)
        {
            /*check output string boundry*/
            if(out_search_index >= output_string_max_len-1)
            {
                output_string[0] = '\0';
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("insufficient out buffer size. out_search_index [%d]",out_search_index));
                break;
            }
            else if(input_string[in_search_index] == 'a' || input_string[in_search_index] == 'A')
            {
                out_search_index += sprintf((char *)(output_string+out_search_index), "[ÁAáa]");
            }
            else if(input_string[in_search_index] == 'e' || input_string[in_search_index] == 'E')
            {
                out_search_index += sprintf((char *)(output_string+out_search_index),"[ÉEée]");
            }
            else if(input_string[in_search_index] == 'i' || input_string[in_search_index] == 'I')
            {
                out_search_index += sprintf((char *)(output_string+out_search_index),"[ÍIíi]");
            }
            else if(input_string[in_search_index] == 'o' || input_string[in_search_index] == 'O')
            {
                out_search_index += sprintf((char *)(output_string+out_search_index),"[ÓOóo]");
            }
            else if(input_string[in_search_index] == 'u' || input_string[in_search_index] == 'U')
            {
                out_search_index += sprintf((char *)(output_string+out_search_index),"[ÚUúu]");
            }
            else
            {
                if (input_string[in_search_index] >= 'A' && input_string[in_search_index] <= 'Z')
                {
                    out_search_index += sprintf((char *)(output_string+out_search_index), "[%c%c]",
                                                    input_string[in_search_index],(input_string[in_search_index] + 32));
                }
                else if(input_string[in_search_index] >= 'a' && input_string[in_search_index] <= 'z')
                {
                    out_search_index += sprintf((char *)(output_string+out_search_index), "[%c%c]",
                                                    input_string[in_search_index],(input_string[in_search_index] -32));
                }
                else
                {
                    out_search_index += sprintf((char *)(output_string+out_search_index), "[%c]", input_string[in_search_index]);
                }
            }
        }
        if(out_search_index < output_string_max_len)
        {
            output_string[out_search_index] = '\0';
            status = DP_API_STATUS_OK;
            /*please note that DIAG_LOG is not printing '%' charecter in the output log*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("output_string [%s]",output_string));
        }
        else
        {
            output_string[0] = '\0';
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("boundry error : out_search_index [%d]",out_search_index));
        }
    }while(FALSE);
    return status;
}

static SYSTEM_STATUS BindEnhancedSearchItemToDataQueryForPlanner(
                                        sqlite3_stmt *sql_prepared_stmt, UBYTE* search_string)
{
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    SQLITE3_STATUS sql_status = SQLITE_ERROR;
    UBYTE dvb_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE spl_chars_search_string[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE *glob_search_string = NULL;
    UBYTE *bind_search_string = NULL;
    USHORT max_strlen = 0;
    NVRAM_GENERAL_SETTINGS  nvram_data = {0};

    DIAG_DECLARE_FUNCTION(("BindEnhancedSearchItemToDataQueryForPlanner"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(search_string != NULL)
    {
        max_strlen = (DPA_TEMP_STRING_LENGTH_256B * MAX_GLOB_CHAR_LEN);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("search string is NUll"));
        return status;
    }

    if(DP_API_STATUS_OK != (status = DPA_JSON_REF_HandleSearchStringSpecialCharacters(search_string,
                                        spl_chars_search_string, DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid parameter"));
    }
    /* Get box language */
    else if(OK != STORAGE_API_GetGeneralSettings(&nvram_data))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("unable to get system settings"));
    }
    else if(!nvram_data.box_language.lang[0])
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("box language not set"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding(&nvram_data.box_language,
                                                                           spl_chars_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B,
                                                                           dvb_search_string,
                                                                           DPA_TEMP_STRING_LENGTH_256B)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_REF_UTIL_ConvertStringEncoding failed [0x%x] \n",status));
    }
    else if(NULL == (glob_search_string = (UBYTE*)DPA_JSON_Malloc(max_strlen)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for Ref Lib glob_search_string"));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_ConvertSearchStringToGlobSearchString(dvb_search_string,
                                                glob_search_string, max_strlen)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in forming the Glob search string"));
    }
    else if(NULL == (bind_search_string = (UBYTE*)DPA_JSON_Malloc(max_strlen)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for Ref Lib bind_search_string"));
    }
    else if((sprintf((char *)bind_search_string, "*%s*", glob_search_string)) < 0)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Error in forming the search string"));
    }
    else if(SQLITE_OK != (sql_status = sqlite3_bind_text(sql_prepared_stmt,
        DPA_REF_PLANNER_ENHANCED_DATA_QUERY_INDEX_STRING, (const char *)bind_search_string,
        strnlen_s((const char *)bind_search_string, max_strlen), SQLITE_TRANSIENT)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Error in DPA_REF_PLANNER_QUERY_INDEX_TITLE[%x] ",sql_status));
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    if (NULL != bind_search_string)
    {
        DPA_JSON_Free(bind_search_string);
        bind_search_string = NULL;
    }

    if (NULL != glob_search_string)
    {
        DPA_JSON_Free(glob_search_string);
        glob_search_string = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

