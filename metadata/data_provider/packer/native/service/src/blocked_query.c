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
*  File Name           :  blocked_query.c                                     *
*  Author              :  Devendhiran Subbaiah                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Utitlity for Blocked DB access *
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
#include "blocked_query.h"
#include "service_onsdb.h"

#include "nwm.h"

/* Debug section */
#define EPGE_ENTRY_DBG(params)
#define EPGE_EXIT_DBG(params)
#define EPGE_DBG(params)  //printf("blocked_query.c %d> ", __LINE__); printf params; printf("\n");
#define EPGE_ERROR_DBG(params)   //printf("blocked_query.c %d> <ERROR> ", __LINE__); printf params; printf("\n");

/* Macros section */
#define SQL_STMT_GET_BAT_BLOCK_LIST \
    SQL_SELECT " DISTINCT "TABLE_BLOCKED"."BLOCKED_COL_LCN" FROM "TABLE_BLOCKED","TABLE_SERVICE\
        " WHERE "TABLE_BLOCKED"."BLOCKED_COL_LCN"="TABLE_SERVICE"."SERVICE_COL_LCN \
        " AND ("SERVICE_COL_FLAGS"&"GET_STRING_FROM_INTEGER(SYSTEMFLAGS_BITMASK_GENERAL_SERVICE)"|"\
        GET_STRING_FROM_INTEGER(BIT_IN_3RD_PARTY_PERSIST_SERVICE)")>0;"

typedef struct _BLOCKED_LIST_CB
{
    LONG *channel_list;
    USHORT size;
    USHORT index;
} BLOCKED_LIST_CB;

/* Static functions definition */
static int GetBlockedListCallback(BLOCKED_LIST_CB *blocked_data, int argc,
        char** argv, char** azColName);

static STATUS VerifyIfBlockedFromBlockedDb(_in_ USHORT pseudo_ch, _out_ BOOLEAN *is_blocked);

/* Exposed functions */
STATUS BLOCKEDQUERY_GetBlockedServiceList(_out_ LONG *channel_list,
        _in_ USHORT filter, _in_ USHORT size)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           *err_msg = 0;
    UBYTE           sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE           query_length = 0;
    BLOCKED_LIST_CB blocked_data = {0};

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_GetBlockedServiceList"));

    if (NULL != channel_list)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            query_length = sprintf((char *)sql_query, SQL_SELECT \
                    TABLE_BLOCKED"."BLOCKED_COL_LCN" FROM "TABLE_BLOCKED
                    "LEFT JOIN "TABLE_SERVICE" WHERE "TABLE_BLOCKED"."BLOCKED_COL_LCN);

            /* Request received for Auto List */
            if (LIST_TYPE_BLOCKED == filter)
            {
                sprintf((char *)&sql_query[query_length],
                    " AND "TABLE_BLOCKED"."BLOCKED_COL_LCN" NOT LIKE %u",
                    ILLEGAL_CHANNEL_NUMBER);
            }

            blocked_data.channel_list = channel_list;
            blocked_data.size = size;

            status = sqlite3_exec(db_handle, (char *)sql_query,
                (void *)GetBlockedListCallback, &blocked_data, (char **)&err_msg);
            EPGE_DBG(("BLOCKEDQUERY_GetBlockedServiceList: sqlite3_exec: status[%d] "
                    "sql[%s] Err[%s]", status, sql_query, err_msg));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                    DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("BLOCKEDQUERY_GetBlockedServiceList"));
    return status;
}

