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
*  File Name           :  DbUtil.c                                            *
*  Author              :  Devendhiran Subbaiah                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to provide Utitlity for DB access         *
*                      :                                                      *
*                                                                             *
*******************************************************************************/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>

#include <time.h>
#include <string.h>
#include <nds/xstd.h>

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "ucos.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "dp_common.h"

#include "apixdbg.h"
#include "api_cmm.h"

#include "locator.h"
#include "service_common.h"
#include "content_util.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

#include "lpsapi_common.h"

/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#if ((defined FEATURE_CABLE_VOD) ||(defined FEATURE_IP_VOD))
#include "appmgr.h"
#include "appvod.h"
#endif

#ifdef FEATURE_AUTO_STANDBY
#include "autostandby.h"
#endif /*FEATURE_AUTO_STANDBY*/

#include "blocked.h"
#include "biss.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "timebasedblock.h"
#include "pmm.h"

#include "clientdef.h"
#include "switchback.h"
#include "context.h"

#ifdef ENGINE_AIT_SUPPORT_ENABLED
#include "api_ait.h"
#include "aithandler.h"
#endif

#include "system_common.h"
#include "dp_api.h"
#include "dp_common.h"
#include "db_client_api.h"
#include "service_internal.h"
#include "service_db.h"
#include "dp_internal.h"
#include "dp_db_service.h"
#include "pkn_query.h"
#include "pkn_internal.h"
#include "sqlite3.h"

#include "service_db_cfg.h"

#include "cmdc_api.h"
#include "cmdc_api_pb.h"

#include "coretask.h"

#include "rtc.h"
#include "coredbg.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "enqutils.h"
#include "oob.h"

#ifdef IP_REF_SI_CLIENT
#include <systemutil_thread.h>
#include <systemstring.h>
#include "ref_client_api.h"
#include "ral.h"
#else
#include "cal_sienq.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#endif

#include "dbsadapter.h"
#include "service_internal.h"
#include "service_onsdb.h"
#include "service_db.h"
#include "db_util.h"

/*JSON parser includes*/
#include "json_parser_util_api.h"
#include "json_parser_util_int.h"

#include "service_util.h"
#include "service_query.h"
#include "dbutil.h"

/* For Logger */
#include "applog.h"

/**********************Macro section******************************/

#define EPGE_DBG(params)  //printf("dbutil.c %d> ", __LINE__); printf params; printf("\n");
//#define EPGE_ERROR_DBG(params)  printf("dbutil.c %d> <ERR> ", __LINE__); printf params; printf("\n");

/* SQL statement MACROS to update IsMarked filed in ServiceList<%x> Table */
#define SQL_STMT_GET_ISMARKED_STATE(id, pos) \
    SQL_SELECT "IsMarked FROM "TABLE_SERVICE_LIST"%u WHERE RecPos=%u;", id, pos

#define SQL_STMT_MARK_N_ITEM(id, size)   \
    SQL_UPDATE TABLE_SERVICE_LIST"%u "SQL_SET" IsMarked=1 WHERE RecPos<=%u;", id, size

#define SQL_STMT_UPDATE_ISMARKED(id, mark, pos)  \
    SQL_UPDATE TABLE_SERVICE_LIST"%u "SQL_SET" IsMarked=%u WHERE RecPos=%u;", id, mark, pos

#define SQL_STMT_UPDATE_ISMARKED_ALL(id, mark)   \
    SQL_UPDATE TABLE_SERVICE_LIST"%u "SQL_SET" IsMarked=%u;", id, mark

#define SQL_STMT_COPY_LIST(dest, src)   \
    SQL_INSERT_INTO TABLE_SERVICE_LIST"%u (ServiceTriplet, LCN) "SQL_SELECT \
        SERVICE_COL_TRIPLET","SERVICE_COL_LCN" FROM "TABLE_SERVICE_LIST"%u;", dest, src

#define SQL_STMT_COPY_LIST_MARKED(dest, src)   \
    SQL_INSERT_INTO TABLE_SERVICE_LIST"%u (ServiceTriplet, LCN) "SQL_SELECT \
        SERVICE_COL_TRIPLET","SERVICE_COL_LCN" FROM "TABLE_SERVICE_LIST"%u WHERE IsMarked=1;", dest, src

/* SQL statement MACROS to query SERVICE information */
#define GET_SERVICE_TRIPLET_BY_TYPE \
    SQL_SELECT SERVICE_COL_TRIPLET" FROM "TABLE_SERVICE" WHERE " \
        SERVICE_COL_TYPE"=%u LIMIT 1"

/**********************Enumeration section************************/

/**********************Static members section******************/

/*********************Static function declaration**************/
static void GetServiceInfo(_in_ sqlite3_stmt *sql_stmt,
                           _out_ EPG_SERVICE_INFO *serv_info);

static void GetServiceExtendedInfo(_in_ sqlite3_stmt *sql_stmt,
        _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info);

static int GetServiceTripletCallback(sqlite_int64 *triplet,
        int argc, char** argv, char** azColName);

static void GetGenreInfoFromString(_in_ BYTE *genre_str, _in_ USHORT max_size,
        _out_ ULONG *genres, _out_ UBYTE *genres_found);

static void GetFavouriteInfoFromString(_in_ BYTE *fav_str, _out_ USHORT *fav);

static STATUS UpdateSLMForAddItem(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record);

static STATUS UpdateSLMForSetItem(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record);

static STATUS UpdateSLMForRemoveItem(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record);

static STATUS UpdateSLMForRemoveAllItem(_in_ UBYTE list_id);

static STATUS UpdateSLMForRollback(_in_ UBYTE list_id, _in_ USHORT list_size,
        _in_ USHORT valid_size);

static STATUS DeFragmentFavoriteList(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record);

static STATUS SwapFavoriteServices(_in_ UBYTE list_id,
        _in_ USHORT index1, _in_ USHORT index2);

static STATUS MoveService(_in_ UBYTE list_id,
        _in_ USHORT from_index, _in_ USHORT to_index);

static STATUS DeleteServiceListEntries(_in_ UBYTE list_id);

static STATUS getServiceDeliveryInfo(SERVICE_REF        *service_ref,
                                     SERVICE_DELIVERY   *service_delivery);

/* Change data type of "srv_del_json" from BYTE to char to avoid compiler warnings */
static STATUS parseServiceDeliveryInfoFromJson(char               *srv_del_json,
                                               SERVICE_DELIVERY   *service_delivery);


/**************************************Function Prototype****************************************/

#ifdef ENABLE_LP64_SUPPORT
STATUS DBUTIL_GetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content, _out_ UBYTE *component_type);
#endif


