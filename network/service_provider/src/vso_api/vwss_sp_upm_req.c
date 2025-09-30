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
*  Task/Module Name    : SP UPM
*  File Name           : vwss_sp_upm_req.c
*  Author              : Vamsi Korada
*  Originated          : 16-NOV-2013
*
*  Description         : This file provides the interfaces to interact
*                        with the data base and MW
*
******************************************************************************/
#include "stdlib.h"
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
#include "systemconfig_private.h"

    /* API Includes*/
#include "locator.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vwss_api_types.h"
#include "vwss_sp_upm.h"
#include "vwss_sp_util.h"
#include "vwss_common.h"
#include "vwss_api_types.h"
#include "vwss_util.h"
#include "vws_context.h"

    /* Inter module includes */

#include "sqlite3.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"


/***************Static functions*****************************/

static SYSTEM_STATUS GetCredentials(VWSS_SP_REQUEST_PARAMS *request_params,
                                                       VWS_JSON_Context_t *json_resp,
                                                       SP_UPM_REQUEST_TYPE *upm_type,
                                                       UPM_PARAMS *param);

static void AddErrorMessageToJsonResponse(VWS_JSON_Context_t *json,
                                          USHORT item,
                                          const char *code,
                                          const char *error_msg);

static void AddEmptyMessageToJsonResponse(VWS_JSON_Context_t *json);

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp,
                                VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS ErrorMessage(VWS_JSON_Context_t *json_resp,
                                  UPM_STATUS status,
                                  SP_UPM_REQUEST_TYPE upm_type);

static UPM_STATUS GetValidUserProfileID(UBYTE *keyword,
                                    UBYTE *user_profile_id);

static UPM_STATUS GetValidHouseholdID(UBYTE *src, UBYTE *dest);

static SYSTEM_STATUS GetResourcePref(VWS_JSON_Context_t *json_resp,
                                                        UPM_PARAMS *params);


static SYSTEM_STATUS GetAllParams(VWS_JSON_Context_t *json_resp,
                                                                UPM_PARAMS *params);

static SP_UPM_REQUEST_TYPE ReqTypeAll(const UBYTE *path, SP_UPM_REQUEST_TYPE request_type);

SYSTEM_STATUS DefPropertyNames( JSON_RESPONSE_CB *json_cb,
                                                        UPM_PARAMS *params);

static SYSTEM_STATUS ExecuteAll(JSON_RESPONSE_CB *json_cb,
                                                        UPM_PARAMS *params);

SYSTEM_STATUS ExecuteDefUserProfile(JSON_RESPONSE_CB *json_cb,
                                                                        UPM_PARAMS *params);

SYSTEM_STATUS AddDefaultUserProfile(JSON_RESPONSE_CB *json_cb,
                                                        UPM_PARAMS *params);
SYSTEM_STATUS AddUserProfile(JSON_RESPONSE_CB *json_cb,
                                                UPM_PARAMS *params);
SYSTEM_STATUS AddDevice(JSON_RESPONSE_CB *json_cb,
                                            UPM_PARAMS *params);