STATUS BLOCKEDQUERY_SetBlockedServiceList(_in_ LONG *channel_list, _in_ USHORT size)
{
    STATUS status = ERROR;
    NVRAM_BLOCKED_CHANNEL blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT nvram_index = 0;

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_SetBlockedServiceList"));

    for (nvram_index = 0; nvram_index < EPGE_NV_MAX_BLOCKED_SERVICES; nvram_index ++)
    {
        if (nvram_index < size)
        {
            blocked_channels[nvram_index].pseudo_channel = channel_list[nvram_index];
        }
        else
        {
            blocked_channels[nvram_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
        }
    }

    status = BLOCKED_CommitIntoDB(blocked_channels);
    EPGE_DBG(("BLOCKEDQUERY_SetBlockedServiceList: BLOCKED_CommitIntoDB: status[%d]", status));
    EPGE_EXIT_DBG(("BLOCKEDQUERY_SetBlockedServiceList"));
    return status;
}

STATUS BLOCKEDQUERY_GetBlockedListSize(_out_ USHORT *size)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    UBYTE           sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE           *err_msg = NULL;

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_GetBlockedListSize"));

    int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
    {
        sprintf((char *)sql_query, SQL_SELECT "COUNT(*) FROM "TABLE_BLOCKED \
            " LEFT JOIN "TABLE_SERVICE" WHERE "TABLE_BLOCKED"."BLOCKED_COL_LCN"=" \
            TABLE_SERVICE"."SERVICE_COL_LCN " AND "TABLE_BLOCKED"."BLOCKED_COL_LCN" NOT LIKE %u",
            ILLEGAL_CHANNEL_NUMBER);
        status = sqlite3_exec(db_handle, (char *)sql_query,
            (void *)DBUTIL_GetListSizeCallback, size, (char **)&err_msg);
        EPGE_DBG(("BLOCKEDQUERY_GetBlockedListSize: sqlite3_exec: status[%d] "
                "sql[%s] Err[%s]", status, sql_query, err_msg));
        if (err_msg)
        {
            sqlite3_free(err_msg);
        }

        DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                    DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
    }
    EPGE_EXIT_DBG(("BLOCKEDQUERY_GetBlockedListSize"));
    return status;
}

STATUS BLOCKEDQUERY_RemoveAllBlockedChannels(void)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    NVRAM_BLOCKED_CHANNEL   blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT                  blocked_index = 0;

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_RemoveAllBlockedChannels"));

    for (blocked_index = 0; blocked_index < EPGE_NV_MAX_BLOCKED_SERVICES; blocked_index++)
    {
        blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
    }
    int_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
            (void *)blocked_channel, DBS_DB_BLKDB);
    status = (DP_API_STATUS_OK == int_status) ? OK : ERROR;
    EPGE_DBG(("BLOCKEDQUERY_RemoveAllBlockedChannels: DBS_API_CommitList: "
            "system_status[%d] status[%d]", int_status, status));

    EPGE_EXIT_DBG(("BLOCKEDQUERY_RemoveAllBlockedChannels"));
    return status;
}

STATUS BLOCKEDQUERY_RemoveBlockedChannelAtIndex(_in_ USHORT blocked_index)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    NVRAM_BLOCKED_CHANNEL   blocked_channel[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_RemoveBlockedChannelAtIndex"));

    if (EPGE_NV_MAX_BLOCKED_SERVICES > blocked_index)
    {
        status = STORAGE_API_GetBlockedChannelList(blocked_channel);
        if (OK == status)
        {
            blocked_channel[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;

            int_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                                (void *)blocked_channel, DBS_DB_BLKDB);
            status = (DP_API_STATUS_OK == int_status) ? OK : ERROR;
            EPGE_DBG(("BLOCKEDQUERY_RemoveBlockedChannelAtIndex: "
                    "DBS_API_CommitList: system_status[%d] status[%d]",
                    int_status, status));
        }
    }
    EPGE_EXIT_DBG(("BLOCKEDQUERY_RemoveBlockedChannelAtIndex"));
    return status;
}

STATUS BLOCKEDQUERY_IsBlocked(_in_ USHORT pseudo_ch, _out_ BOOLEAN *is_blocked)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_MAX_VALUE;
    sqlite3_stmt        *sql_stmt = NULL;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};
    UBYTE                       *text_field = NULL;
    USHORT                       blocked_lcn = 0;
    VWS_NWM_CONN_STATUS          conn_status;
    BOOLEAN                      is_connected_blocked_channel_impl_enabled = CLIENT_IsConnectedBlockedChannelImplEnabled();

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_IsBlocked"));
    EPGE_DBG(("BLOCKEDQUERY_IsBlocked Entry : pseudo_ch[%d] \n", pseudo_ch));

    if (NULL != is_blocked)
    {
        service_info_filter.fetch_type_mask = (SERVICE_FETCH_MASK_LCN |
                                                    SERVICE_FETCH_MASK_FLAGS_WHICH_SET);
        service_info_filter.lcn = pseudo_ch;
        service_info_filter.flags_which_set = BIT_SERVICE_PRIMARY;

        conn_status = VWS_NWM_GetConnectionState();
        statement_type = (is_connected_blocked_channel_impl_enabled && conn_status == VWS_NWM_CONN_STATUS_CONNECTED) ?
            PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR_CONNECTED :
            PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            /* PKN_CheckAndGetStatement would fail incase of No RF as Service Db
             would be empty. Therefore verify if blocked directly from Blocked Db */
            status = VerifyIfBlockedFromBlockedDb(pseudo_ch, is_blocked);
            EPGE_DBG(("Returned from VerifyIfBlockedFromBlockedDb: pseudo_ch[%d] is_blocked[%s]",
                pseudo_ch, *is_blocked?"TRUE":"FALSE"));
        }
        else
        {
            status = OK;
            text_field = (UBYTE *)sqlite3_column_text(sql_stmt,
                                            SERVICE_SELECT_COL_BLOCKED);
            if (NULL != text_field)
            {
                blocked_lcn = DB_UTIL_Atoi(text_field);
                if (pseudo_ch == blocked_lcn)
                {
                    *is_blocked = TRUE;
                }
                EPGE_DBG(("BLOCKEDQUERY_IsBlocked: pseudo_ch[%d] blocked_lcn[%d]"
                    " is_blocked[%d]", pseudo_ch, blocked_lcn, *is_blocked));
            }

            if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                                statement_type,
                                                                sql_stmt)))
            {
                EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                    statement_type, system_status));

                status = ERROR;
            }
        }
    }
    EPGE_EXIT_DBG(("BLOCKEDQUERY_IsBlocked"));
    return status;
}

