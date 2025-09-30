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
 *  Project Name        : Data Provider User profile queries
 *  Task/Module Name    : DP USER_PROFILE
 *  File Name           : dpa_json_ref_user_Profiles_req.c
 *  Author              :
 *  Originated          :
 *
 *  Description         : This file provides the interfaces to interact
 *                        with the data base
 *
 ******************************************************************************/

#include <stdlib.h>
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

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "x37_common.h"
#include "xtvtypes.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "memcfg.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_diag.h"

/* Inter module includes */
#include "sqlite3.h"
#include "locator.h"

/* LPS includes */
#include "lpsapi_common.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_util.h"

/* Ref Api Includes */
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_util.h"
#include "dpa_json_ref_user_profiles.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/***************Static functions*****************************/
static SYSTEM_STATUS BuildUserProfileSQLQueryFromRequestParams(USER_PROFILE_PARAMS params,
        DPA_USER_PROFILES_REQUEST_TYPE request_type,
        USHORT num_services,
        UBYTE *sql_stmt);

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
            DPA_JSON_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt);

static SYSTEM_STATUS GetRefUserProfileID(UBYTE *keyword, UBYTE *user_profile_id);

static SYSTEM_STATUS GetRefUserProfileRequestType (UBYTE *path,
        USHORT path_length,
        USER_PROFILE_PARAMS *param,
        DPA_USER_PROFILES_REQUEST_TYPE *request_type);

/******************************************************************************
 *  Function Name : DPA_JSON_GetRefUserProfiles
 *****************************************************************************/
/*!
 *  \brief          An interface to create a new get list request from the DP.
 *
 *  \param[IN]      request_params - the data provider request strucutre
 *                      DPA_JSON_REQUEST_PARAMS
 *
 *  \param[OUT]     response_params - DPA_RESPONSE_PARAMS
 *
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetRefUserProfiles(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
    DPA_USER_PROFILES_REQUEST_TYPE request_type = DPA_USER_PROFILES_CONFIG_TYPE_INVALID;
    VWS_JSON_Context_t json_resp = {0};
    UBYTE *sql_stmt = NULL;
    USER_PROFILE_PARAMS params = {0};
    int str_operation_ret_status                      = 0;
    USHORT num_services = 0;

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetRefUserProfiles"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_GetRefUserProfiles"));
    num_services = ENGAPIDvbSimGetNumberOfServices(SATELLITE_FRONTEND);

    if ((request_params == NULL) || (request_params->response_callback == NULL))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("DP request_params is NULL"));
        goto Exit;
    }
    else if(DP_API_STATUS_OK != InitJson(&json_resp, request_params))
    {
        sys_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("InitJson failed !!"));
        goto Exit;
    }
    else  if (ERR_IS_OK(strcmp_s((const char*)request_params->method,sizeof(request_params->method),
            HTTP_REQ_GET,&str_operation_ret_status)) &&
            (str_operation_ret_status))
    {
        /* only GET is supported. send error code 405 */
        sys_status = DP_API_STATUS_UNSUPPORTED_METHOD;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("DP request_params is NULL"));
        goto Exit;
    }
    else if (DP_API_STATUS_OK !=
            (sys_status = GetRefUserProfileRequestType (request_params->path,
                request_params->path_length, &params, &request_type)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("GetRefUserProfileRequestType failed !!"));
        goto Exit;
    }
    else
    {
        if ((sql_stmt = (UBYTE *)DPA_JSON_Malloc(MAX_QUERY_SIZE)) == NULL)
        {
            /* error code :Internal server error */
            sys_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("DPA_Malloc failed !!"));
        }
        else if (DP_API_STATUS_OK != (sys_status  = BuildUserProfileSQLQueryFromRequestParams(
                        params,
                        request_type,
                        num_services,
                        sql_stmt)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("BuildUserProfileSQLQueryFromRequestParams failed !!"));
        }
        else
        {
            if (DP_API_STATUS_OK == (sys_status = DPA_JSON_ExecuteUserProfilesQueryAndGetJSONResponse(&json_resp,
                     sql_stmt, request_type, num_services)))
            {
                sys_status = DP_API_STATUS_OK;
            }
        }
    }

Exit:

    if (sys_status != DP_API_STATUS_OK)
    {
        DPA_JSON_REF_FormErrorJson(&json_resp,sys_status) ;
    }
    TermJson(&json_resp, sql_stmt);

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, sys_status);
    return sys_status;
}

