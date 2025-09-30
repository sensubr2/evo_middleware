/*****************************************************************************
*  Copyright(c) 2000  : NDS Ltd.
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
*  File Name           : dpa_json_pps_req.c
*  Author              : muralim
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "sqlite3.h"
#include "metadata_types.h"
#include "vws_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps.h"
#include "dpa_json_util.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("PPS: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("PPS: "); printf y; printf("\n")
#define DIAG_LOG_WARN(x, y)         printf("PPS: WARN "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("PPS: ERROR "); printf y; printf("\n")
#define DIAG_LOG_FATAL(x, y)        printf("PPS: FATAL "); printf y; printf("\n")

#else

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

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_util.h"

/*TODO :: pvr_internal.h should be removed from inclusion list once fetching db field names is formalized*/
#include "pvr_internal.h"
#include "pvr_db.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "dpa_json_pps.h"


#ifdef ENABLE_RCE_SUPPORT
#include "content_util.h"
#include "dp_db_bookmark.h"
#include "bookmark_db.h"
#endif

#ifdef NEED_TO_ENABLE
#include "d_ixtv.h"
#endif /* NEED_TO_ENABLE */

#endif /* METADATA_SIMULATOR */

#define GET_LASTVIEWED_REQUEST_PATH_STRING            "catalog/?/viewed/$"
#define GET_SRS_REC_REQ_PATH_STRING                   "catalog/?/recurrence"

/*********************Defines********************************/
#ifndef NEED_TO_ENABLE /* NEED TO BE REMOVED IF d_ixtv.h IS ENABLED */
typedef enum IXTV_RECORD_BOOKING_STATUS_ {
    E_IXTV_RECORD_BOOKING_STATUS_ILLEGAL           = 0,
    E_IXTV_RECORD_BOOKING_STATUS_TO_RECORD         = 1,
    E_IXTV_RECORD_BOOKING_STATUS_STARTING_RECORD   = 2,
    E_IXTV_RECORD_BOOKING_STATUS_RECORDING         = 3,
    E_IXTV_RECORD_BOOKING_STATUS_ENDING_RECORD     = 4,
    E_IXTV_RECORD_BOOKING_STATUS_ENDED             = 5,
    E_IXTV_RECORD_BOOKING_STATUS_SUSPENDED         = 6,
    E_IXTV_RECORD_BOOKING_STATUS_LAST
} IXTV_RECORD_BOOKING_STATUS;

typedef enum IXTV_REMINDER_BOOKING_STATUS_ {
    E_IXTV_REMINDER_BOOKING_STATUS_ILLEGAL           = 0,
    E_IXTV_REMINDER_BOOKING_STATUS_TO_REMIND         = 1,
    E_IXTV_REMINDER_BOOKING_STATUS_REMINDED          = 2,
    E_IXTV_REMINDER_BOOKING_STATUS_LAST
} IXTV_REMINDER_BOOKING_STATUS;
#endif /* !NEED_TO_ENABLE */

#define GET_SHORT_INT_PARAMVALUE(src_param,out_param) (sscanf(src_param,"%hu",out_param) > 0)
#define DEFAULT_LIMIT_FOR_PPM_QUERIES     100

/**************************Static functions*****************************/
static void ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                  SYSTEM_STATUS status,
                                  UBYTE *error_msg);

static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t *json,
                                          const UBYTE *code,
                                          const UBYTE *error_msg);

static SYSTEM_STATUS InitPPSJSONResponse(VWS_JSON_Context_t *json_resp,
                                            DPA_JSON_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS TermJSONPPSResponse(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt);

static SYSTEM_STATUS GetPPSParamsFromPath(const UBYTE *path,
                                            USHORT path_length,
                                            PPS_REQUEST_PARAMS *pps_req_params,
                                            UBYTE *error_msg);

static SYSTEM_STATUS BuildQueryFromRequestParams(const UBYTE *query,
                                            USHORT query_length,
                                            UBYTE* sql_stmt,
                                            PPS_REQUEST_PARAMS *pps_req_params,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterParams(const UBYTE *param_name,
                                            const UBYTE *param_value,
                                            USHORT param_name_len,
                                            USHORT param_value_len,
                                            PPS_REQUEST_PARAMS *pps_req_params,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterType( const UBYTE *param_value,
                                            USHORT param_value_len,
                                            DPA_REQUEST_TYPE *pps_type,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterState( const UBYTE *param_value,
                                            USHORT param_value_len,
                                            DPA_REQUEST_TYPE *pps_type,
                                            DPA_PPS_REQUEST_STATE *pps_state,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterContentId(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            PPS_REQUEST_PARAMS *pps_req_params,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterChannelId(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            unsigned long long *event_loc,
                                            USHORT *lcn,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterSeriesId(const UBYTE *param_value,
                                            USHORT param_value_len,
                                                 USHORT *series_id,
                                                 USHORT *series_id_count,
                                                 UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterGenre(const UBYTE * param_value,
                                            USHORT param_value_len,
                                            USHORT *genre_count,
                                            USHORT *genre_subgenre_list,
                                            UBYTE *error_msg);

static SYSTEM_STATUS GetPPSRequestFilterRecurrenceId(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            DPA_PPS_RECURRANCE_TYPES *recur_type,
                                            UBYTE *error_msg);
#ifdef ENABLE_RCE_SUPPORT
static USHORT BuildPPSBookmarkDBQuery(PPS_REQUEST_PARAMS *pps_req_params,
                                      UBYTE * sql_stmt,
                                      BOOLEAN * cond_flag);
#endif

static SYSTEM_STATUS PPSParseSortType( const UBYTE* param_value,
                                            USHORT param_value_len,
                                            PPS_SORT_ORDER *sort_order,
                                            PPS_SORT_TYPE sort_type,
                                            UBYTE *error_msg);

static USHORT AddFilterParamsToPPSQuery(PPS_REQUEST_PARAMS *pps_req_params,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterRequestTypeToPPSQuery(DPA_REQUEST_TYPE pps_type,
                                           UBYTE *sql_stmt,
                                           BOOLEAN *cond_flag);

static USHORT AddFilterRequestStateToPPSQuery(DPA_REQUEST_TYPE pps_type,
                                            DPA_PPS_REQUEST_STATE pps_state,
                                            UBYTE *sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterRecurranceToPPSQuery( DPA_PPS_RECURRANCE_TYPES recurrance,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterGenreToPPSQuery( USHORT *genre,
                                            USHORT subgenre,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterIsPlayedToPPSQuery( PPS_EVENT_PLAY_TYPE play_type,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

#ifdef ENABLE_SYNC_AND_GO
static USHORT AddFilterTranscodeProfileToPPSQuery( ULONG transcoded_profile,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterTranscodeStateToPPSQuery(DPA_PPS_TRANSCODE_STATE transcode_state,
                                            UBYTE *sql_stmt,
                                            BOOLEAN *cond_flag);
#endif

static USHORT AddFilterEventLocatorToPPSQuery(unsigned long long event_locator,
                                            USHORT lcn_value,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterContentIdToPPSQuery(PPS_SCHEDULE_INSTANCE_VALUE sch_instance_id,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddFilterSeriesIdToPPSQuery(USHORT *series_id,
                                            USHORT series_id_count,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag);

static USHORT AddSortOrderByToPPSQuery(PPS_SORT_ORDER sort_order,
                                            UBYTE *sql_stmt,
                                            PPS_SORT_TYPE sort_type);

static USHORT AddNumberOfRecordsToPPSQuery(USHORT limit,
                                          USHORT offset,
                                          UBYTE *sql_stmt);

static SYSTEM_STATUS FreePPSQueryParams(PPS_REQUEST_PARAMS *pps_req_params);

static USHORT AddConditionToQuery(UBYTE *sql_stmt,
                                            BOOLEAN *cond_flag,
                                            BOOLEAN and_or_flag);

static USHORT PrepareSelectQueryForPPS(UBYTE *sql_stmt);

static USHORT PrepareSelectQueryForPPSItem(UBYTE *sql_stmt, DPA_REQUEST_TYPE pps_type);

static USHORT PrepareFacetQuery(UBYTE* sql_stmt,PPS_REQUEST_PARAMS* pps_req_params);

static SYSTEM_STATUS ParseAndExecutePPSQuery(const UBYTE *query,USHORT query_length,UBYTE* sql_stmt,
                                                 PPS_REQUEST_PARAMS *pps_req_params,
                                                 VWS_JSON_Context_t * json_resp, UBYTE *error_msg);

static SYSTEM_STATUS ParseAndExecutePPSItemQuery(const UBYTE *path,UBYTE* sql_stmt,
                                                 PPS_REQUEST_PARAMS *pps_req_params,
                                                 VWS_JSON_Context_t * json_resp, UBYTE *error_msg);

static SYSTEM_STATUS ParseAndExecutePPSSRSRecurrenceQuery(
                                            const UBYTE *path,UBYTE* sql_stmt,
                                            PPS_REQUEST_PARAMS *pps_req_params,
                                            VWS_JSON_Context_t * json_resp,
                                            UBYTE *error_msg);

static USHORT PrepareSelectQueryForPPSSRSRecurrence(UBYTE *sql_stmt);

static SYSTEM_STATUS GetPPSRequestFacetParam(const UBYTE *param_value,
                                                        USHORT param_length,
                                                        PPS_REQUEST_PARAMS* req_params);

static STATUS GetPlannerProperty(FACET_REQUEST_PARAM param,USHORT *property);

static void GetFacetProperty(FACET_REQUEST_PARAM param,ULONG* emd_prop);

static USHORT AddPPSItemConditionToPPSQuery(const UBYTE *path,
                                                    UBYTE* sql_stmt,
                                                    BOOLEAN *cond_flag,
                                                    const UBYTE *token_string);

/*********************external functions*****************************/

/*****************************************************************************
* Function Name : DPA_JSON_GetPPSList()
* Description   :  Gets the PPS list as a JSON response
* Returns       : success/failure
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetPPSList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    UBYTE *sql_stmt = NULL;
    PPS_REQUEST_PARAMS pps_params = {0};
    UBYTE error_msg[PPS_ERROR_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetPPSList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("IsValidRequest failed"));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if(!SYSTEM_STATUS_IS_OK((status =
                InitPPSJSONResponse(&json_resp,request_params))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("InitPPSJSONResponse failed with with 0x%08X",
                        status));
    }
    else
    {
        if(!SYSTEM_STATUS_IS_OK(status = GetPPSParamsFromPath(request_params->path,
                                                        request_params->path_length,
                                                        &pps_params,
                                                        error_msg)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("GetPPSRequestTypeAndState failed !!"));
        }
        else if((sql_stmt = (UBYTE*)DPA_JSON_Malloc(MAX_QUERY_SIZE)) == NULL)
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("DPA_JSON_Malloc failed !! size[%d]", MAX_QUERY_SIZE));
             sprintf(error_msg, "Internal server error");
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if (IS_PPS_ITEM_QUERY(pps_params.pps_type))
            {
                status = ParseAndExecutePPSItemQuery(request_params->path,
                                                        sql_stmt,
                                                        &pps_params,
                                                        &json_resp,
                                                        error_msg);
            }
            else if (CHECK_BIT(pps_params.pps_type,
                            DPA_REQUEST_TYPE_PPS_SERIES_RECURRENCE))
            {
                status = ParseAndExecutePPSSRSRecurrenceQuery(
                                                        request_params->path,
                                                        sql_stmt,
                                                        &pps_params,
                                                        &json_resp,
                                                        error_msg);
            }
            else
            {
                status = ParseAndExecutePPSQuery(request_params->query,
                                                 request_params->query_length,
                                                        sql_stmt,
                                                        &pps_params,
                                                        &json_resp,
                                                        error_msg);
            }
         }

    }

    if(!SYSTEM_STATUS_IS_OK(status))
        ComposeJsonError(&json_resp, status, error_msg);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("\n PPS JSON RESPONSE:\n %s \n\n",
                        json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(TermJSONPPSResponse(&json_resp,sql_stmt)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("\n TermJSONPPSResponse failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

/*********************Internal/Static functions*************************/

/***************Static Functions Definitions*****************************************/

/*****************************************************************************
* Function Name : ComposeJsonError()
* Description   : compose error based on status

* Returns       : success/failure
*****************************************************************************/
static void ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                  SYSTEM_STATUS status,
                                  UBYTE *error_msg)
{
    if (status == DP_API_STATUS_INTERNAL_SERVER_ERROR)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_INTERNAL_ERROR);
        AddErrorMessageToJsonResponse(json_resp, JSON_ERRCODE_500,
                                        error_msg);
    }
    else if (status == DP_API_STATUS_INVALID_PARAMETER)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_BAD_REQUEST);
        AddErrorMessageToJsonResponse(json_resp, JSON_ERRCODE_400_001,
                                        error_msg);
    }
    else if (status == DP_API_STATUS_INVALID_MANDATORY_PARAMETER)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_MANDATORY_PARAM_MISSING);
        AddErrorMessageToJsonResponse(json_resp, JSON_ERRCODE_400_001,
                                        error_msg);
    }
    else if (status == DP_API_STATUS_NOT_OK)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_INTERNAL_ERROR);
        AddErrorMessageToJsonResponse(json_resp, JSON_ERRCODE_400_001,
                                        error_msg);
    }
}

/*****************************************************************************
* Function Name : AddErrorMessageToJsonResponse()
* Description   : add error msg to JSON

* Returns       : success/failure
*****************************************************************************/
static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t *json,
                                          const UBYTE *code,
                                          const UBYTE *error_msg)
{
    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartObject(json);

    VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, code);

    VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_MESSAGE, error_msg);

    VWS_JSON_EndObject(json);
}

/*****************************************************************************
* Function Name : InitPPSJSONResponse()
* Description   : initiates JSON response object

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS InitPPSJSONResponse(VWS_JSON_Context_t *json_resp,
                                            DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("InitPPSJSONResponse"));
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
* Function Name : TermJSONPPSResponse()
* Description   : terminates JSON response object

* Returns       : success/failure
*****************************************************************************/
 static SYSTEM_STATUS TermJSONPPSResponse(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt)
 {
     SYSTEM_STATUS status = DP_API_STATUS_OK;

     DIAG_DECLARE_FUNCTION(("TermJSONPPSResponse"));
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
* Function Name : GetPPSParamsFromPath()
* Description   : Gets the PPs request type

* Returns       : Request Type of PPS
*****************************************************************************/
static SYSTEM_STATUS GetPPSParamsFromPath(const UBYTE *path,
                                             USHORT path_length,
                                             PPS_REQUEST_PARAMS *pps_params,
                                             UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE key_word[50] = {0};
    USHORT rc = 0;
    UBYTE house_hold_id[10] = {0};
    UBYTE *string = NULL;
    uint8_t content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    DIAG_DECLARE_FUNCTION(("GetPPSParamsFromPath"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (strncmp(path, PPS_ROOT_PATH"/", strlen(PPS_ROOT_PATH"/")))
    {
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("Path:[%s] Pathlen:[%d]",
                                                    path, path_length));
    rc = strlen(PPS_ROOT_PATH"/");

    /* Skipping household id */
    rc += DPA_JSON_UTIL_GetWordFromPath((path + rc), key_word, '/');

    DIAG_LOG_INFO(g_dp_diag_segment_id,("fetched keyword:[%s] pathlen[%d] rc[%d]\n",
                                         key_word,
                                         path_length,
                                         rc));

    /* checking given house hold id is valid or not */
    if(sscanf(key_word, "%u", house_hold_id) != 1)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported  HOUSE_HOLD_ID type=\"%s\"",
                                                       key_word));
        sprintf(error_msg, "Unsupported HOUSE_HOLD_ID or HOUSE_HOLD_ID not provided");
        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
    }
    else if (rc > 0)
    {
        /* household id need to store for future use */

        while(rc < (path_length-1))
        {
            rc += DPA_JSON_UTIL_GetWordFromPath((path + rc), key_word, '/');

            DIAG_LOG_INFO(g_dp_diag_segment_id,("fetched keyword:[%s] pathlen[%d] rc[%d]\n",
                                                 key_word,
                                                 path_length,
                                                 rc));

            /* As per PPS Spec, Type and State are set, these shouldn't be over-ridden */
            if (STRCMP(key_word, "catalog"))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,("Catalog option is set\n"));
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_CATALOG);

                /* Catalog Item query. In that case, need to skip the content identifier in the path */
                if (rc < (path_length-1))
                {
                    /* Path: /PEL:PVR://123/viewed/PROFILE1 Fetch content identifier from the path and skip it */
                    if (SYSTEM_STATUS_IS_OK(status =  VWSS_UTIL_GetTokenUsingIndicator((uint8_t*)path,
                        (uint8_t*)GET_LASTVIEWED_REQUEST_PATH_STRING, PPS_CI_INDICATOR_CHAR, content_id))||
                        SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetTokenUsingIndicator((uint8_t*)path,
                        (uint8_t*)GET_SRS_REC_REQ_PATH_STRING, PPS_CI_INDICATOR_CHAR, content_id)))
                    {
                        /* Skip the content identifier */
                        rc += strlen(content_id) + 1;
                    }
                    else
                    {
                        sprintf(error_msg, "Missing mandatory content identifier param for catalog item viewed query");
                        status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                    }
                }
            }
            else if (STRCMP(key_word, "bookings"))
            {
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_BOOKING);
                SET_BIT_FOR_DPA(pps_params->pps_state,DPA_REQUEST_STATE_BOOKED);
                SET_BIT_FOR_DPA(pps_params->pps_state,DPA_REQUEST_STATE_RECORDING);
            }
            else if (STRCMP(key_word, "pdl"))
            {
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_PDL);
            }
            else if (STRCMP (key_word, "recommendations"))
            {
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_RECOMMENTAIONS);
            }
            else if (STRCMP (key_word, "recordings"))
            {
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_RECORDING);
                SET_BIT_FOR_DPA(pps_params->pps_state,DPA_REQUEST_STATE_RECORDING);
                SET_BIT_FOR_DPA(pps_params->pps_state,DPA_REQUEST_STATE_RECORDED);
            }
            else if (STRCMP (key_word, "reminders"))
            {
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_REMINDERS);
                SET_BIT_FOR_DPA(pps_params->pps_state,DPA_REQUEST_STATE_ACTIVE);
            }
            else if ((STRCMP (key_word, "conflictingItems")) &&\
                     (CHECK_BIT(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_BOOKING)) )
            {
            }
            else if (STRCMP (key_word, "vod-assets"))
            {
               SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_VOD_ASSETS);
               SET_BIT_FOR_DPA(pps_params->pps_state,DPA_REQUEST_STATE_ACTIVE);
            }
            else if (STRCMP (key_word, "lists"))
            {
               SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_LIST);
            }
