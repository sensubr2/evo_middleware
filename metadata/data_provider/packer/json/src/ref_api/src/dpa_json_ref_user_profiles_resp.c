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
*  File Name           : dpa_json_ref_user_profile_resp.c
*  Author              :
*  Originated          :
*
*  Description         : This file provides the interfaces to Execute sql and
*                        frame json response
*
******************************************************************************/

#include "type.h"
#include "device.h"
#include "xtv1_037.h"

/*API Includes*/
#include "apitype.h"
#include "api_ffs.h"
#include "apisvm.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_diag.h"

/* Inter module includes */
#include "locator.h"
#include "sqlite3.h"

/* Data Provider includes*/
#include "dp_api.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "db_client_api.h"

/* Ref Api Includes */
#include "dpa_json_ref_common.h"
#include "dpa_json_ref_db.h"
#include "dpa_json_ref_user_profiles.h"

/************* Static function declarations **********************************/

static SYSTEM_STATUS ExecuteUserProfileFavSQLQueryAndGetJson(
                                        const UBYTE* favorite_query,
                                        REF_USER_PROF_JSON_RESPONSE_CB* json_cb);

static int GetRefFavoriteServiceListAsJsonCb(void *args, int argc,
                                          char **argv, char **column_name);

static SYSTEM_STATUS ExecuteBlkQueryAndFormJson(const UBYTE *Blocked_query,
                                        REF_USER_PROF_JSON_RESPONSE_CB *json_cb);

static int GetRefBlockedServiceListAsJsonCb(void *args, int argc, char **argv, char **column_name);

/******************************************************************************
 *  Function Name : DPA_JSON_ExecuteUserProfilesQueryAndGetJSONResponse
 *****************************************************************************/
 /*!
 *  \brief          An interface to initialise json response and ececuting sql.
 *
 *  \param[IN]      json_resp - Structure which contains json information
 *
 *  \param[IN]      sql_stmt - sql statement to execute
 *
 *  \param[OUT]
 *
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteUserProfilesQueryAndGetJSONResponse(VWS_JSON_Context_t *json_resp,
                                     UBYTE *sql_stmt,
                                     DPA_USER_PROFILES_REQUEST_TYPE user_profiles_type,
                                     USHORT num_services)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    REF_USER_PROF_JSON_RESPONSE_CB json_cb = {0};

    DIAG_DECLARE_FUNCTION (("DPA_JSON_ExecuteUserProfilesQueryAndGetJSONResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if(json_resp == NULL || sql_stmt == NULL)
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("GetJSONResponse(FAVORITE) - Failed to process the request--[%X]",        status));
    }
    else
    {
        json_cb.json_response = json_resp;
        json_cb.count = 0;
        json_cb.num_services = num_services;
    }
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("sql_stmt:%s", sql_stmt));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("num_services:%u", num_services));
    if (user_profiles_type == DPA_USER_PROFILES_REQUEST_TYPE_FAVORITES)
    {
        if (DP_API_STATUS_OK != (status = ExecuteUserProfileFavSQLQueryAndGetJson(sql_stmt,&json_cb)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("GetJSONResponse(FAVORITE) - Failed to process the request--[%X]",
                status));
        }
    }
    else if (user_profiles_type == DPA_USER_PROFILES_REQUEST_TYPE_LOCKED)
    {
        if (DP_API_STATUS_OK != (status = ExecuteBlkQueryAndFormJson(sql_stmt,&json_cb)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("GetJSONResponse(BLOCKED) - Failed to process the request--[%X]",
                status));
        }
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : ExecuteFavSQLQuery
 *****************************************************************************/
 /*!
 *  \brief          An interface to execute passed sql query.
 *
 *  \param[IN]      favorite_query - query to execute
 *
 *  \param[IN]      json_cbk - Structure which contain info required in callback
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK/USER_PROFILE_DATA_UNAVAILABLE - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS ExecuteUserProfileFavSQLQueryAndGetJson(const UBYTE *favorite_query,
                                        REF_USER_PROF_JSON_RESPONSE_CB *json_cb)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG db_ret_status = 0;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_REF_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION (("ExecuteUserProfileFavSQLQueryAndGetJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("FAVORITE_QUERY:[%s]\n", favorite_query));

    VWS_JSON_StartArray(json_cb->json_response);

    #ifdef ENABLE_IBSI_SUPPORT
    status = DBC_IBSI_AcquireDBAccess(client_handle, DBC_IBSI_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    #else
    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    #endif
    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_IBSI_AcquireDBAccess/DBC_AcquireDBAccess..."));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        db_ret_status = sqlite3_exec(db_handle,
            (char *)favorite_query, GetRefFavoriteServiceListAsJsonCb, (void *)json_cb, NULL);
        if (SQLITE_OK != db_ret_status)
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("FAV sqlite3_exec() Failed the database : status--[%d] reason--[%s] ",
                db_ret_status, sqlite3_errmsg(db_handle)));
            status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        }
        else
        {

            if (json_cb->count)
            {
                VWS_JSON_EndArray(json_cb->json_response);
                status = DP_API_STATUS_OK; /* Overriding the status if status DP_API_STATUS_NEW_DB_HANDLE is given by DBC_IBSI_AcquireDBAccess/DBC_AcquireDBAccess*/
            }
            else
            {
                status = DP_API_STATUS_SUCCESS_NO_DATA;
            }
        }
    }

    if(db_handle)
    {
        #ifdef ENABLE_IBSI_SUPPORT
        if (!SYSTEM_STATUS_IS_OK(DBC_IBSI_ReleaseDBAccess(client_handle,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle)))
        #else
        if (!SYSTEM_STATUS_IS_OK(DBC_ReleaseDBAccess(client_handle,
            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ)))
        #endif
        {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("Failed in ExecuteUserProfileFavSQLQueryAndGetJson DBC_IBSI_ReleaseDBAccess/DBC_ReleaseDBAccess..."));
        }
    }
    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : GetFavoriteServiceListAsJsonClbk
 *****************************************************************************/
 /*!
 *  \brief          Callback function for Favorites sql execution.
 *
 *  \param[IN]      pArg - User defined structure
 *
 *  \param[IN]      argc - number of columns
 *
 *  \param[IN]      argv - value in the columns
 *
 *  \param[IN]      azColName - name of columns
 *
 *  \return         0 - Upon success.
 *                  SQL DEFINED ERRORS - Otherwise.
 *
 *****************************************************************************/