STATUS BLOCKEDQUERY_RefreshBlockedOnBatUpdate(void)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           int_status = DP_API_STATUS_NOT_OK;
    sqlite3                 *db_handle = NULL;
    sqlite3_stmt            *pstmt = NULL;
    NVRAM_BLOCKED_CHANNEL   blocked_channels[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT                  nvram_index = 0;

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_RefreshBlockedOnBatUpdate"));

    int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                            DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
    {
        status = DP_SQLITE3_PREPARE_V2(db_handle,
            (char *)SQL_STMT_GET_BAT_BLOCK_LIST, -1, &pstmt, 0);
        EPGE_DBG(("RefreshBlocked: sqlite3_prepare_v2: status[%d] sql_query[%s] "
            "stmt[%X]", status, SQL_STMT_GET_BAT_BLOCK_LIST, pstmt));
        if (SQLITE_OK == status)
        {
            while (SQLITE_ROW == (status = sqlite3_step(pstmt)))
            {
                blocked_channels[nvram_index].pseudo_channel = sqlite3_column_int(pstmt, 0);
                EPGE_DBG(("RefreshBlocked: sqlite3_step: status[%d] index[%d] "
                    "pseudo_ch[%d]", status, nvram_index,
                    blocked_channels[nvram_index].pseudo_channel));
                nvram_index ++;
            }
            DP_SQLITE3_RESET(pstmt);
            DP_SQLITE3_FINALIZE(pstmt);

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                    DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);

            /* Filling illegal for rest of the entries */
            for (; nvram_index < EPGE_NV_MAX_BLOCKED_SERVICES; nvram_index ++)
            {
                blocked_channels[nvram_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
            }
            status = BLOCKED_CommitIntoDB(blocked_channels);
            EPGE_DBG(("RefreshBlocked: BLOCKED_CommitIntoDB: status[%d]", status));
        }
    }
    EPGE_EXIT_DBG(("BLOCKEDQUERY_RefreshBlockedOnBatUpdate"));
    return status;
}

STATUS BLOCKEDQUERY_RefreshBlockedOnFtaUpdate(void)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           system_status = DP_API_STATUS_NOT_OK;
    NVRAM_BLOCKED_CHANNEL   blocked_ch_list[EPGE_NV_MAX_BLOCKED_SERVICES] = {{0}};
    USHORT                  blocked_index = 0;
    USHORT                  max_blocked = EPGE_NV_MAX_BLOCKED_SERVICES;
    BOOLEAN                 is_refreshed = FALSE;
    BOOLEAN                 is_found = FALSE;
    USHORT                  client_map_index = 0XFF;

    EPGE_ENTRY_DBG(("BLOCKEDQUERY_RefreshBlockedOnFtaUpdate"));

    status = STORAGE_API_GetBlockedChannelList(blocked_ch_list);
    EPGE_DBG(("BLOCKEDQUERY_RefreshBlockListOnFtaUpdate: "
                "STORAGE_API_GetBlockedChannelList: status[%d]", status));
    if (status == OK)
    {
        for (blocked_index = 0; blocked_index < max_blocked; blocked_index++)
        {
            is_found = FALSE;
            if ((blocked_ch_list[blocked_index].pseudo_channel != ILLEGAL_CHANNEL_NUMBER) &&
                (TRUE == ONSDB_IsPCNInClientOrderingRange(blocked_ch_list[blocked_index].pseudo_channel,
                            &client_map_index)))
            {
                status = DBUTIL_IsLCNPresentInONSStored(
                    &blocked_ch_list[blocked_index].pseudo_channel, &is_found);
                if ((OK == status) && (is_found == FALSE))
                {
                    blocked_ch_list[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
                    is_refreshed = TRUE;
                }
            }
        }
    }
    if (TRUE == is_refreshed)
    {
        system_status = DBS_API_CommitList(DBSAdapter_GetClientHandle(),
                    (void *) blocked_ch_list, DBS_DB_BLKDB);
        status = (DP_API_STATUS_OK == system_status) ? OK : ERROR;
        EPGE_DBG(("BLOCKEDQUERY_RefreshBlockedOnFtaUpdate: "
            "DBS_API_CommitList: system_status[%d] status[%d]",
            system_status, status));
    }
    EPGE_DBG(("BLOCKEDQUERY_RefreshBlockedOnFtaUpdate: status[%d]", status));
    EPGE_EXIT_DBG(("BLOCKEDQUERY_RefreshBlockedOnFtaUpdate"));
    return status;
}