#ifdef ENABLE_RCE_SUPPORT
            else if (STRCMP (key_word, "bookmarks"))
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,("Bookmark request"));
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_BOOKMARK);
                status = DP_API_STATUS_OK;
                if ( rc < (path_length - 1) )
                {
                    rc += DPA_JSON_UTIL_GetWordFromPath((path + rc), key_word, '/');
                    pps_params->bookmark_params.bookmark_id = NULL ;
                    pps_params->bookmark_params.bookmark_id = (UBYTE*)DPA_JSON_Malloc(JSON_PVR_FIELD_MAX_LENGTH);

                    if(NULL == pps_params->bookmark_params.bookmark_id )
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Malloc Failed for bookmark id"));
                        status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        strcpy(pps_params->bookmark_params.bookmark_id, key_word);
                        pps_params->bookmark_params.bookmark_id[strlen(key_word)] = '\0';
                        DIAG_LOG_INFO(g_dp_diag_segment_id,("bookamrk id = %s",pps_params->bookmark_params.bookmark_id));
                    }
                }
            }
#endif
            else if ((STRCMP (key_word, "viewed")) &&\
                     (CHECK_BIT(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_CATALOG)) )
            {
                /* Catalog Item Viewed Query */
                DIAG_LOG_INFO(g_dp_diag_segment_id,("Catalog Item Viewed option is set\n"));
                SET_BIT_FOR_DPA(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_CATALOG_ITEM_VIEWED);
                /* Ignoring the UserProfile Param as of now*/
                rc += DPA_JSON_UTIL_GetWordFromPath((path + rc), key_word, '/');
                if (strlen(key_word) == 0)
                {
                    sprintf(error_msg, "Missing mandatory userprofile ID param for catalog item viewed query");
                    status = DP_API_STATUS_INVALID_MANDATORY_PARAMETER;
                }
            }
            else if ((STRCMP (key_word, "recurrence")) &&\
                     (CHECK_BIT(pps_params->pps_type,DPA_REQUEST_TYPE_PPS_CATALOG)) )
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                                    ("Catalog series recurrence option set\n"));
                SET_BIT_FOR_DPA(
                   pps_params->pps_type,DPA_REQUEST_TYPE_PPS_SERIES_RECURRENCE);
            }
            else
            {
                sprintf(error_msg, "Invalid parameter %s",key_word);
                status = DP_API_STATUS_INVALID_PARAMETER;
            }
        }
    }
    else
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("HOUSEHOLDID NOT PROVIDED"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id,status);
    return status;
}

static SYSTEM_STATUS ParseAndExecutePPSQuery(const UBYTE *query,USHORT query_length,UBYTE* sql_stmt,
                                                 PPS_REQUEST_PARAMS *pps_req_params,
                                                 VWS_JSON_Context_t * json_resp,UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    ULONG query_count = 0;
    BOOLEAN cond_flag = FALSE;
    ULONG prop = 0;
    UBYTE* name = NULL;
    DIAG_DECLARE_FUNCTION(("ParseQuery"));

    status = BuildQueryFromRequestParams(query,query_length,sql_stmt,pps_req_params,error_msg);
    if (SYSTEM_STATUS_IS_OK(status))
    {
#ifdef ENABLE_RCE_SUPPORT
        if (CHECK_BIT(pps_req_params->pps_type,DPA_REQUEST_TYPE_PPS_BOOKMARK))
        {
            VWS_JSON_StartObject(json_resp);

            query_count += BuildPPSBookmarkDBQuery(pps_req_params,
                                                   (sql_stmt+query_count),
                                                   &cond_flag);
            if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_ExecutePPSSQLQuery(json_resp, sql_stmt, pps_req_params, error_msg)))
            {
                DIAG_LOG_FATAL(g_dp_diag_segment_id,("DPA_JSON_ExecutePPSSQLQueryEx failed !!"));
            }

            VWS_JSON_EndObject(json_resp);
        }
        else
#endif
        {
            VWS_JSON_StartObject(json_resp);
            /*Check if facet query first. Prepare facet SQL query and execute.*/
            if (pps_req_params->facets.is_valid)
            {
                /*Facet query */
                query_count+= PrepareFacetQuery(sql_stmt,pps_req_params);
                query_count += AddFilterParamsToPPSQuery(pps_req_params,(sql_stmt+query_count), &cond_flag);


                /* Adding offset, Limit query */
                query_count += AddNumberOfRecordsToPPSQuery(pps_req_params->limit, pps_req_params->offset, (sql_stmt+query_count));

                GetFacetProperty(pps_req_params->facets.param,&prop);
                name = PVRDB_PROPERTY_NAME(prop);

                query_count += AddConditionToQuery((sql_stmt+query_count), &cond_flag, ADD_AND);
                query_count += sprintf(sql_stmt+query_count," %s IS NOT NULL GROUP BY %s ",name,name);
                /* Adding Sort query */
                if(pps_req_params->sort_order.facet_sort_type)
                {
                    query_count +=AddSortOrderByToPPSQuery(pps_req_params->sort_order,(sql_stmt+query_count), PPS_SORT_TYPE_FACET);
                }
                status = DPA_JSON_ExecutePPSSQLQuery(json_resp, sql_stmt, pps_req_params, error_msg);

            }

            /* if limit is not passed by user, setting it to default limit */
            if(!(pps_req_params->limit))
            {
                pps_req_params->limit = DEFAULT_LIMIT_FOR_PPM_QUERIES;
            }

            /*Now get the content. prepare PPS SQL query and execute.*/
            {
                cond_flag = FALSE;
                query_count = PrepareSelectQueryForPPS(sql_stmt);
                query_count += AddFilterParamsToPPSQuery(pps_req_params,(sql_stmt+query_count), &cond_flag);

                /* Adding Sort query */
                if(pps_req_params->sort_order.sort_type)
                {
                    query_count +=AddSortOrderByToPPSQuery(pps_req_params->sort_order,(sql_stmt+query_count), PPS_SORT_TYPE_CONTENT);
                }

                /* Adding offset, Limit query */
                query_count += AddNumberOfRecordsToPPSQuery(pps_req_params->limit, pps_req_params->offset, (sql_stmt+query_count));
                status = DPA_JSON_ExecutePPSSQLQuery(json_resp, sql_stmt,pps_req_params, error_msg);

            }
            VWS_JSON_EndObject(json_resp);
       }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        VWS_JSON_Set_Http_Status( json_resp, HTTP_CODE_SUCCESS);
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,true)))
        {
            strcpy(error_msg, "Error in VWS_JSON_Flush_Buffer");
            status = DP_API_STATUS_NOT_OK;
        }
        json_resp->respCb = NULL;
    }

    FreePPSQueryParams(pps_req_params);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("\nPPM SQL Query\n[%s]\n",sql_stmt));

    return status;

}