/******************************************************************************
 *  Function Name : BuildUserProfileSQLQueryFromRequestParams
 *****************************************************************************/
/*!
 *  \brief          An interface to build sql query from path.
 *
 *  \param[IN]      json_resp - Structure which contains json information
 *
 *  \param[IN]      request_type  - type of request
 *
 *  \param[OUT]     sql_stmt - constructed query
 *
 *  \return         SYSTEM_STATUS_OK - Upon success.
 *                  Corresponding error - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS BuildUserProfileSQLQueryFromRequestParams(USER_PROFILE_PARAMS params,
        DPA_USER_PROFILES_REQUEST_TYPE request_type,
        USHORT num_services,
        UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION (("BuildUserProfileSQLQueryFromRequestParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (request_type == DPA_USER_PROFILES_REQUEST_TYPE_FAVORITES)
    {
        if (EPGE_NV_MAX_NUM_USERS == 1)
        {
            /* If there is only one user, then we need to consider All user ID also*/
            sprintf((char *)sql_stmt, "%s AND ("USER_PROFILE_FAV_DB_USERID" = %d \
                    OR "USER_PROFILE_FAV_DB_USERID" = %d)",
                    USER_PROFILE_FAVORITE_QUERY_STMT, params.user_profile_id, ALL_USER_ID);
        }
        else
        {
            sprintf((char *)sql_stmt, "%s AND "USER_PROFILE_FAV_DB_USERID" = %d",
                    USER_PROFILE_FAVORITE_QUERY_STMT, params.user_profile_id);
        }
    }
    else if (request_type == DPA_USER_PROFILES_REQUEST_TYPE_LOCKED)
    {
        if (num_services != 0)
        {
        sprintf((char *)sql_stmt, "%s", USER_PROFILE_LOCKED_QUERY_STMT);
        }
        else
        {
            sprintf((char *)sql_stmt, "SELECT BLOCKED.s_LCN AS "USER_PROFILE_JSON_LOGICALCHANNELNUMBER" FROM \
                BLOCKED WHERE BLOCKED.s_LCN NOT LIKE %u", ILLEGAL_CHANNEL_NUMBER);
        }
    }
    else
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,(" Mandatory fields are missing.."));
        status = DP_API_STATUS_INVALID_PARAMETER;
    }
    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}


/******************************************************************************
 *  Function Name : InitJson
 *****************************************************************************/
/*!
 *  \brief          An interface to initialise JSON.
 *
 *  \param[IN]      json_resp - json context
 *
 *  \param[IN]      request_params - structure contains request params
 *
 *  \return         DP_API_STATUS_OK on success.
 *
 *****************************************************************************/