STATUS DBUTIL_GetServiceInfoAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    SL_GET_DATA         get_data = {0};
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceInfoAtIndex"));
    EPGE_DBG(("DBUTIL_GetServiceInfoAtIndex: list_id[%d] service_index[%d]",
            list_id, service_index));

    /* Get the service triplet from Service index */
    get_data.list_id = list_id;
    get_data.rec_pos = REC_POS_FROM_SERV_INDEX(service_index);
    status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_ITEM, &get_data);
    if (OK == status)
    {
        service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
        /* Get the service info from Service triplet */
        DP_GET_SERVICE_REF(get_data.service_triplet, (&service_info_filter.serv_ref));

        /* fill the pseudo_ch, actual_channel_num information from servicelist table */
        serv_info->pseudo_ch = get_data.channel_number;
        serv_info->actual_channel_num= get_data.channel_number;

        EPGE_DBG(("DBUTIL_GetServiceInfoAtIndex: Triplet[%llu %d %d %d]",
                get_data.service_triplet, service_info_filter.serv_ref.service_id,
                service_info_filter.serv_ref.transport_stream_id,
                service_info_filter.serv_ref.original_network_id));

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                            statement_type,
                                                            (void *)&service_info_filter,
                                                            &sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
        else
        {
            GetServiceInfo(sql_stmt, serv_info);
            status = OK;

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
    EPGE_EXIT_DBG(("DBUTIL_GetServiceInfoAtIndex"));
    return status;
}

STATUS DBUTIL_RemoveServiceList(_in_ UBYTE list_id)
{
    STATUS status = OK;
    SLM_RECORD slm_record = {0};

    EPGE_ENTRY_DBG(("DBUTIL_RemoveServiceList"));

    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    EPGE_DBG(("DBUTIL_RemoveServiceList: DBUTIL_GetListDetailsFromListId: "
        "status[%d] list_id[%d] list_size[%d] list_category[%d] refcount: %d",
        status, slm_record.list_id, slm_record.list_size, slm_record.list_category,
        slm_record.list_refcount));

    /* Delete if refcount == 1 */
    if (1 == slm_record.list_refcount)
    {
        /* Reset the entry */
        memset(&slm_record, 0x00, sizeof(SLM_RECORD));

        slm_record.list_id = list_id;
        status = SERVICEQUERY_UpdateSLMTable(&slm_record);
        EPGE_DBG(("DBUTIL_RemoveServiceList: UpdateEntry: status[%d]", status));

        status = DeleteServiceListEntries(list_id);
        EPGE_DBG(("DBUTIL_RemoveServiceList: DeleteServiceListEntries: "
                "status[%d]", status));
    }
    else
    {
        /* Decrement refcount and keep entry */
        slm_record.list_refcount -= 1;
        status = SERVICEQUERY_UpdateSLMTable(&slm_record);
        EPGE_DBG(("DBUTIL_RemoveServiceList: UpdateEntry: status[%d]", status));
    }
    EPGE_EXIT_DBG(("DBUTIL_RemoveServiceList"));
    return status;
}

static BOOLEAN IsListEntryPresent(_in_ UBYTE list_id,
        _in_ SERVICE_CHANNEL_NUM channel_number)
{
    STATUS status = ERROR;
    SL_GET_DATA get_data = {0};
    BOOLEAN     is_entry_present = FALSE;

    EPGE_ENTRY_DBG(("IsListEntryPresent"));

    get_data.list_id = list_id;
    get_data.channel_number = channel_number;
    status = SERVICEQUERY_GetServiceInfo(
                SL_STATEMENT_SELECT_RECPOS_FROM_LCN, &get_data);
    if (OK == status)
    {
        is_entry_present = TRUE;
    }
    EPGE_DBG(("IsListEntryPresent: status: %d is_entry_present: %d",
                status, is_entry_present));
    EPGE_EXIT_DBG(("IsListEntryPresent"));
    return is_entry_present;
}

static STATUS ValidateAddService(_in_ UBYTE                 list_id,
                                 _in_ SERVICE_CHANNEL_NUM   channel_number,
                                 _in_ SLM_RECORD            *slm_record)
{
    STATUS status = ERROR;
    USHORT max_list_size = 0;

    switch (slm_record->list_category)
    {
        case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            if (slm_record->user_id == ALL_USER_ID)
            {
                max_list_size = ENGAPIFavouritesMaxNumOfFavServices();
            }
            else
            {
                max_list_size = ENGAPIFavouritesUserMaxNumOfFavServices();
            }

            if ((slm_record->num_valid_service < max_list_size) &&
                (FALSE == IsListEntryPresent(list_id, channel_number)))
            {
                status = OK;
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            if ((slm_record->num_valid_service < EPGE_NV_MAX_BLOCKED_SERVICES) &&
                (FALSE == IsListEntryPresent(list_id, channel_number)))
            {
                status = OK;
            }
            break;

        case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            if (slm_record->num_valid_service < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
            {
                status = OK;
            }
            break;
        case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
        default:
            /* TODO */
            break;
    }
    return status;
}

STATUS DBUTIL_AddService(_in_ UBYTE list_id, _in_ USHORT service_index,
        _in_ LOCATOR *locator, _in_ SERVICE_CHANNEL_NUM channel_number)
{
    STATUS status = ERROR;
    sqlite3_int64   service_triplet = 0;
    SLM_RECORD      slm_record = {0};
    SL_UPDATE_DATA  update_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_AddService"));

    EPGE_DBG(("DBUTIL_AddService: list_id[%d] service_index[%d] rec_pos[%d] "
        "channel_number[%d]", list_id, service_index,
        REC_POS_FROM_SERV_INDEX(service_index), channel_number));

    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    if (OK == status)
    {
        /* ILLEGAL_CHANNEL_NUMBER will be passed when the add service called
         * with locator (EPGServiceList.add(Locator).
         * So fetching the channel number and use it when the category is
         * other than ONS stored.
         */
        if ((ILLEGAL_CHANNEL_NUMBER == channel_number) &&
            (EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED != slm_record.list_category))
        {
            (void)SERVICEQUERY_GetPseudoChannelNumberFromServLocator(locator, &channel_number);
        }

        status = ValidateAddService(list_id, channel_number, &slm_record);
        if (OK == status)
        {
            service_triplet = DP_GET_SERVICE_TRIPLET(
                locator->loc.srv_ref.original_network_id,
                locator->loc.srv_ref.transport_stream_id,
                locator->loc.srv_ref.service_id);

            update_data.list_id = list_id;
            update_data.channel_number = channel_number;
            update_data.service_triplet = service_triplet;
            if ((OK == status) && (IS_MANUAL_LIST(slm_record.list_type,
                    slm_record.list_sub_type)))
            {
                update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(service_index);
                status = SERVICEQUERY_UpdateSLTable(
                                    SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                                    &update_data);
            }
            else
            {
                status = SERVICEQUERY_UpdateSLTable(
                                    SL_STATEMENT_UPDATE_TYPE_ADD_SERVICE,
                                    &update_data);
            }
            if (OK == status)
            {
                status = UpdateSLMForAddItem(list_id, &slm_record);
                EPGE_DBG(("DBUTIL_AddService: UpdateSLMForAddItem: status[%d]", status));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("DBUTIL_AddService: MAX limit reached or already added"));
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_AddService"));
    return status;
}

STATUS DBUTIL_AddAllService(_in_ UBYTE list_id)
{
    STATUS status = OK;
    SL_UPDATE_DATA  update_data = {0};
    SLM_RECORD      slm_record = {0};

    EPGE_ENTRY_DBG(("DBUTIL_AddAllService"));

    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    if (OK == status)
    {
        if (slm_record.num_valid_service < EPGE_MAX_OTHER_NETWORK_SERVICES_STORED)
        {
            update_data.list_id = list_id;

            status = SERVICEQUERY_UpdateSLTable(
                                    SL_STATEMENT_UPDATE_TYPE_ADD_ALL_SERVICE,
                                    &update_data);

            if (OK == status)
            {
                status = UpdateSLMForAddItem(list_id, &slm_record);
                EPGE_DBG(("DBUTIL_AddAllService: UpdateSLMForAddItem: status[%d]", status));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("DBUTIL_AddService: MAX limit reached or already added"));
        }
        EPGE_DBG(("DBUTIL_AddAllService:status[%d]", status));
    }
    EPGE_EXIT_DBG(("DBUTIL_AddAllService"));
    return status;
}

STATUS DBUTIL_SetService(_in_ UBYTE list_id, _in_ USHORT service_index,
        _in_ LOCATOR *loc, _in_ SERVICE_CHANNEL_NUM channel_number,
        _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    sqlite3_int64 service_triplet = 0;
    SLM_RECORD slm_record = {0};
    SL_UPDATE_DATA update_data = {0};

    EPGE_DBG(("DBUTIL_SetService: list_id[%d] service_index[%d] "
        "channel_number[%d]", list_id, service_index, channel_number));

    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    if (OK == status)
    {
        status = ValidateAddService(list_id, channel_number, &slm_record);
        if (OK == status)
        {
            service_triplet = DP_GET_SERVICE_TRIPLET(
                loc->loc.srv_ref.original_network_id,
                loc->loc.srv_ref.transport_stream_id,
                loc->loc.srv_ref.service_id);

            update_data.list_id = list_id;
            update_data.channel_number = channel_number;
            update_data.service_triplet = service_triplet;
            update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(service_index);
            status = SERVICEQUERY_UpdateSLTable(
                                SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                                &update_data);
            if (OK == status)
            {
                status = UpdateSLMForSetItem(list_id, &slm_record);
                EPGE_DBG(("DBUTIL_SetService: UpdateSLMForSetItem: "
                    "status[%d]", status));
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("DBUTIL_SetService: MAX limit reached or already added"));
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_SetService"));
    return status;
}

STATUS DBUTIL_RemoveServiceAtIndex(_in_ UBYTE list_id,
        _in_ USHORT service_index, _out_ EPG_SERVICE_INFO *serv_info)
{
    STATUS status = ERROR;
    SLM_RECORD slm_record = {0};
    SL_UPDATE_DATA update_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_RemoveServiceAtIndex"));

    EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: list_id[%d] service_index[%d] "
        "rec_pos[%d]", list_id, service_index, REC_POS_FROM_SERV_INDEX(service_index)));

    update_data.list_id = list_id;
    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    if ((OK == status) && (IS_MANUAL_LIST(slm_record.list_type,
                    slm_record.list_sub_type)))
    {
        update_data.channel_number = ILLEGAL_CHANNEL_NUMBER;
        update_data.service_triplet = INVALID_SERVICE_TRIPLET;
        update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(service_index);
        status = SERVICEQUERY_UpdateSLTable(
                            SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                            &update_data);
        EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: status[%d]", status));
    }
    else
    {
        update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(service_index);
        status = SERVICEQUERY_UpdateSLTable(
                            SL_STATEMENT_UPDATE_TYPE_DELETE_SERVICE,
                            &update_data);
        EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: status[%d]", status));
        if (OK == status)
        {
            update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(service_index);
            update_data.rec_pos_to = slm_record.list_size;
            status = SERVICEQUERY_UpdateSLTable(
                            SL_STATEMENT_UPDATE_TYPE_DECREMENT_REC_POS,
                            &update_data);
            EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: status[%d] service_index[%d] "
                "Dec RecPos from[%d] to[%d]", status, service_index,
                update_data.rec_pos_from, update_data.rec_pos_to));
        }
    }

    if (OK == status)
    {
        status = UpdateSLMForRemoveItem(list_id, &slm_record);
        EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: "
            "UpdateSLMForRemoveItem: status[%d]", status));
        if ((OK == status) && (!(IS_MANUAL_LIST(slm_record.list_type,
                    slm_record.list_sub_type))))
        {
            update_data.rec_pos_from = slm_record.list_size;
            status = SERVICEQUERY_UpdateSLTable(
                            SL_STATEMENT_UPDATE_TYPE_RESET_RECPOS,
                            &update_data);
            EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: status[%d] RecPos Set to[%d]",
                    status, slm_record.list_size));
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_RemoveServiceAtIndex"));
    return status;
}

STATUS DBUTIL_RemoveAllService(_in_ UBYTE list_id)
{
    STATUS status = OK;

    EPGE_ENTRY_DBG(("DBUTIL_RemoveAllService"));

    status = DeleteServiceListEntries(list_id);
    if (OK == status)
    {
        status = UpdateSLMForRemoveAllItem(list_id);
        EPGE_DBG(("DBUTIL_RemoveAllService: UpdateSLMForRemoveAllItem: "
            "status[%d]", status));
    }
    EPGE_EXIT_DBG(("DBUTIL_RemoveAllService"));
    return status;
}

USHORT DBUTIL_RemoveAllMarkedServices(_in_ UBYTE list_id)
{
    STATUS status = ERROR;
    UBYTE sql_query[1024] = {0};
    sqlite3_stmt *pstmt = NULL;
    USHORT rec_pos = 0;
    USHORT num_removed_services = 0;
    SLM_RECORD slm_record = {0};
    SL_UPDATE_DATA update_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_RemoveAllMarkedServices"));

    status = DBUTIL_GetListDetailsFromListId(list_id, &slm_record);
    EPGE_DBG(("DBUTIL_RemoveAllMarkedServices: DBUTIL_GetListDetailsFromListId: "
        "status[%d] list_id[%d] list_size[%d]", status, list_id, slm_record.list_size));
    if (status == OK)
    {
        /* Preparing the statement for getting the Record position of the marked item */
        sprintf((char *)sql_query, "SELECT RecPos FROM "TABLE_SERVICE_LIST
            "%u WHERE IsMarked=1;", list_id);
        status = DP_SQLITE3_PREPARE_V2(g_slm_db_handle, (char *)sql_query, -1,
                        &pstmt, 0);
        EPGE_DBG(("DBUTIL_RemoveAllMarkedServices: sqlite3_prepare_v2: "
            "status[%d] sql_query[%s] pstmt[%u]", status, sql_query, pstmt));
        if (status == SQLITE_OK)
        {
            /* Getting the Record position of the marked item */
            status = sqlite3_step(pstmt);
            if (status == SQLITE_ROW)
            {
                rec_pos = sqlite3_column_int(pstmt, 0);

                /* Deleting the service entry */
                update_data.list_id = list_id;
                update_data.rec_pos_from = rec_pos;
                status = SERVICEQUERY_UpdateSLTable(
                                    SL_STATEMENT_UPDATE_TYPE_DELETE_SERVICE,
                                    &update_data);
                EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: status[%d]", status));

                if (OK == status)
                {
                    /* Updating the RecPos of other service entries */
                    update_data.rec_pos_from = rec_pos;
                    update_data.rec_pos_to = slm_record.list_size;
                    status = SERVICEQUERY_UpdateSLTable(
                                    SL_STATEMENT_UPDATE_TYPE_DECREMENT_REC_POS,
                                    &update_data);
                    EPGE_DBG(("DBUTIL_RemoveServiceAtIndex: status[%d]", status));
                    num_removed_services ++;
                }
                else
                {
                    status = ERROR;
                }
            }
            else
            {
                status = ERROR;
            }
            status = DP_SQLITE3_RESET(pstmt);
            status = DP_SQLITE3_FINALIZE(pstmt);

            UpdateSLMForRollback(list_id, num_removed_services,
                num_removed_services);
        }
    }
    EPGE_DBG(("DBUTIL_RemoveAllMarkedServices: num_removed_services[%d]",
            num_removed_services));
    EPGE_EXIT_DBG(("DBUTIL_RemoveAllMarkedServices"));
    return num_removed_services;
}

STATUS DBUTIL_MarkFirstNNonStoredItems(_in_ UBYTE list_id, _in_ USHORT size,
        _out_ USHORT *marked_services)
{
    STATUS status = ERROR;
    UBYTE sql_query[80] = {0};
    UBYTE *err_msg = NULL;

    EPGE_ENTRY_DBG(("DBUTIL_MarkFirstNNonStoredItems"));

    sprintf((char *)sql_query, SQL_STMT_MARK_N_ITEM(list_id, size));
    status = sqlite3_exec(g_slm_db_handle, (char *)sql_query, NULL,
                NULL, (char **)&err_msg);
    EPGE_DBG(("DBUTIL_MarkFirstNNonStoredItems: sqlite3_exec: status[%d] "
            "sql_query[%s] Error[%s]", status, sql_query, err_msg));
    if (err_msg)
    {
        sqlite3_free(err_msg);
    }

    *marked_services = size; // Need to find

    EPGE_EXIT_DBG(("DBUTIL_MarkFirstNNonStoredItems"));
    return status;
}

BOOLEAN DBUTIL_GetMarkedState(_in_ USHORT service_index, _in_ UBYTE list_id)
{
    STATUS status = ERROR;
    UBYTE sql_query[80] = {0};
    UBYTE *err_msg = NULL;
    FIND_ITEM_CB find_item = {0};

    EPGE_ENTRY_DBG(("DBUTIL_GetMarkedState"));

    sprintf((char *)sql_query, SQL_STMT_GET_ISMARKED_STATE(list_id,
                REC_POS_FROM_SERV_INDEX(service_index)));
    status = sqlite3_exec(g_slm_db_handle, (char *)sql_query,
            (void *)DBUTIL_FindItemCallback, &find_item, (char **)&err_msg);
    EPGE_DBG(("DBUTIL_GetMarkedState: sqlite3_exec: status[%d] "
            "sql_query[%s] is_marked[%d] Error[%s]", status, sql_query,
            find_item.found, err_msg));
    if (err_msg)
    {
        sqlite3_free(err_msg);
    }

    EPGE_EXIT_DBG(("DBUTIL_GetMarkedState"));
    return find_item.found;
}

STATUS DBUTIL_MarkUnmarkServiceAtIndex(_in_ USHORT service_index,
        _in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    STATUS status = ERROR;
    UBYTE sql_query[80] = {0};
    UBYTE *err_msg = NULL;

    EPGE_ENTRY_DBG(("DBUTIL_MarkUnmarkServiceAtIndex"));

    sprintf((char *)sql_query, SQL_STMT_UPDATE_ISMARKED(list_id, mark_id,
            REC_POS_FROM_SERV_INDEX(service_index)));

    status = sqlite3_exec(g_slm_db_handle, (char *)sql_query, NULL,
                NULL, (char **)&err_msg);
    EPGE_DBG(("DBUTIL_MarkUnmarkServiceAtIndex: sqlite3_exec: status[%d] "
            "sql_query[%s] Error[%s]", status, sql_query, err_msg));
    if (status == SQLITE_OK)
    {
        status = OK;
    }
    if (err_msg)
    {
        sqlite3_free(err_msg);
    }
    EPGE_EXIT_DBG(("DBUTIL_MarkUnmarkServiceAtIndex"));
    return status;
}

STATUS DBUTIL_MarkUnMarkAllServices(_in_ UBYTE list_id, _in_ UBYTE mark_id)
{
    STATUS status = ERROR;
    UBYTE sql_query[80] = {0};
    UBYTE *err_msg = NULL;

    EPGE_ENTRY_DBG(("DBUTIL_MarkUnMarkAllServices"));

    sprintf((char *)sql_query, SQL_STMT_UPDATE_ISMARKED_ALL(list_id, mark_id));
    status = sqlite3_exec(g_slm_db_handle, (char *)sql_query, NULL,
                NULL, (char **)&err_msg);
    EPGE_DBG(("DBUTIL_MarkUnMarkAllServices: sqlite3_exec: status[%d] "
            "sql_query[%s] Error[%s]", status, sql_query, err_msg));
    if (status == SQLITE_OK)
    {
        status = OK;
    }
    if (err_msg)
    {
        sqlite3_free(err_msg);
    }
    EPGE_EXIT_DBG(("DBUTIL_MarkUnMarkAllServices"));
    return status;
}

USHORT DBUTIL_CopyEPGServiceList(_in_ UBYTE dst_list_id,
            _in_ UBYTE src_list_id, _in_ USHORT oper_mask)
{
    STATUS status = ERROR;
    UBYTE sql_query[120] = {0};
    UBYTE *err_msg = NULL;
    SL_GET_DATA get_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_CopyEPGServiceList"));

    if (!IS_ALL_COPY(oper_mask) && !IS_ONLY_MARKED_COPY(oper_mask))
    {
        EPGE_ERROR_DBG(("Operation mask not supported, %d", oper_mask));
        return status;
    }

    if (IS_ALL_COPY(oper_mask))
    {
        sprintf((char *)sql_query, SQL_STMT_COPY_LIST(dst_list_id, src_list_id));
    }
    else if (IS_ONLY_MARKED_COPY(oper_mask))
    {
        sprintf((char *)sql_query, SQL_STMT_COPY_LIST_MARKED(dst_list_id, src_list_id));
    }
    status = sqlite3_exec(g_slm_db_handle, (char *)sql_query, NULL,
                NULL, (char **)&err_msg);
    EPGE_DBG(("DBUTIL_CopyEPGServiceList: sqlite3_exec: status[%d] "
            "sql_query[%s] Error[%s]", status, sql_query, err_msg));
    if (status == SQLITE_OK)
    {
        status = OK;
    }
    if (err_msg)
    {
        sqlite3_free(err_msg);
    }

    get_data.list_id = dst_list_id;
    get_data.channel_number = SERVICE_LIST_GET_ALL_ENTRIES;
    status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_LIST_SIZE, &get_data);
    EPGE_DBG(("DBUTIL_CopyEPGServiceList: num_services[%d]", get_data.list_size));

    UpdateSLMForRollback(dst_list_id, get_data.list_size, get_data.list_size);

    EPGE_EXIT_DBG(("DBUTIL_CopyEPGServiceList"));
    return get_data.list_size;
}