static SYSTEM_STATUS ParseAndExecutePPSItemQuery(const UBYTE *path,UBYTE* sql_stmt,
                                                 PPS_REQUEST_PARAMS *pps_req_params,
                                                 VWS_JSON_Context_t * json_resp,UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG query_count = 0;
    BOOLEAN cond_flag = FALSE;

    DIAG_DECLARE_FUNCTION(("ParseAndExecutePPSItemQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count = PrepareSelectQueryForPPSItem(sql_stmt, pps_req_params->pps_type);
    query_count += AddPPSItemConditionToPPSQuery(path, (sql_stmt+query_count),
                                &cond_flag, GET_LASTVIEWED_REQUEST_PATH_STRING);
    status = DPA_JSON_ExecutePPSSQLQuery(json_resp, sql_stmt, pps_req_params, error_msg);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        VWS_JSON_Set_Http_Status( json_resp, HTTP_CODE_SUCCESS);
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,true)))
        {
            strcpy((char*)error_msg, "Error in VWS_JSON_Flush_Buffer");
            status = DP_API_STATUS_NOT_OK;
        }
        json_resp->respCb = NULL;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("PPS Item SQL Query\n[%s]",sql_stmt));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS ParseAndExecutePPSSRSRecurrenceQuery(
                                            const UBYTE *path,UBYTE* sql_stmt,
                                            PPS_REQUEST_PARAMS *pps_req_params,
                                            VWS_JSON_Context_t * json_resp,
                                            UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG query_count = 0;
    BOOLEAN cond_flag = FALSE;

    DIAG_DECLARE_FUNCTION(("ParseAndExecutePPSSRSRecurrenceQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count = PrepareSelectQueryForPPSSRSRecurrence(sql_stmt);

    query_count += AddPPSItemConditionToPPSQuery(path, (sql_stmt+query_count),
                                        &cond_flag, GET_SRS_REC_REQ_PATH_STRING);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("PPS Item SQL Query\n[%s]",sql_stmt));

    status = DPA_JSON_ExecutePPSSQLQuery(json_resp, sql_stmt,
                                         pps_req_params, error_msg);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        VWS_JSON_Set_Http_Status( json_resp, HTTP_CODE_SUCCESS);
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Flush_Buffer(json_resp,true)))
        {
            strcpy((char*)error_msg, "Error in VWS_JSON_Flush_Buffer");
            status = DP_API_STATUS_NOT_OK;
        }
        json_resp->respCb = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;

}

static SYSTEM_STATUS GetPPSRequestFacetParam(const UBYTE *param_value,
                                                        USHORT param_length,
                                                        PPS_REQUEST_PARAMS* req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DIAG_DECLARE_FUNCTION(("GetPPSRequestFacetParam"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (STRNCMP(param_value, FACET_GENRE, param_length))
    {
        req_params->facets.is_valid = TRUE;
        SET_BIT_FOR_DPA(req_params->pps_type,DPA_REQUEST_TYPE_PPS_FACET);
        req_params->facets.param = FACET_REQUEST_GENRE;
    }
    else
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported facet parameter len=%d, name=\"%s\"",
                                                param_length, param_value));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static STATUS GetPlannerProperty(FACET_REQUEST_PARAM param,USHORT *property)
{
    STATUS status = OK;
    if (param == FACET_REQUEST_GENRE)
    {
        *property = EMD_PLANNER_PROP_GENRE;
    }
    else
    {
        status = NOT_OK;
    }
    return status;

}
static void GetFacetProperty(FACET_REQUEST_PARAM param,ULONG* emd_prop)
{
    if (param == FACET_REQUEST_GENRE)
    {
        *emd_prop = EMD_PLANNER_PROP_GENRE;
    }
}
static USHORT PrepareFacetQuery(UBYTE* sql_stmt,PPS_REQUEST_PARAMS* pps_req_params)
{
    USHORT query_count = 0;
    USHORT property = 0;
    STATUS status = NOT_OK;
    UBYTE* field = NULL;
    DIAG_DECLARE_FUNCTION(("PrepareFacetQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Forming an SQL query of the form ' SELECT Genre, COUNT(*) FROM PLANNER GROUP BY Genre'*/

    status = GetPlannerProperty(pps_req_params->facets.param,&property);
    if (status == OK)
    {
        field = PVRDB_PROPERTY_NAME(property);
        query_count = sprintf(sql_stmt,"SELECT %s , %s(%s) AS count FROM %s ",field,SQL_COUNT,field,PVR_TABLE_NAME);
    }
    return query_count;
}

static USHORT PrepareSelectQueryForPPS(UBYTE *sql_stmt)
{
    static USHORT query_count = 0;
    static UBYTE sql_stmt_fields[MAX_SELECT_FIELD_QUERY_SIZE] = {"\0"};

    if ( !sql_stmt_fields[0] )
    {
        query_count += sprintf(sql_stmt_fields, "SELECT ");

        /* This select field index should be in sync with GetPPSDataAsJsonClbk function switch case */
        /* PrgId to form uri */
        query_count += sprintf((sql_stmt_fields + query_count), "%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID));
        /* EvtRef to form channelId and ScheduleInstance */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF));
        /* strategy remind flag to form type */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));
        /* BType to form bookingType */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));
        /* PDL download event to form type */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT));
        /* strategy record flag to form type */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));
        /* Keep flag to form keep */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_KEEP_FLAG));
        /* Failed to form BookingState as FAILED */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
        /* RcBoSt to form Record bookingstate */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS));
        /* DdBoSt to form Downlaod bookingstate */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS));
        /* Title to form title */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
        /* InsId to form scheduleInstance, */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_INSTANCE_ID));
        /* CntId to form scheduleInstance */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENTID));
        /* BSTime to form created */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_START_TIME));
        /* ESTime to form startTime, bookingStateTime */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
        /* RSTime to form recordStartTime */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORDING_START_TIME));
        /* Dur to form duration */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DURATION));
        /* RecDur to form recordDuration */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_DURATION));
        /* SrsId to form seriesId */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));
        /* RecId   AS  recordingId */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORDING_ID));
        /* ExpTme to form assetExpiration */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXPIRATION_TIME));
        /* LPPos to form lastPosition */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_POSITION));
        /* LPTime to form lastPlay */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_TIME));
        /* EvtMed to form event media */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_MEDIA));
        /* PrSzKB to form size on disk */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAM_SIZE_KB));
        /* CPSt to form Partial content */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENT_STATUS));
        /* FilNam to form folder_name for contentStream Objects */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_FILE_NAME));
        /* AudLng for audio languages */
        query_count += sprintf((char *)(sql_stmt_fields + query_count), ",%s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_AUDIO_LANGUAGE));

        /* Adding table name to sql query */
        query_count += sprintf((sql_stmt_fields + query_count), " FROM %s ", PVR_TABLE_NAME);
    }

    strncpy(sql_stmt, sql_stmt_fields, query_count);

    return query_count;
}

#ifdef ENABLE_SYNC_AND_GO
USHORT PrepareSelectQueryForTranscodeItems(UBYTE *sql_stmt, ULONG prgId)
{
    USHORT condition_query_count = 0;
    static USHORT query_count = 0;
    static UBYTE sql_stmt_fields[MAX_SELECT_FIELD_QUERY_SIZE] = {"\0"};

    if ( !sql_stmt_fields[0] )
    {
        query_count += sprintf((sql_stmt_fields + query_count), "SELECT ");
        /* TrnsId to form transcodeId */
        query_count += sprintf((sql_stmt_fields + query_count), "%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODEID));
        /* Transcode error*/
        query_count += sprintf((char *)(sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR));
        /* TrStat to form transcodeState */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE));
        /* TrProf to form transcodeProfile */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_PROFILE));
        /* CPSt to form partialContent */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PARTIAL_CONTENT));
        /* QuePos to form queuePosition */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_QUEUE_POSITION));
        /* PrSzKB to form sizeOnDisk */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_SIZE_ON_DISK));
        /* Trpntg to form transformPercentage */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSFORM_PERCENTAGE));
        /* DlUri to form downloadUri */
        query_count += sprintf((sql_stmt_fields + query_count), ",%s", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_DOWNLOAD_URI));

        query_count += sprintf((sql_stmt_fields + query_count), " FROM %s", TRANSCODE_TABLE_NAME);
    }

    strncpy((sql_stmt ), sql_stmt_fields, query_count);

    condition_query_count = sprintf((sql_stmt+query_count), " WHERE %s = %d ",
                                    PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_PROGRAMID), prgId);

    return (query_count + condition_query_count);
}
#endif

