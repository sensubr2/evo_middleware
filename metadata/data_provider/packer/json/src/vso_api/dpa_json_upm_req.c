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
*  Task/Module Name    : DP UPM
*  File Name           : dpa_json_upm_req.c
*  Author              : Vamsi U
*  Originated          : 16-Sep-2013
*
*  Description         : This file provides the interfaces to interact
*                        with the data base
*
******************************************************************************/
#ifdef METADATA_SIMULATOR
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#include "sqlite3.h"
#include "metadata_types.h"
#include "vws_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_upm.h"
#include "dpa_json_util.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("UPM: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("UPM: "); printf y; printf("\n")
#define DIAG_LOG_WARN(x, y)         printf("UPM: WARN "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("UPM: ERROR "); printf y; printf("\n")
#define DIAG_LOG_FATAL(x, y)        printf("UPM: FATAL "); printf y; printf("\n")

#else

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

    /* Nvram Includes */
#include "nvcfg.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"

    /* Inter module includes */
#include "sqlite3.h"
#include "dp_api.h"
#include "sqlite3.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_util.h"
#include "dpa_json_upm.h"

#endif /* METADATA_SIMULATOR */

/***************Static functions*****************************/
static SYSTEM_STATUS BuildUPMSQLQueryFromRequestParams(UPM_PARAMS params,
                                                       DPA_UPM_REQUEST_TYPE upm_type,
                                                       UBYTE *sql_stmt);

static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t *json,
                                          USHORT item,
                                          const UBYTE *code,
                                          const UBYTE *error_msg);

static void AddEmptyMessageToJsonResponse(VWS_JSON_Context_t *json);

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                     DPA_JSON_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt);

static SYSTEM_STATUS ErrorMessage(VWS_JSON_Context_t *json_resp,
                                  UPM_STATUS status,
                                  DPA_UPM_REQUEST_TYPE upm_type);

static UPM_STATUS GetUserProfileID(UBYTE *keyword, USHORT *user_profile_id);

static UPM_STATUS GetHouseHoldID(UBYTE *keyword, UBYTE *house_hold_id);

static DPA_UPM_REQUEST_TYPE GetUPMCredentials (UBYTE *path,
                                               USHORT path_length,
                                               UPM_PARAMS *param,
                                               DPA_UPM_REQUEST_TYPE *upm_type);

