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
*  File Name           : dpa_json_ref_util.c
*  Author              : IB-REFugees team
*
*  Description         :
*
******************************************************************************/


/* CMCF Includes */
#include "diag_log.h"
#include <stdarg.h>
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "system_common.h"
#include "stdbool.h"
#include "systemconfig_common.h"
#include "systemstring.h"

#include <limits.h>
#include <stdlib.h>
#include <ctype.h>
/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "x37_common.h"
#include "xtvtypes.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apicagen.h"
#include "api_ffs.h"
#include "apisvm.h"
/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vws_ref_error.h"

#include "locator.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Inter module includes */
#include "sqlite3.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "signup_db.h"
#include "event_db.h"
#include "dp_internal.h"
#include "dp_db_util.h"
#include "dp_api.h"
#include "dpa_json.h"
#include "db_client_api.h"
#include "content_util.h"

#include "dpa_json_ref.h"
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_lib.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

typedef struct iso639lang_index
{
    ISO639 iso639;
    SYSTEMLANG_ISO639 *sys_lang;
    SYSTEMSTRING_Encoding encoding;
}ISO639LANG_INDEX;


/************* Static function declarations **********************************/
static FORBIDDEN_REASON GetInternalErrorCode(
                                    USHORT xtv_rec_failure_reason_code);

static SYSTEM_STATUS RemoveLocatorAndOffsetParams(
                                    DPA_JSON_REQUEST_PARAMS* url_query_params,
                                    UBYTE* out_url_query);

const ISO639LANG_INDEX f_box_lang_map[] = {
                        /*English*/           {{{'e','n','g'}},(SYSTEMLANG_ISO639 *)SYSTEMLANG_ISO639_ENGLISH,SYSTEMSTRING_ENCODING_ISO_8859_1},
                        /*Arabic*/            {{{'a','r','a'}},(SYSTEMLANG_ISO639 *)SYSTEMLANG_ISO639_NONE,SYSTEMSTRING_ENCODING_ISO_8859_6},
                        /*Spanish*/            {{{'s','p','a'}},(SYSTEMLANG_ISO639 *)SYSTEMLANG_ISO639_SPANISH,SYSTEMSTRING_ENCODING_ISO_8859_1}
};

/************* Static function definitions **********************************/

/*****************************************************************************
* Function Name : GetInternalErrorCode()
* Description   : Returns in REF mapping of an xtv failure reason code

* Returns       : Reason code
*****************************************************************************/
static FORBIDDEN_REASON GetInternalErrorCode(USHORT xtv_rec_failure_reason_code)
{
    FORBIDDEN_REASON reason = UNMAPPED;

    switch(xtv_rec_failure_reason_code)
    {
        /* Internal server error */
        case E_XREC_ERR_REASON_PFR_FAILURE:
        case E_XREC_ERR_UNREALIZE_FAIL:
        case E_XREC_ERR_REALIZE_FAIL:
        case E_XREC_ERR_SVL_FAIL:
        case E_XREC_ERR_SVL_INDEX_FAIL:
        case E_XREC_WARN_REASON_WRONG_TIMING:
        case E_XREC_WARN_REASON_TUNE_FAILED:
        case E_XREC_WARN_REASON_SERVICE_FAILED:
        case E_XREC_ERR_REASON_MW_SHUTDOWN:
        case E_XREC_WARN_REASON_RECORD_FAILED:
        case E_XREC_WARN_REASON_PROGRAM_FAILED:
        case E_XREC_WARN_REASON_STREAM_FAILED:
        case E_XREC_WARN_REASON_RECORD_STOPPED:
        case E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS:
        case E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE:
        case E_XREC_ERR_FILE_LOST:
        case E_XREC_ERR_FILE_CHOP:
        case E_XREC_WARN_REASON_WRONG_TIER_TABLE:
        case E_XREC_ERR_REASON_DISAPPEARED:
        case E_XREC_ERR_VOD_500_INTERNAL_SERVER_ERROR:
        case E_XREC_WARN_REASON_THERMAL_SHUTDOWN:
        case E_XREC_ERR_PMT_IS_NOT_AVAILABLE:
        case E_XREC_WARN_REASON_TUNER_DEVICE:
        case E_XREC_ERROR_UNKNOWN_SERVICE:
        case E_XREC_WARN_REASON_UNDERFLOW:
        case E_XREC_WARN_REASON_UNDERFLOW_RECOVERED:
        case E_XREC_ERR_REASON_START_FAILED:
        case E_XREC_ERR_REASON_CODEC_CONFIG_FAILED:
        case E_XREC_ERR_REASON_TUNER_CONFIG_FAILED:
        case E_XREC_ERR_REASON_FILE_SRC_CONFIG_FAILED:
        case E_XREC_ERR_REASON_DEMUX_INIT_FAILED:
        case E_XREC_ERR_REASON_XCONN_CONFIG_TIMEDOUT:
        case E_XREC_ERR_REASON_XCONN_RUN_TIMEDOUT:
        case E_XREC_ERR_REASON_REC_TRIGGER_FAILED_UNKNOWN:
        case E_XREC_ERR_REASON_XCONN_RUN_FAILED:
        case E_XREC_ERR_REASON_NO_DECODER:
        case E_XREC_ERR_REASON_MGW_NOT_RESPONDING:
        case E_XREC_ERR_REASON_MGW_COMMUNICATION_ERROR:
        case E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            reason = INT_SERVER_ERROR;
            break;
        /* Metadata missing*/
        case E_XREC_ERR_FILE_METADATA_WRONG_EVENT:
        case E_XREC_ERR_FILE_METADATA_WRONG_PACKET:
        case E_XREC_ERR_FILE_METADATA_WRONG_TIME:
        case E_XREC_ERR_FILE_METADATA_OUT_OF_ORDER:
        case E_XREC_ERR_FILE_METADATA_MISSING_EVENT:
        case E_XREC_ERR_FILE_METADATA_UNEXPECTED_EVENT:
        case E_XREC_ERR_FILE_METADATA_INVALID_PARAM:
            reason = METADATA_MISSING;
            break;
        /* Purchase Required */
        case E_XREC_ERR_VOD_402_PAYMENT_REQUIRED:
            reason = PURCHASE_IS_REQUIRED;
            break;
        /* Recording not authorized */
        case E_XREC_ERR_VOD_401_UNAUTHORIZED:
            reason = REC_NOT_AUTHORIZED;
            break;
        /* Storage not available */
        case E_XREC_ERR_REASON_NO_DISK:
        case E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED:
            reason = STORAGE_NOT_AVAILABLE;
            break;

        /* System not ready */
        case E_XREC_ERR_REASON_TIMEOUT:
        case E_XREC_ERR_REASON_TUNER_NOT_RELEASED:
        case E_XREC_ERR_REASON_DISK_CHECK:
        case E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE:
        case E_XREC_WARN_REASON_STOPPED_FOR_SCANNING:
            reason = SYSTEM_NOT_READY;
            break;

        /* Not Entitled */
        case E_XREC_WARN_REASON_CA_NORUN:
        case E_XREC_WARN_REASON_CA_STOPPED:
        case E_XREC_WARN_REASON_CA_NEED_CARD:
        case E_XREC_WARN_REASON_CA_NO_ALLOW:
        case E_XREC_WARN_REASON_CA_UNKNOWN:
        case E_XREC_WARN_REASON_CA_NO_PERMISSIONS:
        case E_XREC_ERR_IP_CA_SCRAMBLING_INFO:
        case E_XREC_WARN_REASON_CARD_REMOVED:
        case E_XREC_WARN_REASON_FEATURE_DISABLED:
        case E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
        case E_XREC_WARN_DRM_NOT_ENTITLED:
        case E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED:
        case E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED:
        case E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED:
        case E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
        case E_XREC_WARN_DRM_DOMAIN_RESTRICTED:
        case E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
        case E_XREC_WARN_DRM_SUBLICENSE_MISSING:
        case E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR:
        case E_XREC_WARN_DRM_ACCESS_DENIED:
        case E_XREC_WARN_DRM_CONCURRENCY_ERROR:
        case E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING:
        case E_XREC_WARN_DRM_SEC_DEVICE_ERROR:
        case E_XREC_WARN_DRM_LAUNCH_SDLL_FAIL:
        case E_XREC_WARN_DRM_MISSING_ACTIVATION_DATA:
        case E_XREC_WARN_DRM_NO_DEVICE_ERROR:
            reason = NOT_ENTITLED;
            break;
        default:
            reason = UNMAPPED;
            break;
    }
    return reason;
}