/*****************************************************************************
* Function Name : PrepareSelectQueryForPPSItem()
* Description   : prepares select fields for PPS Item query

* Returns       : count
*****************************************************************************/
static USHORT PrepareSelectQueryForPPSItem(UBYTE *sql_stmt, DPA_REQUEST_TYPE pps_type)
{
    static USHORT query_count = 0;
    static UBYTE sql_stmt_fields[MAX_SELECT_FIELD_QUERY_SIZE] = {"\0"};

    DIAG_DECLARE_FUNCTION(("PrepareSelectQueryForPPSItem"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if ( !sql_stmt_fields[0] )
    {
        query_count += sprintf((char*)sql_stmt_fields, "SELECT ");

        if (CHECK_BIT(pps_type, DPA_REQUEST_TYPE_PPS_CATALOG_ITEM_VIEWED))
        {
            /* LPPos to form lastPosition */
            query_count += sprintf((char*)(sql_stmt_fields + query_count), "%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_POSITION));

            /* LPTime to form lastPlay */
            query_count += sprintf((char*)(sql_stmt_fields + query_count), ",%s", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_TIME));
        }
        else
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Unsupported request type:%d", pps_type));
        }
        /* Adding table name to sql query */
        query_count += sprintf((char*)(sql_stmt_fields + query_count), " FROM %s ", PVR_TABLE_NAME);
    }

    strncpy((char*)sql_stmt, (char*)sql_stmt_fields, query_count);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
* Function Name : PrepareSelectQueryForPPSSRSRecurrence()
* Description   : prepares select fields for PPS series query

* Returns       : count
*****************************************************************************/
static USHORT PrepareSelectQueryForPPSSRSRecurrence(UBYTE *sql_stmt)
{
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION(("PrepareSelectQueryForPPSSRSRecurrence"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += sprintf((char*)sql_stmt, "SELECT ");

    query_count += sprintf((char*)(sql_stmt + query_count), "%s",
        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID));

    query_count += sprintf((char*)(sql_stmt + query_count), ",%s",
        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE));

    /* Adding table name to sql query */
    query_count += sprintf((char*)(sql_stmt + query_count),
                            " FROM %s ", PVR_TABLE_NAME);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/**********************Query parsing apis *******************************/
/*****************************************************************************
* Function Name : BuildQueryFromRequestParams()
* Description   : builds the PPS sql query from requested parameters

* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS BuildQueryFromRequestParams(const UBYTE *query,
                                                 USHORT query_length,
                                                 UBYTE* sql_stmt,
                                                 PPS_REQUEST_PARAMS *pps_req_params,
                                                 UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_count = 0,sort_query_count = 0;
    BOOLEAN cond_flag = FALSE;
    const UBYTE *param_name = NULL, *param_value = NULL;
    USHORT param_name_len = 0,param_value_len = 0,query_offset = 0;
    USHORT rc = 0;
    UBYTE *sort_str = NULL;

    DIAG_DECLARE_FUNCTION(("BuildQueryFromRequestParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (query && query_length > 1)
    {
        query_offset = 0;

        do
        {
            DPA_JSON_UTIL_ParseRestfulQueryString(query, query_length, &query_offset,
                                                  &param_name, &param_name_len,
                                                  &param_value, &param_value_len);

            DIAG_LOG_INFO(g_dp_diag_segment_id,("Process parameter len=%u, name=\"%s\","
                                                "value_len=%u, value=\"%s\"",
                                                param_name_len,
                                                param_name,
                                                param_value_len,
                                                param_value));

            if( param_value && param_value_len && param_name && param_name_len )
            {
                if (param_name_len > strlen("filter:") &&\
                                STRNCMP(param_name, "filter:", strlen("filter:")))
                {
                   status =  GetPPSRequestFilterParams(param_name, param_value, param_name_len, param_value_len, pps_req_params, error_msg);
                   if(!SYSTEM_STATUS_IS_OK(status))
                    {
                        break;
                    }
                }
                else if (IS_PARAM_PRESENT(param_name, "facet", param_name_len))
                {
                    status = GetPPSRequestFacetParam(param_value,param_value_len,pps_req_params);

                }
                else if (IS_PARAM_PRESENT(param_name, "metadata", param_name_len))
                {
                }
                else if (IS_PARAM_PRESENT(param_name, "conflicts:", param_name_len))
                {
                }
                else if (IS_PARAM_PRESENT(param_name, "collapse", param_name_len))
                {
                }
                else if (IS_PARAM_PRESENT(param_name, "lang", param_name_len))
                {
                }
                else if (IS_PARAM_PRESENT(param_name, "pset", param_name_len))
                {
                }
                else if (IS_PARAM_PRESENT(param_name, "limit", param_name_len))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&(pps_req_params->limit)))
                    {
                        pps_req_params->limit = 0;
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported param_value_len=%d, param_value=\"%s\"",
                                                                param_value_len, param_value));
                        sprintf(error_msg, "Unsupported param_value");
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (IS_PARAM_PRESENT(param_name, "offset", param_name_len))
                {
                    if(!GET_SHORT_INT_PARAMVALUE(param_value,&(pps_req_params->offset)))
                    {
                        pps_req_params->offset = 0;
                        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported param_value_len=%d, param_value=\"%s\"",
                                                                    param_value_len, param_value));
                        sprintf(error_msg, "Unsupported param_value");
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        break;
                    }
                }
                else if (IS_PARAM_PRESENT(param_name, "total", param_name_len))
                {

                }
                else if (IS_PARAM_PRESENT(param_name, "sort", param_name_len))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = PPSParseSortType(param_value, param_value_len, &(pps_req_params->sort_order), PPS_SORT_TYPE_CONTENT, error_msg)))
                    {
                        break;
                    }
                }
                else if (IS_PARAM_PRESENT(param_name, "facetSort", param_name_len))
                {
                    if(!SYSTEM_STATUS_IS_OK(status = PPSParseSortType(param_value, param_value_len, &(pps_req_params->sort_order), PPS_SORT_TYPE_FACET, error_msg)))
                    {
                        break;
                    }
                }
#ifdef ENABLE_SYNC_AND_GO
                else if (IS_PARAM_PRESENT(param_name, "transcodeItems", param_name_len))
                {
                    if(STRNCMP(param_value, "true", strlen("true")))
                    {
                        pps_req_params->transcode_req_params.include_transcode_items = true;
                    }
                    else if(STRNCMP(param_value, "false", strlen("false")))
                    {
                        pps_req_params->transcode_req_params.include_transcode_items = false;
                    }
                    else
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        sprintf(error_msg, "Invalid filter transcodeItems value for PPS %s ",param_value);
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid filter transcodeItems value for PPS %s",param_value));
                    }
                }
#endif
                else
                {
                     DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter len=%d, name=\"%s\"",
                                                            param_name_len, param_name));
                     sprintf(error_msg, "Invalid paramater name");
                     status = DP_API_STATUS_INVALID_PARAMETER;
                     break;
                }
            }
            /* &filter:series=& : Param Value length will be ZERO for Empty Series Query */
            else if( param_name && param_name_len && STRNCMP(param_name, "filter:series", strlen("filter:series")) )
            {
                status = GetPPSRequestFilterSeriesId(param_value,param_value_len,
                    (USHORT *)&(pps_req_params->series_ids), &(pps_req_params->series_id_count), error_msg);
                if(!SYSTEM_STATUS_IS_OK(status))
                 {
                     break;
                 }
            }
            else
            {
                 DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameters name "));
                 sprintf(error_msg, "Invalid paramater name");
                 status = DP_API_STATUS_INVALID_PARAMETER;
                 break;
            }
        }while (query_offset + 1 < query_length);

        if( (CHECK_PPS_TYPE(pps_req_params->pps_type , DPA_REQUEST_TYPE_PPS_REMINDERS)) &&
            ((CHECK_BIT(pps_req_params->pps_state, DPA_REQUEST_STATE_ACTIVE)) != DPA_REQUEST_STATE_ACTIVE) )
        {
            DIAG_LOG_WARN(g_dp_diag_segment_id,("Invalid filter:state for filter:type=REMINDER"));
            sprintf(error_msg, "Invalid filter:state for filter:type=REMINDER");
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
    }
    else
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Query is NULL/Length is zero Leng:[%d]",
                                                                        query_length ));
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id,("BuildQueryFromRequestParams - Exit status[%x] ",status));

    return status;
}

/*****************************************************************************
* Function Name : GetPPSRequestFilterParams()
* Description   : Gets the PPS request filter type from the query
* Returns       : success/failure
*****************************************************************************/
static SYSTEM_STATUS GetPPSRequestFilterParams(const UBYTE *param_name,
                                               const UBYTE *param_value,
                                               USHORT param_name_len,
                                               USHORT param_value_len,
                                               PPS_REQUEST_PARAMS *pps_req_params,
                                               UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    UBYTE *profile_name = NULL;
    ULONG profile_id = 0;

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (IS_PARAM_PRESENT(param_name, "filter:type", param_name_len))
    {
        /* Filter PPS Type will be supported for CATALOG query only */
        if(CHECK_BIT(pps_req_params->pps_type , DPA_REQUEST_TYPE_PPS_CATALOG))
        {
            status = GetPPSRequestFilterType(param_value, param_value_len, &pps_req_params->pps_type, error_msg);
        }
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:state", param_name_len))
    {
        /* Filter PPS State will be supported for CATALOG query only */
        if(CHECK_BIT(pps_req_params->pps_type , DPA_REQUEST_TYPE_PPS_CATALOG))
        {
            status = GetPPSRequestFilterState(param_value, param_value_len,
                &pps_req_params->pps_type, &pps_req_params->pps_state, error_msg);
        }
    }
    /* Considering Content-Id and Schedule Instance Id same ,as both contains: contentId~instanceId */
    else if ((IS_PARAM_PRESENT(param_name, "filter:contentId", param_name_len))
        || (IS_PARAM_PRESENT(param_name, "filter:scheduleInstance", param_name_len)))
    {
        status = GetPPSRequestFilterContentId(param_value,param_value_len, pps_req_params, error_msg);
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:channel", param_name_len))
    {
        status = GetPPSRequestFilterChannelId(param_value,param_value_len, &(pps_req_params->event_locator), &(pps_req_params->lcn_value), error_msg);
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:notificationHandle", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:startTime", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:contentPlayUri", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:genre", param_name_len))
    {
        status = GetPPSRequestFilterGenre(param_value,param_value_len,
            (USHORT *)&(pps_req_params->genre_count), (USHORT *)&(pps_req_params->genre_subgenre_list),error_msg);
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:series", param_name_len))
    {
        status = GetPPSRequestFilterSeriesId(param_value,param_value_len,
            (USHORT *)&(pps_req_params->series_ids), &(pps_req_params->series_id_count),error_msg);
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:show", param_name_len))
    {
    }
    /*  filter:played=true or false */
    else if (IS_PARAM_PRESENT(param_name, "filter:played", param_name_len))
    {
        if(STRNCMP(param_value, "true", strlen("true")))
        {
            pps_req_params->is_played = PPS_EVENT_PLAYED;
        }
        else if(STRNCMP(param_value, "false", strlen("false")))
        {
            pps_req_params->is_played = PPS_EVENT_NOT_PLAYED;
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf(error_msg, "Invalid filter played value for PPS %s ",param_value);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid filter played value for PPS %s",param_value));
        }
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:adult", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:recordingId", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:parentalRating", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:pvr", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:user", param_name_len))
    {
    }
    /* filter:hasConflicts=true or false */
    else if (IS_PARAM_PRESENT(param_name, "filter:hasConflicts", param_name_len))
    {
        if(STRNCMP(param_value, "true", strlen("true")))
        {
            pps_req_params->is_conflicts_present = true;
        }
        else if(STRNCMP(param_value, "false", strlen("false")))
        {
            pps_req_params->is_conflicts_present = false;
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf(error_msg, "Invalid filter hasConflicts value for PPS %s ",param_value);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid filter hasConflicts value for PPS %s",param_value));
        }
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:modifiedSince", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:recurrence", param_name_len))
    {
            status = GetPPSRequestFilterRecurrenceId(param_value,param_value_len, &(pps_req_params->recurrance), error_msg);
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:expire", param_name_len))
    {
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:lastPlayed", param_name_len))
    {
    }
#ifdef ENABLE_SYNC_AND_GO
    else if (IS_PARAM_PRESENT(param_name, "filter:transcodeProfile", param_name_len))
    {
        pps_req_params->transcode_req_params.include_transcode_items = true;
        profile_name=DPA_JSON_Malloc(param_value_len+1);
        if(!profile_name)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Memory Allocation for profile_name was failed "));
            status = DP_API_STATUS_NOT_OK;
        }
        else
        {
             strncpy(profile_name, param_value, param_value_len);
             if( SYSTEM_STATUS_IS_OK(VWSS_TRANSCODE_GetProfileIdFromProfileName(profile_name, &profile_id)))
             {
                 pps_req_params->transcode_req_params.transcode_profile = profile_id;
             }
             else
             {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in function : VWSS_TRANSCODE_GetProfileIdFromProfileName"));
                status = DP_API_STATUS_NOT_OK;
             }
             DPA_JSON_Free(profile_name);
             profile_name = NULL;
         }
    }
    else if (IS_PARAM_PRESENT(param_name, "filter:transcodeState", param_name_len))
    {
        pps_req_params->transcode_req_params.include_transcode_items = true;
        if(STRNCMP(param_value,"BOOKED",param_value_len))
        {
            SET_BIT_FOR_DPA(pps_req_params->transcode_req_params.transcode_state,DPA_PPS_TRANSCODE_STATE_BOOKED);
        }
        else if(STRNCMP(param_value,"TRANSCODING",param_value_len))
        {
            SET_BIT_FOR_DPA(pps_req_params->transcode_req_params.transcode_state,DPA_PPS_TRANSCODE_STATE_TRANSCODING);
        }
        else if(STRNCMP(param_value,"TRANSCODED",param_value_len))
        {
            SET_BIT_FOR_DPA(pps_req_params->transcode_req_params.transcode_state,DPA_PPS_TRANSCODE_STATE_TRANSCODED);
        }
        else if(STRNCMP(param_value,"FAILED",param_value_len))
        {
            SET_BIT_FOR_DPA(pps_req_params->transcode_req_params.transcode_state,DPA_PPS_TRANSCODE_STATE_FAILED);
        }
        else if(STRNCMP(param_value,"SUSPENDED",param_value_len))
        {
            SET_BIT_FOR_DPA(pps_req_params->transcode_req_params.transcode_state,DPA_PPS_TRANSCODE_STATE_SUSPENDED);
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf(error_msg, "Invalid transcodeState for PPS %s ",param_value);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid transcodeState for PPS %s",param_value));
        }
    }
#endif
#ifdef ENABLE_RCE_SUPPORT
    else if (IS_PARAM_PRESENT(param_name, "filter:bookmarkType", param_name_len))
    {
        if(STRNCMP(param_value,"user",param_value_len))
        {
             pps_req_params->bookmark_params.type = DBB_BOOKMARK_TYPE_USER;
        }
        else if(STRNCMP(param_value,"system",param_value_len))
        {
            pps_req_params->bookmark_params.type = DBB_BOOKMARK_TYPE_SYSTEM;
        }
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf(error_msg, "Invalid bookmarkType for PPS %s ",param_value);
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid bookmarkType for PPS %s",param_value));
        }
     }
#endif
    else
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter len=%d, name=\"%s\"",
                                                param_name_len, param_name));
        sprintf(error_msg, "Unsupported filter parameter : %s",param_name);
        status = DP_API_STATUS_INVALID_PARAMETER;

    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterType( const UBYTE *param_value,
                                        USHORT param_value_len,
                                                DPA_REQUEST_TYPE *pps_type,
                                                UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

/* As LINEAR-RECORDING includes both Recording and Booking */
    if(STRNCMP(param_value, "LINEAR-RECORDING", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_RECORDING);
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_BOOKING);
    }
    else if( STRNCMP(param_value, "REMINDER", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_REMINDERS);
    }
    else if( STRNCMP(param_value, "VOD-ASSET", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_VOD_ASSETS);
    }
    else if( STRNCMP(param_value, "RECOMMENDATION", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_RECOMMENTAIONS);
    }
    else if( STRNCMP(param_value, "PDL", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PDL);
    }
    else if( STRNCMP(param_value, "RECURRENCE", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_RECURRENCE);
    }
    else if( STRNCMP(param_value, "COLLAPSED-INSTANCE", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_COLLAPSED_INSTANCE);
    }
    else if( STRNCMP(param_value, "LIST-ITEM", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_LIST);
    }
    else if( STRNCMP(param_value, "PUSH-RECORDING", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH);
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        sprintf(error_msg, "Invalid Filter Type Params for PPS ");
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Filter Type Params for PPS"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterState( const UBYTE *param_value,
                                        USHORT param_value_len,
                                        DPA_REQUEST_TYPE *pps_type,
                                                DPA_PPS_REQUEST_STATE *pps_state,
                                                UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterState"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(STRNCMP(param_value, "BOOKED", param_value_len))
    {
/* As BOOKED state comes under following request types - LINEAR-RECORDINGS / PDL / PUSH-RECORDING */
        if((CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_BOOKING)) ||
            (CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_PDL)) ||
            (CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH)))
        {
            SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_BOOKED);
        }
        else
        {
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_BOOKING);
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PDL);
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH);
            SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_BOOKED);
        }
    }