static SYSTEM_STATUS ProcessGetRequest(SP_UPM_REQUEST_TYPE upm_type,
                                            UPM_PARAMS *param,
                                            VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS ProcessPutRequest(SP_UPM_REQUEST_TYPE upm_type,
                                        UPM_PARAMS *path_params,
                                        VWSS_SP_REQUEST_PARAMS *request_params);


static SYSTEM_STATUS SetPreferences(UPM_PUT_PAYLOAD *json_put_payload,
                                                                UPM_PARAMS *path_params);

static SYSTEM_STATUS GetFields(SP_UPM_REQUEST_TYPE upm_type,
                                        UPM_PUT_PAYLOAD *json_put_payload,
                                        UPM_PARAMS *path_params);

/******************************************************************************
 *  Function Name : VWSS_SP_UPM_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_UPM_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char resp_string[MAX_JSON_MSG_LEN] = {0};
    SP_UPM_REQUEST_TYPE upm_type = SP_UPM_CONFIG_TYPE_INVALID;
    VWS_JSON_Context_t json_resp = {0};
    UPM_PARAMS param = {{0}};

    VWSS_LOG_FN_ENTRY();

    if(VALIDATE_IN_PARAMS(request_params))
    {
        VWSS_LOG_ERROR(("SP request_params is NULL"));
        return status;
    }
    else if(VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        VWSS_LOG_FATAL(("InitJson failed !!"));
    }
    else
    {
        status = GetCredentials(request_params, &json_resp, &upm_type, &param);
    }

    if(status == VWSS_API_STATUS_OK)
    {
        if(strcmp((const char *)request_params->method, HTTP_REQ_PUT) == 0)
        {
            status = ProcessPutRequest(upm_type, &param, request_params);
            VWSS_LOG_INFO(("exit SP_JSON_Set_UPM status =%d",status));
        }
        else if(strcmp((const char *)request_params->method, HTTP_REQ_GET) == 0)
        {
            status = ProcessGetRequest(upm_type, &param, &json_resp);
        }
        else
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            VWSS_LOG_INFO(("Only GET/PUT is supported for NOW status =%d",status));
        }
    }

    if (VWSS_API_STATUS_OK != status)
    {
        ErrorMessage(&json_resp, status, upm_type);

        if (strcmp((const char *)request_params->method, HTTP_REQ_PUT) == 0)
        {
            strcpy((char *)resp_string, "Internal Server Error");
            request_params->response_callback(request_params->user_data,
                                      VWSS_SP_HTTP_CODE_500,
                                      strlen((const char *)resp_string),
                                      "application/json",
                                      true,
                                      NULL,
                                      resp_string,
                                      strlen((const char *)resp_string)+1,
                                      false);

            VWSS_LOG_ERROR(("response_callback 500 Internal Server Error !!"));
        }
        VWSS_LOG_ERROR(("BuildUPMSQLQueryFromRequestParams failed !!"));
    }
    else
    {
        if (strcmp((const char *)request_params->method, HTTP_REQ_PUT) == 0)
        {
            strcpy((char *)resp_string, "Success");
            request_params->response_callback(request_params->user_data,
                                      VWSS_SP_HTTP_CODE_200,
                                      0,
                                      NULL,
                                      true,
                                      NULL,
                                      NULL,
                                      0,
                                      false);

            VWSS_LOG_INFO(("response_callback 200 OK !!"));
        }
    }

    TermJson(&json_resp);
    VWSS_LOG_FN_EXIT( status);
    return status;
}

/******************************************************************************
 *  Function Name : GetCredentials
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
 *  \param[OUT]      upm_type - type of request
 *

 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  Corresponding error - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS GetCredentials(VWSS_SP_REQUEST_PARAMS *request_params,
                                                    VWS_JSON_Context_t *json_resp,
                                                    SP_UPM_REQUEST_TYPE *upm_type,
                                                    UPM_PARAMS *param)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT count = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();

    *upm_type = SP_UPM_CONFIG_TYPE_INVALID;

    /*  this condition is workaround to avoid infinite loop for astro release for
        /lastChannel api on long run defect is raised in rally to use ref api
        (as vso apis are depricated) in dctap. once defect is fixed this condition
        should be removed
    */
    if (((request_params->path == NULL) ||
        ((const char *)request_params->path[0] == '\0') ||
        (strlen(request_params->path)==0)) && (request_params->path_length>0))
    {
        if (request_params->path == NULL)
        {
            VWSS_LOG_ERROR(("GetCredentials() request_params->path == NULL"));
        }
        if((const char *)request_params->path[0] == '\0')
        {
            VWSS_LOG_ERROR(("GetCredentials() request_params->path[0]==\"0\""));
        }
        if (strlen(request_params->path)==0)
        {
            VWSS_LOG_ERROR(("GetCredentials() strlen(request_params->path): %d",strlen(request_params->path)));
        }
        if (request_params->path_length>0)
        {
            VWSS_LOG_ERROR(("GetCredentials() request_params->path_length: %d",request_params->path_length));
        }

        VWSS_LOG_ERROR(("GetCredentials() breaking infinite loop"));
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        return status;
    }

    do
    {
        count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
            SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("UPM Query Keyword:%s", keyword));

        if (!strcmp((const char *)keyword, UPM_HOUSEHOLDS))
        {
            count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                                                    SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            if (!strlen((const char *)keyword))
            {
                status = UPM_HOUSE_HOLD_ID_MISSING;
                break;
            }
            /*Gets the house_hold_id*/
            else if (VWSS_API_STATUS_OK != (status = GetValidHouseholdID(keyword, param->house_hold_id)))
            {
                status = ((status == VWSS_API_STATUS_MANDATORY_PARAM_MISSING) ? UPM_HOUSE_HOLD_ID_MISSING : UPM_INVALID_HOUSE_HOLD_ID);
                VWSS_LOG_ERROR(("UPM_HOUSEHOLDS ID is NOT VALID or MISSING"));
                break;
            }
            else if(STRNCMP((char*)(request_params->path + count),(char*)UPM_LOCALE_PATH, (char*)UPM_LOCALE_PATH))
            {
                count += strlen(UPM_LOCALE_PATH);
                *upm_type = SP_UPM_REQUEST_TYPE_LOCALE;
            }
            else if (*upm_type == SP_UPM_CONFIG_TYPE_INVALID)
            {
                *upm_type = ReqTypeAll((request_params->path + count), SP_UPM_REQUEST_TYPE_ALL_HOUSEHOLDS);
            }
        }
        else if (!strcmp((const char *)keyword, UPM_USERPROFILES))
        {
            count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                                                    SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            if (!strlen((const char *)keyword))
            {
                status = UPM_USER_PROFILE_ID_MISSING;
                break;
            }
            /*Gets the user_profile_id*/
            else if (VWSS_API_STATUS_OK != (status = GetValidUserProfileID(keyword, param->user_profile_id)))
            {
                status = ((status == VWSS_API_STATUS_MANDATORY_PARAM_MISSING) ? UPM_USER_PROFILE_ID_MISSING : UPM_INVALID_USER_PROFILE_ID);
                VWSS_LOG_ERROR(("UPM_USERPROFILES ID is NOT VALID or MISSING"));
                break;
            }
            else
            {
                *upm_type = ReqTypeAll((request_params->path + count), SP_UPM_REQUEST_TYPE_ALL_USER_PROFILES);
            }
        }
        else if (!strcmp((const char *)keyword, UPM_DEVICES))
        {
            count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                                                    SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            if (!strlen((const char *)keyword))
            {
                status = UPM_DEVICE_ID_MISSING;
            }
            /*Gets the device_id*/
            else if (VWSS_API_STATUS_OK != (status = VWSS_UTIL_GetValidDeviceID(keyword, param->device_id)))
            {
                status = ((status == VWSS_API_STATUS_MANDATORY_PARAM_MISSING) ? UPM_DEVICE_ID_MISSING : UPM_INVALID_DEVICE_ID );
                VWSS_LOG_ERROR(("DeviceID is NOT VALID or MISSING"));
                break;
            }
            else
            {
                *upm_type = ReqTypeAll((request_params->path + count), SP_UPM_REQUEST_TYPE_ALL_DEVICES);
            }
        }
        /* if the keyword is "upm" or "" we will skip bcoz URL starts with word upm and ends with space*/
        else if (!strcmp((const char *)keyword, "upm") || !strcmp((const char *)keyword, ""))
        {
        }
        else if(!strcmp((const char *)keyword, UPM_FAVORITECHANNELS))
        {
            *upm_type = SP_UPM_REQUEST_TYPE_FAVORITES;
        }
        else if (!strcmp((const char *)keyword, UPM_PREFERENCES))
        {
            *upm_type = SP_UPM_REQUEST_TYPE_PREFERENCES;
            /* gets if there is any specific preference_name */
            count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                                                    SEPERATOR_SLASH, (MAX_LENGTH - 1), param->preference_name);
        }
        else if (!strcmp((const char *)keyword, UPM_WISHLISTS))
        {
            *upm_type = SP_UPM_REQUEST_TYPE_WISH_LISTS;
        }
        else if (!strcmp((const char *)keyword, UPM_CONFIGURATION))
        {
            *upm_type = SP_UPM_REQUEST_TYPE_CONFIGURATION;
        }
        else
        {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }
    } while(count < (request_params->path_length - 1));

    VWSS_LOG_INFO(("UPM type : %d", *upm_type));
    VWSS_LOG_FN_EXIT( status);
    return status;
}