/*****************************************************************************
* Function Name : RemoveLocatorAndOffsetParams()
* Description   : Removes locator & offset params from the query params
* Returns       : DP_API_STATUS_OK
*****************************************************************************/
static SYSTEM_STATUS RemoveLocatorAndOffsetParams(
                                    DPA_JSON_REQUEST_PARAMS* url_query_params,
                                    UBYTE* out_url_query)
{
    UBYTE* url_query = url_query_params->query;
    UBYTE* temp_url_query = out_url_query;
    USHORT temp_url_query_length = url_query_params->query_length;
    UBYTE* token_str = NULL;
    USHORT src_index = 0, target_index = 0, token_pos = 0;
    BOOLEAN token_skipped = FALSE;
    int amb_count = 0;

    DIAG_DECLARE_FUNCTION(("RemoveLocatorAndOffsetParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (url_query == NULL || temp_url_query_length == 0)
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,
            (" As query is empty, no need to do anything "));
        return DP_API_STATUS_OK;
    }

    /* 1. copy the query params to temp_url_query skipping the locator */
    if(EOK == strstr_s((char*) url_query, (rsize_t)temp_url_query_length, (const char*)"locator",
                                          strlen((const char*)"locator"), (char**)&token_str))
    {
        if(token_str != NULL)
        {
            token_pos = (USHORT) (token_str - url_query);
            while(src_index < temp_url_query_length)
            {
                if(target_index < token_pos || token_skipped == TRUE)
                {
                    temp_url_query[target_index++] = url_query[src_index++];
                }

                if(src_index >= token_pos)
                {
                    if(url_query[src_index] != '&' && token_skipped == FALSE)
                    {
                        src_index++;
                    }
                    else
                    {
                        token_skipped = TRUE;
                    }

                }
            }
            /* Remove the trailing '&' characters */
            while(temp_url_query[target_index-1] == '&') target_index--;
            temp_url_query[target_index] = 0;
        }
    }
    else
    {
        /* on failure (fail to find 'locator') copy the query */
        strcpy_s((char*)temp_url_query, temp_url_query_length, (const char*) url_query);
    }


    /* 2. copy the query params to temp_url_query in place skipping the offset */
    token_skipped = FALSE;
    src_index = 0;
    target_index = 0;
    token_pos = 0;
    if(EOK == strstr_s((char*) temp_url_query, (rsize_t)temp_url_query_length, (const char*)"offset",
                                          strlen((const char*)"offset"), (char**)&token_str))
    {
        if(token_str != NULL)
        {
            token_pos = (USHORT) (token_str - temp_url_query);
            while(src_index < temp_url_query_length)
            {
                if(target_index < token_pos || token_skipped == TRUE)
                {
                    temp_url_query[target_index++] = temp_url_query[src_index++];
                }
                if(src_index >= token_pos)
                {
                    if(temp_url_query[src_index] != '&' && token_skipped == FALSE)
                    {
                        src_index++;
                    }
                    else
                    {
                        token_skipped = TRUE;
                    }
                }
            }
            /* Remove the trailing '&' characters */
            while(temp_url_query[target_index-1] == '&') target_index--;
            temp_url_query[target_index] = 0;
        }
    }

    /* Remove leading '&' characters */
    temp_url_query_length = strlen((const char*)temp_url_query);
    src_index = 0;
    /* count leading '&' */
    while(src_index < temp_url_query_length)
    {
        if(temp_url_query[src_index++] != '&') break;
        amb_count++;
    }
    src_index = amb_count;
    target_index = 0;
    while(src_index < temp_url_query_length)
    {
        /* copy other characters */
        temp_url_query[target_index++] = temp_url_query[src_index++];
    }
    temp_url_query[target_index] = 0;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}


/************* Global function definitions **********************************/

/*****************************************************************************
 *  Function Name : DPA_JSON_REF_IsValidRequest
 *****************************************************************************/
 /*!
 *  \brief Function for input validation
 *
 *  \param[IN] request_params: input params
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
BOOLEAN DPA_JSON_REF_IsValidRequest(DPA_JSON_REQUEST_PARAMS *request_params)
{
    BOOLEAN is_valid = TRUE;

    /*Mandatory params validation, In DP we will support only GET http methods*/
    if( !(request_params) ||
        !(request_params->path) ||
        !(request_params->path_length > 0) ||
        !(request_params->method_code == HTTP_GET) ||
        !(request_params->response_callback) ||
        !(request_params->user_data))
    {
        is_valid = FALSE;
    }

    return is_valid;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_InitJSONResponse()
* Description   : Initiates JSON response object

* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_InitJSONResponse(VWS_JSON_Context_t *json_resp,
                                            DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_InitJSONResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_Context_Init failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb   = request_params->response_callback;
        json_resp->userData = request_params->user_data;

        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_TermJSONResponse()
* Description   : Terminates JSON response object

* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_TermJSONResponse(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt)
{
     SYSTEM_STATUS status = DP_API_STATUS_OK;

     DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_TermJSONResponse"));
     DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(SYSTEM_STATUS_IS_OK(status = DPA_JSON_Free(sql_stmt)))
    {
        sql_stmt = NULL;
    }

    if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_Context_Term Failed "));
        status = DP_API_STATUS_NOT_OK;
    }

     DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
     return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_ValidateLocatorLimitOffsetParams()
* Description   : Adds number of records to the sql query
* Returns       : status
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ValidateLocatorLimitOffsetParams
                        (REF_QUERY_LOCATOR_INFO *locator_info)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    int start = 0;
    USHORT abs_offset = (USHORT)(abs(locator_info->offset));

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_ValidateLocatorLimitOffsetParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    start = locator_info->locator + locator_info->offset;
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_REF_ValidateLocatorLimitOffsetParams : \
                     locator[%d] limit[%d] offset[%d] start[%d]",
                    locator_info->locator, locator_info->limit, locator_info->offset, start));

    if(locator_info)
    {
        if((abs_offset > REF_MAX_PAGE_ITEMS_COUNT) ||
           ((start >= locator_info->total_items && locator_info->total_items != 0)
           || start < 0 || start > USHRT_MAX) || (locator_info->locator < 0 ||
           (locator_info->locator >= locator_info->total_items && locator_info->total_items != 0)) ||
           (locator_info->limit > REF_MAX_PAGE_ITEMS_COUNT))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
            locator_info->effective_offset = locator_info->locator + locator_info->offset;
            locator_info->effective_limit = locator_info->limit;
            /* Handle no matching data found case => http 204 case */
            if(start >= locator_info->total_items || locator_info->total_items == 0)
            {
                status = DP_API_STATUS_SUCCESS_NO_DATA;
            }
        }
    }
    else
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_ValidateLocatorLimitOffsetParams : failed [0x%x]",status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_Planner_ExecuteQuery()
* Description   : executes passed sql query on planner DB and calls
*                 passed callback for each recrod

* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_Planner_ExecuteQuery(UBYTE *sql_stmt,
                sqlite3_callback sqlite_clbk, void *clbk_params)
{

    PVRDB_SQL_HANDLE* sql_handle = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_Planner_ExecuteQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ((!sql_stmt) || (!sqlite_clbk) )
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid params"));
        return DP_API_STATUS_NOT_OK;
    }

    if (DVR_SYSTEM_MODE_LIVE == DBP_GetCurrentSystemMode())
    {
        status =  DP_DB_AcquireReminderReadHandle(&sql_handle);
    }
    else
    {
        status = DP_DB_AcquirePvrSignupReadHandle(&sql_handle);
    }

    if (NULL == sql_handle || (NULL == sql_handle->db_read_handle))
    {
         DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Planner/signUp db handle is not available [0x%x]",status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        return status;
    }

    if(SQLITE_OK != sqlite3_exec(sql_handle->db_read_handle,
                                        (const char *)sql_stmt,
                                        sqlite_clbk,
                                        (void *)clbk_params,
                                        NULL))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("sqlite3_exec() Failed the database : reason [%s]",
                     sqlite3_errmsg(sql_handle->db_read_handle)));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DP_DB_ReleaseReadHandle(PVRDB_DB_TYPE_PLANNER, sql_handle);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_UTIL_AddParentalRatingToJSON(uint32_t rating_value,
                                VWS_JSON_Context_t *json_resp)
{
    UBYTE rating_name[MAX_TEMP_STR_LENGTH] = {};
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_UTIL_GetParentalRating"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("json_resp is NULL"));
        return DP_API_STATUS_NOT_OK;
    }

    if (SYSTEM_STATUS_IS_OK(DPA_DB_GetParentalRatingValues(rating_value, (char *)rating_name)))
    {
        VWS_JSON_AddItem(json_resp, (const char *)JSON_REF_KEYWORD_PARENTAL_RATING);
        VWS_JSON_StartObject(json_resp);
        VWS_Format_String_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_NAME, (const char *)rating_name);
        VWS_Format_Uint32_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_VALUE, rating_value);
        VWS_JSON_EndObject(json_resp);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_UTIL_AddContentFlagsToJSON(uint32_t content_flags,
                                UBYTE *oppv_text,VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    BOOLEAN is_catchUpAvailable = FALSE;
    BOOLEAN is_restartAvailable = FALSE;
    BOOLEAN is_cdvrRecordable = FALSE;
    BOOLEAN is_oppv = FALSE;
    ULONG oppv_value = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_UTIL_AddContentFlagsToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("json_resp is NULL"));
        return DP_API_STATUS_NOT_OK;
    }

    is_catchUpAvailable=(content_flags & BIT_EVENT_FLAGS_CATCHUP_AVAILABLE_MASK)? TRUE : FALSE;
    is_restartAvailable=(content_flags & BIT_EVENT_FLAGS_RESTART_AVAILABLE_MASK)? TRUE : FALSE;
    is_cdvrRecordable=(content_flags & BIT_EVENT_FLAGS_NPVR_AVAILABLE_MASK)? TRUE : FALSE;

    if(NULL != oppv_text)
    {
        oppv_value = atoi((const char *)oppv_text);
        if(oppv_value == (ULONG)TRUE)
        {
            is_oppv = TRUE;
        }
    }

    /* Create array of (string, value) */
    VWS_JSON_AddItem(json_resp, (const char *)JSON_REF_KEYWORD_CONTENT_FLAGS);
    VWS_JSON_StartArray(json_resp);

    /* is_catchUpAvailable */
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG_CATCHUP);
    VWS_Format_Bool_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_VALUE, is_catchUpAvailable);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_AddItem(json_resp, NULL);

    /* is_restartAvailable */
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG_RESTART);
    VWS_Format_Bool_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_VALUE, is_restartAvailable);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_AddItem(json_resp, NULL);

    /* is_cdvrRecordable */
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG_CDVR_RECORD);
    VWS_Format_Bool_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_VALUE, is_cdvrRecordable);
    VWS_JSON_EndObject(json_resp);
    VWS_JSON_AddItem(json_resp, NULL);

    /* is_oppv */
    VWS_JSON_StartObject(json_resp);
    VWS_Format_String_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG, (const char *)JSON_REF_KEYWORD_CONTENT_FLAG_OPPV);
    VWS_Format_Bool_Property_To_JSON(json_resp, (const char *)JSON_REF_KEYWORD_VALUE, is_oppv);
    VWS_JSON_EndObject(json_resp);

    VWS_JSON_EndArray(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}



SYSTEM_STATUS DPA_JSON_REF_UTIL_FormTargetDevices(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {'\0'};  /* STB Id, which is normally considered as device id */

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_UTIL_FormTargetDevices"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("json_resp is NULL"));
        return DP_API_STATUS_NOT_OK;
    }

    status = VWSS_UTIL_GetDeviceId( (UBYTE *)(device_id));

    if (VWSS_API_STATUS_OK == status)
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, JSON_REF_KEYWORD_TARGETDEVICES)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_AddItem"));
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_StartArray."));
        }
        /* TODO: need to populate array to target devices */
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddString(json_resp,(const char *)device_id)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_AddString."));
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWS_JSON_EndArray."));
        }
        status = DP_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("VWSS_UTIL_GetDeviceId failed"));
    }
    return status;
}

