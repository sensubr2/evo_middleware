/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Utitlity Module for DB access                       *
*  File Name           :  favorite_query.c                                    *
*  Author              :  Devendhiran Subbaiah                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Utitlity for Favorite DB access*
*                      :                                                      *
*                                                                             *
*******************************************************************************/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

#include <time.h>
#include <string.h>

/* General Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

/* API Includes */
#include "apitype.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apiprov.h"
#include "apigui.h"
#include "locator.h"
#include "service_common.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine Includes */
#include "appbase.h"
#include "favourites.h"
#include "blocked.h"
#include "profile.h"
#include "storage.h"
#include "autofav.h"
#include "transportstream.h"
#include "dvbsim.h"
#include "onsim.h"
#include "servicequery.h"

/* DB Includes */
#include "sqlite3.h"
#include "system_common.h"
#include "db_client_api.h"
#include "service_api.h"
#include "dp_common.h"
#include "dbsadapter.h"
#include "service_internal.h"
#include "db_util.h"
#include "pkn_query.h"
#include "pkn_internal.h"
#include "dbutil.h"
#include "favorite_query.h"
#include "service_onsdb.h"

/* Debug section */
#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_DBG(params)  //printf("favorite_query.c %d> ", __LINE__); printf params; printf("\n");
#define EPGE_ERROR_DBG(params)   //printf("favorite_query.c %d> <ERROR> ", __LINE__); printf params; printf("\n");

/* Macros section */
#define SQL_STMT_IS_FAVOURITE_SERVICE \
    SQL_SELECT FAVORITE_COL_LCN " FROM "TABLE_FAVORITE" WHERE "FAVORITE_COL_LCN"=%d"

#define SQL_STMT_SELECT_USER_ID \
    SQL_SELECT FAVORITE_COL_USER_ID " FROM "TABLE_FAVORITE" WHERE "FAVORITE_COL_LCN"=%d"

#define SQL_STMT_GET_FAVOURITE_SERVICE_LIST \
    SQL_SELECT FAVORITE_COL_LCN","FAVORITE_COL_USER_ID " FROM "TABLE_FAVORITE \
        " WHERE "FAVORITE_COL_USER_ID"=:A"

#define SQL_STMT_GET_BAT_FAVOURITE_LIST \
    SQL_SELECT "DISTINCT "FAVORITE_COL_SEQ_NO","TABLE_FAVORITE"."FAVORITE_COL_LCN"," \
        FAVORITE_COL_USER_ID" FROM "TABLE_FAVORITE","TABLE_SERVICE" WHERE " \
        TABLE_FAVORITE"."FAVORITE_COL_LCN"="TABLE_SERVICE"."SERVICE_COL_LCN \
        " AND ("SERVICE_COL_FLAGS"&"GET_STRING_FROM_INTEGER(SYSTEMFLAGS_BITMASK_GENERAL_SERVICE)"|"\
            GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_PERSIST_SERVICE)")>0;"

#define SQL_STMT_GET_LCN_FROM_FAVOURITE \
    SQL_SELECT FAVORITE_COL_LCN","FAVORITE_COL_USER_ID" FROM "TABLE_FAVORITE \
        " WHERE "FAVORITE_COL_SEQ_NO"=:A AND "FAVORITE_COL_LCN"!=:B;"

#define SQL_STMT_GET_SERVICE_FROM_USER_ID \
    SQL_SELECT SERVICE_COL_TRIPLET" FROM "TABLE_SERVICE" LEFT JOIN "TABLE_FAVORITE \
        "WHERE "TABLE_FAVORITE"."FAVORITE_COL_LCN"="TABLE_SERVICE"."SERVICE_COL_LCN \
        " AND "FAVORITE_COL_USER_ID"=%u"

#define SQL_STMT_GET_LCN_FROM_SERVICE \
    SQL_SELECT SERVICE_COL_LCN " FROM "TABLE_SERVICE" WHERE "SERVICE_COL_TRIPLET"=%llu"


typedef struct _FAVORITE_USER_ID_LIST_CB
{
    USHORT *user_id_list;
    USHORT index;
} FAVORITE_USER_ID_LIST_CB;