/*****************************************************************************
* Function Name : ProcessPutRequest
* Description   : Gets the VWSS context for parsing and parses the JSON format
* Parameters    : payload, payload_length, path_paramsm, request_params
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/

static SYSTEM_STATUS ProcessPutRequest(SP_UPM_REQUEST_TYPE upm_type, UPM_PARAMS *path_params,
    VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_CTX_Context sysutil_ctx;
    UPM_PUT_PAYLOAD upm_payload = {0};

    VWSS_LOG_FN_ENTRY();

    if (!request_params->payload)
    {
        VWSS_LOG_ERROR(("Invalid parameters"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if (VWS_STATUS_OK != (status = VWS_ctxGet(&sysutil_ctx)))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
        return VWSS_API_STATUS_ERROR;
    }

    if (upm_type == SP_UPM_REQUEST_TYPE_WISH_LISTS)
    {
        if (VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Set_WishLists(request_params->payload, sysutil_ctx)))
        {
            VWSS_LOG_ERROR(("SP_JSON_UPM_Set_WishLists Failed "));
            status = VWSS_API_STATUS_ERROR;
        }
    }
    else
    {
        upm_payload.payload = request_params->payload;
        upm_payload.payload_length = request_params->payload_length;
        if (VWSS_API_STATUS_OK != (status = GetFields(upm_type, &upm_payload, path_params)))
        {
            VWSS_LOG_ERROR(("GetFields error, status=%u, %p", status));
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : GetFields
* Description   : Gets the JSON array size and array field values.
* Parameters    : SYSTEMUTIL_JSON_Item
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS GetFields(SP_UPM_REQUEST_TYPE upm_type, UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item json = NULL;
    SYSTEMUTIL_CTX_Context sysutil_ctx;

    VWSS_LOG_FN_ENTRY();

    if (upm_type == SP_UPM_REQUEST_TYPE_PREFERENCES)
    {
        if( VWSS_API_STATUS_OK != (status = SetPreferences(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("SP_JSON_PUT_UPM_PREFERENCES Failed "));
        }
    }
    else if(upm_type == SP_UPM_REQUEST_TYPE_FAVORITES)
    {
        if (VWS_STATUS_OK != VWS_ctxGet(&sysutil_ctx))
        {
            VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
            return VWSS_API_STATUS_ERROR;
        }
        else if (!(json = SYSTEMUTIL_JSON_Parse((const char *)json_put_payload->payload, sysutil_ctx)))
        {
            VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", json_put_payload, sysutil_ctx));
            status = VWSS_API_STATUS_ERROR;
        }
        else if( VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Set_Favorites(json, path_params)))
        {
            VWSS_LOG_ERROR(("SP_JSON_UPM_Set_Favorites Failed  "));
        }

        if (json != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(json);
            json = NULL;
        }
        VWS_ctxRelease();
    }
    else
    {
        VWSS_LOG_WARN(("GetJSON request doesn't have any fileds "));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ProcessGetRequest(SP_UPM_REQUEST_TYPE upm_type, UPM_PARAMS *param, VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    JSON_RESPONSE_CB json_cb;
    json_cb.json_response = json_resp;
    json_cb.count = 0;

    VWSS_LOG_FN_ENTRY();

    if (upm_type == SP_UPM_REQUEST_TYPE_PREFERENCES)
    {
        if(VWSS_API_STATUS_OK != (status = GetResourcePref(json_resp, param)))
        {
            VWSS_LOG_ERROR(("Error in GetResourcePref"));
        }
    }
    else if (upm_type == SP_UPM_REQUEST_TYPE_ALL)
    {
        if(VWSS_API_STATUS_OK != (status = GetAllParams(json_resp, param)))
        {
            VWSS_LOG_ERROR(("Error in GetAllParams"));
        }
    }
    else if(upm_type == SP_UPM_REQUEST_TYPE_ALL_HOUSEHOLDS)
    {
        VWS_JSON_StartObject(json_cb.json_response);
        if(VWSS_API_STATUS_OK != (status = ExecuteAll(&json_cb, param)))
        {
            VWSS_LOG_ERROR(("Error in ExecuteAll"));
        }
        VWS_JSON_EndObject(json_cb.json_response);
    }
    else if (upm_type == SP_UPM_REQUEST_TYPE_ALL_USER_PROFILES)
    {
        VWS_JSON_StartArray(json_cb.json_response);
        VWS_JSON_StartObject(json_cb.json_response);
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_UserProfAll(&json_cb, param)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_UserProfAll"));
        }
        VWS_JSON_EndObject(json_cb.json_response);
        VWS_JSON_EndArray(json_cb.json_response);
    }
    else if (upm_type == SP_UPM_REQUEST_TYPE_ALL_DEVICES)
    {
        VWS_JSON_StartArray(json_cb.json_response);
        VWS_JSON_StartObject(json_cb.json_response);
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_DeviceAll(&json_cb, param)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_DeviceAll"));
        }
        VWS_JSON_EndObject(json_cb.json_response);
        VWS_JSON_EndArray(json_cb.json_response);
    }
    else if (upm_type == SP_UPM_REQUEST_TYPE_CONFIGURATION)
    {
        VWS_JSON_StartArray(json_cb.json_response);
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_ConfigurationAll(&json_cb, param)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_Configuration"));
        }

        VWS_JSON_EndArray(json_cb.json_response);

    }
    else if (upm_type == SP_UPM_REQUEST_TYPE_LOCALE)
    {
        VWS_JSON_StartObject(json_cb.json_response);
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_Locale(&json_cb, param)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_Locale"));
        }
        VWS_JSON_EndObject(json_cb.json_response);
    }
    else
    {
            VWSS_LOG_ERROR(("Invalid Parameter"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


/******************************************************************************
 *  Function Name : ReqTypeAll
 *****************************************************************************/
 /*!
 *  \brief          T check if UPM Request Type is ALL
 *
 *  \param[IN]      path - String to parse (contains params)
 *
 *  \return         DPA_UPM_REQUEST_TYPE.
 *
 *****************************************************************************/