/* As RECORDING state comes under following request types - LINEAR-RECORDINGS /PUSH-RECORDING */
    else if( STRNCMP(param_value, "RECORDING", param_value_len))
    {
        if((CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_BOOKING)) ||
            (CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH)))
        {
            SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_RECORDING);
        }
        else
        {
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_RECORDING);
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH);
            SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_RECORDING);
        }
    }
/* As RECORDED state comes under following request types - LINEAR-RECORDINGS /PUSH-RECORDING */
    else if( STRNCMP(param_value, "RECORDED", param_value_len))
    {
        if((CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_BOOKING)) ||
            (CHECK_BIT(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH)))
        {
            SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_RECORDED);
        }
        else
        {
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_RECORDING);
            SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PUSH);
            SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_RECORDED);
        }
    }
    else if( STRNCMP(param_value, "DOWNLOADING", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PDL);
        SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_DOWNLOADING);
    }
    else if( STRNCMP(param_value, "DOWNLOADED", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_PDL);
        SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_DOWNLOADED);
    }
    else if( STRNCMP(param_value, "FAILED", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_FAILED);
    }
    else if( STRNCMP(param_value, "DELETED", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_DELETED);
    }
    else if( STRNCMP(param_value, "EXPIRED", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_EXPIRED);
    }
    else if( STRNCMP(param_value, "ACTIVE", param_value_len))
    {
        SET_BIT_FOR_DPA(*pps_type, DPA_REQUEST_TYPE_PPS_REMINDERS);
        SET_BIT_FOR_DPA(*pps_state, DPA_REQUEST_STATE_ACTIVE);
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        sprintf(error_msg, "Invalid Filter State Params for PPS ");
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Filter State Params for PPS"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterContentId(const UBYTE *param_value,
                                                USHORT param_value_len,
                                                PPS_REQUEST_PARAMS *pps_req_params,
                                                UBYTE *error_msg)
{
    USHORT offset = 0;
    UBYTE *local_content_id = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LOCATOR locator = { LOCATOR_TYPE_DVB_REF_EVENT, 0 };

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterContentId"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(param_value_len)
    {
        if(NULL == (local_content_id = DPA_JSON_Malloc(param_value_len+1)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Malloc Failed for Filter Content-Instance Id in PPM"));
            status = DP_API_STATUS_NOT_OK;
        }
        /* filter:contentId=contentId~instanceId */
        else
        {
            strncpy(local_content_id, param_value, param_value_len);
            local_content_id[param_value_len] = '\0';

            if(NULL == (pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id = DPA_JSON_Malloc(PPS_FIELD_LENGTH)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Malloc Failed for Filter Content Id in PPM"));
                sprintf(error_msg, "Internal server error for Filter Content Id ");
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else if(NULL == (pps_req_params->schedule_instance.sch_inst_val.content_instance_value.instance_id = DPA_JSON_Malloc(PPS_FIELD_LENGTH)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Malloc Failed for Filter Instance Id in PPM"));
                DPA_JSON_Free(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id);
                sprintf(error_msg, "Internal server error for Filter Instance Id");
                status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            }
            else
            {
                memset(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id, 0, PPS_FIELD_LENGTH);
                memset(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.instance_id, 0, PPS_FIELD_LENGTH);

                offset += DPA_JSON_UTIL_GetWordFromPath(local_content_id+offset,
                    pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id, TILT_DELIMITER);
                offset += DPA_JSON_UTIL_GetWordFromPath(local_content_id+offset,
                    pps_req_params->schedule_instance.sch_inst_val.content_instance_value.instance_id, TILT_DELIMITER);

                /* verifying if we have empty instance or content ID */
                if(strlen(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id) == 0
                    || strlen(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.instance_id) == 0)
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    sprintf(error_msg, "Invalid ContentId Params for PPS, content_id or instance_id is NULL ");
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid ContentId Params for PPS, content_id or instance_id is NULL"));
                }
                /* Verifying if Content Id has DVB prefix */
                else if(STRNCMP(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id, DVB_FORMAT_PREFIX, DVB_PREFIX_LENGTH))
                {
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("Execute query on Event Ref \n"));
                    pps_req_params->schedule_instance.sch_format = PPS_SCHEDULE_INSTANCE_FORMAT_DVB;

                    /* event ref will be created from DVB Quadralet, and query will be executed on Event Ref field in DB */
                    if(SYSTEM_STATUS_IS_OK(status = VWSS_UTIL_GetLocatorFromDVBUrl
                        (pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id , &locator)))
                    {
                        pps_req_params->schedule_instance.sch_inst_val.event_row_id = DP_CREATE_EVENT_LOCATOR( \
                           locator.loc.evt_ref.original_network_id, \
                           locator.loc.evt_ref.transport_stream_id, \
                           locator.loc.evt_ref.service_id, \
                           locator.loc.evt_ref.event_id );
                    }
                    else
                    {
                        status = DP_API_STATUS_INVALID_PARAMETER;
                        sprintf(error_msg, "Invalid ContentId Params for PPS %s ",param_value);
                        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid ContentId Params for PPS"));
                    }
                }
                else
                /* As content ID doesnt have DVB Quadralet, query will be executed on Content and Instance Id field in DB */
                {
                    DIAG_LOG_INFO(g_dp_diag_segment_id,("Execute Query on Content and Instance Id \n"));
                    pps_req_params->schedule_instance.sch_format = PPS_SCHEDULE_INSTANCE_FORMAT_CONTENT_INSTANCE;
                }

                DPA_JSON_Free(local_content_id);
            }
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        sprintf(error_msg, "Empty ContentId Params for PPS %s ",param_value);
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Empty ContentId Params for PPS"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterChannelId(const UBYTE *param_value,
                                            USHORT param_value_len,
                                            unsigned long long *event_loc,
                                            USHORT *lcn,
                                            UBYTE *error_msg)
{
    unsigned long long on_id = 0,ts_id = 0,srv_id = 0;
    UBYTE *channel_id = NULL;
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterChannelId"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(param_value_len)
    {
        if(NULL == (channel_id = DPA_JSON_Malloc(param_value_len)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("Malloc Failed for Event Locator in PPS"));
            sprintf(error_msg, "Internal server error for Event Locator ");
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        /* filter:channel=dvb://onid.tsid.sid?chid=LCN */
        else
        {
            strncpy(channel_id,param_value,param_value_len);
            if(sscanf(channel_id,"dvb://%X.%X.%X?chid=%u",&on_id,&ts_id,&srv_id,lcn) == 4)
            {
                *event_loc = on_id | (ts_id << 16) | (srv_id << 32);
                DPA_JSON_Free(channel_id);
            }
           else
           {
               status = DP_API_STATUS_INVALID_PARAMETER;
               sprintf(error_msg, "Invalid ChannelId Params for PPS %s",channel_id);
               DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid ChannelId Params for PPS %s",channel_id));
           }
        }
    }
    else
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        sprintf(error_msg, "Invalid ChannelId Params for PPS ");
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid ChannelId Params for PPS"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterSeriesId(const UBYTE *param_value,
                                                 USHORT param_value_len,
                                                 USHORT *series_id,
                                                 USHORT *series_id_count,
                                                 UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE temp_series_id[PPS_FIELD_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterSeriesId"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* NOTE: Combination of empty and valid Series Id is not supported for now
        eg: filter:series=&filter:series=123
        Verifying if there was any empty series id before */
    if( param_value_len && *series_id_count == 1 && series_id[0] == 0 )
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        sprintf(error_msg, "Empty & Non-Empty Series Id is Not Supported");
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Empty & Non-Empty Series Id is Not Supported"));
    }
    else if(*series_id_count >= PPS_MAX_FILTER_COUNT)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        sprintf(error_msg, "Series Id Query Limit Exceeded");
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Series Id Query Limit Exceeded"));
    }
    /* Empty Series Id: filter:series= */
    else if( !param_value_len )
    {
        /* If we received empty series id, verifying if there was any valid series id before
            eg: filter:series=123&filter:series= */
        if( *series_id_count )
        {
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            sprintf(error_msg, "Non-Empty & Empty Series Id is Not Supported ");
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("Non-Empty & Empty Series Id is Not Supported"));
        }
        else
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id,("Empty Series Id is Supported"));
            status = DP_API_STATUS_OK;

            /* Setting Series Count to 1 in case of empty series Id */
            (*series_id_count) = 1;
        }
    }
    /* Single or Multi Series Id: filter:series=123&filter:series=456 */
    else if( param_value_len )
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id,("Single-Multi Series Id is Supported"));

        /* Getting series Id value, converting it into integer and update it in Series Id array */
        strncpy(temp_series_id, param_value, param_value_len);
        temp_series_id[param_value_len] = '\0';
        series_id[*series_id_count] = atoi(temp_series_id);

        /* Increment Series Id count */
        (*series_id_count)++;

        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterGenre(const UBYTE * param_value,
    USHORT param_value_len,
    USHORT *genre_count,
    USHORT *genre_subgenre_list,
    UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT genre_value = 0,sub_genre_value = 0;

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterGenre"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(*genre_count >= PPS_MAX_FILTER_COUNT)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        sprintf(error_msg, "Genre Query Limit Exceeded");
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Genre Query Limit Exceeded"));
    }
    /* genre_subgenre_list is 2-D integer which had [genre_value][sub_genre_value] */
    /* genre format in query [ filter:genre=genre_value~sub_genre_value ] */
    else if(param_value_len &&
        sscanf(param_value,"%X~%X", &genre_value, &sub_genre_value))
    {
        genre_subgenre_list[*genre_count*COLUMNS_IN_GENRE_LIST + 0] = genre_value;
        genre_subgenre_list[*genre_count*COLUMNS_IN_GENRE_LIST + 1] = sub_genre_value;

        (*genre_count)++;
    }
    else
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        sprintf(error_msg, "Genre Value Invalid");
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Genre Value Invalid"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS GetPPSRequestFilterRecurrenceId(const UBYTE *param_value,
                                                     USHORT param_value_len,
                                                     DPA_PPS_RECURRANCE_TYPES *recur_type,
                                                     UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("GetPPSRequestFilterRecurrenceId"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if( param_value_len )
    {
        if(STRCMP(param_value,"SERIES"))
            *recur_type = PPS_RECURRANCE_EVENT_SERIES;
        else if(STRCMP(param_value,"XPUSH"))
            *recur_type = PPS_RECURRANCE_EVENT_XPUSH;
        else if(STRCMP(param_value,"DAILY"))
            *recur_type = PPS_RECURRANCE_TIME_DAILY;
        else if(STRCMP(param_value,"WEEKLY"))
            *recur_type = PPS_RECURRANCE_TIME_WEEKLY;
        else if(STRCMP(param_value,"WEEKEND"))
            *recur_type = PPS_RECURRANCE_TIME_WEEKEND;
        else if(STRCMP(param_value,"WEEKDAY"))
            *recur_type = PPS_RECURRANCE_TIME_WEEKDAY;
        else
        {
            status = DP_API_STATUS_INVALID_PARAMETER;
            sprintf(error_msg, "Invalid RecurrenceId for PPS %s ",param_value);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS PPSParseSortType(const UBYTE* param_value,
                                   USHORT param_value_len,
                                   PPS_SORT_ORDER *sort_order,
                                   PPS_SORT_TYPE pps_sort_type,
                                   UBYTE *error_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT offset=0, dest_index = 0;
    UBYTE temp_sort_keyword[PPS_FIELD_LENGTH] = {0};
    UBYTE *temp_sort = NULL;
    UBYTE *sort_type = NULL;

    DIAG_DECLARE_FUNCTION(("PPSParseSortType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(NULL == (sort_type = DPA_JSON_Malloc(param_value_len+100)))
    {
        sprintf(error_msg, "Internal server error for sort");
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for PPS Sort"));
    }
    else if(NULL == (temp_sort = DPA_JSON_Malloc(param_value_len + 1)))
    {
        sprintf(error_msg, "Internal server error for sort");
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("Memory allocation is failed for PPS Temp Sort"));
    }
    else
    {
        strncpy(temp_sort,param_value,param_value_len);
       temp_sort[param_value_len] = '\0';

        while(temp_sort[offset])
        {
            if(offset)
                dest_index += sprintf((sort_type)+dest_index, ",");

           memset(temp_sort_keyword, 0, PPS_FIELD_LENGTH);
            offset += DPA_JSON_UTIL_GetWordFromPath(temp_sort+offset,temp_sort_keyword,',');

            if(pps_sort_type == PPS_SORT_TYPE_FACET)
            {
                if(STRNCMP(temp_sort_keyword, "count", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+count", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ASC", "Count");
                }
                else if(STRNCMP(temp_sort_keyword, "-count", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s DESC", "Count");
                }
                else
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    DIAG_LOG_FATAL(g_dp_diag_segment_id,("Invalid param-%s ",temp_sort_keyword));
                    DPA_JSON_Free(sort_type);
                    DPA_JSON_Free(temp_sort);
                    sort_type = NULL;
                    sprintf(error_msg, " Invalid SORT Param - %s ",temp_sort_keyword);
                    break;
                }
            }
            else if(pps_sort_type == PPS_SORT_TYPE_CONTENT)
            {
                if(STRNCMP(temp_sort_keyword, "title", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+title", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-title", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_TITLE));
                    dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else if(STRNCMP(temp_sort_keyword, "startTime", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+startTime", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-startTime", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_START_TIME));
                    dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else if(STRNCMP(temp_sort_keyword, "created", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+created", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_START_TIME));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-created", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_START_TIME));
                        dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else if(STRNCMP(temp_sort_keyword, "endAvailability", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+endAvailability", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXPIRATION_TIME));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-endAvailability", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EXPIRATION_TIME));
                    dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else if(STRNCMP(temp_sort_keyword, "expiration", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+expiration", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-expiration", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE));
                    dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else if(STRNCMP(temp_sort_keyword, "genre", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+genre", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_GENRE));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-genre", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_GENRE));
                        dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else if(STRNCMP(temp_sort_keyword, "lastPlayed", strlen(temp_sort_keyword))
                    || STRNCMP(temp_sort_keyword, "+lastPlayed", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_TIME));
                    dest_index += sprintf((sort_type)+dest_index, " ASC ");
                }
                else if(STRNCMP(temp_sort_keyword, "-lastPlayed", strlen(temp_sort_keyword)))
                {
                    dest_index += sprintf((sort_type)+dest_index, " %s ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_LAST_PLAYED_TIME));
                        dest_index += sprintf((sort_type)+dest_index, " DESC ");
                }
                else
                {
                    status = DP_API_STATUS_INVALID_PARAMETER;
                    DIAG_LOG_FATAL(g_dp_diag_segment_id,("Invalid param-%s ",temp_sort_keyword));
                    DPA_JSON_Free(sort_type);
                    DPA_JSON_Free(temp_sort);
                    sort_type = NULL;
                    sprintf(error_msg, " Invalid SORT Param - %s ",temp_sort_keyword);
                    break;
                }
            }
            else
            {
                status = DP_API_STATUS_INVALID_PARAMETER;
                DIAG_LOG_FATAL(g_dp_diag_segment_id,(" Invalid sort type. Only content or facet sort supported !!! "));
                DPA_JSON_Free(sort_type);
                DPA_JSON_Free(temp_sort);
                sort_type = NULL;
                sprintf(error_msg, " Invalid sort type. Only content or facet sort supported !!! ");
                break;
            }

        }
    }

    if(pps_sort_type == PPS_SORT_TYPE_FACET)
    {
        sort_order->facet_sort_type = sort_type;
    }
    else if(pps_sort_type == PPS_SORT_TYPE_CONTENT)
    {
        sort_order->sort_type = sort_type;
    }

    DPA_JSON_Free(temp_sort);
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

#ifdef ENABLE_RCE_SUPPORT
static USHORT BuildPPSBookmarkDBQuery(PPS_REQUEST_PARAMS *pps_req_params,
                                      UBYTE * sql_stmt,
                                      BOOLEAN * cond_flag)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT query_count = 0;
    uint32_t program_id = 0 ;
    uint32_t bookmark_id = 0 ;
    char *content_instance_id = NULL;
    STATUS mw_status = ERROR;
    DIAG_DECLARE_FUNCTION(("BuildPPSBookmarkDBQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    if (pps_req_params->bookmark_params.bookmark_id != NULL)
    {
        bookmark_id = atoi(pps_req_params->bookmark_params.bookmark_id);
        query_count += sprintf((sql_stmt+query_count),"SELECT * FROM %s WHERE ROWID=%d",
                               DP_BOOKMARK_TABLE_NAME,bookmark_id);
    }
    else
    {
        content_instance_id = pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id;
        mw_status = CU_GetContentReference(content_instance_id,
                                           CU_GET_REF_TYPE_PROGRAM_ID,
                                           (void*)&program_id,
                                           sizeof(program_id));
        if( mw_status == OK)
        {
            if (pps_req_params->bookmark_params.type == DBB_BOOKMARK_TYPE_USER)
            {
                query_count += sprintf((sql_stmt+query_count),"SELECT * FROM %s WHERE program_id=%d AND bookmark_type=%d",
                                       DP_BOOKMARK_TABLE_NAME, program_id,pps_req_params->bookmark_params.type);
            }
            else if (pps_req_params->bookmark_params.type == DBB_BOOKMARK_TYPE_SYSTEM)
            {
                query_count += sprintf((sql_stmt+query_count),"SELECT * FROM %s WHERE program_id=%d AND bookmark_type=%d",
                                       DP_BOOKMARK_TABLE_NAME, program_id,pps_req_params->bookmark_params.type);
            }
            else
            {
                query_count += sprintf((sql_stmt+query_count), "SELECT * FROM %s WHERE program_id=%d",
                                       DP_BOOKMARK_TABLE_NAME, program_id);
            }
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return query_count;
}
#endif

static USHORT AddFilterParamsToPPSQuery(PPS_REQUEST_PARAMS *pps_req_params,
                                                    UBYTE* sql_stmt,
                                                    BOOLEAN *cond_flag)
{
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION(("AddFilterParamsToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Validating if we have any other type along with catalog */
    if( pps_req_params->pps_type != DPA_REQUEST_TYPE_INVALID &&
        pps_req_params->pps_type > GET_VALUE_FROM_BIT_POS(DPA_REQUEST_TYPE_PPS_CATALOG))
    {
        query_count += AddFilterRequestTypeToPPSQuery(pps_req_params->pps_type,(sql_stmt+query_count), cond_flag);
    }

    /*No extra field needed for active reminders. Validation for invalid state(other than ACTIVE) for reminder already done.*/
    /* Adding State condition query */
    if( !(CHECK_BIT(pps_req_params->pps_type , DPA_REQUEST_TYPE_PPS_REMINDERS))
        && (pps_req_params->pps_type != DPA_REQUEST_TYPE_INVALID)
        && (pps_req_params->pps_state != DPA_REQUEST_STATE_UNDEF) )
    {
        query_count += AddFilterRequestStateToPPSQuery(pps_req_params->pps_type, pps_req_params->pps_state,
            (sql_stmt+query_count), cond_flag);
    }

    /* Adding Type condition query */
    if(pps_req_params->series_id_count)
    {
        query_count += AddFilterSeriesIdToPPSQuery((USHORT *)pps_req_params->series_ids,
            pps_req_params->series_id_count,(sql_stmt+query_count), cond_flag);
    }

    /* Adding Content & Instance Id condition query */
    if(pps_req_params->schedule_instance.sch_format)
    {
        query_count += AddFilterContentIdToPPSQuery(pps_req_params->schedule_instance,
                    (sql_stmt+query_count), cond_flag);
    }

    /* Adding Type Event Locator query */
    if(pps_req_params->lcn_value && pps_req_params->event_locator)
    {
        query_count += AddFilterEventLocatorToPPSQuery(pps_req_params->event_locator,
                    pps_req_params->lcn_value,(sql_stmt+query_count), cond_flag);
    }

    /* Adding Recurrance condition query */
    if(pps_req_params->recurrance != PPS_RECURRANCE_TYPE_UNDEF )
    {
        query_count += AddFilterRecurranceToPPSQuery(pps_req_params->recurrance,(sql_stmt+query_count), cond_flag);
    }

    /* Adding Genre condition query */
    if(pps_req_params->genre_count)
    {
        query_count += AddFilterGenreToPPSQuery((USHORT *)pps_req_params->genre_subgenre_list, pps_req_params->genre_count,(sql_stmt+query_count), cond_flag);
    }

    /* Adding Played condition query */
    if(pps_req_params->is_played != PPS_EVENT_PLAY_UNDEF)
    {
       query_count += AddFilterIsPlayedToPPSQuery(pps_req_params->is_played, (sql_stmt+query_count), cond_flag);
    }

#ifdef ENABLE_SYNC_AND_GO
    /*Adding transcodeProfile condition*/
    if( (pps_req_params->transcode_req_params.include_transcode_items == true)
        && (pps_req_params->transcode_req_params.transcode_profile !=0 ) )
    {
        query_count += AddFilterTranscodeProfileToPPSQuery(pps_req_params->transcode_req_params.transcode_profile, (sql_stmt+query_count), cond_flag);
    }

    /*Adding transcodeState condition*/
    if( (pps_req_params->transcode_req_params.include_transcode_items == true) &&
        (pps_req_params->transcode_req_params.transcode_state != DPA_PPS_TRANSCODE_STATE_INVALID) )
    {
        query_count += AddFilterTranscodeStateToPPSQuery(pps_req_params->transcode_req_params.transcode_state, (sql_stmt+query_count), cond_flag);
    }
#endif
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
* Function Name : AddFilterRequestTypeToPPSQuery
* Description   :
* Returns       :
*****************************************************************************/
static USHORT AddFilterRequestTypeToPPSQuery(DPA_REQUEST_TYPE pps_type,
                                           UBYTE *sql_stmt,
                                           BOOLEAN *cond_flag)
{
    USHORT query_cnt = 0;
    USHORT dpa_req_type = 0;
    BOOLEAN first_entry = false;

    DIAG_DECLARE_FUNCTION(("AddFilterRequestTypeToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    DIAG_LOG_INFO(g_dp_diag_segment_id,("AddFilterRequestTypeToPPSQuery -- Entry"));

    DIAG_LOG_INFO(g_dp_diag_segment_id,("AddFilterRequestTypeToPPSQuery -- reqType[%d]",
                                pps_type));

    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);
    query_cnt += sprintf((sql_stmt+query_cnt), " ( ");

    for (dpa_req_type = 0; dpa_req_type < DPA_REQUEST_TYPE_LAST_VALUE; ++dpa_req_type)
    {
        /* Ignoring Catalog, as it doesn't require any specific query, and it will also avoid empty braces */
        if (CHECK_BIT(pps_type, dpa_req_type) && (dpa_req_type != DPA_REQUEST_TYPE_PPS_CATALOG))
        {
            if(first_entry)
                query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);
            else
                first_entry = true;

            switch(dpa_req_type)
            {
                case DPA_REQUEST_TYPE_PPS_CATALOG:
                {
                    /*Catalog includes bookings, recordings, PDL, recommendations,VOD, reminders*/
                }
                break;

                case DPA_REQUEST_TYPE_PPS_BOOKING:
                case DPA_REQUEST_TYPE_PPS_RECORDING:
/* EMD_PLANNER_PROP_STRATEGY_RECORD is set for PDL & XPUSH contents, but there doesnt come under LINEAR-RECORDING */
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " ( ");
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1 ",PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_RECORD));
                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s != 1 ",PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT));
                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);
                    query_cnt += sprintf((sql_stmt+query_cnt), " ((%s & %d) = 0) ",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE), DBP_BOOKING_TYPE_PUSH);
                    query_cnt += sprintf((sql_stmt+query_cnt), " ) ");
                }
                break;

                case DPA_REQUEST_TYPE_PPS_PDL:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1 ",PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT));
                }
                break;

                case DPA_REQUEST_TYPE_PPS_RECOMMENTAIONS:
                {
                   /*Not supported for now*/
                }
                break;

                case DPA_REQUEST_TYPE_PPS_REMINDERS:
                {
                    /*Bit 02 is for EMD_PLANNER_PROP_STRATEGY_REMIND*/
                   query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1 ",PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_STRATEGY_REMIND));
                }
                break;

                case DPA_REQUEST_TYPE_PPS_VOD_ASSETS:
                {
                   /*Not supported for now*/
                }
                break;

                case DPA_REQUEST_TYPE_PPS_LIST:
                {
                    /*Not supported for now*/
                }
                break;

                case DPA_REQUEST_TYPE_PPS_PUSH:
                {
                    /* DBP_BOOKING_TYPE: DBP_BOOKING_TYPE_PUSH */
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s & %d ",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_BOOKING_TYPE), DBP_BOOKING_TYPE_PUSH);
                }
                break;

                default:
                {
                    /* Do Nothing : Default is just to avoid warnings */
                }
            }
        }
    }

    query_cnt += sprintf((sql_stmt+query_cnt), " )");

    /*Show items for which SHOW bit is set.*/
    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);
    query_cnt += sprintf((sql_stmt+query_cnt), " ( ");
    query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1 ",PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_SHOW));
    query_cnt += sprintf((sql_stmt+query_cnt), " )");

    DIAG_LOG_INFO(g_dp_diag_segment_id,("AddFilterRequestTypeToPPSQuery -- Exit"));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, 0);

    return query_cnt;
}

/*****************************************************************************
* Function Name : AddFilterRequestStateToPPSQuery
* Description   : adds requested state condition to the query for recordings.
* Returns       : query_cnt
*****************************************************************************/
static USHORT AddFilterRequestStateToPPSQuery(DPA_REQUEST_TYPE pps_type,
                                            DPA_PPS_REQUEST_STATE pps_state,
                                            UBYTE *sql_stmt,
                                            BOOLEAN *cond_flag)
{
    USHORT query_cnt = 0;
    USHORT dpa_req_state = 0;
    BOOLEAN first_entry = false;

    DIAG_DECLARE_FUNCTION(("AddFilterRequestStateToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("AddFilterRequestStateToPPSQuery -- reqState[%d]",
                                pps_state));

    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);
    query_cnt += sprintf((sql_stmt+query_cnt), " ( ");

    for (dpa_req_state=0; dpa_req_state<DPA_REQUEST_STATE_LASTVALUE; ++dpa_req_state)
    {
        if (CHECK_BIT(pps_state, dpa_req_state))
        {
            if(first_entry)
                query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);
            else
                first_entry = true;

            switch(dpa_req_state)
            {
                case DPA_REQUEST_STATE_BOOKED:
                query_cnt += sprintf((sql_stmt+query_cnt),"(");
                /* BOOKED state is valid for PDL / LINEAR-RECORDING / PUSH-RECORDING request types. */
                /* For PDL, EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS field has to be referred.*/
                if(CHECK_BIT(pps_type, DPA_REQUEST_TYPE_PPS_PDL))
                {
                    query_cnt += sprintf((sql_stmt+query_cnt),"( %s = %d )",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS),DBP_BOOKING_STATUS_BOOKED);
                    /* Checking if LINEAR-RECORDING / PUSH-RECORDING is also set, to append OR before it */
                    if( CHECK_BIT(pps_type, DPA_REQUEST_TYPE_PPS_BOOKING) ||
                        CHECK_BIT(pps_type, DPA_REQUEST_TYPE_PPS_PUSH) )
                    {
                        query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);
                    }
                }
                /* For LINER_RECORDING & PUSH-RECORDING, EMD_PLANNER_PROP_RECORD_BOOKING_STATUS field has to be referred. */
                if( CHECK_BIT(pps_type, DPA_REQUEST_TYPE_PPS_BOOKING) ||
                    CHECK_BIT(pps_type, DPA_REQUEST_TYPE_PPS_PUSH) )
                {
                   query_cnt += sprintf((sql_stmt+query_cnt),"( %s = %d )",
                    PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS), DBP_BOOKING_STATUS_BOOKED);
                }
                query_cnt += sprintf((sql_stmt+query_cnt),")");
                break;

                case DPA_REQUEST_STATE_RECORDING:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), "(( %s = %d",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS), DBP_BOOKING_STATUS_STARTING);
                   query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS), DBP_BOOKING_STATUS_IN_PROGRESS);
                   query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d )",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS), DBP_BOOKING_STATUS_ENDING);

                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);

                    /* State only valid if FAILED bit is not in Planner DB field [EMD_PLANNER_PROP_IS_FAILED]*/
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s != 1 )", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
                }
                break;

                case DPA_REQUEST_STATE_RECORDED:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), "( %s = %d",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RECORD_BOOKING_STATUS), DBP_BOOKING_STATUS_ENDED);

                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);

                    /* State only valid if FAILED bit is not in Planner DB field [EMD_PLANNER_PROP_IS_FAILED]*/
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s != 1 )", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
                }
                break;

                case DPA_REQUEST_STATE_ACTIVE:
                {
                    /* File X37_ctlg.h -Enum:XREMINDER_BOOKING_STATUS   E_XREMINDER_BOOKING_STATUS_TO_REMIND */
                   query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_XTV_EVENT_STATUS));
                   query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                   /* File X37_ctlg.h -Enum:XREMINDER_BOOKING_STATUS   E_XREMINDER_BOOKING_STATUS_REMINDED */
                   query_cnt += sprintf((sql_stmt+query_cnt), " %s = 2", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_XTV_EVENT_STATUS));
                }
                break;

                case DPA_REQUEST_STATE_FAILED:
                {
                   /* Planner DB field   EMD_PLANNER_PROP_IS_FAILED */
                   query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
                }
                break;

                case DPA_REQUEST_STATE_DOWNLOADING:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), "(( %s = %d",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS), DBP_BOOKING_STATUS_STARTING);
                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS), DBP_BOOKING_STATUS_IN_PROGRESS);
                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d )",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS), DBP_BOOKING_STATUS_ENDING);

                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);

                    /* State only valid if FAILED bit is not in Planner DB field [EMD_PLANNER_PROP_IS_FAILED]*/
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s != 1 )", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
                }
                break;

                case DPA_REQUEST_STATE_DOWNLOADED:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), "( %s = %d",
                        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS),DBP_BOOKING_STATUS_ENDED);

                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);

                    /* State only valid if FAILED bit is not in Planner DB field [EMD_PLANNER_PROP_IS_FAILED]*/
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s != 1 )", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_FAILED));
                }
                break;

                case DPA_REQUEST_STATE_DELETED:
                {
                   /* Planner DB field   EMD_PLANNER_PROP_IS_DELETED */
                   query_cnt += sprintf((sql_stmt+query_cnt), " %s = 1", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_DELETED));
                }
                break;

                case DPA_REQUEST_STATE_EXPIRED:
                {
                    /* Need to handle */
                }
                break;
            }
        }
    }

        query_cnt += sprintf((sql_stmt+query_cnt), " )");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_cnt;
}

