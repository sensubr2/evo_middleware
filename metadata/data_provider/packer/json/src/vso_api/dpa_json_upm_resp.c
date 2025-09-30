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
*  File Name           : dpa_json_upm_resp.c
*  Author              : Vamsi U
*  Originated          : 25-Oct-2013
*
*  Description         : This file provides the interfaces to Execute sql and
*                        frame json response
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
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_upm.h"
#include "metadata_stubs.h"

#define DIAG_DECLARE_FUNCTION(x)    printf("UPM: "); printf(x); printf("\n")
#define DIAG_LOG_FN_ENTRY(x)
#define DIAG_LOG_FN_EXIT(x, y)
#define DIAG_LOG_INFO(x, y)         printf("UPM: "); printf y; printf("\n")
#define DIAG_LOG_WARN(x, y)         printf("UPM: WARN "); printf y; printf("\n")
#define DIAG_LOG_ERROR(x, y)        printf("UPM: ERROR "); printf y; printf("\n")
#define DIAG_LOG_FATAL(x, y)        printf("UPM: FATAL "); printf y; printf("\n")

#else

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

#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#include "sqlite3.h"
#include "dp_api.h"
#include "dp_common.h"
#include "dpa_json.h"
#include "dpa_json_db.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_upm.h"
#include "dpa_json_util.h"

#endif /* METADATA_SIMULATOR */

static SYSTEM_STATUS ExecuteFavSQLQueryAndGetJson(const UBYTE* favorite_query,
                                        JSON_RESPONSE_CB* json_cb);

static SYSTEM_STATUS ExecuteLckSQLQueryAndGetJson(const UBYTE* locked_query,
                                        JSON_RESPONSE_CB* json_cb);

static int GetFavoriteServiceListAsJsonCb(void *args, int argc,
                                          char **argv, char **column_name);

static int GetLockedServiceListAsJsonCb(void *args, int argc,
                                        char **argv, char **column_name);

static SYSTEM_STATUS ExecuteWishListNvRamActionAndGetJson(VWS_JSON_Context_t *json_resp);

/******************************************************************************
 *  Function Name : ExecuteQueryAndGetJSONResponse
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
 *  \return         UPM_STATUS_OK - Upon success.
 *                  UPM_STATUS_NOT_OK - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS ExecuteQueryAndGetJSONResponse(VWS_JSON_Context_t *json_resp,
                                     UBYTE *sql_stmt,
                                     DPA_UPM_REQUEST_TYPE upm_type)
{
    SYSTEM_STATUS status = UPM_STATUS_OK;
    JSON_RESPONSE_CB json_cb = {0};
    USHORT db_ret_status  = 0;

    DIAG_DECLARE_FUNCTION (("ExecuteQueryAndGetJSONResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    json_cb.json_response = json_resp;
    json_cb.count = 0;

    if (upm_type == DPA_UPM_REQUEST_TYPE_FAVORITES)
    {
        if (UPM_STATUS_OK != (status = ExecuteFavSQLQueryAndGetJson(sql_stmt,&json_cb)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("GetJSONResponse(FAVORITE) - Failed to process the request--[%X]",
                status));
        }
    }
    else if (upm_type == DPA_UPM_REQUEST_TYPE_LOCKED)
    {
        if (UPM_STATUS_OK != (status = ExecuteLckSQLQueryAndGetJson(sql_stmt, &json_cb)))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("GetJSONResponse(LOCKED) - Failed to process the request--[%X]",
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
 *  \return         UPM_STATUS_OK - Upon success.
 *                  UPM_STATUS_NOT_OK/UPM_DATA_UNAVAILABLE - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS ExecuteFavSQLQueryAndGetJson(const UBYTE *favorite_query,
                                        JSON_RESPONSE_CB *json_cb)
{
    SYSTEM_STATUS status = UPM_STATUS_OK;
    LONG db_ret_status = 0;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION (("ExecuteFavSQLQueryAndGetJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!favorite_query)
    {
        return status;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("FAVORITE_QUERY:[%s]\n", favorite_query));

    VWS_JSON_StartArray(json_cb->json_response);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);

    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else
    {
        db_ret_status = sqlite3_exec(db_handle,
            (char *)favorite_query, GetFavoriteServiceListAsJsonCb, (void *)json_cb, NULL);
        if (SQLITE_OK != db_ret_status)
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("FAV sqlite3_exec() Failed the database : status--[%d] reason--[%s] ",
                db_ret_status, sqlite3_errmsg(db_handle)));
            status = UPM_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if (json_cb->count)
            {
                VWS_JSON_EndArray(json_cb->json_response);
            }
            else
            {
                status = UPM_DATA_UNAVAILABLE;
            }
        }
    }

    if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in ExecuteFavSQLQueryAndGetJson DBC_ReleaseDBAccess..."));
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
static int GetFavoriteServiceListAsJsonCb(void *args, int argc, char **argv, char **column_name)
{
    JSON_RESPONSE_CB *resp_cb = (JSON_RESPONSE_CB *)args;
    VWS_JSON_Context_t *json_resp = resp_cb->json_response;
    USHORT column_index = 0;
    UBYTE url[64] = {0};
    unsigned long long triplet = 0;

    DIAG_DECLARE_FUNCTION(("GetFavoriteServiceListAsJsonCb"));
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("GetFavoriteServiceListAsJsonCb"));

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);
    for (; column_index < argc; column_index++)
    {
        if (!argv[column_index])
            continue;

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("Value:%s", argv[column_index]));
        if (column_index == 0)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                UPM_FAV_JSON_CHANNELID, argv[column_index]);
        }
        else if (column_index == 1)
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
                UPM_FAV_JSON_SEQUENCENUMBER,atoi(argv[column_index]));
        }
        else if (column_index == 2)
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
                UPM_FAV_JSON_LOGICALCHANNELNUMBER, atoi(argv[column_index]));
        }
    }
    resp_cb->count++;
    VWS_JSON_EndObject(json_resp);

    return 0;
}

/******************************************************************************
 *  Function Name : ExecuteLckSQLQuery
 *****************************************************************************/
 /*!
 *  \brief          An interface to execute passed sql query.
 *
 *  \param[IN]      locked_query - query to execute
 *
 *  \param[IN]      json_cbk - Structure which contain info required in callback
 *
 *  \return         UPM_STATUS_OK - Upon success.
 *                  UPM_STATUS_NOT_OK/UPM_DATA_UNAVAILABLE - Otherwise.
 *
 *****************************************************************************/