static STATUS getDeliveryInfoFromDb(SERVICE_REF     *service_ref,
                                char            *srv_del_json_fmt,
                                uint16_t        *delivery_len)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};
    USHORT                      delivery_len_actual = 0;

    if ((NULL == service_ref) || (NULL == srv_del_json_fmt) || (NULL == delivery_len))
    {
        EPGE_ERROR_DBG(("i/p is NULL"));

        /* This statement is to avoid empty block in case of release mode */
        status = ERROR;
    }
    else
    {
        service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
        service_info_filter.serv_ref = *service_ref;
        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                            statement_type,
                                                            (void *)&service_info_filter,
                                                            &sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            /* This statement is to avoid empty block in case of release mode */
            status = ERROR;
        }
        else
        {
            if (0 == (delivery_len_actual = sqlite3_column_bytes(sql_stmt, SERVICE_SELECT_COL_DELIVERY_INFO)))
            {
                EPGE_DBG(("Null Delivery Info"));
            }
            else if (SERVICE_DELIVERY_TYPE_IP_EX !=
                DBS_GET_DELIVERY_TYPE_FROM_DB_VALUE(sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_DELIVERY_TYPE)))
            {
                EPGE_DBG(("Delivery not of SERVICE_DELIVERY_TYPE_IP_EX type"));
            }
            else
            {
                status = OK;

                *delivery_len = (delivery_len_actual > *delivery_len) ?
                                            *delivery_len : delivery_len_actual;
                memcpy((void *)srv_del_json_fmt,
                        sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_DELIVERY_INFO),
                        *delivery_len);
            }

            if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                                statement_type,
                                                                sql_stmt)))
            {
                EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                    statement_type, system_status));

                /* This statement is to avoid empty block in case of release mode */
                status = ERROR;
            }
        }
    }
    return status;
}

STATUS DBUTIL_GetServiceInfoByLocator(_in_ LOCATOR *serv_loc,
            _out_  EPG_SERVICE_INFO *serv_info,
            _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
            _out_ USHORT *service_index)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceInfoByLocator"));

    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    service_info_filter.serv_ref = serv_loc->loc.srv_ref;
    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        status = ERROR;
    }
    else
    {
        GetServiceInfo(sql_stmt, serv_info);
        GetServiceExtendedInfo(sql_stmt, ext_service_info);

        /* Filling the service_index */
        if (NULL != service_index)
        {
            *service_index = sqlite3_column_int(sql_stmt,
                                    SERVICE_SELECT_COL_DISPLAY_ORDER);
                    EPGE_DBG(("DBUTIL_GetServiceInfoByLocator: service_index[%d]",
                        *service_index));
                }
                status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            statement_type,
                                                            sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    EPGE_DBG(("DBUTIL_GetServiceInfoByLocator: status[%d]", status));
    EPGE_EXIT_DBG(("DBUTIL_GetServiceInfoByLocator"));
    return status;
}

STATUS DBUTIL_GetServiceInfoByLCN(_in_ SERVICE_CHANNEL_NUM channel_num,
            _out_  EPG_SERVICE_INFO *serv_info,
            _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info,
            _out_ USHORT *service_index)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceInfoByLCN"));

    service_info_filter.fetch_type_mask = (SERVICE_FETCH_MASK_LCN |
                                                SERVICE_FETCH_MASK_FLAGS_WHICH_SET);
    service_info_filter.lcn = channel_num;
    service_info_filter.flags_which_set = BIT_SERVICE_PRIMARY;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        status = ERROR;
    }
    else
    {
        GetServiceInfo(sql_stmt, serv_info);
        GetServiceExtendedInfo(sql_stmt, ext_service_info);

        /* Filling the service_index */
        if (NULL != service_index)
        {
            *service_index = sqlite3_column_int(sql_stmt,
                                    SERVICE_SELECT_COL_DISPLAY_ORDER);
                EPGE_DBG(("DBUTIL_GetServiceInfoByLCN: service_index[%d]",
                    *service_index));
            }
            status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            statement_type,
                                                            sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    EPGE_DBG(("DBUTIL_GetServiceInfoByLCN: status[%d] ch_no[%d] pseudo[%d] "
            "type[%d]", status, serv_info->actual_channel_num,
            serv_info->pseudo_ch, serv_info->serv_type));
    EPGE_EXIT_DBG(("DBUTIL_GetServiceInfoByLCN"));
    return status;
}

