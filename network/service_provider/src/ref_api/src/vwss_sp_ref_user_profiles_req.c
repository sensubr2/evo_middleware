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
*  File Name           : vwss_sp_user_profiles_req.c
*  Author              : Vamsi Korada
*  Originated          :
*
*  Description         : This file provides the interfaces to interact
*                        with the data base and MW
*
******************************************************************************/
#include "stdlib.h"

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API Includes */
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apihdtv.h"
#include "locator.h"
#include "memcfg.h"
#include "apidld.h"
#include "apicontext.h"
#include "apicaprv.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Nvram Includes */
#include "psclite_nvram.h"
#include "storage_api.h"
#include "nvcfg.h"

#include "client_cfg.h"

/*Intermodule includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "networksearch.h"
#include "xtvcontrol.h"
#include "istorage.h"
#include "dvbsim.h"
#include "system.h"
#include "favourites.h"
#include "parental.h"
#include "videoguard.h"
#include "housekeeping.h"
#include "simonitoring.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "dlna.h"
#include "epgads.h"
#include "gimtypes.h"
#include "remotebook.h"
#include "onsim.h"
#include "clientdef.h"
#include "streamstate.h"

#include "x37_setup.h"


    /* CMCF Includes */
#include "system_common.h"
#include "systemconfig.h"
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

/* EMD Database Includes */
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"
#include "pkr_db.h"


    /* VWSS includes */
#include "vwss_common.h"
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vwss_api_types.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_user_profiles.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"
#include "vwss_util.h"
#include "vws_context.h"


/* Inter module includes */

#include "sqlite3.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_ref_common.h"
#include "dpp_service_api.h"
#include "dbsadapter.h"
#include "dp_common.h"
#include "service_internal.h"
#include "service_db.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#ifdef FEATURE_ANALYTICS_LOGGER
#include "logger_dbus_init.h"
#endif

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"         /* For DAI_PROBE*/
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

/***************Static functions*****************************/

static SYSTEM_STATUS GetRefUsrProfRequestType(VWSS_SP_REQUEST_PARAMS *request_params,
                                            VWS_JSON_Context_t *json_resp,
                                            SP_REF_USER_PROFILE_REQUEST_TYPE *request_type,
                                            USER_PROFILE_PARAMS *param);

static SYSTEM_STATUS InitJson(VWS_JSON_Context_t *json_resp, VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS TermJson(VWS_JSON_Context_t *json_resp);

static SYSTEM_STATUS GetRefValidUserProfileID(UBYTE *keyword, UBYTE *user_profile_id);

static SYSTEM_STATUS ProcessPutRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            USER_PROFILE_PARAMS *path_params,
                                            VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS ParseAndSetFavorites(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload,
                                            USER_PROFILE_PARAMS *path_params);

static SYSTEM_STATUS ProcessPostRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            USER_PROFILE_PARAMS *path_params,
                                            VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS ProcessDeleteRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            USER_PROFILE_PARAMS *path_params,
                                            VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS ProcessPatchRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            USER_PROFILE_PARAMS *path_params,
                                            VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS ProcessGetRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            VWS_JSON_Context_t *json_resp,
                                            USER_PROFILE_PARAMS *path_params,
                                            VWSS_SP_REQUEST_PARAMS *request_params);

static SYSTEM_STATUS FetchFreeSlotFav(NVRAM_FAVORITE_CHANNEL *favourite_list, UBYTE active_user_profile_id,
                                            USHORT req_LCN, SHORT *slot);

static SYSTEM_STATUS DeleteRequestChannelFav(UBYTE username_id, USHORT channel_id);

static SYSTEM_STATUS DeleteRequestChannelLocked(USHORT lcn_del);

static SYSTEM_STATUS PostRequestChannelLocked(USHORT url_lcn, REF_USER_PROFILE_PUT_PAYLOAD *json_post_payload);

static SYSTEM_STATUS ParseAndSetLckChannels(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload);

static SYSTEM_STATUS FetchFreeSlotAndUpdateLockCh(USHORT url_lcn);