/* Static functions definition */
static int GetValueCallback(USHORT *value, int argc, char** argv, char** azColName);

static int GetFavoriteUserIdListCallback(FAVORITE_USER_ID_LIST_CB *user_id_data,
        int argc, char** argv, char** azColName);

static int GetFavoriteServiceListCallback(DVB_SERVICE_LIST *serv_list, int argc,
        char** argv, char** azColName);

static void Defragment(NVRAM_FAVORITE_CHANNEL  *favourite_list);

/* Exposed functions */
STATUS FAVORITEQUERY_IsFavourite(_in_ USHORT pseudo_ch, _in_ USHORT user_id,
        _out_ BOOLEAN *is_favourite)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE           *err_msg = NULL;
    USHORT          query_index = 0;
    FIND_ITEM_CB    find_item = {0};

    EPGE_ENTRY_DBG(("FAVORITEQUERY_IsFavourite"));
    EPGE_DBG(("FAVORITEQUERY_IsFavourite:"));

    if (NULL != is_favourite)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            query_index = sprintf((char *)sql_query,
                                  (char *)SQL_STMT_IS_FAVOURITE_SERVICE,
                                  pseudo_ch);

            /* Append the user id */
            if (user_id != ALL_USER_ID)
            {
                query_index += sprintf((char *)&sql_query[query_index],
                    (char *)"%s "FAVORITE_COL_USER_ID"=%d", sqlAND, user_id);
            }

            status = sqlite3_exec(db_handle, (char *)sql_query,
                        (void *)DBUTIL_FindItemCallback, &find_item, (char **)&err_msg);
            EPGE_DBG(("FAVORITEQUERY_IsFavourite: sqlite3_exec: status[%d] "
                    "sql[%s] found[%d] index[%d] Err[%s]", status, sql_query,
                    find_item.found, find_item.index, err_msg));
            if (find_item.found == TRUE)
            {
                *is_favourite = TRUE;
                status = OK;
            }
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }
            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_IsFavourite"));
    return status;
}