static SYSTEM_STATUS ExecuteLckSQLQueryAndGetJson(const UBYTE *locked_query,
                                        JSON_RESPONSE_CB *json_cb)
{
    SYSTEM_STATUS status = UPM_STATUS_OK;
    LONG db_ret_status = 0;
    sqlite3 *db_handle = NULL;
    DBC_CLIENT_HANDLE client_handle = DPA_JSON_GetDBClientHandle();

    DIAG_DECLARE_FUNCTION (("ExecuteLckSQLQueryAndGetJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    if (!locked_query)
        return UPM_INTERNAL_SERVER_ERROR;

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("LOCKED_QUERY:[%s]", locked_query));

    VWS_JSON_StartArray(json_cb->json_response);

    status = DBC_AcquireDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if (status != DP_API_STATUS_OK && status != DP_API_STATUS_NEW_DB_HANDLE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in  DBC_AcquireDBAccess..."));
    }
    else
    {
        db_ret_status = sqlite3_exec(db_handle,
            (char *)locked_query, GetLockedServiceListAsJsonCb, (void *)json_cb, NULL);
        if (SQLITE_OK != db_ret_status)
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id,
                ("LCK sqlite3_exec() Failed the database : status--[%d] reason--[%s] ",
                db_ret_status, sqlite3_errmsg(db_handle)));
            status = UPM_INTERNAL_SERVER_ERROR;
        }
        else
        {
            if (json_cb->count)
            {
                VWS_JSON_EndArray(json_cb->json_response);
            }
            else
            {
                status = UPM_DATA_UNAVAILABLE;
            }
        }
    }
    if(db_handle && (!SYSTEM_STATUS_IS_OK( DBC_ReleaseDBAccess(client_handle, DBC_SOURCE_DB_SERVICE,
                    DBC_DB_ACCESS_TYPE_READ))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed in ExecuteLckSQLQueryAndGetJson DBC_ReleaseDBAccess..."));
    }

    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);

    return status;
}