/******************************************************************************
 *  Function Name : VWSS_SP_Ref_User_Profiles_ProcessRequest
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
SYSTEM_STATUS VWSS_SP_Ref_User_Profiles_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    SP_REF_USER_PROFILE_REQUEST_TYPE request_type = SP_REF_USER_PROFILE_CONFIG_TYPE_INVALID;
    VWS_JSON_Context_t json_resp = {0};
    USER_PROFILE_PARAMS param = {0};

    VWSS_LOG_FN_ENTRY();

    if (VALIDATE_IN_PARAMS(request_params))
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profiles_ProcessRequest is NULL"));
        goto Exit;
    }

    if (VWSS_API_STATUS_OK != (InitJson(&json_resp, request_params)))
    {
        status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        VWSS_LOG_FATAL(("InitJson failed !!"));
        goto Exit;
    }

    status = GetRefUsrProfRequestType(request_params, &json_resp, &request_type, &param);
    if (status != VWSS_API_STATUS_OK)
    {
        VWSS_LOG_FATAL(("User Profile Invalid Request"));
        goto Exit;
    }

    switch (request_params->method_code)
    {
    case HTTP_POST:
        status = ProcessPostRefUserProfRequest(request_type, &param, request_params);
        VWSS_LOG_INFO(("exit ProcessPostRefUserProfRequest status =%d",status));
        break;

    case HTTP_GET:
        status = ProcessGetRefUserProfRequest(request_type, &json_resp, &param, request_params);
        VWSS_LOG_INFO(("exit ProcessGetRefUserProfRequest status =%d",status));
        break;

    case HTTP_DELETE:
        status = ProcessDeleteRefUserProfRequest(request_type, &param, request_params);
        VWSS_LOG_INFO(("exit ProcessDeleteRefUserProfRequest status =%d", status));
        break;

    case HTTP_PUT:
        status = ProcessPutRefUserProfRequest(request_type, &param, request_params);
        VWSS_LOG_INFO(("exit ProcessPutRefUserProfRequest status =%d",status));
        break;

    case HTTP_PATCH:
        status = ProcessPatchRefUserProfRequest(request_type, &param, request_params);
        VWSS_LOG_INFO(("exit ProcessPatchRefUserProfRequest status =%d",status));
        break;

    default:
        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        VWSS_LOG_INFO(("Only GET/PUT is supported for NOW status =%d",status));
        break;
    }

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        goto Exit;
    }

    if (request_params->method_code == HTTP_PUT || request_params->method_code == HTTP_DELETE
        || request_params->method_code == HTTP_POST || request_params->method_code == HTTP_PATCH)
    {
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

Exit:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (!SYSTEM_STATUS_IS_OK(status = VWS_UTIL_FormRefErrorJson(&json_resp,status)))
        {
            VWSS_LOG_ERROR(("VWS_UTIL_FormRefErrorJson failed"));
        }
    }

    TermJson(&json_resp);

    VWSS_LOG_FN_EXIT( status);
    return status;
}

/******************************************************************************
 *  Function Name : GetRefUsrProfRequestType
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
static SYSTEM_STATUS GetRefUsrProfRequestType(VWSS_SP_REQUEST_PARAMS *request_params,
                                                    VWS_JSON_Context_t *json_resp,
                                                    SP_REF_USER_PROFILE_REQUEST_TYPE *request_type,
                                                    USER_PROFILE_PARAMS *param)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT count = 0;
    UBYTE keyword[MAX_STRING_LENG] = {0};
    UBYTE next_keyword[MAX_STRING_LENG] = {0};
    int str_operation_ret_status = 0;
    USHORT length = 0;
    USHORT nwid = 0;
    USHORT tsid = 0;
    USHORT svcid = 0;
    ULONG service_key = 0;
    char validation_char = 0;
    DVB_EVENT_REF dvb_event_ref = {0};
    UBYTE *errorcode = NULL;
    int base = 0;

    VWSS_LOG_FN_ENTRY();

    *request_type = SP_REF_USER_PROFILE_CONFIG_TYPE_INVALID;
    do
    {
        (void)memset_s((void*)keyword, (rsize_t)MAX_STRING_LENG, '\0', (rsize_t)MAX_STRING_LENG);
        (void)memset_s((void*)next_keyword, (rsize_t)MAX_STRING_LENG, '\0', (rsize_t)MAX_STRING_LENG);

        count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
        VWSS_LOG_INFO(("User Profiles Query Keyword:%s", keyword));

        if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        REF_USER_PROFILES,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
        {
            count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                    SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
            VWSS_LOG_INFO(("VWSS_UTIL_GetTokenFromPath:%s", keyword));
            /*Gets the user_profile_id*/
            param->user_profile_id = (UBYTE)ILLEGAL_USER_ID;
            if (VWSS_API_STATUS_OK != (status = GetRefValidUserProfileID(keyword, &param->user_profile_id)))
            {
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                VWSS_LOG_ERROR(("USERPROFILES ID is NOT VALID or MISSING"));
                break;
            }

            /* 1. Request to serve all userProfiles when "GET /userProfiles */
            if ((param->user_profile_id == (UBYTE)ILLEGAL_USER_ID) && (request_params->method_code == HTTP_GET))
            {
                *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_ALL;
                status = VWSS_API_STATUS_OK;
                break;
            }
            /* 2. Add userProfiles when "POST /userProfiles" */
            if ((param->user_profile_id == (UBYTE)ILLEGAL_USER_ID) && (request_params->method_code == HTTP_POST))
            {
                *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_ADD;
                status = VWSS_API_STATUS_OK;
                break;
            }

            VWSS_UTIL_GetTokenFromPath((request_params->path + count), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), next_keyword);
            VWSS_LOG_INFO(("User Profiles Query next Keyword:%s", next_keyword));

            /* 3. Delete requested userProfiles when "DELETE /userProfiles/<user_profile_id> */
            if ((param->user_profile_id != (UBYTE)ILLEGAL_USER_ID) &&
                 (request_params->method_code == HTTP_DELETE) &&
                 (strnlen_s((void *)next_keyword, (size_t)MAX_STRING_LENG) == 0))
            {
                *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_DELETE;
                status = VWSS_API_STATUS_OK;
                break;
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword,sizeof(keyword),
                        USER_PROFILE_FAVORITECHANNELS,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES;
            if (request_params->method_code == HTTP_DELETE || request_params->method_code == HTTP_POST)
            {
                /* Get the channel id for POST/DELETE requests */
                count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                        SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("VWSS_UTIL_GetTokenFromPath:%s", keyword));
                if((length = strnlen_s((void*)keyword,MAX_STRING_LENG)) == 0)
                {
                    VWSS_LOG_ERROR(("Channel id is missing"));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }

                /* Unescape the dvb triplet channel id string */
                VWSS_UTIL_UnescapeString((UBYTE *)keyword,&length);
                if (sscanf((const char *)keyword, "dvb://%hx.%hx.%hx%c", &nwid, &tsid, &svcid, &validation_char) != 3)
                {
                    /*dvb triplet not found. It can be service key in connected environment.*/
                    VWSS_LOG_INFO(("Failed to fetch dvb triplet from input parameter [%s]: Assuming it to be service key in connected environment.\n", keyword));

                    /*Use strtol instead of atoi here. See the previous explaination for strtol in this file for details.*/
                    service_key = (ULONG)strtol((const char *)keyword,(char**)&errorcode,base);

                    if(*errorcode != '\0')
                    {
                        /*Error as It means some characters found along with number.*/
                        VWSS_LOG_ERROR(("Invalid Parameter : Something wrong with service key :: service key [%s]\n", keyword));
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }

                    if (DP_API_STATUS_OK != DPPService_API_GetDVBRefBySerivceKey(service_key, &dvb_event_ref))
                    {
                        /*If service_key mapping to dvb triplet fails, Map it to VWSS_API_STATUS_CONTENT_NOT_FOUND.*/
                        VWSS_LOG_ERROR(("Invalid Parameter : Failed to fetch dvb ref from service key. service key [%lu]\n", service_key));
                        status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                        break;
                    }

                    (void)memset_s((void*)keyword, (rsize_t)MAX_STRING_LENG, '\0', (rsize_t)MAX_STRING_LENG);
                    sprintf((char *)keyword,"dvb://%04X.%04X.%04X",
                                               dvb_event_ref.original_network_id,
                                               dvb_event_ref.transport_stream_id,
                                               dvb_event_ref.service_id);
                }

                if (EOK != strcpy_s((char *)param->channel_id, VWS_TEMP_STRING_LENGTH_64B, (const char *)keyword))
                {
                    VWSS_LOG_ERROR(("String copy error"));
                    status = VWSS_API_STATUS_ERROR;
                    break;
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                USER_PROFILE_LOCKEDCHANNELS,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED;
            if (request_params->method_code == HTTP_DELETE || request_params->method_code == HTTP_POST)
            {
                /* Get the channel id for POST/DELETE requests */
                count += VWSS_UTIL_GetTokenFromPath((request_params->path + count),
                        SEPERATOR_SLASH, (MAX_STRING_LENG - 1), keyword);
                VWSS_LOG_INFO(("VWSS_UTIL_GetTokenFromPath:%s", keyword));
                if((length = strnlen_s((void*)keyword,MAX_STRING_LENG)) == 0)
                {
                    VWSS_LOG_ERROR(("Channel id is missing"));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }

                /* Unescape the dvb triplet channel id string */
                VWSS_UTIL_UnescapeString((UBYTE *)keyword,&length);
                if (sscanf((const char *)keyword, "dvb://%hx.%hx.%hx%c", &nwid, &tsid, &svcid, &validation_char) != 3)
                {
                    VWSS_LOG_ERROR(("Invalid Channel id"));
                    status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                    break;
                }

                if (EOK != strcpy_s((char *)param->channel_id, VWS_TEMP_STRING_LENGTH_64B, (const char *)keyword))
                {
                    VWSS_LOG_ERROR(("String copy error"));
                    status = VWSS_API_STATUS_ERROR;
                    break;
                }
            }
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_UI_LANG, &str_operation_ret_status))
                        && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_UI_LANG;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    USER_PROFILE_AUDIO_LANG, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_AUDIO_LANG;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    USER_PROFILE_SUBTITLE_LANG, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_LANG;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    USER_PROFILE_SUBTITLE_STATUS, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLE_STATUS;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                    USER_PROFILE_PARENTAL_THRESHOLD, &str_operation_ret_status))
                    && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_PARENTALRATING_THRESHOLD;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_DISPLAY_NAME, &str_operation_ret_status))
                        && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_USER_DISPLAYNAME;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_CLOUD_PROFILE_ID, &str_operation_ret_status))
                        && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_CLOUD_PROFILE_ID;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_AVATAR_ID, &str_operation_ret_status))
                        && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_ID;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_AVATAR_MEDIA_URL, &str_operation_ret_status))
                        && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_AVATAR_MEDIA_URL;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                        USER_PROFILE_SUBTITLES, &str_operation_ret_status))
                        && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_SUBTITLES;
        }
        else if (ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                USER_PROFILE_USER_PREFERENCE_SUBTITLES, &str_operation_ret_status))
                && (!str_operation_ret_status))
        {
            *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_USER_PREFERENCE_SUBTITLES;
        }
        else if(ERR_IS_OK(strcmp_s((const char*)keyword, sizeof(keyword),
                USER_PROFILE_SETTINGS,&str_operation_ret_status)) &&
                (!str_operation_ret_status))
        {
            if(*request_type == SP_REF_USER_PROFILE_CONFIG_TYPE_INVALID)
            {
                VWSS_UTIL_GetTokenFromPath((request_params->path + count), SEPERATOR_SLASH, (MAX_STRING_LENG - 1), next_keyword);
                if ((request_params->method_code == HTTP_POST) &&
                    (strnlen_s((void *)next_keyword, (size_t)MAX_STRING_LENG) == 0))
                {
                    *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_UPDATE;
                }
                else
                {
                    *request_type = SP_REF_USER_PROFILE_REQUEST_TYPE_ALL;
                }
            }
            else
            {
                VWSS_LOG_ERROR(("Invalid Uri format"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
                break;
            }
        }
        else
        {
            if (strnlen_s((void*)keyword, (size_t)MAX_STRING_LENG))
            {
                VWSS_LOG_ERROR(("Invalid Parameter"));
                status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
            }

            break;
        }
    } while(count < (request_params->path_length - 1));

    VWSS_LOG_INFO(("userProfile type : %d  ", *request_type));
    VWSS_LOG_FN_EXIT( status);
    return status;
}