STATUS FAVORITEQUERY_SetFavouriteServiceList(_in_ USHORT user_id,
        _in_ FAV_SERVICE *fav_service_array, _in_ USHORT length)
{
    STATUS status = ERROR;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    USHORT fav_index = 0;
    USHORT max_fav = 0;
    USHORT temp = 0;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_SetFavouriteServiceList"));

    if (NULL != fav_service_array)
    {
        EPGE_DBG(("FAVORITEQUERY_SetFavouriteServiceList: user_id[%d] length[%d] max_users[%d]",
            user_id, length, ENGAPIFavouritesMaxNumOfUsers()));
        if ((user_id < ENGAPIFavouritesMaxNumOfUsers()) || (user_id == ALL_USER_ID))
        {
            max_fav = ENGAPIFavouritesMaxNumOfFavServices();

            if (user_id == ALL_USER_ID)
            {
                for (fav_index = 0; fav_index < max_fav; fav_index++)
                {
                    if (fav_index < length)
                    {
                        fav_channels[fav_index].pseudo_ch = fav_service_array[fav_index].chanNum;
                        fav_channels[fav_index].user_id = fav_service_array[fav_index].userID;
                    }
                    else
                    {
                        fav_channels[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                        fav_channels[fav_index].user_id = (UBYTE)DBS_FAV_GetDefaultUserId(fav_index);
                    }
                }
                status = OK;
            }
            else
            {
                status = STORAGE_API_GetFavoriteList(fav_channels);
                EPGE_DBG(("STORAGE_API_GetFavoriteList: status[%d]", status));

                if (status == OK)
                {
                    for (fav_index = 0, temp = 0; fav_index < max_fav; fav_index++)
                    {
                        /*if it is not a super user, overwrite array content into NVRAM which
                            contains that user_id or illegal reference*/
                        if ((temp < length)
                            && ((fav_channels[fav_index].user_id == (UBYTE)user_id)
                            || (fav_channels[fav_index].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)))
                        {
                            fav_channels[fav_index].pseudo_ch = fav_service_array[temp].chanNum;
                            fav_channels[fav_index].user_id = fav_service_array[temp].userID;
                            temp++;
                        }
                        else if (fav_channels[fav_index].user_id == (UBYTE)user_id)
                        {
                            fav_channels[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                            fav_channels[fav_index].user_id = (UBYTE)DBS_FAV_GetDefaultUserId(fav_index);
                        }
                    }
                }
            }

            if (status == OK)
            {
                status = FAVORITEQUERY_UpdateFavouriteIntoDB(fav_channels);
                EPGE_DBG(("FAVORITEQUERY_SetFavouriteServiceList: "
                    "FAVORITEQUERY_UpdateFavouriteIntoDB: status[%d]", status));
            }
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_SetFavouriteServiceList"));
    return status;
}

STATUS FAVORITEQUERY_GetFavouriteServiceList(_in_ USHORT user_id,
        _out_ FAV_SERVICE *fav_services)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    sqlite3_stmt    *pstmt = NULL;
    USHORT          service_count = 0;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_GetFavouriteServiceList"));

    if (NULL != fav_services)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            status = DP_SQLITE3_PREPARE_V2(db_handle,
                (char *)SQL_STMT_GET_FAVOURITE_SERVICE_LIST, -1, &pstmt, 0);
            EPGE_DBG(("FAVORITEQUERY_GetFavouriteServiceList: sqlite3_prepare_v2: "
                    "status[%d] sql_query[%s] stmt[%X]", status,
                    SQL_STMT_GET_FAVOURITE_SERVICE_LIST, pstmt));
            if (SQLITE_OK == status)
            {
                sqlite3_bind_int(pstmt, 1, user_id);
                status = sqlite3_step(pstmt);
                EPGE_DBG(("FAVORITEQUERY_GetFavouriteServiceList: sqlite3_step: "
                        "status[%d]", status));
                while (SQLITE_ROW == status)
                {
                    fav_services[service_count].chanNum = sqlite3_column_int(pstmt, 0);
                    fav_services[service_count].userID = sqlite3_column_int(pstmt, 1);
                    ++ service_count;

                    status = sqlite3_step(pstmt);
                }
                EPGE_DBG(("FAVORITEQUERY_GetFavouriteServiceList: "
                        "service_count[%d]", service_count));
                DP_SQLITE3_RESET(pstmt);
                DP_SQLITE3_FINALIZE(pstmt);
                if (SQLITE_DONE == status)
                {
                    status = OK;
                }
                else
                {
                    status = ERROR;
                }
                DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
            }
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_GetFavouriteServiceList"));
    return status;
}

STATUS FAVORITEQUERY_GetUserIdofFavCh(_in_ USHORT pseudo_ch, _out_ USHORT *user_id)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE           *err_msg = NULL;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_GetUserIdofFavCh"));
    if (NULL != user_id)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            sprintf((char *)sql_query,
                    (char *)SQL_STMT_SELECT_USER_ID " LIMIT 1",
                    pseudo_ch);

            status = sqlite3_exec(db_handle, (char *)sql_query,
                (void *)GetValueCallback, user_id, (char **)&err_msg);
            EPGE_DBG(("FAVORITEQUERY_GetUserIdofFavCh: sqlite3_exec: status[%d] "
                    "sql[%s] user_id[%d] Err[%s]", status, sql_query,
                    *user_id, err_msg));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_GetUserIdofFavCh"));
    return status;
}

STATUS FAVORITEQUERY_GetUserListCache(_in_ SERVICE_CHANNEL_NUM ch_num,
        _out_ USHORT *user_list, _out_ USHORT *user_list_size)
{
    STATUS                      status = ERROR;
    SYSTEM_STATUS               int_status = DP_API_STATUS_NOT_OK;
    sqlite3                     *db_handle = NULL;
    UBYTE                       sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE                       *err_msg = NULL;
    FAVORITE_USER_ID_LIST_CB    user_id_data = {0};

    EPGE_ENTRY_DBG(("FAVORITEQUERY_GetUserListCache"));

    if ((NULL != user_list) && (NULL != user_list_size))
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            sprintf((char *)sql_query,
                    (char *)SQL_STMT_SELECT_USER_ID,
                    ch_num);

            user_id_data.user_id_list = user_list;

            status = sqlite3_exec(db_handle, (char *)sql_query,
                        (void *)GetFavoriteUserIdListCallback, &user_id_data,
                        (char **)&err_msg);
            EPGE_DBG(("FAVORITEQUERY_GetUserListCache: sqlite3_exec: status[%d] "
                    "sql[%s] size[%d] Err[%s]", status, sql_query,
                    user_id_data.index, err_msg));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            *user_list_size = user_id_data.index;

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_GetUserListCache"));
    return status;
}

STATUS FAVORITEQUERY_GetServiceListCache(_in_ USHORT user_id,
        _out_ DVB_SERVICE_LIST *srv_list, _in_ USHORT max_fav)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE           *err_msg = NULL;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_GetServiceListCache"));

    if (NULL != srv_list)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            sprintf((char *)sql_query,
                    (char *)SQL_STMT_GET_SERVICE_FROM_USER_ID,
                    user_id);

            status = sqlite3_exec(db_handle, (char *)sql_query,
                        (void *)GetFavoriteServiceListCallback, srv_list,
                        (char **)&err_msg);
            EPGE_DBG(("FAVORITEQUERY_GetServiceListCache: sqlite3_exec: status[%d] "
                    "sql[%s] size[%d] Err[%s]", status, sql_query,
                    srv_list->serv_ref_list_size, err_msg));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_GetServiceListCache"));
    return status;
}

STATUS FAVORITEQUERY_AddServiceToFavourite(_in_ LOCATOR *loc, _in_ UBYTE user_id)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    sqlite3                 *db_handle = NULL;
    USHORT                  fav_index = 0;
    NVRAM_FAVORITE_CHANNEL  favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};
    UBYTE                   sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE                   *err_msg = NULL;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_AddServiceToFavourite"));

    if (NULL != loc)
    {
        status = STORAGE_API_GetFavoriteList(favourite_list);
        EPGE_DBG(("FAVORITEQUERY_AddServiceToFavourite: "
            "STORAGE_API_GetFavoriteList: status[%d]", status));
        if (OK == status)
        {
            for (; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index ++)
            {
                if ((favourite_list[fav_index].user_id == user_id) || (user_id == ALL_USER_ID))
                {
                    int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
                    if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
                    {
                        sprintf((char *)sql_query,
                                (char *)SQL_STMT_GET_LCN_FROM_SERVICE,
                                DP_GET_SERVICE_TRIPLET(
                                    loc->loc.srv_ref.original_network_id,
                                    loc->loc.srv_ref.transport_stream_id,
                                    loc->loc.srv_ref.service_id));
                        status = sqlite3_exec(db_handle, (char *)sql_query,
                                        (void *)GetValueCallback,
                                        &favourite_list[fav_index].pseudo_ch,
                                        (char **)&err_msg);
                        EPGE_DBG(("FAVORITEQUERY_AddServiceToFavourite: sqlite3_exec:"
                            " status[%d] sql[%s] ch_no[%d] Err[%s]", status, sql_query,
                            favourite_list[fav_index].pseudo_ch, err_msg));
                        if (err_msg)
                        {
                            sqlite3_free(err_msg);
                        }

                        DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                                DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
                    }
                    status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                                (void *) favourite_list, DBS_DB_FAVDB);

                    status = OK;
                    break;
                }
            }
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_AddServiceToFavourite"));
    return status;
}