static SP_UPM_REQUEST_TYPE ReqTypeAll(const UBYTE *path, SP_UPM_REQUEST_TYPE request_type)
{
    SP_UPM_REQUEST_TYPE upm_type = SP_UPM_CONFIG_TYPE_INVALID;
    UBYTE keyword[MAX_STRING_LENG] = {0};

    VWSS_LOG_FN_ENTRY();
    VWSS_UTIL_GetTokenFromPath((UBYTE *)path, SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
    if(!strlen((const char *)keyword))
    {
        upm_type = request_type;
    }

    VWSS_LOG_FN_EXIT(0);
    return upm_type;
}


/*test code */

/******************************************************************************
 *  Function Name : GetAllParams
 *****************************************************************************/
 /*!
 *  \brief          An interface to Execute_Json_Schema for UPM
 *
 *  \param[IN]      path - String to parse (contains params)
 *
 *  \param[IN]      path_length - length of the string
 *
 *  \param[IN]      json_resp - Structure which contains json information
 *
 *  \param[IN]      params - contains(user_profile_id / device_id / House_hold_id)
 *
 *  \param[OUT]     sql_stmt - builded query
 *
 *  \return         void.
 *
 *****************************************************************************/

static SYSTEM_STATUS GetAllParams(VWS_JSON_Context_t *json_resp, UPM_PARAMS *params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    JSON_RESPONSE_CB json_cb;
    json_cb.json_response = json_resp;
    json_cb.count = 0;


    VWSS_LOG_FN_ENTRY();
    VWS_JSON_StartObject(json_cb.json_response);

    if(strlen((const char *)params->user_profile_id))
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_UserProfAll(&json_cb, params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_UserProfAll"));
        }
    }
    else if(strlen((const char *)params->device_id))
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_DeviceAll(&json_cb, params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_DeviceAll"));
        }
    }
    else if(strlen((const char *)params->house_hold_id))
    {
        status = ExecuteAll(&json_cb, params);

    }
    VWS_JSON_EndObject(json_cb.json_response);
    VWSS_LOG_FN_EXIT (status);
    return status;
}