static int GetRefFavoriteServiceListAsJsonCb(void *args, int argc, char **argv, char **column_name)
{
    REF_USER_PROF_JSON_RESPONSE_CB *resp_cb = (REF_USER_PROF_JSON_RESPONSE_CB *)args;
    VWS_JSON_Context_t *json_resp = resp_cb->json_response;
    USHORT column_index = 0;
    UBYTE dvb_url[DPA_TEMP_STRING_LENGTH_64B] = {0};
    unsigned long long triplet = 0;

    DIAG_DECLARE_FUNCTION(("GetRefFavoriteServiceListAsJsonCb"));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("GetRefFavoriteServiceListAsJsonCb"));

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);
    for (; column_index < argc; column_index++)
    {
        if (!argv[column_index])
            continue;

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Value:%s", argv[column_index]));
        if (column_index == 0)
        {
            triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[column_index]);
            sprintf((char *)dvb_url, "dvb://%lx.%lx.%lx", EXTRACT_CHANNEL_URI(triplet));
            VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_FAV_JSON_CHANNELID, (const char*)dvb_url);
        }
        else if (column_index == 1)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_JSON_LOGICALCHANNELNUMBER,argv[column_index]);
        }
    }
    resp_cb->count++;
    VWS_JSON_EndObject(json_resp);
    return 0;
}