STATUS FAVORITEQUERY_GetNumOfFavCh(_in_ USHORT user_id,_in_ USHORT filter_type,
        _out_ USHORT* num_fav_ch)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           sql_query[SRV_QUERY_SIZE_256] = {0};
    UBYTE           *err_msg = NULL;
    USHORT          query_length = 0;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_GetNumOfFavCh"));

    if (NULL != num_fav_ch)
    {
        if (FAVOURITES_LIST_UNIQUE == filter_type)
        {
            query_length = sprintf((char *)sql_query, SQL_SELECT" COUNT(*) FROM ("
                SQL_SELECT" DISTINCT "TABLE_FAVORITE"."FAVORITE_COL_LCN" FROM "TABLE_FAVORITE);
        }
        else
        {
            query_length = sprintf((char *)sql_query, SQL_SELECT" COUNT(*) FROM "TABLE_FAVORITE);
        }

        query_length += sprintf((char *)&sql_query[query_length],
                " LEFT JOIN "TABLE_SERVICE" WHERE "TABLE_FAVORITE"."FAVORITE_COL_LCN"="TABLE_SERVICE"."SERVICE_COL_LCN);

        if (user_id != ALL_USER_ID)
        {
            query_length += sprintf((char *)&sql_query[query_length],
                " AND "FAVORITE_COL_USER_ID"=%u", user_id);
        }

        /* Request received for Auto List */
        if (FAVOURITES_LIST == filter_type)
        {
            query_length += sprintf((char *)&sql_query[query_length],
                " AND "TABLE_FAVORITE"."FAVORITE_COL_LCN" NOT LIKE %u", ILLEGAL_CHANNEL_NUMBER);
        }

        if (FAVOURITES_LIST_UNIQUE == filter_type)
        {
            query_length += sprintf((char *)&sql_query[query_length], ")");
        }

        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            status = sqlite3_exec(db_handle, (char *)sql_query,
                (void *)DBUTIL_GetListSizeCallback, num_fav_ch, (char **)&err_msg);
            EPGE_DBG(("FAVORITEQUERY_GetNumOfFavCh: sqlite3_exec: "
                "status[%d] sql[%s] size[%d] Err[%s]", status, sql_query,
                *num_fav_ch, err_msg));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                           DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("FAVORITEQUERY_GetNumOfFavCh"));
    return status;
}