/*****************************************************************************
* Function Name : ProcessPutRefUserProfRequest
* Description   : Gets the VWSS context for parsing and parses the JSON format
* Parameters    : payload, payload_length, path_paramsm, request_params
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/

static SYSTEM_STATUS ProcessPutRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
    USER_PROFILE_PARAMS *path_params, VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    REF_USER_PROFILE_PUT_PAYLOAD payload = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if ((SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES != request_type)
                && (SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED != request_type)
                && (SP_REF_USER_PROFILE_REQUEST_TYPE_PARENTALRATING_THRESHOLD != request_type))
        {
            VWSS_LOG_ERROR(("Method Not Allowed"));
            status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
            break;
        }

        if (!request_params->payload)
        {
            VWSS_LOG_ERROR(("Invalid payload parameters for PUT request"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        payload.payload = request_params->payload;
        payload.payload_length = request_params->payload_length;
        payload.method= request_params->method;

        switch(request_type)
        {
            case SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES:
                if (VWSS_API_STATUS_OK != (status = ParseAndSetFavorites(request_type, &payload, path_params)))
                {
                    VWSS_LOG_ERROR(("ParseAndSetFavorites error, status=%u", status));
                }
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED:
                if (VWSS_API_STATUS_OK != (status = ParseAndSetLckChannels(&payload)))
                {
                    VWSS_LOG_ERROR(("ParseAndSetLocked error, status=%u", status));
                }
                break;

            case SP_REF_USER_PROFILE_REQUEST_TYPE_PARENTALRATING_THRESHOLD:
                if (VWSS_API_STATUS_OK != (status = VWSS_SP_Ref_User_Profile_Set_PR_Threshold(&payload)))
                {
                    VWSS_LOG_ERROR(("ParseAndSetLocked error, status=%u", status));
                }
                break;

            default:
                /* For put we got a request type =SP_REF_USER_PROFILE_REQUEST_TYPE_ALL */
                /* eg :http://10.197.40.18:4730/userProfiles/0/settings/ */
                /* This is an error case for put,send 405 */
                VWSS_LOG_ERROR(("Method Not Allowed"));
                status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
                break;
        }
    } while (FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : ProcessPatchRefUserProfRequest
* Description   : Gets the VWSS context for parsing and parses the JSON format
* Parameters    : payload, payload_length, path_paramsm, request_params
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/

static SYSTEM_STATUS ProcessPatchRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
    USER_PROFILE_PARAMS *path_params, VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_INVALID_PARAMETER;
    REF_USER_PROFILE_PUT_PAYLOAD payload = {0};

    VWSS_LOG_FN_ENTRY();

    do
    {
        if (request_type != SP_REF_USER_PROFILE_REQUEST_TYPE_ALL)
        {
            VWSS_LOG_ERROR(("Method Not Allowed"));
            status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
            break;
        }

        if (!request_params->payload)
        {
            VWSS_LOG_ERROR(("Invalid payload parameters for PATCH request"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
            break;
        }

        payload.payload = request_params->payload;
        payload.payload_length = request_params->payload_length;
        payload.method= request_params->method;

        if (!SYSTEM_STATUS_IS_OK(status = VWSS_SP_Ref_User_Profile_Update_Settings(&payload)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Update_Settings error, status=%u", status));
        }
    } while(FALSE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : ParseAndSetLckChannels
* Description   : Gets the JSON array size and array field values.
* Parameters    : SYSTEMUTIL_JSON_Item
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS ParseAndSetLckChannels(REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if( VWSS_API_STATUS_OK != (status = VWSS_SP_Ref_User_Profile_Set_Lck_Channels(json_put_payload)))
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Set_Lck_Channels Failed"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : ParseAndSetFavorites
* Description   : Gets the JSON array size and array field values.
* Parameters    : SYSTEMUTIL_JSON_Item
* Changes       :
* Returns       : STATUS_OK / STATUS_NOT_OK
*****************************************************************************/

static SYSTEM_STATUS ParseAndSetFavorites(SP_REF_USER_PROFILE_REQUEST_TYPE request_type, REF_USER_PROFILE_PUT_PAYLOAD *json_put_payload, USER_PROFILE_PARAMS *path_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    SYSTEMUTIL_CTX_Context sysutil_ctx;

    VWSS_LOG_FN_ENTRY();

    if(request_type == SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES)
    {
        if (VWS_STATUS_OK != VWS_ctxGet(&sysutil_ctx))
        {
            VWSS_LOG_ERROR(("VWS_ctxGet status=%u", status));
            return VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else if( VWSS_API_STATUS_OK != (status = VWSS_SP_Ref_User_Profile_Set_Favorites(json_put_payload, path_params)))
        {
            VWSS_LOG_ERROR(("VWSS_SP_Ref_User_Profile_Set_Favorites Failed  "));
        }
    }
    else
    {
        VWSS_LOG_WARN(("GetJSON request doesn't have any fileds "));
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    VWSS_LOG_FN_EXIT(status);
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
 *  Function Name : GetRefValidUserProfileID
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
static SYSTEM_STATUS GetRefValidUserProfileID(UBYTE *keyword, UBYTE *user_profile_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    UBYTE *errorcode = NULL;
    int base = 0;

    VWSS_LOG_FN_ENTRY();

    if(keyword[0])
    {
        VWSS_LOG_INFO(("User Profile ID is:%s", keyword));
        *user_profile_id = (UBYTE)strtol((const char *)keyword,(char**)&errorcode,base);
        /*
        1)If errorcode is not NULL, strtol() stores the address of the first  invalid character
           (ex:if string is  "123abc") in *errorcode(address of abc).
        2)If there were no digits at all((ex:if string is"abc")),
          strtol() stores the original value of keyword in *errorcode (and strtol returns 0).
        3)If the entire string is valid decimal number , *errorcode is '\0',  strtol will return integer vallue .*/
        if(*errorcode != '\0')
        {
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else if (*user_profile_id >= EPGE_NV_MAX_NUM_USERS && *user_profile_id != ALL_USER_ID)
        {
            status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : ProcessPostRefUserProfRequest
* Description   : Processes the post request for adding a favorite service
* Parameters    : path_params, request_params
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/

static SYSTEM_STATUS ProcessPostRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type, USER_PROFILE_PARAMS *path_params,
    VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT url_lcn = 0;
    SHORT slot = -1;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    REF_USER_PROFILE_PUT_PAYLOAD payload = {0};
#ifdef ALIGN_WITH_OVP
    BOOLEAN is_connected_blocked_channel_impl_enabled = CLIENT_IsConnectedBlockedChannelImplEnabled();
    SERVICE_LIST_BLOCKED service_list = {0};
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("POST User Profile id: %d, Channel number: %s\n",
        path_params->user_profile_id, path_params->channel_id));


    if ((request_type == SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES) ||
        (request_type == SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED))
    {
        if (DP_API_STATUS_OK != DPPService_API_GetLCNByServiceID((char *)path_params->channel_id, &url_lcn))
        {
            VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to get the LCN"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }

    VWSS_LOG_INFO(("Channel Add to Fav/Locked = %d", url_lcn));

    switch (request_type)
    {
    case SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES:
        status = FetchFreeSlotFav(favourite_list, path_params->user_profile_id, url_lcn, &slot);
        if (status == VWSS_API_STATUS_OK  && slot > -1)
        {
            favourite_list[slot].user_id = path_params->user_profile_id;
            favourite_list[slot].pseudo_ch = url_lcn;
            VWSS_LOG_INFO(("New Favourite channel is added into Fav List"));
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
            msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_FAVOURITE;
            msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_ADDED;
            msg.info.ch_monitor_info.channel_number = url_lcn;
            EMS_MONITOR_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

            if (DP_API_STATUS_OK != DBS_API_CommitList(DBSAdapter_GetClientHandle(),(void *)favourite_list, DBS_DB_FAVDB))
            {
                status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
#ifdef ALIGN_WITH_OVP
            else if(!VWS_NWM_IsConnected(FALSE) && !is_connected_blocked_channel_impl_enabled &&
                    ((cloud_sync_flag & E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK) > 0) &&
                    OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK,FALSE))
            {
                VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for favorite channels"));
            }
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
        if (VWSS_API_STATUS_INTERNAL_SERVER_ERROR != status)
        {
            VWSS_LOG_INFO(("Calling NotifyFavouriteEvent with FAVOURITE_ADDED"));
            NotifyFavouriteEvent(FAVOURITE_ADDED, url_lcn);
        }
#endif

        }
        break;

    case SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED:
        if (!request_params->payload)
        {
            VWSS_LOG_ERROR(("Invalid payload parameters for POST request"));
            status = VWSS_API_STATUS_INVALID_PARAMETER;
        }
        else
        {
#ifdef FEATURE_EMS_TEST_FRAME_WORK
            msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
            msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_BLOCKED;
            msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_ADDED;
            msg.info.ch_monitor_info.channel_number = url_lcn;
            EMS_MONITOR_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
            payload.payload = request_params->payload;
            payload.payload_length = request_params->payload_length;
            payload.method= request_params->method;
        }

        if (VWSS_API_STATUS_OK != (status = PostRequestChannelLocked(url_lcn, &payload)))
        {

#ifdef ALIGN_WITH_OVP
            if (VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS == status && VWS_NWM_IsConnected(FALSE) &&
                is_connected_blocked_channel_impl_enabled)
            {
                service_list.no_of_services = 1;
                service_list.pseudo_ch = &url_lcn;
                /* Channel already exists in NVRAM, so adding the service to connected blocked table and
                 * reloading the blocked status for current channel */
                if(!SYSTEM_STATUS_IS_OK(DBS_DB_ConnectedBLKInsert(&service_list)))
                {
                    VWSS_LOG_ERROR(("DBS_DB_ConnectedBLKInsert() for lcn: %d failed ", url_lcn));
                }
                else if (OK != ENGAPIBlockedHandleCurrentChannel(url_lcn))
                {
                    VWSS_LOG_ERROR(("ENGAPIBlockedHandleCurrentChannel error"));
                }
                else
                {
                    VWSS_LOG_INFO(("Successfully added the service to CONNECTED_BLOCKED table"));
                    status = VWSS_API_STATUS_OK;
                }
            }
            else
#endif
            {
                VWSS_LOG_ERROR(("PostRequestChannelLocked error, status=%u", status));
            }
        }
        else
        {
#ifdef ALIGN_WITH_OVP
            if (!VWS_NWM_IsConnected(FALSE) && !is_connected_blocked_channel_impl_enabled &&
                ((cloud_sync_flag & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK) > 0) &&
                OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK,FALSE))
            {
                VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for block channels"));
            }

            service_list.no_of_services = 1;
            service_list.pseudo_ch = &url_lcn;
            if(VWS_NWM_IsConnected(FALSE) && is_connected_blocked_channel_impl_enabled &&
                !SYSTEM_STATUS_IS_OK(DBS_DB_ConnectedBLKInsert(&service_list)))
            {
                VWSS_LOG_ERROR(("DBS_DB_ConnectedBLKInsert() for lcn: %d failed ", url_lcn));
            }
#endif
            if (OK != ENGAPIBlockedHandleCurrentChannel(url_lcn))
            {
                VWSS_LOG_ERROR(("ENGAPIBlockedHandleCurrentChannel error, status=%u", url_lcn));
            }
        }
        break;

    case SP_REF_USER_PROFILE_REQUEST_TYPE_ADD:
        payload.payload = request_params->payload;
        payload.payload_length = request_params->payload_length;
        payload.method= request_params->method;

        /* Add user profile usecase */
        status = VWSS_SP_Ref_User_Profile_Add(&payload);
        break;

    case SP_REF_USER_PROFILE_REQUEST_TYPE_UPDATE:
        payload.payload = request_params->payload;
        payload.payload_length = request_params->payload_length;
        payload.method= request_params->method;

        /* Update user profile usecase */
        status = VWSS_SP_Ref_User_Profile_Update(path_params->user_profile_id, &payload);
        break;

    default:
        VWSS_LOG_ERROR(("Invalid Request Type: Not Allowed"));
        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
* Function Name : ProcessDeleteRefUserProfRequest
* Description   : Processes the delete request to remove a service from favorites
* Parameters    : request_type, request_params
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/

static SYSTEM_STATUS ProcessDeleteRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type, USER_PROFILE_PARAMS *path_params,
    VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    USHORT url_lcn = 0;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("DELETE User Profile id: %d, Channel number: %s\n",
        path_params->user_profile_id, path_params->channel_id));

    if ((request_type == SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES) ||
        (request_type == SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED))
    {
        if (DP_API_STATUS_OK != DPPService_API_GetLCNByServiceID((char *)path_params->channel_id, &url_lcn))
        {
            VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to get the LCN"));
            status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            goto Exit;
        }
    }

    VWSS_LOG_INFO(("Channel Delete From Fav/Locked = %d", url_lcn));

    switch (request_type)
    {
    case SP_REF_USER_PROFILE_REQUEST_TYPE_FAVORITES:
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
        msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_FAVOURITE;
        msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_REMOVED;
        msg.info.ch_monitor_info.channel_number = url_lcn;
        EMS_MONITOR_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
        status = DeleteRequestChannelFav(path_params->user_profile_id, url_lcn);
        break;

    case SP_REF_USER_PROFILE_REQUEST_TYPE_LOCKED:
#ifdef FEATURE_EMS_TEST_FRAME_WORK
        msg.msg_class = E_EMS_SRV_CLASS_CHANNEL_MONITOR;
        msg.info.ch_monitor_info.type = EMS_SRV_CHANNEL_MONITOR_TYPE_BLOCKED;
        msg.info.ch_monitor_info.action = EMS_SRV_CHANNEL_MONITOR_ACTION_REMOVED;
        msg.info.ch_monitor_info.channel_number = url_lcn;
        EMS_MONITOR_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
        status = DeleteRequestChannelLocked(url_lcn);
        break;

    case SP_REF_USER_PROFILE_REQUEST_TYPE_DELETE:
        status = VWSS_SP_Ref_User_Profile_Delete(path_params->user_profile_id);
        break;

    default:
        VWSS_LOG_ERROR(("Invalid Request Type: Not Allowed"));
        status = VWSS_API_STATUS_METHOD_NOT_ALLOWED;
        break;
    }

Exit:
    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS ProcessGetRefUserProfRequest(SP_REF_USER_PROFILE_REQUEST_TYPE request_type,
                                            VWS_JSON_Context_t *json_resp,
                                            USER_PROFILE_PARAMS *path_params,
                                            VWSS_SP_REQUEST_PARAMS *request_params)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    if (request_type == SP_REF_USER_PROFILE_REQUEST_TYPE_ALL)
    {
        if (path_params->user_profile_id == (UBYTE)ILLEGAL_USER_ID)
        {
            status = VWSS_SP_Ref_User_Profiles_All_FormJSONResponse(json_resp, path_params);
        }
        else
        {
            status = VWSS_SP_Ref_User_Profiles_FormJSONResponse(json_resp, path_params);
        }
    }
    else
    {
        status = VWSS_SP_Ref_User_Profiles_Setting_FormJSONResponse(request_type, json_resp, path_params);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS FetchFreeSlotFav(NVRAM_FAVORITE_CHANNEL *favourite_list, UBYTE active_user_profile_id, USHORT req_LCN, SHORT *slot)
{
    SYSTEM_STATUS return_status = VWSS_API_STATUS_OK;
    USHORT fav_index = 0;
    USHORT max_allow_fav = 0;
    USHORT max_fav_limit = ENGAPIFavouritesMaxNumOfFavServices();
    USHORT max_fav_per_user = ENGAPIFavouritesUserMaxNumOfFavServices();

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetFavoriteList(favourite_list))
    {
        while(fav_index < max_fav_limit )
        {
            if (max_allow_fav >= max_fav_per_user && CLIENT_IsUserProfileEnabled() == TRUE )
            {
                *slot = -1;
                VWSS_LOG_ERROR(("FORBIDDEN ERROR: Max limit of favourite_list size per user exceeded"));
                return_status = VWSS_API_STATUS_FORBIDDEN;
                break;
            }
            else if ((favourite_list[fav_index].user_id == (UBYTE)ILLEGAL_USER_ID || favourite_list[fav_index].user_id == active_user_profile_id)
                && favourite_list[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)
            {
                if (*slot==-1 )
                {
                    *slot = fav_index;
                }
                else if(*slot>=0)
                {
                    VWSS_LOG_INFO(("Found the free Index, Looping to check the Max Limit of Active User"));
                }
            }
            else if ((favourite_list[fav_index].user_id == active_user_profile_id)
                && (favourite_list[fav_index].pseudo_ch > 0 && favourite_list[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER))
            {
                if (favourite_list[fav_index].pseudo_ch == req_LCN)
                {
                    *slot = -1;
                    VWSS_LOG_ERROR(("RESOURCE ALREADY EXIST ERROR: Not found the lcn to delete in favourite_list DB"));
                    return_status = VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS;
                    break;
                }

                max_allow_fav++;
            }

            fav_index++;
        }
        if ((fav_index >= max_fav_limit) && (*slot == -1))
        {
            VWSS_LOG_ERROR(("FORBIDDEN ERROR: Max limit of favourite_list size per user exceeded"));
            return_status = VWSS_API_STATUS_FORBIDDEN;
        }

    }

    else
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to get the favourite_list from storage_api"));
        return_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(return_status);
     return return_status;
}


static SYSTEM_STATUS DeleteRequestChannelFav(UBYTE username_id, USHORT channel_id)
{
    SYSTEM_STATUS sp_ret_status = VWSS_API_STATUS_OK;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    USHORT nvram_index = 0;
    BOOLEAN status_flag = FALSE;
    USHORT last_updated_index = 0;
#ifdef ALIGN_WITH_OVP
    BOOLEAN is_fav_sync_not_needed = CLIENT_IsConnectedBlockedChannelImplEnabled();
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif

    VWSS_LOG_FN_ENTRY();

    if (OK == STORAGE_API_GetFavoriteList(fav_channels))
    {
        for (; nvram_index < EPGE_NV_MAX_FAV_SERVICES; nvram_index ++)
        {
            if ((fav_channels[nvram_index].user_id == username_id || fav_channels[nvram_index].user_id == ALL_USER_ID)
                && fav_channels[nvram_index].pseudo_ch == channel_id)
            {
                status_flag = TRUE;
                break;
            }
        }

        if (status_flag == TRUE)
        {
            last_updated_index = nvram_index;
            if(FALSE == CLIENT_IsFavouriteLCNSupportEnabled())
            {
                for (nvram_index+=1; nvram_index < EPGE_NV_MAX_FAV_SERVICES; nvram_index ++)
                {
                    if( (fav_channels[nvram_index].user_id == username_id) || (fav_channels[nvram_index].user_id == ALL_USER_ID) )
                    {
                        /* Check the next Item is it with ILLEGAL_CHANNEL_NUMBER if so break*/
                        if(fav_channels[nvram_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)
                        {
                            break;
                        }
                        fav_channels[last_updated_index].user_id = username_id;
                        fav_channels[last_updated_index].pseudo_ch = fav_channels[nvram_index].pseudo_ch;
                        last_updated_index = nvram_index;
                    }
                }
            }
            /* In case the list is full and to be updated one is the lats item after compaction*/
            if(fav_channels[last_updated_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER)
            {
                fav_channels[last_updated_index].user_id = username_id;
                fav_channels[last_updated_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
            }

            if (DP_API_STATUS_OK != DBS_API_CommitList(DBSAdapter_GetClientHandle(),(void *)fav_channels, DBS_DB_FAVDB))
            {
                VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to commit the favourite_list DB"));
                sp_ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
            }
#ifdef ALIGN_WITH_OVP
            else if(!VWS_NWM_IsConnected(FALSE) && !is_fav_sync_not_needed &&
                ((cloud_sync_flag & E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK) > 0) &&
            OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_FAVOURITE_CHANNEL_BIT_MASK,FALSE))
            {
                VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for favorite channels"));
            }
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
            if (VWSS_API_STATUS_INTERNAL_SERVER_ERROR != sp_ret_status)
            {
                VWSS_LOG_INFO(("Calling NotifyFavouriteEvent with FAVOURITE_DELETED"));
                NotifyFavouriteEvent(FAVOURITE_DELETED, channel_id);
            }
#endif

        }
        else
        {
            VWSS_LOG_ERROR(("CONTENT NOT FOUND: Not found the lcn to delete in favourite_list DB"));
            sp_ret_status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed get the favourite_list from Storage API"));
        sp_ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    VWSS_LOG_FN_EXIT(sp_ret_status);

    return sp_ret_status;

}

/*****************************************************************************
* Function Name : DeleteRequestChannelLocked
* Description   : find the requested LCN in the Blocked list and
*                 make the slot as free and commit the BLOCK DB with same
* Parameters    : lcn_del - channel number to be delete
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/
static SYSTEM_STATUS DeleteRequestChannelLocked(USHORT lcn_del)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;
    NVRAM_BLOCKED_CHANNEL lck_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT nvram_index = 0;
    BOOLEAN status_flag = FALSE;
#ifdef ALIGN_WITH_OVP
    BOOLEAN is_connected_blocked_channel_impl_enabled = CLIENT_IsConnectedBlockedChannelImplEnabled();
    BOOLEAN refresh_blocked_for_current_channel = FALSE;
    USHORT cloud_sync_flag = CLIENT_GetDefaultCloudSyncFlag();
#endif

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetBlockedChannelList(lck_channels))
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed get the LockedChannel_list from Storage API"));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    for (nvram_index = 0; nvram_index < EPGE_NV_MAX_BLOCKED_SERVICES; nvram_index ++)
    {
        if (lck_channels[nvram_index].pseudo_channel == lcn_del)
        {
            status_flag = TRUE;
            break;
        }
    }

#ifdef ALIGN_WITH_OVP
    if(VWS_NWM_IsConnected(FALSE) && is_connected_blocked_channel_impl_enabled)
    {
        if(!SYSTEM_STATUS_IS_OK(DBS_DB_ConnectedBLKDeleteByLCN(lcn_del)))
        {
            VWSS_LOG_ERROR(("DBS_DB_ConnectedBLKDeleteByLCN() for lcn: %d failed ", lcn_del));
        }
        else
        {
            refresh_blocked_for_current_channel = TRUE;
        }
    }
#endif

    if (status_flag == TRUE)
    {
        lck_channels[nvram_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
        if (DP_API_STATUS_OK != DBS_API_CommitList(DBSAdapter_GetClientHandle(),(void *)lck_channels, DBS_DB_BLKDB))
        {
            VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to commit the LockedChannel_list DB"));
            ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {
#ifdef ALIGN_WITH_OVP
            if(!VWS_NWM_IsConnected(FALSE) && !is_connected_blocked_channel_impl_enabled &&
                ((cloud_sync_flag & E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK) > 0) &&
                OK != STORAGE_API_UpdateGeneralSettingsExSyncFlag(E_NV_GSEX_CS_BLOCKED_CHANNEL_BIT_MASK,FALSE))
            {
                VWSS_LOG_ERROR(("in TLC mode, failed to set dirty bit for block channels"));
            }
#endif
            if (OK != ENGAPIBlockedHandleCurrentChannel(lcn_del))
            {
                VWSS_LOG_ERROR(("ENGAPIBlockedHandleCurrentChannel error, status=%u", lcn_del));
            }
        }
    }
#ifdef ALIGN_WITH_OVP
    /* Channel(which is not there in NVRAM) is successfully removed from CONNECTED_BLOCKED table.
     * Now refresh blocked status for current channel */
    else if (refresh_blocked_for_current_channel == TRUE)
    {
        if (OK != ENGAPIBlockedHandleCurrentChannel(lcn_del))
        {
            VWSS_LOG_ERROR(("ENGAPIBlockedHandleCurrentChannel returned error"));
        }
    }
#endif
    else
    {
        VWSS_LOG_ERROR(("CONTENT NOT FOUND: Not found the lcn to delete in LockedChannel_list DB"));
        ret_status = VWSS_API_STATUS_CONTENT_NOT_FOUND;
    }

Exit:
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*****************************************************************************
* Function Name : PostRequestChannelLocked
* Description   : find the requested LCN in the Blocked list,
*                 if found already exist or lock the channel
*                 and commit the BLOCK DB
* Parameters    : url_lcn - channel number to get locked
*                 json_post_payload - json payload
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/
static SYSTEM_STATUS PostRequestChannelLocked(USHORT url_lcn, REF_USER_PROFILE_PUT_PAYLOAD *json_post_payload)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    UBYTE channel_id[VWS_TEMP_STRING_LENGTH_64B] = {0};
    UBYTE payload_chan_lcn[VWS_TEMP_STRING_LENGTH_8B] = {0};
    SYSTEMUTIL_JSON_Item root = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    uint8_t time_lckd = FALSE;
    USHORT map_lcn = 0;
    int payload_lcn = 0;

    VWSS_LOG_FN_ENTRY();

    if (VWS_STATUS_OK != VWS_ctxGet(&ctx))
    {
        VWSS_LOG_ERROR(("VWS_ctxGet status=%u", VWSS_API_STATUS_ERROR));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!(root = SYSTEMUTIL_JSON_Parse((const char *)json_post_payload->payload, ctx)))
    {
        VWSS_LOG_ERROR(("SYSTEMUTIL_JSON_Parse error, body=%s, %p", json_post_payload->payload, ctx));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (VWSS_API_STATUS_OK !=  VWSS_UTIL_GetItemValueFromJSON(root, USER_PROFILE_LOCKEDCHID,
                                (void *)channel_id))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetItemValueFromJSON Failed to get the channelId"));
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        goto Exit;
    }
    else if (VWSS_API_STATUS_OK != (ret_status = VWSS_UTIL_GetBooleanValueFromJSON(root,
                                USER_PROFILE_LOCKED_ISTIMELOCK, &time_lckd)))
    {
        VWSS_LOG_ERROR(("VWSS_UTIL_GetItemValueFromJSON Failed to get isTimeLocked"));
        ret_status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        goto Exit;
    }
    else if (time_lckd == TRUE)
    {
        ret_status = VWSS_API_STATUS_FORBIDDEN_NOT_SUPPORTED;
        goto Exit;
    }

    /* parsing optinal parameter logicalchannelnumber */
    if (VWSS_API_STATUS_OK ==  VWSS_UTIL_GetItemValueFromJSON(root, USER_PROFILE_LOCKED_LCN,
                                (void *)payload_chan_lcn))
    {
        payload_lcn = atoi((char *)payload_chan_lcn);
    }

    if (DP_API_STATUS_OK != DPPService_API_GetLCNByServiceID((char *)channel_id, &map_lcn))
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to get the LCN"));
        ret_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    if (!(url_lcn == map_lcn))
    {
        VWSS_LOG_ERROR(("INVALID_PARAMETER ERROR: LCN's of URL, payload channelId, payload LCN mismatched"));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (payload_lcn && map_lcn != payload_lcn)
    {
        VWSS_LOG_ERROR(("INVALID_PARAMETER ERROR: LCN's of URL, payload channelId, payload LCN mismatched"));
        ret_status = VWSS_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (VWSS_API_STATUS_OK != (ret_status = FetchFreeSlotAndUpdateLockCh(url_lcn)))
    {
        VWSS_LOG_ERROR(("UpdateLockedListIntoDB Failed "));
    }

Exit:
    if (root)
    {
        SYSTEMUTIL_JSON_Item_Delete(root);
        root = NULL;
    }
    VWSS_UTIL_TermSystemUtilJson(&ctx);
    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*****************************************************************************
* Function Name : FetchFreeSlotAndUpdateLockCh
* Description   : find the empty slot, update and commit the BLOCK DB
*                 with the requested LCN
* Parameters    : url_lcn - channel number to get locked
* Changes       :
* Returns       : STATUS_OK / Corresponding error - Otherwise
*****************************************************************************/
static SYSTEM_STATUS FetchFreeSlotAndUpdateLockCh(USHORT url_lcn)
{
    SYSTEM_STATUS return_status = VWSS_API_STATUS_OK;
    NVRAM_BLOCKED_CHANNEL lck_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT nvram_index = 0;
    BOOLEAN status_flag = FALSE;

    VWSS_LOG_FN_ENTRY();

    if (OK != STORAGE_API_GetBlockedChannelList(lck_channels))
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed get the LockedChannel_list from Storage API"));
        return_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    for (nvram_index = 0; nvram_index < EPGE_NV_MAX_BLOCKED_SERVICES; nvram_index ++)
    {
        if (lck_channels[nvram_index].pseudo_channel == ILLEGAL_CHANNEL_NUMBER)
        {
            lck_channels[nvram_index].pseudo_channel = url_lcn;
            status_flag = TRUE;
            break;
        }
        else if (lck_channels[nvram_index].pseudo_channel == url_lcn)
        {
            VWSS_LOG_ERROR(("RESOURCE ALREADY EXISTS ERROR: Requested locked channel number already exist in LockedChannel_list DB"));
            return_status = VWSS_API_STATUS_RESOURCE_ALREADY_EXISTS;
            status_flag = TRUE;
            break;
        }
    }

    if (!status_flag)
    {
        VWSS_LOG_ERROR(("FORBIDDEN ERROR: Failed get the free slot in LockedChannel_list DB"));
        return_status = VWSS_API_STATUS_FORBIDDEN;
    }

    if ((return_status == VWSS_API_STATUS_OK) &&
        (DP_API_STATUS_OK != DBS_API_CommitList(DBSAdapter_GetClientHandle(),
        (void *)lck_channels, DBS_DB_BLKDB)))
    {
        VWSS_LOG_ERROR(("INTERNAL SERVER ERROR: Failed to commit the LockedChannel_list DB"));
        return_status = VWSS_API_STATUS_INTERNAL_SERVER_ERROR;
    }

Exit:
    VWSS_LOG_FN_EXIT(return_status);
    return return_status;
}