static SYSTEM_STATUS ExecuteAll(JSON_RESPONSE_CB *json_cb, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_DECLARE_FN();

    if(VWSS_API_STATUS_OK != (status  = SP_JSON_UPM_Execute_HouseHoldAll(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in Execute_HouseHold_JSON_Schema "));
    }
    else if(VWSS_API_STATUS_OK != (status = AddDefaultUserProfile(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in Add_Default_User_Profile "));
    }
    else if(VWSS_API_STATUS_OK != (status = AddUserProfile(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in Add_User_Profile "));
    }
    else if(VWSS_API_STATUS_OK != (status = AddDevice(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in Add_Device "));
    }

    return status;
}
SYSTEM_STATUS AddDefaultUserProfile(JSON_RESPONSE_CB *json_cb, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    VWS_JSON_AddItem(json_cb->json_response, JSON_FIELD_UPM_DEFAULT_USERPROFILE);

    if(VWSS_API_STATUS_OK != (status = ExecuteDefUserProfile(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in ExecuteDefUserProfile "));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AddUserProfile(JSON_RESPONSE_CB *json_cb, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    VWS_JSON_AddItem(json_cb->json_response, UPM_USERPROFILES);
    VWS_JSON_StartArray(json_cb->json_response);
    VWS_JSON_StartObject(json_cb->json_response);

    if (VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_UserProfAll(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_UserProfAll "));
    }
        VWS_JSON_EndObject(json_cb->json_response);
        VWS_JSON_EndArray(json_cb->json_response);

        VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AddDevice(JSON_RESPONSE_CB *json_cb, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    VWS_JSON_AddItem(json_cb->json_response, UPM_DEVICES);
    VWS_JSON_StartArray(json_cb->json_response);
    VWS_JSON_StartObject(json_cb->json_response);

    if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_DeviceAll(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_DeviceAll "));
    }

    VWS_JSON_EndObject(json_cb->json_response);
    VWS_JSON_EndArray(json_cb->json_response);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS ExecuteDefUserProfile(JSON_RESPONSE_CB *json_cb, UPM_PARAMS *params)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();
    /* Currently hardcoding to 0, as it corresponds to first user profile (nvram index) */
    strcpy((char *)params->user_profile_id, "0");
    VWS_JSON_StartObject(json_cb->json_response);

    if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Execute_UserProfAll(json_cb, params)))
    {
        VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Execute_UserProfAll "));
    }

    VWS_JSON_EndObject(json_cb->json_response);

    VWSS_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS DefPropertyNames( JSON_RESPONSE_CB *json_cb, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(strlen((const char *)params->user_profile_id))
    {
        VWS_Format_String_Property_To_JSON(json_cb->json_response, JSON_FIELD_USER_PROFILE_ID, (const char *)params->user_profile_id);
        json_cb->count++;
    }
    else if(strlen((const char *)params->device_id))
    {
        VWS_Format_String_Property_To_JSON(json_cb->json_response, JSON_FIELD_DEVICE_ID, (const char *)params->device_id);
        json_cb->count++;
        VWS_Format_String_Property_To_JSON(json_cb->json_response, JSON_FIELD_DEVICE_TYPE, DUMMY_VALUE);
        json_cb->count++;
        VWS_Format_String_Property_To_JSON(json_cb->json_response, JSON_FIELD_DEVICE_CATEGORY, DUMMY_VALUE);
        json_cb->count++;
        VWS_Format_Uint32_Property_To_JSON(json_cb->json_response, JSON_FIELD_DRM_DEVICE_ID, 0);
        json_cb->count++;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : GetResourcePref
 *****************************************************************************/
 /*!
 *  \brief          An interface to Get the MW data
 *
 *  \param[IN]      path - String to parse (contains params)
 *
 *  \param[IN]      path_length - length of the string
 *
 *  \param[IN]      json_resp - Structure which contains json information
 *
 *  \param[IN]      params - contains(user_profile_id / device_id / House_hold_id)
 *
 *  \param[OUT]     sql_stmt - builded query
 *
 *  \return         void.
 *
 *****************************************************************************/
static SYSTEM_STATUS GetResourcePref(VWS_JSON_Context_t *json_resp, UPM_PARAMS *params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    JSON_RESPONSE_CB json_cb;

    json_cb.json_response = json_resp;
    json_cb.count = 0;
    VWS_JSON_StartObject(json_resp);

    if(strlen((const char *)params->user_profile_id))
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Get_UserProfile_Preferences(&json_cb, params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Get_UserProfile_Preferences "));
        }
    }
    else if(strlen((const char *)params->device_id))
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Get_Device_Preferences(&json_cb, params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Get_Device_Preferences "));
        }
    }
    else
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Get_HouseHold_Preferences(&json_cb, params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_UPM_Get_HouseHold_Preferences "));
        }
    }

        VWS_JSON_EndObject(json_resp);

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS SetPreferences(UPM_PUT_PAYLOAD *json_put_payload, UPM_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if(strlen((const char *)path_params->user_profile_id))
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_UPM_Set_UserProfile_Preferences(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_PUT_UPM_UsrProfPref "));
        }
    }
    else if(strlen((const char *)path_params->device_id))
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_Set_UPM_DevPref(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_PUT_UPM_DevPref "));
        }
    }
    else
    {
        if(VWSS_API_STATUS_OK != (status = SP_JSON_Set_UPM_HousHoldPref(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("Error in SP_JSON_PUT_UPM_HousHoldPref "));
        }
    }
    VWSS_LOG_FN_EXIT( status);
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
                                          const char *code,
                                          const char *error_msg)
{
    VWSS_LOG_FN_ENTRY();

    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartObject(json);

    VWS_Format_String_Property_To_JSON(json,JSON_ERROR_FIELD_CODE, code);

    VWS_Format_String_Property_To_JSON(json, JSON_ERROR_FIELD_MESSAGE, error_msg);

    VWS_JSON_EndObject(json);
    VWSS_LOG_FN_EXIT(0);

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
    VWSS_LOG_FN_ENTRY();

    VWS_JSON_Clear_Buffer(json);

    VWS_JSON_StartArray(json);

    VWS_JSON_EndArray(json);

    VWSS_LOG_FN_EXIT(0);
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
                     VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    /* create context for JSON response creation */
    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(json_resp)))
    {
        VWSS_LOG_ERROR(("InitJson failed"));
    }
    else
    {
        /* Initialise the response */
        json_resp->respCb = request_params->response_callback;
        json_resp->userData = request_params->user_data;
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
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

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    VWS_JSON_Context_Term(json_resp);

    VWSS_LOG_FN_EXIT( status);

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
 *  \return         DPA_STATUS_NOT_OK.
 *
 *****************************************************************************/
static SYSTEM_STATUS ErrorMessage(VWS_JSON_Context_t *json_resp,
                                  UPM_STATUS status,
                                  SP_UPM_REQUEST_TYPE upm_type)
{
    VWSS_LOG_FN_ENTRY();

    if (status == VWSS_API_STATUS_MANDATORY_PARAM_MISSING)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_MANDATORY_PARAM_MISSING);

    }
    else if (status == VWSS_API_STATUS_INVALID_PARAMETER)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_INVALID_PARAM);
    }
    else if (status == UPM_INVALID_USER_PROFILE_ID)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_404_002,
                                        JSON_ERRDESC_USERPROFILE_NOT_VALID);
    }
    else if (status == UPM_INVALID_HOUSE_HOLD_ID)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_404_001,
                                        JSON_ERRDESC_HOUSEHOLD_NOT_VALID);
    }
    else if (status == UPM_INVALID_DEVICE_ID)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_404_003,
                                        JSON_ERRDESC_DEVICE_ID_NOT_VALID);
    }
    else if (status == UPM_DEVICE_ID_MISSING)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_002,
                                        JSON_ERRDESC_DEVICE_ID_NOT_EXISTS);
    }
    else if (status == UPM_HOUSE_HOLD_ID_MISSING)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_002,
                                        JSON_ERRDESC_HOUSEHOLD_NOT_EXISTS);
    }
    else if (status == UPM_USER_PROFILE_ID_MISSING)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_002,
                                        JSON_ERRDESC_USERPROFILE_NOT_EXISTS);
    }
    else if (status == VWSS_API_STATUS_INTERNAL_SERVER_ERROR)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_500,
                                        JSON_ERRDESC_INTERNAL_SERVER_ERROR);
    }
    else if (status == UPM_BAD_REQUEST)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_000,
                                        JSON_ERRDESC_INCORRECT_SYNTAX);
    }
    else if (status == VWSS_API_STATUS_ERROR)
    {
        AddErrorMessageToJsonResponse(json_resp, upm_type, JSON_ERRCODE_UPM_400_001,
                                        JSON_ERRDESC_INVALID_INPUT);
    }
    else if (status == UPM_DATA_UNAVAILABLE)
    {
        AddEmptyMessageToJsonResponse(json_resp);
    }
    VWSS_LOG_FN_EXIT(status);

    return VWSS_API_STATUS_OK;
}