STATUS FAVORITEQUERY_GetFavouriteActualChannelNumber(_in_ USHORT service_index,
        _out_ SERVICE_CHANNEL_NUM *actual_chan_num)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           *err_msg = NULL;
    UBYTE           sql_query[SRV_QUERY_SIZE_128] = {0};
    SERVICE_CHANNEL_NUM channel_no = ILLEGAL_CHANNEL_NUMBER;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_GetFavouriteActualChannelNumber"));
    EPGE_DBG(("FAVORITEQUERY_GetFavouriteActualChannelNumber: service_index[%d]",
            service_index));

    if (NULL != actual_chan_num)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            snprintf((char *)sql_query, SRV_QUERY_SIZE_128,
                    (char *)SQL_STMT_GET_FAVORITE_LCN,
                    service_index, ILLEGAL_CHANNEL_NUMBER);

            status = sqlite3_exec(db_handle, (char *)sql_query,
                                (void *)GetValueCallback,
                                &channel_no,
                                (char **)&err_msg);
            EPGE_DBG(("FAVORITEQUERY_GetFavouriteActualChannelNumber: "
                "sqlite3_exec: status[%d] sql[%s] channel_no[%d] Err[%s]",
                status, sql_query, channel_no, err_msg));
            if((status != SQLITE_OK) || (channel_no == ILLEGAL_CHANNEL_NUMBER))
            {
                /* Two reasons if the control comes here.
                   sqlite gave an error or
                   sqlite executed with out any error, but we did not find the favorite channel number */
                status = ERROR;
            }
            else
            {
               *actual_chan_num = channel_no;
            }
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                           DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_DBG(("FAVORITEQUERY_GetFavouriteActualChannelNumber: status[%d] *actual_chan_num= %ld", status,*actual_chan_num));
    EPGE_EXIT_DBG(("FAVORITEQUERY_GetFavouriteActualChannelNumber"));
    return status;
}