void DPA_JSON_REF_FormErrorJson(VWS_JSON_Context_t *json_resp,
                                  SYSTEM_STATUS status)
{
    UBYTE error_id[MAX_ERROR_ID_LENGTH] = HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR;
    UBYTE error_text[MAX_ERROR_TEXT_LENGTH] = HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR;
    VWS_REF_ERROR_INFO err_info = {};
    char *error_msg[1]= {};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_FormErrorJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("json_resp is NULL"));
        return;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("STATUS [0x%x]", status));
    error_msg[0] = (char*)error_text;
    err_info.err_id = (char *)error_id;
    err_info.err_msg = error_msg;

    switch(status)
    {
        case DP_API_STATUS_NOT_OK:
        case DP_API_STATUS_INTERNAL_SERVER_ERROR:
            VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_500);
            strcpy_s((char *)err_info.err_id, MAX_ERROR_ID_LENGTH, HTTP_500_ERROR_ID_INTERNAL_SERVER_ERROR);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_500_ERROR_TEXT_INTERNAL_SERVER_ERROR);
            break;
        case DP_API_STATUS_INVALID_PARAMETER:
            VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_400);
            strcpy_s((char *)err_info.err_id, MAX_ERROR_ID_LENGTH, HTTP_400_ERROR_ID_BAD_REQUEST);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_400_ERROR_TEXT_BAD_REQUEST);
            break;
        case DP_API_STATUS_NO_DATA:
        case DP_API_STATUS_RESOURCE_DOES_NOT_EXIST: /* Error 404 planner db not available/Live mode */
            VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_404);
            strcpy_s((char *)err_info.err_id, MAX_ERROR_ID_LENGTH, HTTP_404_ERROR_ID_RESOURCE_NOT_FOUND);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_404_ERROR_TEXT_RESOURCE_NOT_FOUND);
            break;
        case DP_API_STATUS_UNSUPPORTED_METHOD:
            VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_405);
            strcpy_s((char *)err_info.err_id, MAX_ERROR_ID_LENGTH, HTTP_405_ERROR_ID_METHOD_NOT_ALLOWED);
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, HTTP_405_ERROR_ID_METHOD_NOT_ALLOWED);
            break;
        case DP_API_STATUS_SUCCESS_NO_DATA:
            VWS_JSON_Set_Http_Status(json_resp, HTTP_STATUS_CODE_204);
            /* TODO: temporary change till fix found for issue: Unable to send response with empty body */
            strcpy_s((char *)err_info.err_id, MAX_ERROR_ID_LENGTH, "NO CONTENT");
            strcpy_s((char *)error_text, MAX_ERROR_TEXT_LENGTH, "No matching content found");
        break;

        default:
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("status not handled : 0x%x", status));
            break;
    }

    /* As of now length hard coded for 1, needs to be enhanced once spec has multiple errors */
    err_info.err_msg_len = 1;
    VWS_Format_REF_Error_To_JSON(json_resp, &err_info);
}