/******************************************************************************
 *  Function Name : ExecuteBlkQueryAndFormJson
 *****************************************************************************/
 /*!
 *  \brief          An interface to execute passed sql query.
 *
 *  \param[IN]      Blocked_query - query to execute
 *
 *  \param[IN]      json_cbk - Structure which contain info required in callback
 *
 *  \return         DP_API_STATUS_OK - Upon success.
 *                  DP_API_STATUS_NOT_OK/USER_PROFILE_DATA_UNAVAILABLE - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS ExecuteBlkQueryAndFormJson(const UBYTE *Blocked_query,
                                        REF_USER_PROF_JSON_RESPONSE_CB *json_cb)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    LONG db_ret_status = 0;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_REF_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION (("ExecuteBlkQueryAndFormJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("BLOCKED_QUERY:[%s]\n", Blocked_query));

    #ifdef ENABLE_IBSI_SUPPORT
    status = DBC_IBSI_AcquireDBAccess(client_handle, DBC_IBSI_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    #else
    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    #endif

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_IBSI_AcquireDBAccess..."));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        goto Exit;
    }

    VWS_JSON_StartArray(json_cb->json_response);

    db_ret_status = sqlite3_exec(db_handle,
        (char *)Blocked_query, GetRefBlockedServiceListAsJsonCb, (void *)json_cb, NULL);

    if (SQLITE_OK != db_ret_status)
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("BLK sqlite3_exec() Failed the database : status--[%d] reason--[%s] ",
            db_ret_status, sqlite3_errmsg(db_handle)));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    else
    {
        if (json_cb->count)
        {
            VWS_JSON_EndArray(json_cb->json_response);
            status = DP_API_STATUS_OK; /* Overriding the status if status DP_API_STATUS_NEW_DB_HANDLE is given by DBC_IBSI_AcquireDBAccess*/
        }
        else
        {
            status = DP_API_STATUS_SUCCESS_NO_DATA;
        }
    }

Exit:

    if (db_handle)
    {
        #ifdef ENABLE_IBSI_SUPPORT
        if (!SYSTEM_STATUS_IS_OK(DBC_IBSI_ReleaseDBAccess(client_handle,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle)))
        #else
        if (!SYSTEM_STATUS_IS_OK(DBC_ReleaseDBAccess(client_handle,
            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ)))
        #endif
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,
                ("Failed in ExecuteBlkQueryAndFormJson DBC_IBSI_ReleaseDBAccess/DBC_ReleaseDBAccess..."));
        }
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

/******************************************************************************
 *  Function Name : GetRefBlockedServiceListAsJsonCb
 *****************************************************************************/
 /*!
 *  \brief          Callback function for Favorites sql execution.
 *
 *  \param[IN]      pArg - User defined structure
 *
 *  \param[IN]      argc - number of columns
 *
 *  \param[IN]      argv - value in the columns
 *
 *  \param[IN]      azColName - name of columns
 *
 *  \return         0 - Upon success.
 *                  SQL DEFINED ERRORS - Otherwise.
 *
 *****************************************************************************/
static int GetRefBlockedServiceListAsJsonCb(void *args, int argc, char **argv, char **column_name)
{
    REF_USER_PROF_JSON_RESPONSE_CB *resp_cb = (REF_USER_PROF_JSON_RESPONSE_CB *)args;
    VWS_JSON_Context_t *json_resp = resp_cb->json_response;
    USHORT column_index = 0;
    UBYTE dvb_url[DPA_TEMP_STRING_LENGTH_64B] = {0};
    unsigned long long triplet = 0;

    DIAG_DECLARE_FUNCTION(("GetRefBlockedServiceListAsJsonCb"));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("GetRefBlockedServiceListAsJsonCb"));

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);
    for (; column_index < argc; column_index++)
    {
        if (!argv[column_index])
            continue;

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Value:%s", argv[column_index]));
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("resp_cb->num_services:%u", resp_cb->num_services));
        if (resp_cb->num_services != 0)
        {
        if (column_index == JSON_FIELD_BLOCKED_INDEX_TRIPLET)
        {
            triplet = DPA_JSON_UTIL_StringToLongLongInt((unsigned char *)argv[column_index]);
            sprintf((char *)dvb_url, "dvb://%lx.%lx.%lx", EXTRACT_CHANNEL_URI(triplet));
            VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_BLK_JSON_CHANNELID, (const char*)dvb_url);
        }
        else if (column_index == JSON_FIELD_BLOCKED_INDEX_LCN)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_JSON_LOGICALCHANNELNUMBER,argv[column_index]);
        }
        }
        else
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                USER_PROFILE_JSON_LOGICALCHANNELNUMBER,argv[column_index]);
        }

        /* TODO : Currently NVRAM and Blocked table does not have field timelocked, so hardcoded to false and sent as response.
                   Need to be enhanced when support is available.*/
        VWS_Format_Bool_Property_To_JSON(json_resp, USER_PROFILE_BLK_JSON_TIMELOCKED, false);

    }
    resp_cb->count++;
    VWS_JSON_EndObject(json_resp);
    return 0;
}