STATUS FAVORITEQUERY_RefreshFavouriteOnFTAUpdate(void)
{
    STATUS status = ERROR;
    NVRAM_FAVORITE_CHANNEL favourite_list[EPGE_NV_MAX_FAV_SERVICES]= {{0}};
    BOOLEAN is_fav_list_refreshed = FALSE;
    USHORT fav_index = 0;
    USHORT client_map_index = 0XFF;
    BOOLEAN is_found = FALSE;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_RefreshFavouriteOnFTAUpdate"));

    status = STORAGE_API_GetFavoriteList(favourite_list);
    EPGE_DBG(("FAVORITEQUERY_RefreshFavouriteOnFTAUpdate: "
                "STORAGE_API_GetFavoriteList: status[%d]", status));
    if (status == OK)
    {
        for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
        {
            is_found = FALSE;
            if ((favourite_list[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER) &&
                (TRUE == ONSDB_IsPCNInClientOrderingRange(favourite_list[fav_index].pseudo_ch, &client_map_index)))
            {
                status = DBUTIL_IsLCNPresentInONSStored(
                    &favourite_list[fav_index].pseudo_ch, &is_found);
                if ((OK == status) && (is_found == FALSE))
                {
                    favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                    favourite_list[fav_index].user_id   = (UBYTE)DBS_FAV_GetDefaultUserId(fav_index);
                    is_fav_list_refreshed = TRUE;
                }
            }
        }
    }
    if (TRUE == is_fav_list_refreshed)
    {
        status = FAVORITEQUERY_UpdateFavouriteIntoDB(favourite_list);
        EPGE_DBG(("FAVORITEQUERY_RefreshFavouriteOnFTAUpdate: "
                "FAVORITEQUERY_UpdateFavouriteIntoDB: status[%d]", status));
    }
    EPGE_DBG(("FAVORITEQUERY_RefreshFavouriteOnFTAUpdate: status[%d]", status));
    EPGE_EXIT_DBG(("FAVORITEQUERY_RefreshFavouriteOnFTAUpdate"));
    return status;
}


STATUS FAVORITEQUERY_RefreshFavouriteOnBatUpdate(void)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    sqlite3                 *db_handle = NULL;
    NVRAM_FAVORITE_CHANNEL  favourite_list[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    sqlite3_stmt            *pstmt = NULL;
    USHORT                  fav_index = 0;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_RefreshFavouriteOnBatUpdate"));

    for (fav_index = 0; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
        favourite_list[fav_index].user_id = (UBYTE)DBS_FAV_GetDefaultUserId(fav_index);
    }

    int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
    {
        status = DP_SQLITE3_PREPARE_V2(db_handle,
                        (char *)SQL_STMT_GET_BAT_FAVOURITE_LIST, -1, &pstmt, 0);
        EPGE_DBG(("FAVORITEQUERY_RefreshFavouriteOnBatUpdate: sqlite3_prepare_v2: "
                "status[%d] sql_query[%s] stmt[%X]", status,
                SQL_STMT_GET_BAT_FAVOURITE_LIST, pstmt));
        if (SQLITE_OK == status)
        {
            while (SQLITE_ROW == (status = sqlite3_step(pstmt)))
            {
                fav_index = sqlite3_column_int(pstmt, 0);
                if (fav_index < EPGE_NV_MAX_FAV_SERVICES)
                {
                    favourite_list[fav_index].pseudo_ch = sqlite3_column_int(pstmt, 1);
                    favourite_list[fav_index].user_id = sqlite3_column_int(pstmt, 2);
                }
                EPGE_DBG(("FAVORITEQUERY_RefreshFavouriteOnBatUpdate: sqlite3_step: "
                    "status[%d] index[%d] pseudo_ch[%d] user_id[%d]", status,
                    fav_index, favourite_list[fav_index].pseudo_ch,
                    favourite_list[fav_index].user_id));
            }
            DP_SQLITE3_RESET(pstmt);
            DP_SQLITE3_FINALIZE(pstmt);

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                               DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
        status = FAVORITEQUERY_UpdateFavouriteIntoDB(favourite_list);
        EPGE_DBG(("FAVORITEQUERY_RefreshFavouriteOnBatUpdate: "
            "FAVORITEQUERY_UpdateFavouriteIntoDB: status[%d]", status));
    }
    EPGE_EXIT_DBG(("DBUTIL_RefreshFavouriteOnBatUpdate"));
    return status;
}

STATUS FAVORITEQUERY_RemoveUser(USHORT user_id)
{
    STATUS status = ERROR;
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;
    NVRAM_FAVORITE_CHANNEL fav_channels[EPGE_NV_MAX_FAV_SERVICES] = {{0}};
    USHORT nvram_index = 0;

    EPGE_ENTRY_DBG(("FAVORITEQUERY_RemoveUser"));

    status = STORAGE_API_GetFavoriteList(fav_channels);
    if (OK == status)
    {
        for (; nvram_index < EPGE_NV_MAX_FAV_SERVICES; nvram_index ++)
        {
            if (fav_channels[nvram_index].user_id == (UBYTE)user_id)
            {
                fav_channels[nvram_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                fav_channels[nvram_index].user_id   = (UBYTE)DBS_FAV_GetDefaultUserId(nvram_index);
            }
        }
        system_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
            (void *)fav_channels, DBS_DB_FAVDB);
        status = (system_status == DP_API_STATUS_OK) ? OK : ERROR;
    }
    EPGE_DBG(("FAVORITEQUERY_RemoveUser: status[%d]", status));
    EPGE_EXIT_DBG(("FAVORITEQUERY_RemoveUser"));
    return status;
}

STATUS FAVORITEQUERY_RefreshListBeforeFTAUpdate(_in_ UBYTE list_id,
    _out_ NVRAM_FAVORITE_CHANNEL *favourite_list,
    _out_ BOOLEAN *is_refreshed)
{
    STATUS status = ERROR;
    USHORT fav_index = 0;
    USHORT service_index = 0;
    USHORT max_fav_services = EPGE_NV_MAX_FAV_SERVICES;
    BOOLEAN is_found = FALSE;
    BOOLEAN is_fav_list_refreshed = FALSE;
    USHORT client_pcn_map_index = 0xFF;
    BOOLEAN is_service_removed = FALSE;

    if((favourite_list != NULL) && (is_refreshed != NULL))
    {
        status = STORAGE_API_GetFavoriteList(favourite_list);
        EPGE_DBG(("FAVORITEQUERY_RefreshListBeforeFTAUpdate: "
            "STORAGE_API_GetFavoriteList: status[%d]", status));

        if (status == OK)
        {
            /* 1. Going throuth complete FAV list */
            for (fav_index = 0; fav_index < max_fav_services; fav_index++)
            {
                /* 2. Searching services belongs to given user's filetered FTA service list('list_id') */
                if ((favourite_list[fav_index].pseudo_ch != ILLEGAL_CHANNEL_NUMBER) &&
                    (TRUE == SERVICEQUERY_IsPCNBelongsToUserFilteredFTAList(
                                    favourite_list[fav_index].pseudo_ch, list_id, &client_pcn_map_index)))
                {
                    /* 3. Finding the service in user's manipulated Filtered FTA list */
                    is_found = DBUTIL_FindService(FIND_TYPE_CHANNEL_NUMBER, NULL,
                        &favourite_list[fav_index].pseudo_ch, list_id, &service_index);
                    EPGE_DBG(("FAVORITEQUERY_RefreshListBeforeFTAUpdate: "
                        "DBUTIL_FindService: status[%d] fav_index[%d] is_found[%d] "
                        "service_index[%d] fav pseudo_ch[%d]", status, fav_index,
                        is_found, service_index, favourite_list[fav_index].pseudo_ch));

                    if ((OK == status) && (FALSE == is_found))
                    {
                        /* 4.1 Resetting Favorite slot with invalid channel number as that service gets removed */
                        favourite_list[fav_index].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                        favourite_list[fav_index].user_id = (UBYTE)DBS_FAV_GetDefaultUserId(fav_index);
                        is_fav_list_refreshed = TRUE;
                        is_service_removed = TRUE;
                    }
                }
            }

            /* 5. Commiting Favorite service list in NVRAM if any changes marked */
            if (is_service_removed)
            {
                /* Defragment the list to move the empty slot down */
                Defragment(favourite_list);
            }
        }

        *is_refreshed = is_fav_list_refreshed;
    }
    EPGE_DBG(("FAVORITEQUERY_RefreshListBeforeFTAUpdate: status[%d] "
            "is_refreshed[%d]", status, is_fav_list_refreshed));
    return status;
}

STATUS FAVORITEQUERY_UpdateFavouriteIntoDB(_in_ NVRAM_FAVORITE_CHANNEL *fav_list)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;
#ifdef _DEBUG
    USHORT fav_index = 0;
#endif /* _DEBUG */

#ifdef _DEBUG
    for (; fav_index < EPGE_NV_MAX_FAV_SERVICES; fav_index++)
    {
        EPGE_DBG(("index[%d] user_id[%d] pseudo_ch[%d]", fav_index,
            fav_list[fav_index].user_id, fav_list[fav_index].pseudo_ch));
    }
#endif

    sys_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
            (void *) fav_list, DBS_DB_FAVDB);
    status = (DP_API_STATUS_OK == sys_status) ? OK : ERROR;

    EPGE_DBG(("FAVORITEQUERY_UpdateFavouriteIntoDB: status[%d]", status));
    return status;
}