/******************************************************************************
 *  Function Name : DPA_JSON_GetUPMList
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
SYSTEM_STATUS DPA_JSON_GetUPMList(DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    DPA_UPM_REQUEST_TYPE upm_type = DPA_UPM_CONFIG_TYPE_INVALID;
    JSON_RESPONSE_CB json_cb  = {0};
    VWS_JSON_Context_t json_resp = {0};
    UBYTE json_error[256] = {0};
    UBYTE *sql_stmt = NULL;
    UPM_PARAMS params = {0};

    DIAG_DECLARE_FUNCTION(("DPA_JSON_GetUPMList"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("DPA_JSON_GetUPMList"));
    InitJson(&json_resp, request_params);

    if ((request_params == NULL) || (request_params->response_callback == NULL))
    {
        status = DP_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("DP request_params is NULL"));
        goto Exit;
    }

    if (UPM_STATUS_OK !=
        (status = GetUPMCredentials (request_params->path, request_params->path_length, &params, &upm_type)))
    {
        status = ErrorMessage(&json_resp, UPM_MANDATORY_FIELD_MISSING, upm_type);
        DIAG_LOG_FATAL(g_dp_diag_segment_id,("GetUPMCredentials failed !!"));
        goto Exit;
    }

    if (upm_type == DPA_UPM_REQUEST_TYPE_WISHLISTS)
    {
        if (UPM_STATUS_OK != (status = ExecuteNvRamActionAndGetJSONResponse(&json_resp, upm_type)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("DPA_JSON_GetUPMList - Failed to GetWishListAndFormJson--[%X]",
                status));
        }
    }
    else
    {
        if ((sql_stmt = (char*)DPA_JSON_Malloc(MAX_QUERY_SIZE)) == NULL)
        {
            status = ErrorMessage(&json_resp, UPM_INTERNAL_SERVER_ERROR, upm_type);
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("DPA_Malloc failed !!"));
        }
        else if (UPM_STATUS_OK != (status = BuildUPMSQLQueryFromRequestParams(
                                                params,
                                                upm_type,
                                                sql_stmt)))
        {
            status = ErrorMessage(&json_resp, status, upm_type);
            DIAG_LOG_FATAL(g_dp_diag_segment_id,("BuildUPMSQLQueryFromRequestParams failed !!"));
        }
        else
        {
            status = ExecuteQueryAndGetJSONResponse(&json_resp, sql_stmt, upm_type);
            if (status != UPM_STATUS_OK)
            {
                status = ErrorMessage(&json_resp, status, upm_type);
            }
                DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("\n UPM JSON RESPONSE:\n%s\n\n",
                    json_resp.buffer?json_resp.buffer:"NULL Response"));

        }
    }

Exit:
    TermJson(&json_resp, sql_stmt);

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : BuildUPMSQLQueryFromRequestParams
 *****************************************************************************/
 /*!
 *  \brief          An interface to build sql query from path.
 *
 *  \param[IN]      path - String to parse (contains params)
 *
 *  \param[IN]      path_length - length of the string
 *
 *  \param[IN]      json_resp - Structure which contains json information
 *
 *  \param[IN]      upm_type - type of request
 *
 *  \param[OUT]     sql_stmt - builded query
 *
 *
 *  \return         UPM_STATUS_OK - Upon success.
 *                  Corresponding error - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS BuildUPMSQLQueryFromRequestParams(UPM_PARAMS params,
                                                        DPA_UPM_REQUEST_TYPE upm_type,
                                                        UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = UPM_STATUS_OK;

    DIAG_DECLARE_FUNCTION (("BuildUPMSQLQueryFromRequestParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (upm_type == DPA_UPM_REQUEST_TYPE_FAVORITES)
    {
        sprintf(sql_stmt, "%s AND "UPM_FAV_DB_USERID" = %d",
                UPM_FAVORITE_QUERY_STMT, params.user_profile_id);
    }
    else if (upm_type == DPA_UPM_REQUEST_TYPE_LOCKED)
    {
        upm_type = DPA_UPM_REQUEST_TYPE_LOCKED;
        sprintf(sql_stmt, "%s", UPM_LOCKED_QUERY_STMTS);
        }
    else
        {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,(" Mandatory fields are missing.."));
        status = UPM_STATUS_NOT_OK;
    }
    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : AddErrorMessageToJsonResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to append error format to json .
 *
 *  \param[IN]      json - Structure which contains json information
 *
 *  \param[IN]      item - to add empty actual request json
 *
 *  \param[IN]      code - error code
 *
 *  \param[IN]      error_msg - error message
 *
 *
 *  \return         void.
 *
 *****************************************************************************/
static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t *json,
                                          USHORT item,
                                          const UBYTE *code,
                                          const UBYTE *error_msg)
{
    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartObject(json);

    VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, code);

    VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_MESSAGE, error_msg);

    VWS_JSON_EndObject(json);

}

/******************************************************************************
 *  Function Name : AddEmptyMessageToJsonResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to append error format to json .
 *
 *  \param[IN]      json - Structure which contains json information
 *
 *  \return         void.
 *
 *****************************************************************************/