STATUS BLOCKEDQUERY_RefreshListBeforeFTAUpdate(_in_ UBYTE list_id,
    _out_ NVRAM_BLOCKED_CHANNEL *blocked_list, _out_ BOOLEAN *is_refreshed)
{
    STATUS                  status = ERROR;
    USHORT                  blocked_index = 0;
    USHORT                  service_index = 0;
    USHORT                  max_blocked_services = EPGE_NV_MAX_BLOCKED_SERVICES;
    USHORT                  missing_pcn_counts = 0;
    USHORT                  client_pcn_map_index = 0xFF;
    BOOLEAN                 is_block_list_refreshed = FALSE;
    BOOLEAN                 is_found = FALSE;

    if((blocked_list != NULL) && (is_refreshed != NULL))
    {
        status = STORAGE_API_GetBlockedChannelList(blocked_list);
        EPGE_DBG(("BLOCKEDQUERY_RefreshListBeforeFTAUpdate: STORAGE_API_GetBlockedChannelList: "
            "status[%d]", status));
        if (status == OK)
        {
            /* 1. Going throuth complete BLOCKED list */
            for (blocked_index = 0; blocked_index < max_blocked_services; blocked_index++)
            {
                /* 2. Searching services belongs to given user's filetered FTA service list('list_id') */
                if ((blocked_list[blocked_index].pseudo_channel != ILLEGAL_CHANNEL_NUMBER) &&
                    (TRUE == SERVICEQUERY_IsPCNBelongsToUserFilteredFTAList(
                                    blocked_list[blocked_index].pseudo_channel, list_id, &client_pcn_map_index)))
                {
                    /* 3. Finding the service in user's manipulated Filtered FTA list */
                    is_found = DBUTIL_FindService(FIND_TYPE_CHANNEL_NUMBER, NULL,
                        &blocked_list[blocked_index].pseudo_channel, list_id, &service_index);
                    EPGE_DBG(("BLOCKEDQUERY_RefreshListBeforeFTAUpdate: BLOCKEDQUERY_FindService: "
                        "status[%d] blocked_index[%d] is_found[%d] service_index[%d] "
                        "blocked pseudo_ch[%d]", status, blocked_index, is_found,
                        service_index, blocked_list[blocked_index].pseudo_channel));

                    if ((OK == status) && (FALSE == is_found))
                    {
                        /* 4.1 Resetting BLOCKED slot with invalid channel number as that service gets removed */
                        blocked_list[blocked_index].pseudo_channel = ILLEGAL_CHANNEL_NUMBER;
                        is_block_list_refreshed = TRUE;
                    }
                }
            }
        }
        *is_refreshed = is_block_list_refreshed;
    }
    EPGE_DBG(("BLOCKEDQUERY_RefreshListBeforeFTAUpdate: status[%d] "
            "is_refreshed[%d]", status, is_block_list_refreshed));
    return status;
}