STATUS DBUTIL_GetNumServiceBasedOnFrontEnd(_in_ FRONTEND_TYPE front_end_type,
                _out_ USHORT *num_services)
{
    STATUS status = ERROR;
#ifndef FEATURE_HYBRID_SERVICE_LIST
    ULONG front_end_types[MAX_SUPPORTED_FRONT_ENDS] = {0};
    UBYTE num_of_front_end = 0;
#endif /* FEATURE_HYBRID_SERVICE_LIST */
    DBS_GET_NUM_SERVICE_FILTER filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetNumServiceBasedOnFrontEnd"));

    if (num_services!= NULL)
    {
#ifndef FEATURE_HYBRID_SERVICE_LIST
        if (OK == APIGetFrontEndTypes((FRONTEND_TYPE *)front_end_types, &num_of_front_end))
        {
            if ((1 == num_of_front_end) && (front_end_types[0] == front_end_type))
#endif /* FEATURE_HYBRID_SERVICE_LIST */
            {
                if (front_end_type == IP_FRONTEND)
                {
                    filter.flags_which_set = BIT_SERVICE_IN_IP;
                }
                else
                {
                    filter.flags_which_set = BIT_SERVICE_IN_BAT;
                }
                status = OK;
            }
#ifndef FEATURE_HYBRID_SERVICE_LIST
        }
#endif
        if (OK == status)
        {
            filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
            filter.flags_which_set |= BIT_SERVICE_PRIMARY;
            /* Fetch all primary services excluding secondary services */
            if (DP_API_STATUS_OK != DBS_DB_GetNumberOfService(&filter,
                    (uint16_t *)num_services))
            {
                status = ERROR;
            }
            EPGE_DBG(("DBUTIL_GetNumServiceBasedOnFrontEnd: status[%d] "
                "no_of_services[%d]", status, *num_services));
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetNumServiceBasedOnFrontEnd"));
    return status;
}

STATUS DBUTIL_GetAlternateServiceLocator(
                _in_ DP_ALTERNATE_SERVICE_FILTER_TYPE   filter_type,
                _in_out_ LOCATOR                        *src_locator)
{
    STATUS              status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_MAX_VALUE;
    sqlite3_int64       service_triplet = 0;
    sqlite3_stmt        *sql_stmt = NULL;

    EPGE_ENTRY_DBG(("DBUTIL_GetAlternateServiceLocator"));

    if (NULL != src_locator)
    {
        if(DP_ALTERNATE_SERVICE_FILTER_TYPE_LCN == filter_type)
        {
            statement_type = PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_LCN;
        }
        else
        {
            statement_type = PKN_STATEMENT_TYPE_GET_ALTERNATE_SERVICE_LOCATOR_BY_EQUIVALENCE_KEY;
        }

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                            statement_type,
                                                            (void *)src_locator,
                                                            &sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
        else
        {
            service_triplet = sqlite3_column_int64(sql_stmt, 0);
            DP_GET_SERVICE_REF(service_triplet, (&(src_locator->loc.srv_ref)));
            status = OK;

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
    EPGE_DBG(("DBUTIL_GetAlternateServiceLocator: status[%d]", status));
    EPGE_EXIT_DBG(("DBUTIL_GetAlternateServiceLocator"));
    return status;
}

BOOLEAN DBUTIL_IsEITLoaded(_in_ LOCATOR *src_locator)
{
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    BOOLEAN             is_eit_loaded = FALSE;
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_IsEITLoaded"));

    filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    filter.serv_ref = src_locator->loc.srv_ref;
    if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
    {
        if ((svc_info.system_flags & BIT_EIT_TABLE1_LOADED) > 0)
        {
            is_eit_loaded = TRUE;
        }
    }

    EPGE_EXIT_DBG(("DBUTIL_IsEITLoaded"));
    return is_eit_loaded;
}

STATUS DBUTIL_GetServiceName(_in_ LOCATOR *serv_loc, _out_ UBYTE *service_name,
        _in_out_ USHORT *length)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    UBYTE               *text_field = NULL;
    USHORT              str_length = 0;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceName"));

    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    service_info_filter.serv_ref = serv_loc->loc.srv_ref;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        status = ERROR;
    }
    else
    {
        text_field = (UBYTE *)sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_NAME);
        if (NULL != text_field)
        {
            str_length = sqlite3_column_bytes(sql_stmt, SERVICE_SELECT_COL_NAME);
            str_length = (str_length >= *length) ? (*length - 1) : str_length;

            memcpy(service_name, text_field, str_length);
            service_name[str_length] = '\0';

            EPGE_DBG(("DBUTIL_GetServiceName: service_name[%s] length[%d]",
                    service_name, str_length));
        }
        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            statement_type,
                                                            sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetServiceName"));
    return status;
}

STATUS DBUTIL_GetServiceProviderName(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_provider, _in_out_ USHORT *length)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    UBYTE               *text_field = NULL;
    USHORT              str_length = 0;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceProviderName"));

    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    service_info_filter.serv_ref = serv_loc->loc.srv_ref;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        status = ERROR;
    }
    else
    {
        text_field = (UBYTE *)sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_PROVIDER);
        if (NULL != text_field)
        {
            str_length = sqlite3_column_bytes(sql_stmt, SERVICE_SELECT_COL_PROVIDER);
            str_length = (str_length >= *length) ? (*length - 1) : str_length;

            memcpy(serv_provider, text_field, str_length);
            serv_provider[str_length] = '\0';

            EPGE_DBG(("DBUTIL_GetServiceProviderName: serv_provider[%s] length[%d]",
                    serv_provider, str_length));
        }
        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            statement_type,
                                                            sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetServiceProviderName"));
    return status;
}

STATUS DBUTIL_GetServiceDescription(_in_ LOCATOR *serv_loc,
        _out_ UBYTE *serv_desc, _in_out_ USHORT *length)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    UBYTE               *text_field = NULL;
    USHORT              str_length = 0;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceDescription"));

    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    service_info_filter.serv_ref = serv_loc->loc.srv_ref;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        status = ERROR;
    }
    else
    {
        text_field = (UBYTE *)sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_DESCRIPTION);
        if (NULL != text_field)
        {
            str_length = sqlite3_column_bytes(sql_stmt, SERVICE_SELECT_COL_DESCRIPTION);
            str_length = (str_length >= *length) ? (*length - 1) : str_length;

            memcpy(serv_desc, text_field, str_length);
            serv_desc[str_length] = '\0';

            EPGE_DBG(("DBUTIL_GetServiceDescription: serv_desc[%s] length[%d]",
                    serv_desc, str_length));
        }
        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            statement_type,
                                                            sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetServiceDescription"));
    return status;
}

STATUS DBUTIL_GetPrivateEPGInfoBits(_in_ LOCATOR *serv_loc,
        _in_ int descriptor_Tag, _out_ UBYTE *epg_info, _in_out_ USHORT *length)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    sqlite3_int64       systmem_flags = 0;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetPrivateEPGInfoBits"));

    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    service_info_filter.serv_ref = serv_loc->loc.srv_ref;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        status = ERROR;
    }
    else
        {
            if (descriptor_Tag == DT_EPG_INFORMATION_DESC)
            {
            *epg_info = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_EPG_INFO_BIT);
                *length = 1;
                status = OK;
            }
            else if (descriptor_Tag == RECORD_REPLAY_DESC)
            {
            systmem_flags = sqlite3_column_int64(sql_stmt, SERVICE_SELECT_COL_FLAGS);
                if (systmem_flags & BIT_IS_RECORD_REPLAY_DESC_AVAILABLE)
                {
                    *epg_info |= (systmem_flags >> RECORD_REPLAY_INFO_VALUE_SHIFT) & DP_BIT_MASK_RECORDABLE;
                    if (systmem_flags & BIT_IS_RESTART)
                    {
                        *epg_info |= DP_BIT_MASK_RESTARTABLE;
                    }
                    if (systmem_flags & BIT_IS_CATCHUP)
                    {
                        *epg_info |= DP_BIT_MASK_CATCHUP;
                    }
                    if (systmem_flags & BIT_IS_NPVR)
                    {
                        *epg_info |= DP_BIT_MASK_NPVR;
                    }
                    if ((*length > 1) && (systmem_flags & (ULONG)BIT_IS_NLP))
                    {
                        epg_info[1] |= DP_BIT_MASK_NLP;
                    }
                    status = OK;
                }
            }
        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                            statement_type,
                                                            sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetPrivateEPGInfoBits"));
    return status;
}

/******************************************************************************
 *
 *  Function Name : DBUTIL_GetPrivateEPGInfoBits2
 *  Description   : Retrieves bitmask information related to service.
 *                       This is an extension to above DBUTIL_GetPrivateEPGInfoBits, as it's fields are
 *                       exhausted.
 *                       Currently only TimeshiftAvailable information alone is processed.
 *  Returns       : OK/NOT_OK
 *
 ******************************************************************************/
STATUS DBUTIL_GetTimeshiftAvailableInfo(_in_ LOCATOR *serv_loc, _out_ BOOLEAN *timeshift_available)
{
    STATUS status = ERROR;
    SYSTEM_STATUS       system_status = DP_API_STATUS_NOT_OK;
    PKN_STATEMENT_TYPE  statement_type = PKN_STATEMENT_TYPE_GET_SERVICE_BY_LOCATOR;
    sqlite3_stmt        *sql_stmt = NULL;
    sqlite3_int64       system_flags_2 = 0;
    DBS_GET_SERVICE_INFO_FILTER service_info_filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_GetTimeshiftAvailableInfo"));

    if((serv_loc == NULL) || (timeshift_available == NULL))
    {
        EPGE_ERROR_DBG(("DBUTIL_GetTimeshiftAvailableInfo INVALID INPUT ARGS"));
        return status;
    }

    service_info_filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
    service_info_filter.serv_ref = serv_loc->loc.srv_ref;

    if (!SYSTEM_STATUS_IS_OK(system_status = PKN_CheckAndGetStatement(
                                                        statement_type,
                                                        (void *)&service_info_filter,
                                                        &sql_stmt)))
    {
        EPGE_ERROR_DBG(("PKN_CheckAndGetStatement(stmt_type: %d) failed with 0x%08X",
            statement_type, system_status));

        *timeshift_available = FALSE;
        status = ERROR;
    }
    else
    {
        system_flags_2 = (sqlite3_uint64)sqlite3_column_int64(sql_stmt, SERVICE_SELECT_COL_FLAGS_2);

        if ((system_flags_2 & (sqlite3_uint64)BIT_IS_TIMESHIFT_AVAILABLE)==BIT_IS_TIMESHIFT_AVAILABLE)
        {
            *timeshift_available = TRUE;
        }

        EPGE_DBG(("DBUTIL_GetTimeshiftAvailableInfo: system_flags_2[%llu] timeshift_available[0x%X]",
            system_flags_2, *timeshift_available));
        status = OK;

        if (!SYSTEM_STATUS_IS_OK(system_status = PKN_ReleaseStatement(
                                                        statement_type,
                                                        sql_stmt)))
        {
            EPGE_ERROR_DBG(("PKN_ReleaseStatement(stmt_type: %d) failed with 0x%08X",
                statement_type, system_status));

            status = ERROR;
        }
    }
    return status;
}

