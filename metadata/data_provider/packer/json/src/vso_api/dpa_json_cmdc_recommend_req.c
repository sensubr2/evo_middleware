/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : 
*  File Name           : dpa_json_cmdc_recommend_req.c
*  Author              : 
*  Originated          : 
*
*  Description         : 
*
*
******************************************************************************/

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "sqlite3.h"
/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_common.h"

#include "type.h"
#include "vws_json.h"

/* Inter module includes */
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"

/***************Static Functions Declarations*****************************************/

static SYSTEM_STATUS VerifyRecommendQueryPath(DPA_JSON_REQUEST_PARAMS *request_params);


/***************Global Functions Definitions*****************************************/

/*****************************************************************************
 *  Function Name : DPA_JSON_GetRecommendList
 *****************************************************************************/
 /*!
 *  \brief This function will frame JSON response from Input params
 *
 *  \param[IN] request_params : Which has filter values to get appropriate JSON response
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetRecommendList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status  = DP_API_STATUS_NOT_OK;
    VWS_JSON_Context_t json_resp = {0};
    UBYTE error_param[MAX_ERROR_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("DPA_JSON_GetRecommendList");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(!IsValidRequest(request_params))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("IsValidRequest failed"));
        return status;
    }
    else if(DP_API_STATUS_OK != (status = VerifyRecommendQueryPath(request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("VerifyRecommendQueryPath failed with with 0x%08X",status));
        strncpy(error_param,request_params->path,
            (request_params->path_length > MAX_ERROR_LENGTH)?(MAX_ERROR_LENGTH-1):(request_params->path_length));
        error_param[MAX_ERROR_LENGTH-1] = '\0';
    }
    /* TO DO: As for now, we are sending Service Response for Recommendation APIs 
     so we are using Service Code for Query Parsing and JSON Forming. 
     When we have relevant code for Recommendation also then doing following 
     cmdc_json_cmdc_recommend_req : Query Parsing and Sqlite query formation 
     cmdc_json_cmdc_recommend_resp : JSON Response formation  */
    else if(!SYSTEM_STATUS_IS_OK(status = DPA_JSON_GetServiceList(request_params)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("ParseCMDCQuery Failed with status : %x  ",status));
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if(!SYSTEM_STATUS_IS_OK( InitJSONResponse(&json_resp,request_params)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("InitJSONResponse failed "));
        }
        else if (!SYSTEM_STATUS_IS_OK (status = DPA_JSON_CMDC_ComposeJsonError(&json_resp, status, error_param)))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_CMDC_ComposeJsonError failed with with 0x%08X",
                            status));
        }

        if (!SYSTEM_STATUS_IS_OK (status = TermJSONResponse(&json_resp, NULL, NULL)))
        {
            SET_ERROR_MESSAGE(status, DP_API_STATUS_INTERNAL_SERVER_ERROR, error_param, INTERNAL_ERROR_SOURCE);
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}


/***************Static Functions Definitions*****************************************/

static SYSTEM_STATUS VerifyRecommendQueryPath(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status  = DP_API_STATUS_INVALID_PARAMETER;
    USHORT count = 0;
    UBYTE panel_id[MAX_DEF_STRING_LENGTH] = {0};

    DIAG_DECLARE_FUNCTION("VerifyRecommendQueryPath");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (STRNCMP(request_params->path, DPA_JSON_REQUEST_PATH_RECOMMEND, DPA_JSON_REQUEST_PATH_RECOMMEND_LEN))
    {
        count = strlen(DPA_JSON_REQUEST_PATH_RECOMMEND);
        count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count),
                                             panel_id, BACKLASH_DELIMITER);

        if(panel_id[0] == '\0')
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Invalid Panel ID...."));
            status = DP_API_STATUS_INVALID_PARAMETER;
        }
        else if (STRNCMP((request_params->path + count),
                                REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH,
                                REQUEST_RECOMMEND_SERVICE_PREFERENCE_PATH_LEN))
        {
            status = DP_API_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