/******************************************************************************
 *  Function Name : GetValidUserProfileID
 *****************************************************************************/
 /*!
 *  \brief          An interface to validate and copy user profile id
 *
 *  \param[IN]      keyword - string which contains userprofileid
 *
 *  \param[OUT]      user_profile_id - to store user profile id
 *
 *  \return         VWSS_API_STATUS_OK/DPA_STATUS_NOT_OK.
 *
 *****************************************************************************/
//below two function can merge to one function once household implementation is done
static UPM_STATUS GetValidUserProfileID(UBYTE *keyword, UBYTE *user_profile_id)
{
    UPM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (strcmp((const char *)keyword, ""))
    {
        VWSS_LOG_INFO(("User Profile ID is:%s", keyword));

        if (!strcmp((const char *)keyword, "0xfd"))
        {
            strcpy((char *)user_profile_id, "253");
        }
        else if (!strcmp((const char *)keyword, "defaultUserProfile"))
        {
            strcpy((char *)user_profile_id, "253");
        }
        else if( (atoi((const char *)keyword) >= 0) && ((atoi((const char *)keyword) < EPGE_NV_MAX_NUM_USERS)) )
        {
            strncpy((char *)user_profile_id, (char *)keyword, strlen((const char *)keyword));
        }
        else
        {
            status = VWSS_API_STATUS_ERROR;
        }
        VWSS_LOG_INFO(("User Profile ID is:%s", user_profile_id));
    }
    else
    {
            status = VWSS_API_STATUS_ERROR;
    }
    VWSS_LOG_FN_EXIT(status);

    return status;
}

/******************************************************************************
 *  Function Name : GetValidHouseholdID
 *****************************************************************************/
 /*!
 *  \brief          An interface to validate and copy house hold id / device id
 *
 *  \param[IN]      keyword - string which contains
 *
 *  \param[OUT]      id - to store household/device. id
 *
 *  \return         VWSS_API_STATUS_OK/DPA_STATUS_NOT_OK.
 *
 *****************************************************************************/
static UPM_STATUS GetValidHouseholdID(UBYTE *src, UBYTE *dest)
{
    UPM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (strcmp((const char *)src, ""))
    {
        /* Currently Session management has not been implemented in dCTAP, hence
           session mock common to IH has been implemented. This mock uses 1_HH as
           HH ID. Hence direclty copying the string, without any further validation
           the string */
        strncpy((char *)dest, (char *)src, strlen((const char *)src));
        VWSS_LOG_INFO(("Given ID is:%s", dest));
    }
    else
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }
    VWSS_LOG_FN_EXIT(0);
    return status;
}