STATUS FAVORITEQUERY_RebuildONSFavListForNVRAM(_in_ NVRAM_FAVORITE_CHANNEL *nvram_fav_list,
        _in_ NVRAM_FAVORITE_CHANNEL *mod_fav_list,
        _in_ USHORT old_pcn, _in_ USHORT new_pcn,
        _out_ BOOLEAN *is_rebuilt)
{
    STATUS status = ERROR;
    USHORT count = 0;

    EPGE_DBG(("FAVORITEQUERY_RebuildONSFavListForNVRAM: ",
        "favourite_list: %p, is_rebuilt: %p, old_pcn=%d, new_pcn = %d", nvram_fav_list, is_rebuilt, old_pcn, new_pcn));

    if((nvram_fav_list!=NULL) && (mod_fav_list!=NULL) && (is_rebuilt!=NULL))
    {
        *is_rebuilt = FALSE;
        for (count=0; count < EPGE_NV_MAX_FAV_SERVICES; count++)
        {
            if(old_pcn == nvram_fav_list[count].pseudo_ch)
            {
                EPGE_DBG(("FAVORITEQUERY_RebuildONSFavListForNVRAM: ",
                    "replacing fav list PCN[%d] %d with %d", count, old_pcn, new_pcn));
                mod_fav_list[count].pseudo_ch = new_pcn;
                *is_rebuilt = TRUE;
            }
        }
    }

    EPGE_DBG(("FAVORITEQUERY_RebuildONSFavListForNVRAM: ",
        "return status: %u", status));

    return status;
}