/*****************************************************************************
* Function Name : DPA_JSON_REF_AddRecordStopReasonCode()
* Description   : Get and add the XTV record failure reason code for the given reason code

* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddRecordStopReasonCode(VWS_JSON_Context_t* json_resp, USHORT reason_code)
{
    UBYTE reason[DPA_TEMP_STRING_LENGTH_256B] = {0};
    FORBIDDEN_REASON int_reason;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddRecordStopReasonCode"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (json_resp)
    {
        int_reason = GetInternalErrorCode(reason_code);
        switch (int_reason)
        {
            case METADATA_MISSING:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_ID_METADATA_MISSING);
                break;
            case PURCHASE_IS_REQUIRED:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_ID_PURCHASE_REQUIRED);
                break;
            case REC_NOT_AUTHORIZED:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_ID_RECORDING_NOT_AUTHORIZED);
                break;
            case STORAGE_NOT_AVAILABLE:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_ID_STORAGE_NOT_AVAILABLE);
                break;
            case SYSTEM_NOT_READY:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_ID_SYSTEM_NOT_READY);
                break;
            case NOT_ENTITLED:
                sprintf((char *)reason, "%s", (const char *)HTTP_401_ERROR_ID_NOT_ENTITLED);
                break;
            case INT_SERVER_ERROR:
            case UNMAPPED:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_ID_INTERNAL_SERVER_ERROR);
                break;
            default:
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Unknown reason code"));
                break;
        }
        VWS_JSON_AddString(json_resp, (char*)reason);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("json_resp is NULL"));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddRecordStopReasonMessage()
* Description   : Get and add the XTV record failure reason message for the given reason code

* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddRecordStopReasonMessage(VWS_JSON_Context_t* json_resp, USHORT reason_code)
{
    UBYTE reason[DPA_TEMP_STRING_LENGTH_256B] = {0};
    FORBIDDEN_REASON int_reason = UNMAPPED;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddRecordStopReasonMessage"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (json_resp)
    {
        int_reason = GetInternalErrorCode(reason_code);
        switch (int_reason)
        {
            case METADATA_MISSING:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_TEXT_METADATA_MISSING);
                break;
            case PURCHASE_IS_REQUIRED:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_TEXT_PURCHASE_REQUIRED);
                break;
            case REC_NOT_AUTHORIZED:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_TEXT_RECORDING_NOT_AUTHORIZED);
                break;
            case STORAGE_NOT_AVAILABLE:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_TEXT_STORAGE_NOT_AVAILABLE);
                break;
            case SYSTEM_NOT_READY:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_TEXT_SYSTEM_NOT_READY);
                break;
            case NOT_ENTITLED:
                sprintf((char *)reason, "%s", (const char *)HTTP_401_ERROR_TEXT_NOT_ENTITLED);
                break;
            case INT_SERVER_ERROR:
            case UNMAPPED:
                sprintf((char *)reason, "%s", (const char *)HTTP_403_ERROR_TEXT_INTERNAL_SERVER_ERROR);
                break;
            default:
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Unknown reason code"));
                break;
        }
        VWS_JSON_AddString(json_resp, (char *)reason);
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("json_resp is NULL"));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddRecordDownloadStateToJSON
* Description   : Fills the recording/downloading state
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddRecordDownloadStateToJSON(USHORT record_booking_state,
                                const char* state_item_name, VWS_JSON_Context_t *json_resp)
{
    switch(record_booking_state)
    {
        case DBP_BOOKING_STATUS_BOOKED:
        case DBP_BOOKING_STATUS_STARTING:
            VWS_Format_String_Property_To_JSON(json_resp,
                state_item_name, DPA_REF_LIB_STATE_NOT_STARTED_VALUE);
        break;

        case DBP_BOOKING_STATUS_IN_PROGRESS:
        case DBP_BOOKING_STATUS_ENDING:
            VWS_Format_String_Property_To_JSON(json_resp,
                state_item_name, DPA_REF_LIB_STATE_IN_PROGRESS_VALUE);
        break;

        case DBP_BOOKING_STATUS_ENDED:
            VWS_Format_String_Property_To_JSON(json_resp,
                state_item_name, DPA_REF_LIB_STATE_ENDED_VALUE);
        break;

        case DBP_BOOKING_STATUS_SUSPENDED:
            VWS_Format_String_Property_To_JSON(json_resp,
                state_item_name, DPA_REF_LIB_STATE_SUSPENDED_VALUE);
        break;

        default:
            VWS_Format_String_Property_To_JSON(json_resp,
                state_item_name, DPA_REF_LIB_STATE_FAILED_VALUE);
    }
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddContentStateToJSON
* Description   : Fills recording/download content state
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddContentStateToJSON(USHORT record_content_state,
                                const char* content_state_item_name, VWS_JSON_Context_t *json_resp)
{
    switch(record_content_state)
    {
        case DBP_CONTENT_STATUS_NO_CONTENT:
            VWS_Format_String_Property_To_JSON(json_resp,
                content_state_item_name, DPA_REF_LIB_CONTENT_STATE_EMPTY_VALUE);
        break;

        case DBP_CONTENT_STATUS_PARTIAL:
            VWS_Format_String_Property_To_JSON(json_resp,
                content_state_item_name, DPA_REF_LIB_CONTENT_STATE_PARTIAL_VALUE);
        break;

        case DBP_CONTENT_STATUS_ALL:
            VWS_Format_String_Property_To_JSON(json_resp,
                content_state_item_name, DPA_REF_LIB_CONTENT_STATE_COMPLETE_VALUE);
        break;

        default:
            VWS_Format_String_Property_To_JSON(json_resp,
                content_state_item_name, DPA_REF_LIB_CONTENT_STATE_EMPTY_VALUE);
    }
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddEventBookingTypeToJSON()
* Description   : Add event booking type
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddEventBookingTypeToJSON(USHORT booking_type, VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddEventBookingTypeToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (DBP_BOOKING_TYPE_SERIES == (booking_type & DBP_BOOKING_TYPE_SERIES))
    {
        VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_SEASON_VALUE);
    }
    else if (DBP_BOOKING_TYPE_EXPLICIT == (booking_type & DBP_BOOKING_TYPE_EXPLICIT))
    {
        VWS_Format_String_Property_To_JSON(json_resp,
                       JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);
    }
    else if (DBP_BOOKING_TYPE_PUSH == (booking_type & DBP_BOOKING_TYPE_PUSH))
    {
        VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_VOD_VALUE);
    }
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
    else if (DBP_BOOKING_TYPE_REMBOOK_OPERATOR_INITIATED == (booking_type & DBP_BOOKING_TYPE_REMBOOK_OPERATOR_INITIATED))
    {
        VWS_Format_String_Property_To_JSON(json_resp,
                               JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_REMOTE_OPERATOR_VALUE);
    }
#endif
    else
    {
        VWS_Format_String_Property_To_JSON(json_resp,
                                       JSON_FIELD_REF_LIB_PLANNER_BOOKING_TYPE, DPA_REF_LIB_BOOKING_TYPE_EVENT_VALUE);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}
/*****************************************************************************
* Function Name : DPA_JSON_REF_AddTranscodeErrorReasonToJSON()
* Description   : Add transcode error reason
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddTranscodeErrorReasonToJSON(USHORT transcode_error_reason, VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddTranscodeErrorReasonToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(transcode_error_reason)
    {
        case TRANSCODE_ERR_SOURCE_FAILED:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_SOURCE_FAILED);
            break;

        case TRANSCODE_ERR_SOURCE_NOT_FOUND:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_SOURCE_NOT_FOUND);
            break;

        case TRANSCODE_ERR_CONTENT_NOT_AUTHORISED :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_CONTENT_NOT_AUTHORISED);
            break;

        case TRANSCODE_ERR_NO_PROGRAM_INFO:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_NO_PROGRAM_INFO);
            break;

        case TRANSCODE_ERR_DRM_LICENSE_LOCALIZATION_ERROR:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DRM_LICENSE_LOCALIZATION_ERROR);
            break;

        case TRANSCODE_ERR_DRM_LICENSE_CONTENT_NOT_ENTITLED :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DRM_LICENSE_CONTENT_NOT_ENTITLED);
            break;

        case TRANSCODE_ERR_DRM_LICENSE_CONTENT_EXPIRED:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DRM_LICENSE_CONTENT_EXPIRED);
            break;

        case TRANSCODE_ERR_DRM_LICENSE_PLAYBACK_NOT_ALLOWED:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DRM_LICENSE_PLAYBACK_NOT_ALLOWED);
            break;

        case TRANSCODE_ERR_DRM_LICENSE_TEMPLATE_MISSING :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DRM_LICENSE_TEMPLATE_MISSING);
            break;

        case TRANSCODE_ERR_DISK_READ_FAILED:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DISK_READ_FAILED);
            break;

        case TRANSCODE_ERR_DISK_WRITE_FAILED:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DISK_WRITE_FAILED);
            break;

        case TRANSCODE_ERR_DEVICE_FAILED :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_DEVICE_FAILED);
            break;

        case TRANSCODE_ERR_MW_SHUTDOWN :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_MW_SHUTDOWN);
            break;

        case TRANSCODE_ERR_UNKNOWN :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_UNKNOWN);
            break;

        case TRANSCODE_ERR_CA_DESCRAMBLING_NOT_ALLOWED :
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_CONTENT_NOT_AUTHORISED);
            break;

        default:
            VWS_Format_String_Property_To_JSON(json_resp,
                            JSON_REF_TRANSCODE_ERROR,
                            TRANSCODE_ERR_REASON_UNKNOWN);
            break;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}
/*****************************************************************************
* Function Name : DPA_JSON_REF_AddTranscodeBookingStatusToJSON()
* Description   : Add transcoding booking status
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddTranscodeBookingStatusToJSON(USHORT transcode_booking_status,VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddTranscodeBookingStatusToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(transcode_booking_status)
    {
        case E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_TRANSCODE_STATE,
                DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_BOOKED);
            break;

        case E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE:
        case E_XTRANSCODE_BOOKING_STATUS_TRANSCODING :
        case E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_TRANSCODE_STATE,
                DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_TRANSCODING);
            break;

        case E_XTRANSCODE_BOOKING_STATUS_ENDED :
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_TRANSCODE_STATE,
                DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_COMPLETED);
            break;

        case E_XTRANSCODE_BOOKING_STATUS_SUSPENDED:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_TRANSCODE_STATE,
                DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_SUSPENDED);
            break;

        default:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_TRANSCODE_STATE,
                DPA_REF_LIB_TRANSCODE_BOOKING_STATUS_FAILED);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Unknown Booking Status"));
            break;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}
/*****************************************************************************
* Function Name : DPA_JSON_REF_AddTranscodingContentStateToJSON()
* Description   : Add transcode content state
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddTranscodingContentStateToJSON(USHORT transcode_content_state,VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddTranscodingContentStateToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch(transcode_content_state)
    {
        case E_XCONTENT_STATUS_NO_CONTENT:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_CONTENT_STATE,
                DPA_REF_LIB_TRANSCODE_CONTENT_STATE_EMPTY);
            break;

        case E_XCONTENT_STATUS_PARTIAL:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_CONTENT_STATE,
                DPA_REF_LIB_TRANSCODE_CONTENT_STATE_PARTIAL);
            break;

        case E_XCONTENT_STATUS_ALL :
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_CONTENT_STATE,
                DPA_REF_LIB_TRANSCODE_CONTENT_STATE_COMPLETE);
            break;

        default:
            VWS_Format_String_Property_To_JSON(json_resp,
                JSON_REF_TRANSCODE_CONTENT_STATE,
                DPA_REF_LIB_TRANSCODE_CONTENT_STATE_EMPTY);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Unknown content state"));
            break;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddReminderStateToJSON()
* Description   : Add reminder state
* Returns       : void
*****************************************************************************/
void DPA_JSON_REF_AddReminderStateToJSON(USHORT reminder_shown, VWS_JSON_Context_t *json_resp)
{
    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddReminderStateToJSON"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    VWS_Format_String_Property_To_JSON(json_resp,
            DPA_REF_LIB_REMINDER_STATE_VALUE,
            (reminder_shown ?
                DPA_REF_LIB_REMINDER_STATE_REMINDED_VALUE
                : DPA_REF_LIB_REMINDER_STATE_BOOKED_VALUE));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_AddGenreToJson()