STATUS BLOCKEDQUERY_RebuildONSBlockedListForNVRAM(_in_ NVRAM_BLOCKED_CHANNEL *nvram_blocked_list,
    _in_ NVRAM_BLOCKED_CHANNEL *mod_blocked_list,
    _in_ USHORT old_pcn,
    _in_ USHORT new_pcn,
    _out_ BOOLEAN *is_rebuilt)
{
    STATUS status = ERROR;
    USHORT count = 0;

    EPGE_DBG(("BLOCKEDQUERY_RebuildONSBlockedListForNVRAM: nvram_blocked_list: %p, is_rebuilt: %p, old_pcn=%d, new_pcn = %d",
        nvram_blocked_list, is_rebuilt, old_pcn, new_pcn));

    if((nvram_blocked_list != NULL) && (mod_blocked_list != NULL) && (is_rebuilt !=NULL))
    {
        *is_rebuilt = FALSE;
        for (count=0; count < EPGE_NV_MAX_BLOCKED_SERVICES; count++)
        {
            if(old_pcn == nvram_blocked_list[count].pseudo_channel)
            {
                EPGE_DBG(("BLOCKEDQUERY_RebuildONSBlockedListForNVRAM:replacing blocked PCN[%d] %d with %d",count,
                    old_pcn, new_pcn));
                mod_blocked_list[count].pseudo_channel = new_pcn;
                *is_rebuilt = TRUE;
            }
        }
    }
    EPGE_DBG(("BLOCKEDQUERY_RebuildONSBlockedListForNVRAM: ",
        "return status: %u", status));

    return status;
}

static STATUS VerifyIfBlockedFromBlockedDb(_in_ USHORT pseudo_ch, _out_ BOOLEAN *is_blocked)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       int_status = DP_API_STATUS_NOT_OK;
    sqlite3             *db_handle = NULL;
    UBYTE               *err_msg = 0;
    UBYTE               sql_query[SRV_QUERY_SIZE_128] = {0};
    UBYTE               query_length = 0;
    ULONG               blocked_lcn = 0;
    BLOCKED_LIST_CB     blocked_data = {0};
    VWS_NWM_CONN_STATUS conn_status;
    BOOLEAN             is_connected_blocked_channel_impl_enabled = CLIENT_IsConnectedBlockedChannelImplEnabled();

    EPGE_ENTRY_DBG(("VerifyIfBlockedFromBlockedDb"));

    EPGE_DBG(("VerifyIfBlockedFromBlockedDb: pseudo_ch[%d] is_blocked[%s]",
        pseudo_ch, *is_blocked?"TRUE":"FALSE"));
    conn_status = VWS_NWM_GetConnectionState();

    int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
    if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
    {
        if (is_connected_blocked_channel_impl_enabled && conn_status == VWS_NWM_CONN_STATUS_CONNECTED)
        {
            query_length = sprintf((char *)sql_query, SQL_SELECT \
                    TABLE_CONNECTED_BLOCKED"."BLOCKED_COL_LCN" FROM "TABLE_CONNECTED_BLOCKED \
                    " WHERE "TABLE_CONNECTED_BLOCKED"."BLOCKED_COL_LCN" = %u ", pseudo_ch);
        }
        else
        {
            query_length = sprintf((char *)sql_query, SQL_SELECT \
                    TABLE_BLOCKED"."BLOCKED_COL_LCN" FROM "TABLE_BLOCKED \
                    " WHERE "TABLE_BLOCKED"."BLOCKED_COL_LCN" = %u ", pseudo_ch);
        }

        blocked_data.channel_list = &blocked_lcn;
        blocked_data.size = 1;
        blocked_data.index = 0;

        status = sqlite3_exec(db_handle, (char *)sql_query,
            (void *)GetBlockedListCallback, &blocked_data, (char **)&err_msg);
        EPGE_DBG(("VerifyIfBlockedFromBlockedDb: sqlite3_exec: status[%d] "
                "sql[%s] Err[%s] channel_list[%u] ", status, sql_query, err_msg, blocked_data.channel_list[0]));
        if (err_msg)
        {
            sqlite3_free(err_msg);
            status = ERROR;
        }
        else
        {
            status = OK;
            if(blocked_data.channel_list[0] == pseudo_ch){
                *is_blocked = TRUE;
            }
        }
        EPGE_DBG(("VerifyIfBlockedFromBlockedDb: pseudo_ch[%d] channel_list[%u] is_blocked[%s]",
            pseudo_ch, blocked_data.channel_list[0], *is_blocked?"TRUE":"FALSE"));

        DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
    }

    EPGE_EXIT_DBG(("VerifyIfBlockedFromBlockedDb"));
    return status;
}

static int GetBlockedListCallback(BLOCKED_LIST_CB *blocked_data, int argc,
        char** argv, char** azColName)
{
    if (blocked_data->index < blocked_data->size)
    {
        blocked_data->channel_list[blocked_data->index] = (USHORT)DB_UTIL_Atoi((UBYTE *)argv[0]);
        ++ blocked_data->index;
    }
    return 0;
}