static USHORT AddFilterRecurranceToPPSQuery( DPA_PPS_RECURRANCE_TYPES recurrance,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION(("AddFilterEventLocatorToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

#if 0 /* This below logic has to entirely corrected, so commenting it as of now */
    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt+query_count), "(" );
    query_count += sprintf((sql_stmt+query_count), " ( %s ) & 1 = 0 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);

    switch (recurrance)
    {
        case PPS_RECURRANCE_EVENT_SERIES:
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 1) & 1 = 1 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 4) & 1 = 0 ", "(", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
        break;
        case PPS_RECURRANCE_EVENT_XPUSH:
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 1) & 1 = 1 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 4) & 1 = 1 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
        break;
        case PPS_RECURRANCE_TIME_DAILY:
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 1) & 1 = 0 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 8) & 3 = 0 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
        break;
        case PPS_RECURRANCE_TIME_WEEKLY:
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 1) & 1 = 0 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 8) & 3 = 1 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
        break;
        case PPS_RECURRANCE_TIME_WEEKEND:
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 1) & 1 = 0 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 8) & 3 = 2 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
        break;
        case PPS_RECURRANCE_TIME_WEEKDAY:
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 1) & 1 = 0 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " ( %s >> 8) & 3 = 3 ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_RESERVED_1));
          break;
        default:
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("Invalied Recurrence Param"));
    }
    query_count += sprintf((sql_stmt+query_count), ")" );