static void AddEmptyMessageToJsonResponse(VWS_JSON_Context_t *json)
{
    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartArray(json);

    VWS_JSON_EndArray(json);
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
 *  \return         void.
 *
 *****************************************************************************/
static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                     DPA_JSON_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = UPM_STATUS_NOT_OK;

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
        status = UPM_STATUS_OK;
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
 *  \return         void.
 *
 *****************************************************************************/
static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp, UBYTE *sql_stmt)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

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
 *  Function Name : ErrorMessage
 *****************************************************************************/
 /*!
 *  \brief          An interface to frame error JSON response
 *
 *  \param[IN]      json_resp - json context
 *
 *  \param[IN]      status - type of error
 *
 *  \param[IN]      upm_type - request type
 *
 *  \return         DP_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
static SYSTEM_STATUS ErrorMessage(VWS_JSON_Context_t *json_resp,
                                  UPM_STATUS status,
                                  DPA_UPM_REQUEST_TYPE upm_type)
{
    if (status == UPM_MANDATORY_FIELD_MISSING)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_MANDATORY_PARAM_MISSING);
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_MANDATORY_PARAM_MISSING);

    }
    else if (status == UPM_INVALID_FIELD)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_BAD_REQUEST);
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_INVALID_PARAM);
    }
    else if (status == UPM_INVALID_USER_PROFILE_ID)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_BAD_REQUEST);
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_USERPROFILE_NOT_EXISTS);
    }
    else if (status == UPM_INVALID_HOUSE_HOLD_ID)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_BAD_REQUEST);
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_HOUSEHOLD_NOT_EXISTS);
    }
    else if (status == UPM_INTERNAL_SERVER_ERROR)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_INTERNAL_ERROR);
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_500,
                                        JSON_ERRDESC_INTERNAL_SERVER_ERROR);
    }
    else if (status == UPM_STATUS_NOT_OK)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_INTERNAL_ERROR);
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_INVALID_INPUT);
    }
    else if (status == UPM_DATA_UNAVAILABLE)
    {
        VWS_JSON_Set_Http_Status(json_resp, HTTP_CODE_DATA_UNAVAILABLE);
        AddEmptyMessageToJsonResponse(json_resp);
    }

    return DP_API_STATUS_OK;
}

/******************************************************************************
 *  Function Name : GetUserProfileID
 *****************************************************************************/
 /*!
 *  \brief          An interface to validate and copy user profile id
 *
 *  \param[IN]      keyword - string which contains userprofileid
 *
 *  \param[OUT]      user_profile_id - to store user profile id
 *
 *  \return         UPM_STATUS_OK/DP_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
static UPM_STATUS GetUserProfileID(UBYTE *keyword, USHORT *user_profile_id)
{

    UPM_STATUS status = UPM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION(("GetUserProfileID"));
    if (strcmp(keyword, ""))
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("User Profile ID is:%s", keyword));

         if (!strcmp(keyword, "defaultUserProfile"))
        {
            *user_profile_id = 0;
        }
        else
        {
            sscanf(keyword, "%d", user_profile_id);
        }

        if (*user_profile_id >= EPGE_NV_NUM_USER_PROFILE)
        {
            *user_profile_id = 0xFFFF;
        }
        status = UPM_STATUS_OK;
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("User Profile ID is:%d", *user_profile_id));
    }

    return status;
}

/******************************************************************************
 *  Function Name : GetHouseHoldID
 *****************************************************************************/
 /*!
 *  \brief          An interface to validate and copy house hold id
 *
 *  \param[IN]      keyword - string which contains userprofileid
 *
 *  \param[OUT]      house_hold_id - to store user profile id
 *
 *  \return         UPM_STATUS_OK/DP_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
static UPM_STATUS GetHouseHoldID(UBYTE *keyword, UBYTE *house_hold_id)
{
    UPM_STATUS status = UPM_STATUS_NOT_OK;
    DIAG_DECLARE_FUNCTION(("GetHouseHoldID"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    if (strcmp(keyword, ""))
    {
        strncpy(house_hold_id, keyword, strlen(keyword));
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("HouseHold ID is:%s", house_hold_id));
        status = UPM_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : GetUPMCredentials
 *****************************************************************************/
 /*!
 *  \brief          An interface to Capture UPM credentials from Path
 *
 *  \param[IN]      UPM path,path_length
 *
 *  \param[OUT]      UPM params,upm_type : request type
 *
 *  \return         UPM_STATUS_OK/DP_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
static SYSTEM_STATUS GetUPMCredentials (UBYTE *path,
                                               USHORT path_length,
                                               UPM_PARAMS *params,
                                               DPA_UPM_REQUEST_TYPE *upm_type)
{
    SYSTEM_STATUS status                = UPM_STATUS_OK;
    USHORT count                        = 0;
    UBYTE keyword[MAX_LENGTH]           = {0};

    DIAG_DECLARE_FUNCTION(("GetUPMCredentials"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!path || !path_length)
    {
        return UPM_STATUS_NOT_OK;
    }

    do
    {
        count += DPA_JSON_UTIL_GetWordFromPath((path + count), keyword,
                                                BACKLASH_DELIMITER);
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("UPM Query Keyword:%s", keyword));


        if (!strcmp(keyword, UPM_HOUSEHOLDS))
        {
            count += DPA_JSON_UTIL_GetWordFromPath((path + count), keyword,
                                                    BACKLASH_DELIMITER);

            /*Gets the house_hold_id*/
            if (UPM_STATUS_OK != (status = GetHouseHoldID(keyword, params->house_hold_id)))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("UPM_HOUSEHOLDS ID is NOT VALID or MISSING"));
                status = UPM_INVALID_HOUSE_HOLD_ID;
                break;
            }
        }
        else if (!strcmp(keyword, UPM_USERPROFILES))
        {
            count += DPA_JSON_UTIL_GetWordFromPath((path + count), keyword,
                                                    BACKLASH_DELIMITER);

            /*Gets the user_profile_id*/
            if (UPM_STATUS_OK != (status = GetUserProfileID(keyword, &(params->user_profile_id))))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("UserProfileID is NOT VALID or MISSING"));
                status = UPM_INVALID_USER_PROFILE_ID;
                break;
            }
            *upm_type = DPA_UPM_REQUEST_TYPE_USER_PROFILE;

            /* gets if there is any specific preference_name */
            count += DPA_JSON_UTIL_GetWordFromPath((path + count), params->preference_name,
                                                    BACKLASH_DELIMITER);
            break;
        }
        /* if the keyword is "upm" or "" we will skip bcoz URL starts with word upm and ends with space*/
        else if (!strcmp(keyword, "upm") || !strcmp(keyword, ""))
        {
        }
        else if (!strcmp(keyword, UPM_PREFERENCES))
        {
            /* gets if there is any specific preference_name */
            count += DPA_JSON_UTIL_GetWordFromPath((path + count), params->preference_name,
                                                    BACKLASH_DELIMITER);

            *upm_type = DPA_UPM_REQUEST_TYPE_PREFERENCES;
            break;
        }
    } while(count < (path_length - 1));

    if (*upm_type == DPA_UPM_REQUEST_TYPE_USER_PROFILE)
    {
        if (!strcmp(params->preference_name, UPM_WISHLISTS))
        {
            *upm_type = DPA_UPM_REQUEST_TYPE_WISHLISTS;
        }
        else if (!strcmp(params->preference_name, UPM_FAVORITECHANNELS))
        {
            *upm_type = DPA_UPM_REQUEST_TYPE_FAVORITES;
        }
        else
        {
             status = UPM_STATUS_NOT_OK;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Mandatory Parameter is missing"));
        }
    }
    else if (*upm_type == DPA_UPM_REQUEST_TYPE_PREFERENCES)
    {
        if (!strcmp(params->preference_name, UPM_LOCKEDCHANNELS))
        {
            *upm_type = DPA_UPM_REQUEST_TYPE_LOCKED;
        }
        else
        {
            status = UPM_STATUS_NOT_OK;
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("Mandatory Parameter is missing"));
        }
    }
    else
    {
        status = UPM_STATUS_NOT_OK;
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("Mandatory Parameter is missing"));
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("UPM type : %d", *upm_type));
    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