* Description   : Form Genre json list on providing genere value. Genere value can
*                 be single genere or multiple genre values separated using commas.
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_AddGenreToJson(VWS_JSON_Context_t *json_resp,UBYTE *genre_buffer)
{
    UBYTE genre_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE sub_genre_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_256B] = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG genre = 0;
    ULONG sub_genre = 0;
    ULONG genre_buffer_len = 0;
    USHORT genre_idx =0;
    rsize_t genre_str_maxlen = DPA_TEMP_STRING_LENGTH_256B;
    char* p2str = NULL;
    UBYTE* genre_val = NULL;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddGenreToJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(genre_buffer && json_resp)
    {
        genre_buffer_len = strnlen_s((const char*)genre_buffer,DPA_TEMP_STRING_LENGTH_256B);
        strncpy_s((char*)temp_str, DPA_TEMP_STRING_LENGTH_256B, (const char*)genre_buffer, genre_buffer_len);
        genre_val = (UBYTE *)strtok_s((char*)temp_str, (rsize_t *)&genre_str_maxlen, COMMA, &p2str);
        if(genre_val && genre_str_maxlen)
        {
            VWS_JSON_AddItem(json_resp, JSON_REF_FLD_GENRES);
            VWS_JSON_StartArray(json_resp);
            do
            {
                if(genre_idx)
                {
                    VWS_JSON_AddItem(json_resp, NULL);
                }
                genre = (USHORT)atoi((const char*)genre_val);
                status = DPA_DB_GetGenreValues((uint32_t)genre, (uint32_t)sub_genre, (char *)genre_str, (char *)sub_genre_str);
                VWS_JSON_StartObject(json_resp);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_GENREID, (const char*)genre_val);
                VWS_Format_String_Property_To_JSON(json_resp, JSON_REF_FLD_GENRE_NAME, (const char*)genre_str);
                VWS_JSON_EndObject(json_resp);
                genre_idx++;
                genre_val = (UBYTE *)strtok_s(NULL, (rsize_t *)&genre_str_maxlen, COMMA, &p2str);
            }while(genre_val);

            VWS_JSON_EndArray(json_resp);
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid input parameters"));
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_GetVideoFormat()
* Description   : Forms video format string(sd, hd, 3d, 4k) depending on
                  servicetype/resoltion and fills out param
* Returns       : DP_API_STATUS_NOT_OK/DP_API_STATUS_OK
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_GetVideoFormat(USHORT service_type,
                        USHORT resolution, UBYTE *video_format)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    XSTREAM_DEFINITION_TYPE res_type = XSTREAM_DEFINITION_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_MapServiceTypeToResolution"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!video_format)
        return DP_API_STATUS_NOT_OK;

    if(SRVC_TYPE_NDS_ALL_TYPES != service_type)
    {
        switch(service_type)
        {
            case SRVC_TYPE_DIGITAL_TV:
            case SRVC_TYPE_MOSAIC:
            case SRVC_TYPE_AVC_SD_DIGITAL_TV:
                res_type = XSTREAM_DEFINITION_TYPE_VIDEO_SD;
                break;

            case SRVC_TYPE_AVC_HD_DIGITAL_TV:
            case SRVC_TYPE_MPEG2_HD_DIGITAL_TV:
                res_type = XSTREAM_DEFINITION_TYPE_VIDEO_HD;
                break;

            case SRVC_TYPE_3D_HD_DIGITAL_TV:
                res_type = XSTREAM_DEFINITION_TYPE_VIDEO_3D;
                break;

            case SRVC_TYPE_HEVC_DIGITAL_TV:
                res_type = XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K;
                break;

            default:
                DIAG_LOG_ERROR(g_dp_diag_segment_id,
                    ("Service Type not mapped to Resolution"));
                break;
        }
    }
    else if (XSTREAM_DEFINITION_TYPE_UNDEF != resolution)
    {
        res_type = resolution;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Inavlid Service Type and Resolution"));
    }

    if(XSTREAM_DEFINITION_TYPE_UNDEF != res_type)
    {
        status = DPA_DB_GetVideoFormatValues((uint32_t)res_type,
                            (char *)video_format);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_GetGroupIdAndCollectionTypeFromCrid
                                        (_in_ UBYTE *crid,
                                        _out_ ULONG *group_id,
                                        _out_ XTV_COLLECTION_TYPE *collection_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE ptr_position = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_GetGroupIdAndCollectionTypeFromCrid"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!crid || !group_id || !collection_type)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid parameters passed"));
        return status;
    }

    if (crid[8] == 'S')
    {
        status = DP_API_STATUS_OK;
        *collection_type = XTV_COLLECTION_TYPE_SERIES;
        ptr_position = 15; /* Group Id starts from 15th index in the buf for SERIES */
    }
    else if (crid[8] == 'P')
    {
        status = DP_API_STATUS_OK;
        *collection_type = XTV_COLLECTION_TYPE_XPUSH;
        ptr_position = 13; /* Group Id starts from 13th index in the buf for XPUSH */
    }

    if (status == DP_API_STATUS_OK)
    {
        sscanf((const char *)&(crid[ptr_position]),
                "%08lu", group_id);

        DIAG_LOG_INFO(g_dp_diag_segment_id,("ExtractGroupIdAndCollectionTypeFromCrid: ",
            "group_id[%ld] coll_type[%d] dp_status[%x]",
                  *group_id, *collection_type, status));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_CreateCridFromGroupId(UBYTE *signup_crid,
                            ULONG group_id, XTV_COLLECTION_TYPE collection_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_CreateCridFromGroupId"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch (collection_type)
    {
        case XTV_COLLECTION_TYPE_SERIES:
            sprintf((char*)signup_crid, "%s%lu",DP_CRID_SERIES_START, group_id);
            status = DP_API_STATUS_OK;
        break;
#ifdef FEATURE_XPUSH
        case XTV_COLLECTION_TYPE_XPUSH:
            sprintf((char*)signup_crid, "%s%lu",DP_CRID_XPUSH_START, group_id);
            status = DP_API_STATUS_OK;
        break;
#endif
        default:
            DIAG_LOG_ERROR(g_dp_diag_segment_id,(
                "DPA_JSON_REF_CreateCridFromGroupId failed for group_id[%ld] and type[%d]",
                    group_id, collection_type));
            break;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

SYSTEM_STATUS DPA_JSON_REF_AddLocatorDetails(VWS_JSON_Context_t *json_resp,
                             REF_QUERY_LOCATOR_INFO *query_locator_info,
                             USHORT count)
{
    UBYTE temp_str[DPA_TEMP_STRING_LENGTH_64B] = {0};
    USHORT locator_start = 0;
    USHORT locator_end = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddLocatorDetails"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!query_locator_info || !json_resp)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" DPA_JSON_REF_AddLocatorDetails : Invalid data "));
        return DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    locator_start = query_locator_info->locator + query_locator_info->offset;
    locator_end = locator_start + count - 1;

    VWS_JSON_AddItem(json_resp, JSON_FIELD_REF_LOCATOR);

    VWS_JSON_StartObject(json_resp);

    sprintf((char*) temp_str, "%hu",  locator_start );
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LOCATOR_START, (const char*)temp_str);

    sprintf((char*) temp_str, "%hu",  locator_end );
    VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_REF_LOCATOR_END, (const char*)temp_str);

    VWS_JSON_EndObject(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return DP_API_STATUS_OK;
}

SYSTEM_STATUS DPA_JSON_REF_AddLinkDetails(VWS_JSON_Context_t *json_resp,
                             REF_QUERY_LOCATOR_INFO *query_locator_info,
                             DPA_JSON_REQUEST_PARAMS* url_query_params,
                             USHORT count)
{
    UBYTE* url_path = NULL;
    UBYTE* url_query = NULL;
    UBYTE* temp_str = NULL;
    UBYTE* temp_url_query = NULL;
    USHORT temp_len = 0;
    USHORT temp_url_query_length = 0;
    /* Temporary variables for calculating the next page links */
    int locator_start = 0;
    int page_locator_start = 0;
    int offset = 0;
    int locator = 0;
    int limit = 0;
    ULONG total_items = 0;
    SYSTEM_STATUS status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_AddLinkDetails"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!query_locator_info || !json_resp || !url_query_params)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            (" DPA_JSON_REF_AddLinkDetails : Invalid data "));
        return status;
    }

    /* Setting prerequites before starting the operation */
    url_path = url_query_params->path;
    url_query = url_query_params->query;
    temp_len = url_query_params->path_length + url_query_params->query_length +
                      DPA_TEMP_STRING_LENGTH_64B;
    temp_url_query_length = url_query_params->query_length;

    total_items = query_locator_info->total_items;
    offset = query_locator_info->offset;
    locator = query_locator_info->locator;
    limit = query_locator_info->limit;

    /* _links */
    VWS_JSON_AddItem(json_resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(json_resp); /* start _links object */

    /*  self */
    temp_str = (UBYTE*) DPA_JSON_Malloc(temp_len+1);
    if (temp_str != NULL)
    {
        memset_s((void*)temp_str, (size_t)(temp_len+1), 0, (size_t)(temp_len+1));
        /* Even though there is no query parameters,
            url_query is not NULL so verifying its length */
        if (url_query != NULL && (strlen((const char*)url_query) > 1))
        {
            sprintf((char*)temp_str,(const char*)"%s?%s", url_path , url_query);
        }
        else
        {
            sprintf((char*)temp_str,(const char*)"%s", url_path);
        }
        status = DP_API_STATUS_OK;
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ERROR IN Malloc for temp_str"));
    }

    if(status == DP_API_STATUS_OK)
    {
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_FIELD_LINK_SELF,
            (const char*) temp_str, (const char *)HTTP_REQ_GET, false);

        /* page links */
        /* 1. copy the query params to temp_url_query
           2. Remove "locator" param & value from the query
           3. Format new url params from path + temp_url_query + next page locator */
        temp_url_query = (UBYTE*) DPA_JSON_Malloc(temp_url_query_length+1);
        if (temp_url_query != NULL)
        {
            memset_s ((void*)temp_url_query, (size_t)(temp_url_query_length+1),
                0, (size_t)(temp_url_query_length+1));
            RemoveLocatorAndOffsetParams(url_query_params, temp_url_query);
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ERROR IN Malloc for temp_url_query"));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
    }

    if(status == DP_API_STATUS_OK)
    {
        /* calculate new page locator */
        locator_start = locator + offset;
        page_locator_start = locator_start + limit;

        if (temp_url_query != NULL && temp_str != NULL)
        {
            /* add page element only if locator is valid */
            if(locator_start < total_items && locator_start >= 0 &&
               page_locator_start < total_items && page_locator_start >= 0)
            {
                sprintf((char*)temp_str,(const char*)"%s?%s&locator=%hu",
                    url_path , temp_url_query, page_locator_start);
                VWS_Format_Link_To_JSON (json_resp,
                    (const char *)JSON_FIELD_REF_LIB_PLANNER_LINKS_PAGE,
                    (const char*) temp_str, (const char *)HTTP_REQ_GET, false);
            }
        }

        /*  end links object */
        VWS_JSON_EndObject(json_resp);
    }

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(temp_url_query)))
    {
        temp_url_query = NULL;
    }

    if(SYSTEM_STATUS_IS_OK(DPA_JSON_Free(temp_str)))
    {
        temp_str = NULL;
    }

    if(temp_url_query || temp_str )
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Memory Leak exists "));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*Convert a UTF-8 string to the current system language encoding.*/
SYSTEM_STATUS DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding(ISO639 *iso_lang,
                                                          UBYTE *input_string,
                                                          USHORT input_string_max_len,
                                                          UBYTE* out_string,
                                                          USHORT out_string_max_len)
{
    SYSTEM_STATUS          status = DP_API_STATUS_NOT_OK;
    uint32_t               fetch_length = 0,out_length = 0,input_length = 0;
    SYSTEMSTRING_Handle    input_string_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Encoding  encoding = SYSTEMSTRING_ENCODING_UNDEF;
    SYSTEMLANG_ISO639*     lang = (SYSTEMLANG_ISO639*)SYSTEMLANG_ISO639_NONE;
    USHORT lang_index = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_UTIL_ConvertUTF8ToSystemEncoding"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(!iso_lang || !input_string || !out_string
           || !input_string_max_len || !out_string_max_len)
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("invalid parameter"));
            break;
        }
        if(((input_length = strnlen_s((const char*)input_string, input_string_max_len)) <= 0)
                                       || (out_string_max_len < input_length))
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("string length error input [%d] out max[%d]",input_length,out_string_max_len));
            break;
        }
        /*Finding supported languages*/
        for (lang_index =0; lang_index < NELEMENTS(f_box_lang_map); lang_index++)
        {
            if((f_box_lang_map[lang_index].iso639.lang[0] == tolower(iso_lang->lang[0])) &&
               (f_box_lang_map[lang_index].iso639.lang[1] == tolower(iso_lang->lang[1])) &&
               (f_box_lang_map[lang_index].iso639.lang[2] == tolower(iso_lang->lang[2])))
            {
                encoding = f_box_lang_map[lang_index].encoding;
                lang = f_box_lang_map[lang_index].sys_lang;
                status = DP_API_STATUS_OK;
                break;
            }
        }

        if(!SYSTEM_STATUS_IS_OK(status))
        {
            /*language not found*/
            status = DP_API_STATUS_INVALID_PARAMETER;
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("language unsupported.[%c%c%c]",
                iso_lang->lang[0],iso_lang->lang[1],iso_lang->lang[2]));
            break;
        }
        /* Create systemstring handle */
        status = SYSTEMSTRING_CreateLong((const uint8_t*)input_string,
                                           (uint16_t)input_length,
                                           SYSTEMSTRING_ENCODING_UTF8,
                                           *lang,
                                           TRUE,
                                            &input_string_handle);

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("system string create status [0x%x]",status));
        if(SYSTEM_STATUS_IS_OK(status))
        {
            if(!SYSTEM_STATUS_IS_OK(status = SYSTEMSTRING_GetByteLength(input_string_handle, encoding, &out_length)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("failed to get string length [0x%x]",status));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else if(!out_length || (out_length >= (uint32_t)out_string_max_len))
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("length error calculated len[%d], max len[%d]",out_length,out_string_max_len));
                break;
            }
            else if(!SYSTEM_STATUS_IS_OK(status = SYSTEMSTRING_GetBytes(input_string_handle,
                                                                        encoding,out_length,
                                                                        (uint32_t*)&fetch_length,
                                                                        (uint8_t *)out_string)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("failed to copy string [0x%x]",status));
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                break;
            }
            else
            {
                out_string[fetch_length] = (UBYTE)0;
                status = DP_API_STATUS_OK;
            }
        }
    }while(FALSE);

    if(SYSTEMSTRING_NULL_HANDLE != input_string_handle
       && !SYSTEM_STATUS_IS_OK(status = SYSTEMSTRING_Destroy(input_string_handle)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("failed to free system string handle[0x%x]",status));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    return status;
}