#endif

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

static USHORT AddFilterGenreToPPSQuery( USHORT *genre, USHORT genre_count, UBYTE* sql_stmt, BOOLEAN *cond_flag)
{
    USHORT query_count =0;
    USHORT i=0;

    DIAG_DECLARE_FUNCTION(("AddFilterGenreToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt+query_count), "(" );
    for(i=0; i < genre_count; i++)
    {
        if(i)
        {
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_OR);
        }

        /* genre is 2-D integer which had [genre_value][sub_genre_value] */
        query_count += sprintf((sql_stmt+query_count), "(" );
        query_count += sprintf((sql_stmt+query_count), " %s = %d ",
        PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_GENRE), genre[i*COLUMNS_IN_GENRE_LIST + 0]);

        /* As sub-genre is optional */
        if( genre[i * COLUMNS_IN_GENRE_LIST + 1] != 0 )
        {
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((sql_stmt+query_count), " %s = %d ",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SUBGENRE), genre[i*COLUMNS_IN_GENRE_LIST + 1]);
        }
        query_count += sprintf((sql_stmt+query_count), ")" );
    }
    query_count += sprintf((sql_stmt+query_count), ")" );

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

static USHORT AddFilterIsPlayedToPPSQuery( PPS_EVENT_PLAY_TYPE play_type,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION(("AddFilterIsPlayedToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt+query_count), "(" );
    query_count += sprintf((sql_stmt+query_count), " %s  = %d ", PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_IS_VIEWED), (play_type == PPS_EVENT_PLAYED ? 1 : 0));
    query_count += sprintf((sql_stmt+query_count), ")" );

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

#ifdef ENABLE_SYNC_AND_GO
static USHORT AddFilterTranscodeProfileToPPSQuery( ULONG transcoded_profile,
                                            UBYTE* sql_stmt,
                                            BOOLEAN *cond_flag)
{
    USHORT query_count =0;

    DIAG_DECLARE_FUNCTION(("AddFilterTranscodeProfileToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt + query_count), " PRGID IN ( SELECT PRGID FROM %s WHERE ", TRANSCODE_TABLE_NAME);

    query_count += sprintf((sql_stmt+query_count), " %s  = \"%ld\" ", PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_PROFILE), transcoded_profile);
    query_count += sprintf((sql_stmt+query_count), ")" );

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

static USHORT AddFilterTranscodeStateToPPSQuery(DPA_PPS_TRANSCODE_STATE transcode_state,
                                            UBYTE *sql_stmt,
                                            BOOLEAN *cond_flag)
{
    USHORT query_cnt = 0;
    USHORT dpa_req_state = 0;
    BOOLEAN first_entry = false;

    DIAG_DECLARE_FUNCTION(("AddFilterTranscodeStateToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("AddFilterTranscodeStateToPPSQuery -- reqState[%d]",
                                transcode_state));

    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_AND);
    query_cnt += sprintf((sql_stmt + query_cnt), " PRGID IN ( SELECT PRGID FROM %s WHERE ", TRANSCODE_TABLE_NAME);

    for (dpa_req_state=0; dpa_req_state<DPA_PPS_TRANSCODE_STATE_LAST; ++dpa_req_state)
    {
        if (CHECK_BIT(transcode_state, dpa_req_state))
        {
            if(first_entry)
                query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);
            else
                first_entry = true;

            switch(dpa_req_state)
            {
                case DPA_PPS_TRANSCODE_STATE_BOOKED:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);
                }
                break;

                case DPA_PPS_TRANSCODE_STATE_TRANSCODING:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE);

                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), E_XTRANSCODE_BOOKING_STATUS_TRANSCODING);

                    query_cnt += AddConditionToQuery((sql_stmt+query_cnt), cond_flag, ADD_OR);

                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE);
                }
                break;

                case DPA_PPS_TRANSCODE_STATE_TRANSCODED:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), E_XTRANSCODE_BOOKING_STATUS_ENDED);
                }
                break;

                case DPA_PPS_TRANSCODE_STATE_FAILED:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s != %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_ERROR), TRANSCODE_ERR_OK);
                }
                break;

                case DPA_PPS_TRANSCODE_STATE_SUSPENDED:
                {
                    query_cnt += sprintf((sql_stmt+query_cnt), " %s = %d",
                        PVRDB_TRANSCODE_PROPERTY_NAME(EMD_TRANSCODE_PROP_TRANSCODE_STATE), E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);
                }
                break;

            }
        }
    }

    query_cnt += sprintf((sql_stmt+query_cnt), " )");

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_cnt;
}
#endif