/******************************************************************************
 *  Function Name : GetLockedServiceListAsJsonClbk
 *****************************************************************************/
 /*!
 *  \brief          Callback function for Blocked sql execution.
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
static int GetLockedServiceListAsJsonCb(void *args, int argc, char **argv, char **column_name)
{
    JSON_RESPONSE_CB *resp_cb = (JSON_RESPONSE_CB *)args;
    VWS_JSON_Context_t     *json_resp = resp_cb->json_response;
    UBYTE channel_uri[MAX_TEMP_STRING_LENGTH] = "\0";
    unsigned long long triplet = 0;
    USHORT column_index = 0;
    BOOLEAN time_locked = 0;

    VWS_JSON_AddItem(json_resp, NULL);
    VWS_JSON_StartObject(json_resp);
    for(; column_index < argc; column_index++)
    {
        if (!argv[column_index])
            continue;

        if (column_index == 0)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                UPM_LCK_JSON_CHANNELID, argv[column_index]);
        }
        else if ((column_index == 1) && (argv[column_index]) && (!argv[0]))
        {
            triplet = DPA_JSON_UTIL_StringToLongLongInt(argv[column_index]);
            sprintf(channel_uri, "dvb://%x.%x.%x",EXTRACT_CHANNEL_URI(triplet));
            VWS_Format_String_Property_To_JSON(json_resp,
                UPM_LCK_JSON_CHANNELID, channel_uri);
        }
        else if (column_index == 2)
        {
            time_locked = atoi(argv[column_index]);
            VWS_Format_Bool_Property_To_JSON(json_resp,
                UPM_LCK_JSON_TIMELOCKED, time_locked);

            if (!time_locked)
                break;
        }
        else if (column_index == 3)
        {
            VWS_Format_String_Property_To_JSON(json_resp,
                UPM_LCK_JSON_STARTTIME, argv[column_index]);
        }
        else if (column_index == 4)
        {
            VWS_Format_Uint32_Property_To_JSON(json_resp,
                UPM_LCK_JSON_DURATION, atoi(argv[column_index]));
        }
    }
    resp_cb->count++;
    VWS_JSON_EndObject(json_resp);

    return SQLITE_OK;
}

SYSTEM_STATUS ExecuteNvRamActionAndGetJSONResponse(VWS_JSON_Context_t *json_resp,
    DPA_UPM_REQUEST_TYPE upm_type)
{
    SYSTEM_STATUS status = UPM_STATUS_OK;

    DIAG_DECLARE_FUNCTION (("ExecuteQueryAndGetJSONResponse"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    switch (upm_type)
    {
    case DPA_UPM_REQUEST_TYPE_WISHLISTS:
        status = ExecuteWishListNvRamActionAndGetJson(json_resp);
        break;

    default:
        break;
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("ExecuteNvRamActionAndGetJSONResponse: status[%d]",
        status));
    DIAG_LOG_FN_EXIT (g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ExecuteWishListNvRamActionAndGetJson(VWS_JSON_Context_t *json_resp)
{
    SYSTEM_STATUS status = UPM_STATUS_OK;
    NVRAM_WISH_LIST_EX_ITEM *wish_lists = NULL;
    USHORT array_index = 0;

    DIAG_DECLARE_FUNCTION (("ExecuteWishListNvRamActionAndGetJson"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    wish_lists = (NVRAM_WISH_LIST_EX_ITEM *)DPA_JSON_Malloc(EPGE_NV_MAX_WISH_LIST_EX_ITEMS
        *sizeof(NVRAM_WISH_LIST_EX_ITEM));
    if (!wish_lists)
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id,
            ("ExecuteWishListNvRamActionAndGetJson : DPA_JSON_Malloc Failed"));
        status = UPM_STATUS_NOT_OK;
        goto Exit;
    }

    status = STORAGE_API_GetWishListEx(wish_lists);
    if (status != OK)
    {
        status = UPM_STATUS_NOT_OK;
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("ExecuteWishListNvRamActionAndGetJson : "
            "STORAGE_API_GetWishListEx Failed"));
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("VWS_JSON_StartObject Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(json_resp, UPM_WISHLISTS)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("VWS_JSON_AddItem Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartArray(json_resp)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("VWS_JSON_StartArray Failed"));
    }

    for (array_index = 0; array_index < EPGE_NV_MAX_WISH_LIST_EX_ITEMS; array_index++)
    {
        if ((wish_lists[array_index].wishlist_type != UPM_WISHLIST_TYPE_CONTENT_ID) &&
            (wish_lists[array_index].wishlist_type != UPM_WISHLIST_TYPE_FILTER_STR))
        {
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("ExecuteWishListNvRamActionAndGetJson: "
                "Get WishLists index[%d] Type[%d]", array_index, wish_lists[array_index].wishlist_type));
            continue;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_JSON_Property_To_JSON(json_resp, NULL,
                                            (const char *) &(wish_lists[array_index].wishlist_data))))
        {
            DIAG_LOG_FATAL(g_dp_diag_segment_id, ("VWS_Format_JSON_Property_To_JSON Failed"));
            break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ExecuteWishListNvRamActionAndGetJson: Get WishLists index[%d] Type[%d], Data[%s]",
            array_index, wish_lists[array_index].wishlist_type, wish_lists[array_index].wishlist_data));
    }

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndArray(json_resp)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("VWS_JSON_EndArray Failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
    {
        DIAG_LOG_FATAL(g_dp_diag_segment_id, ("VWS_JSON_EndObject Failed"));
    }
    else
    {
        DIAG_LOG_INFO(g_dp_diag_segment_id, ("ExecuteWishListNvRamActionAndGetJson: "
            "JSON for Wishlists created Successfully VWS_JSON_status[%d]", status));
        status = UPM_STATUS_OK;
    }
    DIAG_LOG_INFO(g_dp_diag_segment_id, ("ExecuteWishListNvRamActionAndGetJson: status[%d]", status));

Exit:
    if (wish_lists)
    {
        DPA_JSON_Free(wish_lists);
        wish_lists = NULL;
    }

    return status;
}