#ifdef ENABLE_IBSI_SUPPORT
SYSTEM_STATUS DPA_JSON_REF_UTIL_GetServiceHandle(sqlite3_stmt *service_seq,
                                          SERVICE_REF serv_ref, ULONG *svc_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    USHORT sqlite_status = SQLITE_ERROR;

    DIAG_DECLARE_FUNCTION(("GetServiceHandle"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if(!service_seq)
        {
            /* Need to prepare the statement again once the infra for preparing statements depending on segments is available */
            DIAG_LOG_WARN(g_dp_diag_segment_id,("Service sequence DB not yet available"));
            status = DP_API_STATUS_NO_DATA;
            break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id,("Finding service handle for nid[%d],tid[%d],sid[%d]",serv_ref.original_network_id,
                      serv_ref.transport_stream_id,serv_ref.service_id));

        if (SQLITE_OK != sqlite3_bind_int(service_seq, SVC_SEQ_QUERY_BIND_IDX_ON_ID, serv_ref.original_network_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[1] Failed."));
            break;
        }

        if (SQLITE_OK != sqlite3_bind_int(service_seq, SVC_SEQ_QUERY_BIND_IDX_TS_ID, serv_ref.transport_stream_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[2] Failed."));
            break;
        }

        if (SQLITE_OK != sqlite3_bind_int(service_seq, SVC_SEQ_QUERY_BIND_IDX_SVC_ID, serv_ref.service_id))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Bind index[3] Failed."));
            break;
        }

        sqlite_status = sqlite3_step(service_seq);
        if (sqlite_status == SQLITE_DONE)
         {
             DIAG_LOG_ERROR(g_dp_diag_segment_id,("service handle not found."));
             status = DP_API_STATUS_NO_DATA;
         }
         else if (sqlite_status == SQLITE_ROW)
         {
            *svc_handle = sqlite3_column_int(service_seq, 0);
             status = DP_API_STATUS_OK;
             DIAG_LOG_INFO(g_dp_diag_segment_id,("service handle [%d]",*svc_handle));
         }
         else
         {
             /* Aborted due to other SQLite errors. */
             DIAG_LOG_ERROR(g_dp_diag_segment_id,("Step Failed.error id [%d]",sqlite_status));
             status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
         }
     }while(0);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("clearing prepared query bindings"));
    DPA_JSON_REF_UTIL_ClearBindings(service_seq);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
#endif

void DPA_JSON_REF_UTIL_ClearBindings(sqlite3_stmt *prep_stmt)
{
    if (prep_stmt)
    {
        DP_SQLITE3_RESET(prep_stmt);
        DP_SQLITE3_CLEAR_BINDINGS(prep_stmt);
    }
}



void DPA_JSON_REF_UTIL_FormFavBlckLinks(VWS_JSON_Context_t* json_resp,
    UBYTE *enc_dvb_url, BOOLEAN is_favorite,  BOOLEAN is_locked)
{
    UBYTE  href[VWS_MAX_URI_LEN] = {0};

    FORM_FAVORITE_URL(href, 0, enc_dvb_url);
    if (is_favorite)
    {
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_FIELD_LINK_FAVORITES_REMOVE,
            (const char*) href, (const char *)HTTP_REQ_DELETE, false);
    }
    else
    {
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_FIELD_LINK_FAVORITES_ADD,
            (const char*) href, (const char *)HTTP_REQ_POST, false);
    }

    FORM_LOCKED_URL(href, 0, enc_dvb_url);
    if (is_locked)
    {
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_FIELD_LINK_UNLOCK,
            (const char*) href, (const char *)HTTP_REQ_DELETE, false);
    }
    else
    {
        VWS_Format_Link_To_JSON (json_resp,
            (const char *)JSON_FIELD_LINK_LOCK,
            (const char*) href, (const char *)HTTP_REQ_POST, false);
    }
}