static USHORT AddFilterEventLocatorToPPSQuery(unsigned long long event_locator,
                                        USHORT lcn_value, UBYTE* sql_stmt, BOOLEAN *cond_flag)
{
    USHORT query_count =0;
#if 0

    DIAG_DECLARE_FUNCTION(("AddFilterEventLocatorToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt+query_count), "(" );

    query_count += sprintf((sql_stmt+query_count), DB_FIELD_PVR_EVENT_LOCATOR " = %lld ",event_locator);
    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt+query_count), DB_FIELD_PVR_LCN " = %d ",lcn_value);

    query_count += sprintf((sql_stmt+query_count), ")" );

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
#endif
    return query_count;
}

static USHORT AddFilterContentIdToPPSQuery(PPS_SCHEDULE_INSTANCE_VALUE sch_instance_id,
                                                UBYTE* sql_stmt,
                                                BOOLEAN *cond_flag)
{
    USHORT query_count =0;
    USHORT length = 0;

    DIAG_DECLARE_FUNCTION(("AddFilterContentIdToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
    query_count += sprintf((sql_stmt+query_count), "(" );

    switch( sch_instance_id.sch_format )
    {
    /* As content ID doesnt have DVB Quadralet, query will be executed on Content and Instance Id fields in DB */
    case PPS_SCHEDULE_INSTANCE_FORMAT_CONTENT_INSTANCE:
        length = strlen(sch_instance_id.sch_inst_val.content_instance_value.content_id);
        query_count += sprintf((sql_stmt+query_count), " %s LIKE \"%s\" ",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_CONTENTID),
                UnescapeString(sch_instance_id.sch_inst_val.content_instance_value.content_id, &length));

    query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);

        length = strlen(sch_instance_id.sch_inst_val.content_instance_value.instance_id);
        query_count += sprintf((sql_stmt+query_count), " %s LIKE \"%s\" ",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_INSTANCE_ID),
                UnescapeString(sch_instance_id.sch_inst_val.content_instance_value.instance_id, &length));
        break;

    /* As content ID has DVB Quadralet, query will be executed on Event Ref field in DB */
    case PPS_SCHEDULE_INSTANCE_FORMAT_DVB :
        query_count += sprintf((sql_stmt+query_count), " %s = %lld ",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_EVENT_REF), sch_instance_id.sch_inst_val.event_row_id);
        break;

    default :
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Invalid Schedule Format Value"));
    }
    query_count += sprintf((sql_stmt+query_count), ")" );

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

static USHORT AddFilterSeriesIdToPPSQuery(USHORT *series_id,USHORT series_id_count,
    UBYTE* sql_stmt, BOOLEAN *cond_flag)
{
    USHORT query_count =0;
    UBYTE empty_series_id[PPS_FIELD_LENGTH] = "\'\'";
    USHORT i=0;

    DIAG_DECLARE_FUNCTION(("AddFilterSeriesIdToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += AddConditionToQuery((sql_stmt+query_count),cond_flag,ADD_AND);

/* When series id count is ONE and series id value is ZERO, then empty series id is considered */
    if(series_id_count == 1 && series_id[0] == 0)
    {
        query_count += sprintf((sql_stmt+query_count), " ( %s IS %s OR %s = %s ) ",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID), "NULL",
            PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID), empty_series_id);
    }
    else
    {
        query_count += sprintf((sql_stmt+query_count), "(" );
        for(i=0; i<series_id_count; i++)
        {
            if(i)
            {
                query_count += AddConditionToQuery((sql_stmt+query_count),cond_flag,ADD_OR);
            }
            query_count += sprintf((sql_stmt+query_count), " ( %s = %u ) ",
                PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_SERIES_ID), series_id[i] );
        }
        query_count += sprintf((sql_stmt+query_count), ")" );
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

static USHORT AddSortOrderByToPPSQuery(PPS_SORT_ORDER sort_order,
                                            UBYTE *sql_stmt,
                                            PPS_SORT_TYPE sort_type)
{
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION(("AddSortOrderByToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    query_count += sprintf((sql_stmt+query_count), " ORDER BY ");
    if(sort_type == PPS_SORT_TYPE_CONTENT)
    {
        query_count += sprintf((sql_stmt+query_count), " %s ", sort_order.sort_type);
    }
    else if(sort_type == PPS_SORT_TYPE_FACET)
    {
        query_count += sprintf((sql_stmt+query_count), " %s ", sort_order.facet_sort_type);
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
* Function Name : AddNumberOfRecordsToPPSQuery()
* Description   : adds number of records to the sql query
* Returns       : query_count
*****************************************************************************/
static USHORT AddNumberOfRecordsToPPSQuery(USHORT limit, USHORT offset, UBYTE *sql_stmt)
{
    USHORT query_count = 0;

    DIAG_DECLARE_FUNCTION(("AddNumberOfRecordsToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id,("AddNumberOfRecordsToPPSQuery -- Count[%d] offset[%d]",
                                limit, offset ));

    if (sql_stmt && limit)
    {
        query_count += sprintf((sql_stmt+query_count), " LIMIT %d,%d", offset, limit); // LIMIT index, count
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

/*****************************************************************************
* Function Name : FreePPSQueryParams()
* Description   : free query params
* Returns       : status
*****************************************************************************/
static SYSTEM_STATUS FreePPSQueryParams(PPS_REQUEST_PARAMS *pps_req_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("FreePPSQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (pps_req_params->sort_order.sort_type)
    {
        status = DPA_JSON_Free(pps_req_params->sort_order.sort_type);
    }

    if (pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id
        || pps_req_params->schedule_instance.sch_inst_val.content_instance_value.instance_id)
    {
        status = DPA_JSON_Free(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.content_id);
        status = DPA_JSON_Free(pps_req_params->schedule_instance.sch_inst_val.content_instance_value.instance_id);
    }
#ifdef ENABLE_RCE_SUPPORT
    if (pps_req_params->bookmark_params.bookmark_id != NULL)
    {
        status = DPA_JSON_Free(pps_req_params->bookmark_params.bookmark_id);
    }
#endif

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/*****************************************************************************
* Function Name : AddConditionToQuery()
* Description   : adds AND or OR or WHERE condition to the query
* Returns       : count
*****************************************************************************/
static USHORT AddConditionToQuery(UBYTE *sql_stmt, BOOLEAN *cond_flag, BOOLEAN and_or_flag)
{
    int count = 0;
    if (!*cond_flag)
    {
        count = sprintf(sql_stmt, " WHERE ");
        *cond_flag = TRUE;
    }
    else
    {
        if (and_or_flag)
            count = sprintf(sql_stmt, " AND ");
        else
            count = sprintf(sql_stmt, " OR ");
    }
    return count;
}

/*****************************************************************************
* Function Name : AddPPSItemConditionToPPSQuery()
* Description   : adds programId condition to query
* Returns       : count
*****************************************************************************/
static USHORT AddPPSItemConditionToPPSQuery(const UBYTE *path,
                                                    UBYTE* sql_stmt,
                                                    BOOLEAN *cond_flag,
                                                    const UBYTE *token_string)
{
    uint8_t content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    uint32_t program_id = 0 ;
    USHORT query_count = 0;
    STATUS mw_status = ERROR;
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("AddPPSItemConditionToPPSQuery"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (SYSTEM_STATUS_IS_OK (status = VWSS_UTIL_GetTokenUsingIndicator((uint8_t*)path, (uint8_t*)token_string, PPS_CI_INDICATOR_CHAR, content_id)))
    {
        mw_status = CU_GetContentReference(content_id,
                                           CU_GET_REF_TYPE_PROGRAM_ID,
                                           (void*)&program_id,
                                           sizeof(program_id));
        if( mw_status == OK)
        {
            query_count += AddConditionToQuery((sql_stmt+query_count), cond_flag, ADD_AND);
            query_count += sprintf((char*)(sql_stmt+query_count), "%s=%d",
                                    PVRDB_PROPERTY_NAME(EMD_PLANNER_PROP_PROGRAMID), program_id);
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Failed to extract content identifier from path!!"));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, DP_API_STATUS_OK);
    return query_count;
}