STATUS DBUTIL_GetServiceLocatorFromType(_in_ SERVICE_TYPE svc_type,
        _out_ LOCATOR *serv_locator)
{
    STATUS          status = ERROR;
    SYSTEM_STATUS   int_status = DP_API_STATUS_NOT_OK;
    sqlite3         *db_handle = NULL;
    sqlite3_int64   service_triplet = INVALID_SERVICE_TRIPLET;
    UBYTE           sql_query[MAX_SERVICE_QUERY_SIZE] = {0};
    UBYTE           *err_msg = NULL;

    EPGE_ENTRY_DBG(("DBUTIL_GetServiceLocatorFromType"));

    if (NULL != serv_locator)
    {
        int_status = DBC_AcquireDBAccess(PKN_GetClientHandle(),
                        DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ, &db_handle);
        if ((DP_API_STATUS_OK == int_status) || (DP_API_STATUS_NEW_DB_HANDLE == int_status))
        {
            snprintf((char *)sql_query,
                     MAX_SERVICE_QUERY_SIZE,
                     GET_SERVICE_TRIPLET_BY_TYPE,
                     svc_type);

            status = sqlite3_exec(db_handle,
                                 (char *)sql_query,
                                 (void *)GetServiceTripletCallback,
                                 &service_triplet,
                                 (char **)err_msg);
            EPGE_DBG(("DBUTIL_GetServiceLocatorFromType: sqlite3_exec: status[%d] "
                        "sql[%s] Err[%s] service_triplet[%llu]", status,
                        sql_query, err_msg, service_triplet));
            if (err_msg)
            {
                sqlite3_free(err_msg);
            }

            DBC_ReleaseDBAccess(PKN_GetClientHandle(),
                    DBC_SOURCE_DB_SERVICE, DBC_DB_ACCESS_TYPE_READ);
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetServiceLocatorFromType"));
    return status;
}

STATUS DBUTIL_IsLCNPresent(_in_ USHORT pseudo_ch, _out_ BOOLEAN *is_found)
{
    return ERROR;
}

STATUS DBUTIL_IsServicePresent(_in_ LOCATOR *service_locator,
        _out_ BOOLEAN *is_found)
{
    STATUS              status = ERROR;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_IsServicePresent"));
    if ((NULL != service_locator) && (NULL != is_found))
    {
        filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
        filter.serv_ref = service_locator->loc.srv_ref;
        if ((DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info)) &&
            ((svc_info.system_flags & SYSTEMFLAGS_BITMASK_GENERAL_SERVICE) > 0))
        {
            *is_found = TRUE;
        }
        status = OK;
    }
    EPGE_EXIT_DBG(("DBUTIL_IsServicePresent"));
    return status;
}

STATUS DBUTIL_IsServicePresentInONSStored(_in_ LOCATOR *service_locator,
                                          _out_ BOOLEAN *is_found)
{
    STATUS              status = ERROR;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_IsServicePresentInONSStored"));
    if ((NULL != service_locator) && (NULL != is_found))
    {
        filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
        filter.serv_ref = service_locator->loc.srv_ref;
        if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
        {
            if ((svc_info.system_flags & BIT_IN_3RD_PARTY_PERSIST_SERVICE) > 0)
            {
                status = OK;
                *is_found = TRUE;
            }
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_IsServicePresentInONSStored"));
    return status;
}

STATUS DBUTIL_IsServicePresentInONS (_in_ LOCATOR *service_locator,
                                          _out_ BOOLEAN *is_found)
{
    STATUS              status = ERROR;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_IsServicePresentInONS"));
    if ((NULL != service_locator) && (NULL != is_found))
    {
        filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
        filter.serv_ref = service_locator->loc.srv_ref;
        if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
        {
            if ((svc_info.system_flags & BIT_IN_3RD_PARTY_SERVICE) > 0)
            {
                status = OK;
                *is_found = TRUE;
            }
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_IsServicePresentInONS"));
    return status;
}

STATUS DBUTIL_IsLCNPresentInONSStored(_in_ USHORT *lcn, _out_ BOOLEAN *is_found)
{
    STATUS              status = ERROR;
    DBS_SERVICE_INFO    svc_info = {{0}, 0};
    DBS_GET_SERVICE_INFO_FILTER filter = {{0},};

    EPGE_ENTRY_DBG(("DBUTIL_IsLCNPresentInONSStored"));

    if ((NULL == lcn) || (NULL == is_found))
    {
        return status;
    }

    EPGE_DBG(("DBUTIL_IsLCNPresentInONSStored: *lcn[%d]", *lcn));

    filter.fetch_type_mask = SERVICE_FETCH_MASK_LCN;
    filter.lcn = *lcn;
    if (DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
    {
        if ((svc_info.system_flags & BIT_IN_3RD_PARTY_PERSIST_SERVICE) > 0)
        {
            status = OK;
            *is_found = TRUE;
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_IsLCNPresentInONSStored"));
    return status;
}

STATUS DBUTIL_GetListDetailsFromListId(_in_ UBYTE list_id,
        _out_ SLM_RECORD *slm_record)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("DBUTIL_GetListDetailsFromListId"));

    slm_record->list_id = list_id;
    status = SERVICEQUERY_GetSLMInfo(SLM_STATEMENT_SELECT_ENTRY_BY_ID, slm_record);
    EPGE_DBG(("DBUTIL_GetListDetailsFromListId: status: %d", status));

    EPGE_EXIT_DBG(("DBUTIL_GetListDetailsFromListId"));
    return status;
}

static STATUS getServiceDeliveryInfo(SERVICE_REF        *service_ref,
                                     SERVICE_DELIVERY   *service_delivery)
{
    STATUS                  status = ERROR;
    char                    *srv_del_json_fmt = NULL;
    uint16_t                delivery_len = MAX_TEMP_BUFFER;

    if (NULL != (srv_del_json_fmt = DP_Malloc(delivery_len)))
    {
        memset((void *)srv_del_json_fmt, 0, delivery_len);
        if (OK == getDeliveryInfoFromDb(service_ref, srv_del_json_fmt, &delivery_len))
        {
            if(OK == parseServiceDeliveryInfoFromJson(srv_del_json_fmt, service_delivery))
            {
                status = OK;
            }
        }
        DP_Free((void*)srv_del_json_fmt);
    }
    return status;
}

static STATUS parseServiceDeliveryInfoFromJson(char               *srv_del_json,
                                               SERVICE_DELIVERY   *service_delivery)
{
    STATUS                   status = ERROR;
    JSON_SERVICE_DELIVERY    json_service_delivery = {{0}};


    if(srv_del_json != NULL)
    {
        if (SYSTEM_STATUS_OK == DBS_UTIL_ParseServiceDelivery(srv_del_json,
                        strlen(srv_del_json), &json_service_delivery))
        {
            if (OK == DBS_UTIL_GetDeliveryStruct(srv_del_json,
                                   &json_service_delivery, service_delivery))
            {
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("Failed to get service delivery structure"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to Parse service delivery structure from JSON"));
        }
    }

    return status;
}

STATUS DBUTIL_GetCMDCService_DeliveryParams(
                        SERVICE_REF         *service_ref,
                        IP_DELIVERY_DESC_EX *ip_delivery_params)
{
    STATUS              status = ERROR;
    SERVICE_DELIVERY    service_delivery = {0};

    EPGE_ENTRY_DBG(("DBUTIL_GetCMDCService_DeliveryParams"));

    if (OK == getServiceDeliveryInfo(service_ref, &service_delivery))
    {
        if (CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR == service_delivery.del_type)
        {
            memset((void*)&ip_delivery_params->delivery_prop, 0,
				sizeof(NWF_DELIVERY_PROPERTY));

            switch(service_delivery.delivery_info.abr_delivery.abr_mode)
            {
                case MPEGDAHABR:
                {
                    ip_delivery_params->del_type = HTTP_NONTS_PLAYBACK;
                    memcpy((void*)ip_delivery_params->delivery_prop.http_nts_property.url,
                        (void*)service_delivery.delivery_info.abr_delivery.uri,
                        service_delivery.delivery_info.abr_delivery.uri_length);
                }
                    break;
                case HLSABR:
                case NDSABR:
                case SMOOTHABR:
                default:
                {
            ip_delivery_params->del_type = HTTP_ABR_PLAYBACK;
            memcpy((void*)ip_delivery_params->delivery_prop.http_abr_property.url,
                (void*)service_delivery.delivery_info.abr_delivery.uri,
                service_delivery.delivery_info.abr_delivery.uri_length);
                }
                    break;
            }

            EPGE_DBG(("CMDC Del type 0x%X URL %s", ip_delivery_params->del_type,
                ip_delivery_params->delivery_prop.http_abr_property.url));

            status = OK;
        }
        else if (CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST == service_delivery.del_type)
        {
            memset((void*)&ip_delivery_params->delivery_prop.udp_plbk_property, 0,
                sizeof(IP_UDP_PLAYBACK_PROPERTY));
            ip_delivery_params->del_type = IP_MULTICAST_PLAYBACK;
            sprintf((char *)ip_delivery_params->delivery_prop.udp_plbk_property.url,
                "udp_bind_address=\"%s\" udp_bind_port=\"%d\"",
                service_delivery.delivery_info.multicast_delivery.group_addr,
                service_delivery.delivery_info.multicast_delivery.port);

            EPGE_DBG(("CMDC Del type 0x%X URL %s", ip_delivery_params->del_type,
                ip_delivery_params->delivery_prop.udp_plbk_property.url));

            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("Unsupported delivery type, %u",
                    service_delivery.del_type));
        }
    }
    EPGE_EXIT_DBG(("DBUTIL_GetCMDCService_DeliveryParams"));
    return status;
}

STATUS DBUTIL_GetRestartWindowDepth(_in_ LOCATOR *serv_loc, _out_ ULONG *window_depth)
{
    STATUS              status = ERROR;
    SERVICE_DELIVERY    service_delivery = {0};

    if (!serv_loc || !window_depth)
    {
        EPGE_ERROR_DBG(("DBUTIL_GetRestartWindowDepth : Parameter NULL"));
        return status;
    }

    EPGE_ENTRY_DBG(("DBUTIL_GetRestartWindowDepth"));

    if ((OK == getServiceDeliveryInfo(&(serv_loc->loc.srv_ref),&service_delivery)) &&
        (CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR == service_delivery.del_type))
    {
        *window_depth = service_delivery.delivery_info.abr_delivery.restart_window;
        status = OK;
    }

    EPGE_DBG(("DBUTIL_GetRestartWindowDepth: status[%d] window_depth[%d] "
        "del_type[%d]", status, *window_depth, service_delivery.del_type));
    EPGE_EXIT_DBG(("DBUTIL_GetRestartWindowDepth"));
    return status;
}

static void GetServiceInfo(_in_ sqlite3_stmt *sql_stmt,
                           _out_ EPG_SERVICE_INFO *serv_info)
{
    sqlite3_int64 service_triplet = 0;
    sqlite3_int64 system_flags = 0;
    SERVICE_DELIVERY    service_delivery = {0};

    service_triplet = sqlite3_column_int64(sql_stmt, SERVICE_SELECT_COL_TRIPLET);
    if (service_triplet > 0)
    {
        system_flags = sqlite3_column_int64(sql_stmt, SERVICE_SELECT_COL_FLAGS);

        /* Assigning Channel number */
        serv_info->actual_channel_num = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_LCN);
        serv_info->pseudo_ch = serv_info->actual_channel_num;

        /* Assigning service locator */
        serv_info->serv_locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
        DP_GET_SERVICE_REF(service_triplet, (&(serv_info->serv_locator.loc.srv_ref)));

        /* Assigning service type */
        serv_info->serv_type = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_TYPE);

        /* Assigning service flags */
        serv_info->serv_info.eitsc_flag = ((system_flags & BIT_EIT_SCH_AVAIL)>0?1:0);
        serv_info->serv_info.eitpf_flag = ((system_flags & BIT_EIT_PF_AVAIL)>0?1:0);
        serv_info->serv_info.free_ca_mode = ((system_flags & BIT_FREE_CA_MODE)>0?1:0);
        serv_info->serv_info.running_status = ((system_flags & BIT_RUNNING_STATUS)>>3);

        if (system_flags & SYSTEMFLAGS_BITMASK_GENERAL_SERVICE)
        {
            serv_info->serv_locator.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_SI;
            serv_info->serv_locator.extra_info.cache_info.cache_index = 0;
        }
        else if (system_flags & BIT_IN_3RD_PARTY_PERSIST_SERVICE)
        {
            serv_info->serv_locator.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_STORED;
            serv_info->serv_locator.extra_info.cache_info.cache_index = 0;
        }
        else if (system_flags & BIT_IN_3RD_PARTY_SCAN)
        {
            serv_info->serv_locator.extra_info.cache_info.cache_type = LOCATOR_CACHE_TYPE_DVB_FTA_SEARCH;
            serv_info->serv_locator.extra_info.cache_info.cache_index = 0;
        }

        GetGenreInfoFromString((BYTE *)sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_GENRE_LIST),
                BYTES_SERVICE_GENRE_LEN,
                serv_info->service_genre.genre_list,
                &(serv_info->service_genre.genre_list_size));

        if ('\0' != sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_BLOCKED))
        {
            serv_info->serv_user_info = USER_INFO_BLOCKED_MASK;
        }

        if (((system_flags & BIT_IN_3RD_PARTY_SCAN) > 0)
            || ((system_flags & BIT_IN_3RD_PARTY_PERSIST_SERVICE) > 0)
            || ((system_flags & SYSTEMFLAGS_BITMASK_GENERAL_SERVICE) > 0))
        {
            serv_info->serv_user_info |= USER_INFO_SERVICE_AVAILABLE;
        }

        /* Assigning delivery type/mask */
        serv_info->hybrid_serv_info.delivery_type = sqlite3_column_int(
                                sql_stmt, SERVICE_SELECT_COL_DELIVERY_TYPE);

        /* Assigning the proper IP delivery tag for SERVICE_DELIVERY_TYPE_IP_EX */
        if (SERVICE_DELIVERY_TYPE_IP_EX == serv_info->hybrid_serv_info.delivery_type)
        {
            serv_info->hybrid_serv_info.delivery_type = SERVICE_DELIVERY_TYPE_IP;
        }
        serv_info->hybrid_serv_info.delivery_sub_type = sqlite3_column_int(
                                sql_stmt, SERVICE_SELECT_COL_DELIVERY_SUB_TYPE);

        if ((serv_info->hybrid_serv_info.delivery_sub_type == SERVICE_DEL_SUB_TYPE_ABR) &&
            (sqlite3_column_bytes(sql_stmt, SERVICE_SELECT_COL_DELIVERY_INFO)!=0))
        {
			parseServiceDeliveryInfoFromJson((char *)sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_DELIVERY_INFO),
                                    &service_delivery);
		
            switch(service_delivery.delivery_info.abr_delivery.abr_mode)
            {
            case HLSABR:
            serv_info->hybrid_serv_info.delivery_sub_type_mode = SERVICE_DEL_ABR_MODE_HLS;
                break;
            case NDSABR:
            serv_info->hybrid_serv_info.delivery_sub_type_mode = SERVICE_DEL_ABR_MODE_NDS;
                break;
            case SMOOTHABR:
            serv_info->hybrid_serv_info.delivery_sub_type_mode = SERVICE_DEL_ABR_MODE_SMOOTH;
                break;
            case MPEGDAHABR:
            serv_info->hybrid_serv_info.delivery_sub_type_mode = SERVICE_DEL_ABR_MODE_MPEGDASH;
                break;
            default:
            EPGE_ERROR_DBG(("Undefined abr mode received  [%d]",service_delivery.delivery_info.abr_delivery.abr_mode));
                break;
            }
			   
        }
        /*
         * Storing the delivery_type in LOCATOR itself to use in
         * other places without further query */
        serv_info->serv_locator.extra_info.cache_info.cache_index =
                        serv_info->hybrid_serv_info.delivery_type;

        /*
         * IMPORTANT: hybrid_serv_info.alternate_index is not filled
         * Instead use DBUTIL_GetAlternateServiceLocator()
         */

        if (system_flags & BIT_SERVICE_HYBRID)
        {
            serv_info->hybrid_serv_info.delivery_type_mask = HYBRID_SERVICE;
        }
        else
        {
            serv_info->hybrid_serv_info.delivery_type_mask |=
                serv_info->hybrid_serv_info.delivery_type;
        }

        GetFavouriteInfoFromString(
            (BYTE *)sqlite3_column_text(sql_stmt, SERVICE_SELECT_COL_FAV_USER_ID_LIST),
            &(serv_info->serv_user_info));

        serv_info->serv_locator.origin_type = ORIGIN_TYPE_LOCAL;
    }
    EPGE_DBG(("GetServiceInfo: ch_no[%u] system_flags[%llu] "
        "cache_type[%d] identifier[%s]", serv_info->actual_channel_num,
        system_flags, serv_info->serv_locator.extra_info.cache_info.cache_type,
        serv_info->serv_locator.content_identifier));
}

static void GetServiceExtendedInfo(_in_ sqlite3_stmt *sql_stmt,
        _out_ EXTENDED_DVB_SERVICE_INFO *ext_service_info)
{
    UBYTE *text_field = NULL;
    USHORT  str_length = 0;

    if (NULL != ext_service_info)
    {
        if (NULL != ext_service_info->title)
        {
            text_field = (UBYTE *)sqlite3_column_text(sql_stmt,
                                        SERVICE_SELECT_COL_NAME);
            if (NULL != text_field)
            {
                str_length = sqlite3_column_bytes(sql_stmt, SERVICE_SELECT_COL_NAME);
                str_length = (str_length >= ext_service_info->title_length) ?
                                (ext_service_info->title_length - 1) : str_length;

                memcpy(ext_service_info->title, text_field, str_length);
                ext_service_info->title[str_length] = '\0';

                EPGE_DBG(("GetServiceExtendedInfo: service_name[%s] length[%d]",
                        ext_service_info->title, str_length));
            }
        }

        if (NULL != ext_service_info->provider)
        {
            text_field = (UBYTE *)sqlite3_column_text(sql_stmt,
                                        SERVICE_SELECT_COL_PROVIDER);
            if (NULL != text_field)
            {
                str_length = sqlite3_column_bytes(sql_stmt,
                                    SERVICE_SELECT_COL_PROVIDER);
                str_length = (str_length >= ext_service_info->provider_length) ?
                                (ext_service_info->provider_length - 1) : str_length;

                memcpy(ext_service_info->provider, text_field, str_length);
                ext_service_info->provider[str_length] = '\0';

                EPGE_DBG(("GetServiceExtendedInfo: provider_name[%s] length[%d]",
                        ext_service_info->provider, str_length));
            }
        }
    }
}

int DBUTIL_FindItemCallback(FIND_ITEM_CB *cb_data, int argc, char** argv,
        char** azColName)
{
    cb_data->found = TRUE;
    cb_data->index = (USHORT)DB_UTIL_Atoi((UBYTE *)argv[0]);
    return 0;
}

static int GetServiceTripletCallback(sqlite_int64 *triplet,
        int argc, char** argv, char** azColName)
{
    *triplet = DB_UTIL_Atoll((UBYTE *)argv[0]);
    return 0;
}

int DBUTIL_GetListSizeCallback(USHORT *size, int argc, char** argv, char** azColName)
{
    if (NULL != argv[0])
    {
        *size = (USHORT)DB_UTIL_Atoi((UBYTE *)argv[0]);
    }
    return 0;
}

/* Statis functions */
static void GetGenreInfoFromString(_in_ BYTE *genre_str, _in_ USHORT max_size,
        _out_ ULONG *genres, _out_ UBYTE *genres_found)
{
    char word[4] = {0};
    int word_index = 0;
    BOOLEAN done = 0;
    int genre_str_index = 0;

    if (NULL == genre_str)
    {
        return;
    }

    *genres_found = 0;
    while (done != 1)
    {
        if ((*(genre_str + genre_str_index) == ',') ||
            (*(genre_str + genre_str_index) == '\0'))
        {
            word[word_index] = '\0';
            if (max_size < (*genres_found) + 1)
            {
                break;
            }
            genres[*genres_found] = (USHORT)DB_UTIL_Atoi((UBYTE *)word);
            *genres_found = *genres_found+1;
            word_index = 0;
        }
        else
        {
            word[word_index++] = *(genre_str + genre_str_index);
        }
        if (*(genre_str + genre_str_index) == '\0')
        {
            done = 1;
        }
        else
        {
            genre_str_index++;
        }
    }
}

static void GetFavouriteInfoFromString(_in_ BYTE *fav_str, _out_ USHORT *fav)
{
#define GET_FAV_INFO_LEN                (5)
    UBYTE word[GET_FAV_INFO_LEN] = {0};
    USHORT word_index = 0;
    USHORT fav_str_index = 0;
    USHORT user_id = 0;
    BOOLEAN done = 0;

    if (NULL == fav_str)
    {
        return;
    }

    while ((done != 1) && (GET_FAV_INFO_LEN > word_index))
    {
        if ((*(fav_str + fav_str_index) == ',') ||
            (*(fav_str + fav_str_index) == '\0'))
        {
            word[word_index] = '\0';
            user_id = (USHORT)DB_UTIL_Atoi(word);

            switch(user_id)
            {
            case 0:
                *fav |= USER_INFO_FAV_ID_0_MASK;
                break;
            case 1:
                *fav |= USER_INFO_FAV_ID_1_MASK;
                break;
            case 2:
                *fav |= USER_INFO_FAV_ID_2_MASK;
                break;
            case 3:
                *fav |= USER_INFO_FAV_ID_3_MASK;
                break;
            case 4:
                *fav |= USER_INFO_FAV_ID_4_MASK;
                break;
            case 0xfd:
                *fav |= USER_INFO_FAV_ID_ALL_MASK;
                break;
            }
            word_index = 0;
        }
        else
        {
            word[word_index++] = *(fav_str+fav_str_index);
        }

        if (*(fav_str + fav_str_index) == '\0')
        {
            done = 1;
        }
        else
        {
            fav_str_index++;
        }
    }
}

static STATUS UpdateSLMForAddItem(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record)
{
    STATUS status = ERROR;

    if (!(IS_MANUAL_LIST(slm_record->list_type, slm_record->list_sub_type)))
    {
        slm_record->list_size += 1;
    }
    slm_record->is_modified = TRUE;
    slm_record->num_valid_service += 1;

    status = SERVICEQUERY_UpdateSLMTable(slm_record);
    EPGE_DBG(("UpdateSLMForAddItem: status[%d]", status));
    return status;
}

static STATUS UpdateSLMForSetItem(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record)
{
    STATUS status = ERROR;

    slm_record->is_modified = TRUE;
    status = SERVICEQUERY_UpdateSLMTable(slm_record);
    EPGE_DBG(("UpdateSLMForSetItem: status[%d]", status));
    return status;
}

static STATUS UpdateSLMForRemoveItem(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record)
{
    STATUS status = ERROR;

    if (!(IS_MANUAL_LIST(slm_record->list_type, slm_record->list_sub_type)))
    {
        slm_record->list_size -= 1;
    }
    slm_record->is_modified = TRUE;
    slm_record->num_valid_service -= 1;

    status = SERVICEQUERY_UpdateSLMTable(slm_record);
    EPGE_DBG(("UpdateSLMForRemoveItem: status[%d]", status));
    return status;
}

static STATUS UpdateSLMForRemoveAllItem(_in_ UBYTE list_id)
{
    STATUS status = ERROR;
    SLM_RECORD slm_record = {0};

    if (OK == DBUTIL_GetListDetailsFromListId(list_id, &slm_record))
    {
        slm_record.is_modified = TRUE;
        slm_record.list_size = slm_record.num_valid_service = 0;

        status = SERVICEQUERY_UpdateSLMTable(&slm_record);
    }
    EPGE_DBG(("UpdateSLMForRemoveAllItem: status[%d]", status));
    return status;
}

static STATUS UpdateSLMForRollback(_in_ UBYTE list_id, _in_ USHORT list_size,
        _in_ USHORT valid_size)
{
    STATUS status = ERROR;
    SLM_RECORD  slm_record = {0};

    if (OK == DBUTIL_GetListDetailsFromListId(list_id, &slm_record))
    {
        slm_record.is_modified = TRUE;
        slm_record.list_size = list_size;
        slm_record.num_valid_service = valid_size;

        status = SERVICEQUERY_UpdateSLMTable(&slm_record);
    }
    EPGE_DBG(("UpdateSLMForRollback: status[%d]", status));
    return status;
}

BOOLEAN DBUTIL_FindService(_in_ FIND_TYPE type, _in_ LOCATOR *locator,
        _in_ SERVICE_CHANNEL_NUM *chan_num, _in_ UBYTE list_id,
        _out_ USHORT *service_index)
{
    STATUS              status = SQLITE_OK;
    SL_STATEMENT_SELECT_TYPE statement_type = SL_STATEMENT_SELECT_MAX;
    BOOLEAN             is_found = FALSE;
    SL_GET_DATA         get_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_FindService"));
    if (NULL == service_index)
    {
        return is_found;
    }

    EPGE_DBG(("DBUTIL_FindService: type[%d] list_id[%d] chan_num[%d]",
        type, list_id, (chan_num != NULL) ? *chan_num : 0));

    if ((FIND_TYPE_SERVICE_LOCATOR == type) && (NULL != locator))
    {
        get_data.service_triplet = DP_GET_SERVICE_TRIPLET(
                            locator->loc.srv_ref.original_network_id,
                            locator->loc.srv_ref.transport_stream_id,
                            locator->loc.srv_ref.service_id);
        if (INVALID_SERVICE_TRIPLET != get_data.service_triplet)
        {
            statement_type = SL_STATEMENT_SELECT_RECPOS_FROM_TRIPLET;
        }
    }
    else if ((FIND_TYPE_CHANNEL_NUMBER == type) && (NULL != chan_num))
    {
        get_data.channel_number = *chan_num;
        statement_type = SL_STATEMENT_SELECT_RECPOS_FROM_LCN;
    }

    if (statement_type != SL_STATEMENT_SELECT_MAX)
    {
        get_data.list_id = list_id;
        status = SERVICEQUERY_GetServiceInfo(statement_type, &get_data);
        if (OK == status)
        {
            is_found = TRUE;
            *service_index = get_data.service_index;
        }
    }
    EPGE_DBG(("DBUTIL_FindService: found[%d] *service_index[%d]",
        is_found, *service_index));
    EPGE_EXIT_DBG(("DBUTIL_FindService"));
    return is_found;
}

SHORT DBUTIL_GetFirstFreeSlot(_in_ UBYTE list_id)
{
    STATUS status = SQLITE_OK;
    SHORT free_slot = -1;

    SL_GET_DATA get_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_GetFirstFreeSlot"));

    get_data.list_id = list_id;
    get_data.channel_number = ILLEGAL_CHANNEL_NUMBER;
    status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_RECPOS_FROM_LCN, &get_data);
    if (OK == status)
    {
        free_slot = get_data.service_index;
    }
    EPGE_DBG(("DBUTIL_GetFirstFreeSlot: status: %d free_slot: %d", status, free_slot));
    EPGE_EXIT_DBG(("DBUTIL_GetFirstFreeSlot"));
    return free_slot;
}

STATUS DBUTIL_DeFragmentServiceList(_in_ UBYTE list_id)
{
    STATUS status = ERROR;
    SLM_RECORD slm_record = {0};

    EPGE_ENTRY_DBG(("DBUTIL_DeFragmentServiceList"));

    if (OK == DBUTIL_GetListDetailsFromListId(list_id, &slm_record))
    {
        switch (slm_record.list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                if (EPG_SERVICE_LIST_TYPE_MANUAL == slm_record.list_type)
                {
                    status = DeFragmentFavoriteList(list_id, &slm_record);
                }
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                 EPGE_DBG(("DBUTIL_DeFragmentServiceList: FEATURE Not supported "));
                 break;

            default:
                EPGE_ERROR_DBG(("DBUTIL_DeFragmentServiceList::List category does not match"));
                break;
        }
        if (OK == status)
        {
            /* Set the is_modified field as data got changed */
            slm_record.is_modified = TRUE;
            status = SERVICEQUERY_UpdateSLMTable(&slm_record);
            EPGE_DBG(("DBUTIL_DeFragmentServiceList: UpdateEntry: status[%d]", status));
        }
    }
    EPGE_DBG(("DBUTIL_DeFragmentServiceList: status[%d]", status));
    EPGE_EXIT_DBG(("DBUTIL_DeFragmentServiceList"));
    return status;
}

STATUS DBUTIL_MoveService(_in_ UBYTE list_id,
        _in_ USHORT from_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;
    SLM_RECORD slm_record = {0};

    EPGE_ENTRY_DBG(("DBUTIL_MoveService"));

    if (OK == DBUTIL_GetListDetailsFromListId(list_id, &slm_record))
    {
        switch (slm_record.list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
            {
                status = MoveService(list_id, from_index, to_index);
            }
                break;
            default:
                EPGE_ERROR_DBG(("DBUTIL_MoveService::List category does not match"));
                break;
        }
        if (OK == status)
        {
            /* Set the is_modified field as data got changed */
            slm_record.is_modified = TRUE;
            status = SERVICEQUERY_UpdateSLMTable(&slm_record);
            EPGE_DBG(("DBUTIL_MoveService: UpdateEntry: status[%d]", status));
        }
    }
    EPGE_DBG(("DBUTIL_MoveService: status[%d]", status));
    EPGE_EXIT_DBG(("DBUTIL_MoveService"));
    return status;
}

STATUS DBUTIL_SwapService(_in_ UBYTE list_id,
        _in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;
    SLM_RECORD slm_record = {0};

    EPGE_ENTRY_DBG(("DBUTIL_SwapService"));
    if (OK == DBUTIL_GetListDetailsFromListId(list_id, &slm_record))
    {
        switch (slm_record.list_category)
        {
            case EPG_SERVICE_LIST_CATEGORY_FAVOURITE:
            {
                status = SwapFavoriteServices(list_id, index1, index2);
            }
                break;

            case EPG_SERVICE_LIST_CATEGORY_BLOCK:
                 EPGE_DBG(("DBUTIL_SwapService: FEATURE Not supported"));
                 break;

            case EPG_SERVICE_LIST_CATEGORY_OTHER_NETWORK_STORED:
            case EPG_SERVICE_LIST_CATEGORY_PROFILE_SERVICES:
                 EPGE_DBG(("DBUTIL_SwapService: TO BE Implemented"));
                break;

            default:
                EPGE_ERROR_DBG(("DBUTIL_SwapService::List category does not match"));
                break;
        }
        if (OK == status)
        {
            /* Set the is_modified field as data got changed */
            slm_record.is_modified = TRUE;
            status = SERVICEQUERY_UpdateSLMTable(&slm_record);
            EPGE_DBG(("DBUTIL_SwapService: UpdateEntry: status[%d]", status));
        }
    }
    EPGE_DBG(("DBUTIL_SwapService: status[%d]", status));
    EPGE_EXIT_DBG(("DBUTIL_SwapService"));
    return status;
}

STATUS DBUTIL_GetLCNAtIndex(_in_ UBYTE list_id, _in_ USHORT service_index,
        _out_ SERVICE_CHANNEL_NUM *channel_num)
{
    STATUS status = SQLITE_OK;
    SL_GET_DATA get_data = {0};

    EPGE_ENTRY_DBG(("DBUTIL_GetLCNAtIndex"));

    if (NULL != channel_num)
    {
        get_data.list_id = list_id;
        get_data.rec_pos = REC_POS_FROM_SERV_INDEX(service_index);
        status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_ITEM, &get_data);
        if (OK == status)
        {
            *channel_num = get_data.channel_number;
        }
        EPGE_DBG(("DBUTIL_GetLCNAtIndex: status[%d] *channel_num[%d]",
                status, *channel_num));
    }
    EPGE_EXIT_DBG(("DBUTIL_GetLCNAtIndex"));
    return status;
}