/*****************************************************************************
* Function Name : DPA_JSON_REF_UTIL_RemoveControlcharacters()
* Description   : API to remove control characters from string
* Returns       : SYSTEM_STATUS
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_UTIL_RemoveControlcharacters(UBYTE *src_buf,
                                                        UBYTE *dest_buf,
                                                        USHORT dest_buf_max_len)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE *p = NULL;
    USHORT length = 0;
    USHORT loop_index = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_REF_UTIL_RemoveControlcharacters"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!src_buf || !dest_buf || !dest_buf_max_len)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid input parameters.."));
        return status;
    }

    for ( p=src_buf; *p && loop_index < (dest_buf_max_len-1); p++,loop_index++)
    {
        switch (*p)
        {
            case 0x95:  /* IVP series delimiter (0x95) */
                if ((p > src_buf) && (*(p-1) == 0xAE)) /* in utf8 encoding, 0x95 is coming as a part of string. so to differentiate series delimiter and string */
                {
                    dest_buf[length++] = *p;
                }
                break;
            case 0xFF:  /* evo to ivp migration series delimiter (0xFFFD) */
                if (*(p+1) && (*(p+1) == 0xFD))
                {
                    p++;
                }
                else
                {
                    dest_buf[length++] = *p;
                }
                break;
            case 0xC2:
                if ((p+1) && (*(p+1)) && (*(p+1) == 0x95))
                {
                    p++;
                }
                else
                {
                    dest_buf[length++] = *p;
                }
                break;
            default:
                dest_buf[length++] = *p;
                break;
        }
    }

    dest_buf[length] = '\0';
    status = DP_API_STATUS_OK;

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