static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
        DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("InitJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("InitJson failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb = request_params->response_callback;
        json_resp->userData = request_params->user_data;
        status = DP_API_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : TermJson
 *****************************************************************************/
/*!
 *  \brief          An interface to terminate JSON
 *
 *  \param[IN]      json_resp - json context
 *
 *  \param[IN]      sql_stmt - pointer to free
 *
 *  \return         DP_API_STATUS_OK on success.
 *
 *****************************************************************************/
static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION(("TermJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (sql_stmt)
    {
        DPA_JSON_Free(sql_stmt);
        sql_stmt = NULL;
    }

    VWS_JSON_Context_Term(json_resp);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}
/******************************************************************************
 *  Function Name : GetRefUserProfileID
 *****************************************************************************/
/*!
 *  \brief          An interface to validate and copy user profile id
 *
 *  \param[IN]      keyword - string which contains userprofileid
 *
 *  \param[OUT]     user_profile_id - to store user profile id
 *
 *  \return         DP_API_STATUS_NOT_OK/DP_API_STATUS_NO_DATA/DP_API_STATUS_OK
 *
 *****************************************************************************/
static SYSTEM_STATUS GetRefUserProfileID(UBYTE *keyword, UBYTE *user_profile_id)
{

    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    UBYTE *errorcode = NULL;
    int base = 0;
    DIAG_DECLARE_FUNCTION(("GetRefUserProfileID"));

    if(strnlen_s((const char *)keyword,MAX_LENGTH))
    {
        /* validating the given string is decimal or not */
        *user_profile_id = (UBYTE)strtol((const char *)keyword,(char**)&errorcode,base);
        /*
        1)If errorcode is not NULL, strtol() stores the address of the first  invalid character (ex:if string is  "123abc") in *errorcode(address of abc).
        2)If there were no digits at all((ex:if string is"abc")),strtol() stores the original value of keyword in *errorcode (and strtol returns 0).
        3)If the entire string is valid decimal number , *errorcode is '\0',  strtol will return integer vallue .*/

        if(*errorcode != '\0')
        {
            status = DP_API_STATUS_NO_DATA;
        }
        else if (*user_profile_id >= EPGE_NV_MAX_NUM_USERS)
        {
            /* Invalid profile id ,send error code:404 */
            status = DP_API_STATUS_NO_DATA;
        }
        else
        {
            status = DP_API_STATUS_OK;
        }
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("User Profile ID is:%d", *user_profile_id));
    }
    else
    {
        /* profile id is not  present in request.Send error code 404*/
        status = DP_API_STATUS_NO_DATA;
    }
    return status;
}

/******************************************************************************
 *  Function Name : GetRefUserProfileRequestType
 *****************************************************************************/
/*!
 *  \brief          An interface to Capture USER_PROFILE credentials from Path
 *
 *  \param[IN]      USER_PROFILE path,path_length
 *
 *  \param[OUT]      USER_PROFILE type
 *
 *  \return         DP_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
static SYSTEM_STATUS GetRefUserProfileRequestType (UBYTE *path,
        USHORT path_length,
        USER_PROFILE_PARAMS *params,
        DPA_USER_PROFILES_REQUEST_TYPE *request_type)
{
    SYSTEM_STATUS status                = DP_API_STATUS_OK;
    USHORT count                        = 0;
    UBYTE keyword[MAX_LENGTH]           = {0};
    int str_operation_ret_status = 0;

    DIAG_DECLARE_FUNCTION(("GetRefUserProfileRequestType"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!path || !path_length)
    {
        return DP_API_STATUS_NOT_OK;
    }

    do
    {
        count += DPA_JSON_UTIL_GetWordFromPath((path + count), keyword,
                BACKLASH_DELIMITER);
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("USER_PROFILE Query Keyword:%s", keyword));

        /* check for 'userProfiles' keyword */
        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                REF_USER_PROFILES,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
        {
            count += DPA_JSON_UTIL_GetWordFromPath((path + count), keyword,
                    BACKLASH_DELIMITER);

            /*Gets the user_profile_id*/
            if (DP_API_STATUS_OK != (status = GetRefUserProfileID(keyword, &(params->user_profile_id))))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("UserProfileID is NOT VALID or MISSING"));
                break;
            }
        }
        /* check for 'settings' keyword*/
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
               USER_PROFILE_SETTINGS,&str_operation_ret_status)) &&
               (!str_operation_ret_status))
        {
            /* gets if there is any specific preference_name */
            count += DPA_JSON_UTIL_GetWordFromPath((path + count), params->preference_name,
                    BACKLASH_DELIMITER);
            break;
        }
    } while(count < (path_length - 1));

    if (status == DP_API_STATUS_OK)
    {
        /* The ending keyword was 'settings' ? */
        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_SETTINGS,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
        {
            /* check if the keyword following 'settings'  is 'favoriteChannels' */
            if(ERR_IS_OK(strcmp_s((const char*)params->preference_name,sizeof(params->preference_name),
                            USER_PROFILE_FAVORITECHANNELS,&str_operation_ret_status)) &&
                    (!str_operation_ret_status))
            {
                *request_type = DPA_USER_PROFILES_REQUEST_TYPE_FAVORITES;
            }
            /* check if the keyword following 'settings'  is 'lockedChannels' */
            else if(ERR_IS_OK(strcmp_s((const char*)params->preference_name,sizeof(params->preference_name),
                            USER_PROFILE_LOCKEDCHANNELS,&str_operation_ret_status)) &&
                    (!str_operation_ret_status))
            {
                *request_type = DPA_USER_PROFILES_REQUEST_TYPE_LOCKED;
            }
            else
            {
                /* if the keyword following 'settings' is  not  favoriteChannels  then */
                /* send error code 404 */
                /* We do not hit this case today, because vws will not call DPA_JSON_GetRefUserProfiles if */
                /*  'favoriteChannles'/lockedChannels keyword is not present in the request*/
                status = DP_API_STATUS_NO_DATA;
            }
        }
        else
        {
            /* settings keyword is not found :send error code 404*/
            status = DP_API_STATUS_NO_DATA;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Mandatory Parameter is missing"));
        }
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);

    return status;
}