static STATUS DeFragmentFavoriteList(_in_ UBYTE list_id, _in_ SLM_RECORD *slm_record)
{
    STATUS status = ERROR;
    USHORT  fav_index = 0;
    USHORT rec_pos = 1;
    USHORT  last_valid_item = 0;
    SHORT   first_invalid_item = 0;
    SL_GET_DATA get_data = {0};
    SL_UPDATE_DATA update_data = {0};

    EPGE_DBG(("DeFragmentFavoriteList: list_id[%d]", list_id));

    get_data.list_id = list_id;
    get_data.channel_number = SERVICE_LIST_GET_ALL_VALID_ENTRIES;
    status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_LIST_SIZE,
                                         &get_data);
    EPGE_DBG(("DeFragmentFavoriteList: Get all data, status[%d] size[%d] "
        "last_rec_pos[%d]", status, get_data.list_size, get_data.rec_pos));
    /* Proceed if holes found in the list */
    if ((OK == status) && (get_data.list_size != get_data.rec_pos))
    {
        last_valid_item = get_data.rec_pos;

        /* Get first invalid entry and override with the next valid entry */
        first_invalid_item = DBUTIL_GetFirstFreeSlot(list_id);
        EPGE_DBG(("DeFragmentFavoriteList: first_invalid_item[%d]",
                first_invalid_item));

        rec_pos = REC_POS_FROM_SERV_INDEX(first_invalid_item);
        update_data.list_id = list_id;

        /* Loop between first_invalid_item and last_valid_item and move invalid to last */
        for (fav_index = rec_pos + 1;
             fav_index <= last_valid_item;
             fav_index ++)
        {
            get_data.rec_pos = fav_index;
            if ((OK == SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_ITEM,
                    &get_data)) && (get_data.channel_number != ILLEGAL_CHANNEL_NUMBER))
            {
                update_data.channel_number = get_data.channel_number;
                update_data.service_triplet = get_data.service_triplet;
                update_data.rec_pos_from = rec_pos;
                status = SERVICEQUERY_UpdateSLTable(
                                    SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                                    &update_data);
                EPGE_DBG(("DeFragmentFavoriteList: updating LCN[%d] from[%d] "
                    "to[%d]", update_data.channel_number, fav_index, rec_pos));
                rec_pos ++;
            }
        }

        EPGE_DBG(("DeFragmentFavoriteList: trying to reset from recpos %d to %d",
                rec_pos, last_valid_item));

        /* Reset valid channels to invalid after its moved up */
        for (fav_index = rec_pos;
             fav_index <= last_valid_item;
             fav_index ++)
        {
            update_data.channel_number = ILLEGAL_CHANNEL_NUMBER;
            update_data.service_triplet = INVALID_SERVICE_TRIPLET;
            update_data.rec_pos_from = fav_index;
            status = SERVICEQUERY_UpdateSLTable(
                                SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                                &update_data);
        }
    }
    EPGE_DBG(("DeFragmentFavoriteList: status[%d]", status));
    return status;
}