static int GetValueCallback(USHORT *value, int argc, char** argv,
        char** azColName)
{
    *value = (USHORT)DB_UTIL_Atoi((UBYTE *)argv[0]);
    return 0;
}

static int GetFavoriteUserIdListCallback(FAVORITE_USER_ID_LIST_CB *user_id_data,
        int argc, char** argv, char** azColName)
{
    user_id_data->user_id_list[user_id_data->index] = (USHORT)DB_UTIL_Atoi((UBYTE *)argv[0]);
    ++ user_id_data->index;
    return 0;
}

static int GetFavoriteServiceListCallback(DVB_SERVICE_LIST *serv_list, int argc,
        char** argv, char** azColName)
{
    sqlite3_int64 service_triplet = 0;
    SERVICE_REF *serv_ref = NULL;

    service_triplet = DB_UTIL_Atoll((UBYTE *)argv[0]);
    serv_ref = &(serv_list->serv_ref_list[serv_list->serv_ref_list_size].serv_ref);

    DP_GET_SERVICE_REF(service_triplet, serv_ref);
    ++ serv_list->serv_ref_list_size;
    return 0;
}

static void Defragment(NVRAM_FAVORITE_CHANNEL  *favourite_list)
{
    USHORT service_count = 0;
    USHORT temp_slot = 0;
    BOOLEAN free_slot_found = FALSE;

    for (service_count = 0; service_count < EPGE_NV_MAX_FAV_SERVICES; service_count++)
    {
        if  (favourite_list[service_count].pseudo_ch == ILLEGAL_CHANNEL_NUMBER)
        {
            free_slot_found = TRUE;
        }
        else
        {
            if (free_slot_found)
            {
                /* Shift the servcie to free slot and make current slot as a empty slot */
                favourite_list[temp_slot] = favourite_list[service_count];
                favourite_list[service_count].pseudo_ch = ILLEGAL_CHANNEL_NUMBER;
                favourite_list[service_count].user_id = (UBYTE)DBS_FAV_GetDefaultUserId(service_count);
            }
            temp_slot ++;
        }
    }
}