static STATUS SwapFavoriteServices(_in_ UBYTE list_id,
        _in_ USHORT index1, _in_ USHORT index2)
{
    STATUS status = ERROR;
    sqlite3_int64 triplet_at_index1 = INVALID_SERVICE_TRIPLET;
    sqlite3_int64 triplet_at_index2 = INVALID_SERVICE_TRIPLET;
    USHORT lcn_at_index1 = 0;
    USHORT lcn_at_index2 = 0;

    SL_GET_DATA get_data = {0};
    SL_UPDATE_DATA update_data = {0};

    EPGE_DBG(("SwapFavoriteServices: list_id[%d] index1[%d] index2[%d]",
            list_id, index1, index2));

    get_data.list_id = list_id;

        /* Get the LCN and Service Triplet from the first index */
    get_data.rec_pos = index1;
    status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_ITEM, &get_data);
    if(OK == status)
    {
        lcn_at_index1 = get_data.channel_number;
        triplet_at_index1 = get_data.service_triplet;
    }

        /* Get the LCN and Service Triplet from the second index */
    get_data.rec_pos = index2;
    status = SERVICEQUERY_GetServiceInfo(SL_STATEMENT_SELECT_ITEM, &get_data);
    if(OK == status)
    {
        lcn_at_index2 = get_data.channel_number;
        triplet_at_index2 = get_data.service_triplet;
    }

        /* Update the LCN and Service Triplet of first one from second index */
    update_data.list_id = list_id;
    update_data.channel_number = lcn_at_index2;
    update_data.service_triplet = triplet_at_index2;
    update_data.rec_pos_from = index1;
    status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                        &update_data);

        /* Update the LCN and Service Triplet of second one from first index */
    update_data.channel_number = lcn_at_index1;
    update_data.service_triplet = lcn_at_index1;
    update_data.rec_pos_from = index2;
    status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_UPDATE_SERVICE,
                        &update_data);
    EPGE_DBG(("SwapFavoriteServices: status[%d]", status));
    return status;
}

static STATUS MoveService(_in_ UBYTE list_id,
        _in_ USHORT from_index, _in_ USHORT to_index)
{
    STATUS status = ERROR;
    USHORT temp_rec_pos = (ILLEGAL_CHANNEL_NUMBER - 1);
    USHORT rec_pos = 0;
    SL_UPDATE_DATA update_data = {0};

    EPGE_DBG(("MoveService: list_id[%d] from_index[%d] to_index[%d]",
            list_id, from_index, to_index));

        /* Keep RecPos of from_index INVALID temporarily */
    update_data.list_id = list_id;
    update_data.rec_pos_from = temp_rec_pos;
    update_data.rec_pos_to = REC_POS_FROM_SERV_INDEX(from_index);
    status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_UPDATE_REC_POS,
                        &update_data);
    EPGE_DBG(("MoveService: Moved to %d from %d",
            temp_rec_pos, REC_POS_FROM_SERV_INDEX(from_index)));

        if (from_index < to_index)
        {
        update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(from_index);
        update_data.rec_pos_to = REC_POS_FROM_SERV_INDEX(to_index);
        status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_DECREMENT_REC_POS, &update_data);
        EPGE_DBG(("MoveService: status[%d]", status));
        }
        else if (from_index > to_index)
        {
            /* Move the RecPos one by downwards */
            for (rec_pos = REC_POS_FROM_SERV_INDEX(from_index);
                    rec_pos > REC_POS_FROM_SERV_INDEX(to_index);
                    rec_pos --)
            {
            update_data.rec_pos_from = rec_pos;
            update_data.rec_pos_to = rec_pos - 1;
            status = SERVICEQUERY_UpdateSLTable(
                                SL_STATEMENT_UPDATE_TYPE_UPDATE_REC_POS,
                                &update_data);
            EPGE_DBG(("MoveService: Moved to %d from %d",
                    rec_pos, (rec_pos - 1)));
            }
        }
        else
        {
        EPGE_DBG(("MoveService: From and To are same"));
        }

        /* Update RecPos of temp_rec_pos to to_index */
    update_data.rec_pos_from = REC_POS_FROM_SERV_INDEX(to_index);
    update_data.rec_pos_to = temp_rec_pos;
    status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_UPDATE_REC_POS,
                        &update_data);
    EPGE_DBG(("MoveService: Moved to %d from %d",
            REC_POS_FROM_SERV_INDEX(to_index), temp_rec_pos));
    return status;
}

static STATUS DeleteServiceListEntries(_in_ UBYTE list_id)
{
    STATUS          status = OK;
    SL_UPDATE_DATA  update_data = {0};

    update_data.list_id = list_id;
    status = SERVICEQUERY_UpdateSLTable(
                        SL_STATEMENT_UPDATE_TYPE_REMOVE_ALL_ENTRY, &update_data);
    EPGE_DBG(("DeleteServiceListEntries: status: %d <Remove All>", status));

    update_data.rec_pos_from = 0; // Reset the recpos
    status = SERVICEQUERY_UpdateSLTable(
                    SL_STATEMENT_UPDATE_TYPE_RESET_RECPOS,
                    &update_data);
    EPGE_DBG(("DeleteServiceListEntries: status: %d <Reset RecPos>", status));
    return status;
}

STATUS DBUTIL_CreateServiceList(
            _in_ DVB_SERVICE_FILTER *serv_list_filter,
            _in_ DVB_SERVICE_REF    *serv_ref_list,
            _in_out_ USHORT         *serv_ref_list_size)
{
    return SERVICEQUERY_GetServiceRefList(serv_list_filter,
                serv_ref_list, serv_ref_list_size);
}

/*
* Function :      DBUTIL_GetStreamCompType
* Description:   Returns the stream content and component type from db based on service
*
*/
STATUS DBUTIL_GetStreamCompType(_in_ LOCATOR *serv_locator, _out_ UBYTE *stream_content, _out_ UBYTE *component_type)
{
     STATUS              status = ERROR;
     DBS_SERVICE_INFO    svc_info = {{0}, 0};
     DBS_GET_SERVICE_INFO_FILTER filter = {{0},0};

     EPGE_ENTRY_DBG(("DBUTIL_GetStreamCompType"));

     /* Currently stream type is not supported in DB */

     if ((NULL != serv_locator) && (NULL != component_type))
     {
         filter.fetch_type_mask = SERVICE_FETCH_MASK_TRIPLET;
         filter.serv_ref = serv_locator->loc.srv_ref;
         if(DP_API_STATUS_OK == DBS_DB_GetServiceInfo(&filter, &svc_info))
         {
             *component_type = svc_info.component_type;
             status = OK;
         }
     }
     EPGE_DBG(("DBUTIL_GetStreamCompType status = %d",status));
     EPGE_EXIT_DBG(("DBUTIL_GetStreamCompType"));
     return status;
}

