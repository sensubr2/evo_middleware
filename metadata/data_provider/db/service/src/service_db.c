/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : Service
*  File Name            : service_db.c
*  Author               : Pravallika Choudhary T
*  Originated           : 22-Aug-2013
*
*  Description          : handlees updation of service database
*
******************************************************************************/
#ifdef __cplusplus

extern "C" {

#endif

/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <nds/xstd.h>

/* General Includes */
#include "type.h"
#include "sqlite3.h"

#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisvm.h"
#include "api_ffs.h"

/* CMCF Includes */
#include "system_common.h"

#include "appbase.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "apirtc.h"

/* Service includes */
#include "dp_common.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_service.h"
#include "service_cfg.h"
#include "service_db_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "event_db.h"
#include "event_internal.h"
#include "dp_internal.h"

/*SafeC Includes*/
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#ifdef ENABLE_FEATURE_ENC
#include "apimdm.h"
#include "enc.h"
#endif

#ifdef SYSTEMD_SUPPORT
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "apiipc.h"
#endif

#define MAX_SQL_QUERY_SIZE                      (256)
#define MAX_SEK_UPDATE_MEDIA_FILED_LENGTH       (512)

#define NEW_DB_SERVICE                          "new_db_service"
#define DEL_TABLE_SERVICE                       "DELETE FROM SERVICE"
#define DEL_TABLE_FAVORITE                      "DELETE FROM FAVORITE"
#define DEL_TABLE_BLOCKED                       "DELETE FROM BLOCKED"
#define DEL_TABLE_GENRE                         "DELETE FROM GENRE"
#define DEL_TABLE_DELIVERY                      "DELETE FROM DELIVERY"
#define CPY_TABLE_SERVICE                       "INSERT INTO SERVICE SELECT * FROM "NEW_DB_SERVICE".SERVICE"
#define CPY_TABLE_FAVORITE                      "INSERT INTO FAVORITE SELECT * FROM "NEW_DB_SERVICE".FAVORITE"
#define CPY_TABLE_BLOCKED                       "INSERT INTO BLOCKED SELECT * FROM "NEW_DB_SERVICE".BLOCKED"
#define CPY_TABLE_GENRE                         "INSERT INTO GENRE SELECT * FROM "NEW_DB_SERVICE".GENRE"
#define CPY_TABLE_DELIVERY                      "INSERT INTO DELIVERY SELECT * FROM "NEW_DB_SERVICE".DELIVERY"
#define ATTACH_SER_DB                           "ATTACH DATABASE"
#define DETACH_SER_DB                           "DETACH DATABASE "NEW_DB_SERVICE""
#define DB_ALIAS_SERVICE_LOGO_TOC               "service_logo_toc"
#define FORM_TRIPLET(onid, tsid, sid) (((unsigned long long)sid << 32) \
    | ((unsigned long long)tsid << 16) | ((unsigned long long)onid))


/* All sqlite database handlees */
static sqlite3      *f_service_db_handles[DB_HANDLE_INDEX_MAX] = {0};

/* All Prepared statements */
static sqlite3_stmt *f_service_prepared_stmts[MAX_SERVICE_STMT_INDEX] = {0};

/* Number of service entries present in cache/transaction */
static USHORT f_num_entry_committed = 0;

/* Internal structure used to hold basic service info */
typedef struct _DBS_BASIC_SERVICE_INFO
{
    SERVICE_REF     serv_ref;                            /* Service reference */
    SERVICE_TYPE    serv_type;                           /* Service type */
    uint32_t        system_flags;                        /* Each bit contains different info */
} DBS_BASIC_SERVICE_INFO;

/* Caches the service logo db file name and path as received during
   DP_EV_RMD_SERVICE_LOGO_DB_UPDATED event handling in DBS_DB_UpdateServiceMediaAndServiceKey */
static DP_PL_RMD_SERVICE_LOGO_DB_UPDATED f_rmd_service_logo = {0};

static SYSTEM_STATUS openDBS(uint32_t db_index);
static sqlite3 * getDBhandle(SERVICE_STMT_HANDLE_INDEX stmt_index);
static SYSTEM_STATUS prepareStatements(void);

static SYSTEM_STATUS stepAndResetStatement(SERVICE_STMT_HANDLE_INDEX stmt_index);

static SYSTEM_STATUS updateOnLanguageChange(void);

static SYSTEM_STATUS updateServiceName(DBS_SERVICE_INFO *service_info);

static SYSTEM_STATUS resetStatement(sqlite3_stmt *sqlite_stmt);

static SYSTEM_STATUS disableOldServiceEit(DBS_DB_SERVICE_TYPE db_service_type,
                                          uint16_t            old_service_count);

static SYSTEM_STATUS updateSystemFlagByLCNCount(DBS_DB_SERVICE_TYPE db_service_type,
                                                uint32_t            system_flag_to_reset,
                                                uint32_t            system_flag_to_set,
                                                uint16_t            lcn_count);

static SYSTEM_STATUS deleteService(DBS_DB_SERVICE_TYPE db_service_type,
                                   bool                is_old_service);

static SYSTEM_STATUS bindServiceNameAndPriceInfo(DBS_SERVICE_INFO *service_info,
                                                sqlite3_stmt    *sql_stmt,
                                                int32_t service_name_bind_index,
                                                int32_t price_info_bind_index);

static SYSTEM_STATUS DBS_DB_AttachDB(char *new_db_path);

static SYSTEM_STATUS UpdateServiceInActiveProfile(SEK_UPDATE_EVENT_TYPE update_event, DP_SEK_CHANNEL_LIST_PL *sek_channel_list_payload);
static int serviceLogoFromTripletCallback(void *pArg, int  num_line, char **parameter_array, char **param);

SYSTEM_STATUS DBS_DB_Init(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
#ifdef SYSTEMD_SUPPORT
    STATUS              status = ERROR;
#endif
    int32_t             sqlite_status = SQLITE_ERROR;
    char *              sqlite_message = NULL;
    uint16_t            loop_index;
    char                *sql_stmt = NULL;

    DBS_DECLARE_FUNCTION("DBS_DB_Init");
    DBS_LOG_FN_ENTRY();

    /* Open Service DB and create handles for Read/Write operation*/
    for (loop_index = 0; loop_index < DB_HANDLE_INDEX_MAX; loop_index++)
    {
        if (!SYSTEM_STATUS_IS_OK(return_status = openDBS(loop_index)))
        {
            DBS_LOG_FATAL(("openDBS(loop_index: %d) failed with 0x%08X",
                    loop_index, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
    }

    if (DP_API_STATUS_OK == return_status)
    {
        #ifdef SYSTEMD_SUPPORT
            status = APINotifySystemd(SD_MW_STATE_SERVICE_DB_READY);
            if(status != OK)
            {
                return_status = DP_API_STATUS_NOT_OK;
            }
        #endif
        /* Create tables of Service DB */
        for (loop_index = 0; loop_index < DB_TABLE_TYPE_MAX; loop_index++)
        {
            switch (loop_index)
            {
                case DB_TABLE_TYPE_SERVICE:
                    sql_stmt = SQL_STMT_CREATE_SERVICE_TBL;
                    break;

                case DB_TABLE_TYPE_GENRE:
                    sql_stmt = SQL_STMT_CREATE_SERVICE_GENRE_TBL;
                    break;

                case DB_TABLE_TYPE_DELIVERY:
                    sql_stmt = SQL_STMT_CREATE_SERVICE_DELIVERY_TBL;
                    break;

                case DB_TABLE_TYPE_FAVORITE:
                    sql_stmt = SQL_STMT_CREATE_FAVORITE_TBL;
                    break;

                case DB_TABLE_TYPE_BLOCKED:
                    sql_stmt = SQL_STMT_CREATE_BLOCKED_TBL;
                    break;

                case DB_TABLE_TYPE_CONNECTED_BLOCKED:
                    sql_stmt = SQL_STMT_CREATE_CONNECTED_BLOCKED_TBL;
                    break;

                default:
                    DBS_LOG_FATAL(("Invalid loop index: %d", loop_index));
                    sql_stmt = NULL;
                    return_status = DP_API_STATUS_NOT_OK;
                    break;
            }

            if (NULL == sql_stmt)
            {
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_service_db_handles[0],
                                                    sql_stmt,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message)))
            {
                DBS_LOG_FATAL(("sqlite3_exec(f_service_db_handles[%d]: 0x%08X, [%s]) " \
                    "failed with 0x%08X [%s]", loop_index, f_service_db_handles[0],
                    sql_stmt, sqlite_status, sqlite_message));
                sqlite3_free(sqlite_message);

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }

        /* Create INDEX for the combination of LCN and Genre of GENRE table */
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                f_service_db_handles[0],
                                                SQL_STMT_INDEX_GENRE_TBL_COMBINED,
                                                NULL,
                                                NULL,
                                                &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, %s) "
                "failed with 0x%08X [%s]", f_service_db_handles[0],
                SQL_STMT_INDEX_GENRE_TBL_COMBINED, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Create INDEX for the LCN of SERVICE table */
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                f_service_db_handles[0],
                                                SQL_STMT_INDEX_SERVICE_TBL,
                                                NULL,
                                                NULL,
                                                &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, %s) "
                "failed with 0x%08X [%s]", f_service_db_handles[0],
                SQL_STMT_INDEX_SERVICE_TBL, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Create INDEX for the LCN of FAVORITE table */
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_service_db_handles[0],
                                                    SQL_STMT_INDEX_FAVORITE_TBL,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(f_service_db_handles[%d]: 0x%08X, [%s]) " \
                    "failed with 0x%08X [%s]", 0, f_service_db_handles[0],
                    SQL_STMT_INDEX_FAVORITE_TBL, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Create INDEX for the LCN of BLOCKED table */
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_service_db_handles[0],
                                                    SQL_STMT_INDEX_BLOCKED_TBL,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(f_service_db_handles[%d]: 0x%08X, [%s]) " \
                    "failed with 0x%08X [%s]", 0, f_service_db_handles[0],
                    SQL_STMT_INDEX_BLOCKED_TBL, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Create INDEX for the LCN of CONNECTED_BLOCKED table */
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_service_db_handles[0],
                                                    SQL_STMT_INDEX_CONNECTED_BLOCKED_TBL,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(f_service_db_handles[%d]: 0x%08X, [%s]) " \
                    "failed with 0x%08X [%s]", 0, f_service_db_handles[0],
                    SQL_STMT_INDEX_BLOCKED_TBL, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Create INDEX for the LCN of GENRE table */
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_service_db_handles[0],
                                                    SQL_STMT_INDEX_GENRE_TBL,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(f_service_db_handles[%d]: 0x%08X, [%s]) " \
                    "failed with 0x%08X [%s]", 0, f_service_db_handles[0],
                    SQL_STMT_INDEX_GENRE_TBL, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        /* Create INDEX for the ServiceTriplet of DELIVERY table */
        else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                                    f_service_db_handles[0],
                                                    SQL_STMT_INDEX_DELIVERY_TBL,
                                                    NULL,
                                                    NULL,
                                                    &sqlite_message)))
        {
            sqlite3_free(sqlite_message);
            DBS_LOG_FATAL(("sqlite3_exec(f_service_db_handles[%d]: 0x%08X, [%s]) " \
                    "failed with 0x%08X [%s]", 0, f_service_db_handles[0],
                    SQL_STMT_INDEX_DELIVERY_TBL, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(return_status = prepareStatements()))
        {
            DBS_LOG_FATAL(("prepareStatements() failed with 0x%08X",
                    return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }
    DBS_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_InsertREFServInfo(
                            DBS_REF_SERVICE_INFO * service_info)
{

    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    DBS_SERVICE_INFO    bat_service_info = {{0}};

    DBS_DECLARE_FUNCTION("DBS_DB_InsertCMDCServInfo");
    DBS_LOG_FN_ENTRY();

    /* For IP services, from REF Server, service triplets are not generated.
        It is to be removed in future.
        For now, network and stream ID are not involved for any processing of IP services,
        hence making it to 0 and assigning LCN to service ID */
    service_info->serv_ref.original_network_id = 0;
    service_info->serv_ref.transport_stream_id = 0;
    service_info->serv_ref.service_id = service_info->pseudo_ch;

    bat_service_info.serv_ref = service_info->serv_ref;
    memcpy(bat_service_info.service_name,service_info->service_name, MAX_SERVICE_NAME);
    bat_service_info.cmdc_service_id = service_info->service_id;
    bat_service_info.cmdc_service_id_length = service_info->service_id_length;
    bat_service_info.pseudo_ch = service_info->pseudo_ch;
    bat_service_info.media_obj = service_info->media_obj;
    bat_service_info.media_obj_length = service_info->media_obj_length;
    bat_service_info.system_flags = service_info->system_flags;
    bat_service_info.delivery_type = service_info->delivery_type;

    /* Insert constraint check */
    if (DP_API_STATUS_INVALID_PARAMETER == (return_status = DBS_DB_BATInsert(&bat_service_info)))
    {
        DBS_LOG_WARN(("Invalid param & BAT insert failed ONID:%u TSID:%u SID:%u",
                                            service_info->serv_ref.original_network_id,
                                            service_info->serv_ref.transport_stream_id,
                                            service_info->serv_ref.service_id));

        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status)))
    {
        DBS_LOG_ERROR(("DBS_DB_BATInsert() failed with 0x%08X",
            return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);

}

SYSTEM_STATUS DBS_DB_BATUpdate(DBS_SERVICE_INFO *service_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];

    DBS_DECLARE_FUNCTION("DBS_DB_BATUpdate");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_TYPE,
                                service_info->serv_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, serv_type: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->serv_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_COMPONENT_TYPE,
                                service_info->component_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, component_type: %d) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->component_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_LCN,
                                service_info->pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->pseudo_ch, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_DISPLAY_ORDER,
                                service_info->display_order)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, display_order: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->display_order, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_DELIVERY_TYPE,
                                service_info->delivery_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, delivery_type: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->delivery_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_RETAIN,
                                RETAIN_FLAGS_BAT_UPDATE)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, retain_flags: 0x%8X) " \
            "failed with 0x%08X", sql_stmt, RETAIN_FLAGS_BAT_UPDATE, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_SET,
                                service_info->system_flags)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flags: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->system_flags, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_info->serv_ref.original_network_id,
                                    service_info->serv_ref.transport_stream_id,
                                    service_info->serv_ref.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->serv_ref.original_network_id,
                service_info->serv_ref.transport_stream_id,
                service_info->serv_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS DBS_DB_AttachDB(char *new_db_path)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    char buffer[MAX_SQL_QUERY_SIZE] = {0};

    DBS_DECLARE_FUNCTION("DBS_DB_AttachDB");
    DBS_LOG_FN_ENTRY();

    /*before attach ensure COMMIT TRANSACTION is called */
    DBS_DB_CommitTransaction(TRUE);
    snprintf(buffer, sizeof(buffer), "%s \"%s\" as %s", ATTACH_SER_DB, new_db_path, NEW_DB_SERVICE);
    return_status = (uint32_t)sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], (char *)buffer, NULL, NULL, NULL);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_UpdateDB(char *new_db_path)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateDB");
    DBS_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], DEL_TABLE_SERVICE, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "DEL_TABLE_SERVICE" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], DEL_TABLE_FAVORITE, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "DEL_TABLE_FAVORITE" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], DEL_TABLE_BLOCKED, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "DEL_TABLE_BLOCKED" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], DEL_TABLE_GENRE, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "DEL_TABLE_GENRE" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], DEL_TABLE_DELIVERY, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "DEL_TABLE_DELIVERY" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != DBS_DB_AttachDB(new_db_path))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "ATTACH_SER_DB" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], CPY_TABLE_SERVICE, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "CPY_TABLE_SERVICE" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], CPY_TABLE_FAVORITE, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "CPY_TABLE_FAVORITE" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], CPY_TABLE_BLOCKED, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "CPY_TABLE_BLOCKED" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], CPY_TABLE_GENRE, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "CPY_TABLE_GENRE" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], CPY_TABLE_DELIVERY, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "CPY_TABLE_DELIVERY" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], DETACH_SER_DB, NULL, NULL, NULL)))
    {
        DBS_LOG_FATAL(("sqlite3_exec failed with "DETACH_SER_DB" STATUS[%d]"
            "ERRMSG[%s]", sqlite_status,
            sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        DBS_LOG_INFO1(("return_status: %d", return_status));
    }

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_UpdateSDTInfo(DBS_SERVICE_INFO *service_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];
    USHORT          provider_length = 0;

    APIStrLen((const UBYTE *)service_info->service_provider, &provider_length);

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateSDTInfo");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(DP_API_STATUS_OK != bindServiceNameAndPriceInfo(service_info, sql_stmt, SERVICE_COL_UPDATE_NAME, SERVICE_COL_UPDATE_PRICE))
    {
        DBS_LOG_FATAL(("bindServiceNameAndPriceInfo failed, service_info->service_name: [%s]) ", service_info->service_name));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_UPDATE_PROVIDER,
                                (const char*)service_info->service_provider,
                                (int)provider_length,
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_provider: [%s]) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->service_provider, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_RETAIN,
                                RETAIN_FLAGS_SDT_UPDATE)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, retain_flags: 0x%08X) " \
            "failed with 0x%08X", sql_stmt, RETAIN_FLAGS_SDT_UPDATE, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_SET,
                                service_info->system_flags)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flags: 0x%08X) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->system_flags, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_EPG_INFO_BIT,
                                service_info->epg_info_bit)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, epg_info_bit: 0x%08X) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->epg_info_bit, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_COMPONENT_TYPE,
                                service_info->component_type)))
    {
         DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, epg_info_bit: 0x%08X) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->component_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_info->serv_ref.original_network_id,
                                    service_info->serv_ref.transport_stream_id,
                                    service_info->serv_ref.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->serv_ref.original_network_id,
                service_info->serv_ref.transport_stream_id,
                service_info->serv_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (NULL != service_info->app_info_obj &&
             SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_UPDATE_APP_INFO,
                                (const char*)service_info->app_info_obj,
                                service_info->app_info_obj_length,
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, app_info: [0x%x] app_info_len: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->app_info_obj, service_info->app_info_obj_length, sqlite_status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    if (NULL != service_info->app_info_obj)
    {
        service_info->app_info_obj_length = 0U;
        DP_Free(service_info->app_info_obj);
        service_info->app_info_obj = NULL;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS disableOldServiceEit(DBS_DB_SERVICE_TYPE db_service_type,
                                          uint16_t            old_service_count)
{
    SYSTEM_STATUS           return_status   = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           local_status    = DP_API_STATUS_NOT_OK;
    int32_t                 sqlite_status   = SQLITE_ERROR;
    sqlite_int64            service_triplet = 0;
    sqlite3_stmt            *sqlite_stmt    = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
    uint32_t                system_flag     = 0;
    STATUS                  status          = ERROR;
    DBS_BASIC_SERVICE_INFO  *old_serv_info  = NULL;
    uint16_t                num_service     = 0;
    uint16_t                serv_loop       = 0;

    DBS_DECLARE_FUNCTION("disableOldServiceEit");

    if (NULL == sqlite_stmt)
    {
        DBS_LOG_ERROR(("Statement is NULL"));
    }
    else if ((db_service_type != DBS_DB_SERVICE_TYPE_SAT) &&
                (db_service_type != DBS_DB_SERVICE_TYPE_IP))
    {
        DBS_LOG_ERROR(("Invalid db_service_type[%d]", db_service_type));
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        system_flag = DBS_DB_GetSystemFlagFromDBServiceType(db_service_type);
        system_flag |= (db_service_type == DBS_DB_SERVICE_TYPE_SAT) ?
                            BIT_EIT_ENABLE_STATUS_SAT : BIT_EIT_ENABLE_STATUS_IP;
        DBS_LOG_INFO3(("system_flag = 0x%8x", system_flag));

        old_serv_info = (DBS_BASIC_SERVICE_INFO *)DP_Malloc(old_service_count *
                                sizeof(DBS_BASIC_SERVICE_INFO));
        if (NULL != old_serv_info)
        {
            memset(old_serv_info,
                   0x00,
                   old_service_count * sizeof(DBS_BASIC_SERVICE_INFO));

            DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sqlite_stmt)))
            {
                DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                               sqlite_stmt));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                    sqlite_stmt, SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_SET, system_flag)))
            {
                DBS_LOG_ERROR(("Failed to bind int to stmt[%p], @ index[%d], val[%d]",
                               sqlite_stmt, 1, system_flag));
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                    sqlite_stmt, SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_NOT_SET, BIT_SERVICE_NEW)))
            {
                DBS_LOG_ERROR(("Failed to bind int to stmt[%p], @ index[%d], val[%d]",
                               sqlite_stmt, 2, BIT_SERVICE_NEW));
            }
            else
            {
                return_status = DP_API_STATUS_OK;
                while ((num_service < old_service_count) &&
                       (SQLITE_ROW == (sqlite_status = sqlite3_step(sqlite_stmt))))
                {
                    service_triplet = sqlite3_column_int64(sqlite_stmt, SERVICE_SELECT_COL_TRIPLET);
                    old_serv_info[num_service].serv_type = sqlite3_column_int(sqlite_stmt, SERVICE_SELECT_COL_TYPE);

                    DP_GET_SERVICE_REF(service_triplet,
                                (&old_serv_info[num_service].serv_ref));

                    num_service ++;
                }
            }
            if ((SQLITE_DONE != sqlite_status) && (SQLITE_OK != sqlite_status))
            {
                DBS_LOG_ERROR(("sqlite3_step(stmt handle: 0x%08X) failed with 0x%08X",
                               sqlite_stmt, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }

            /* reset statement */
            local_status = resetStatement(sqlite_stmt);
            if (!SYSTEM_STATUS_IS_OK(local_status))
            {
                DBS_LOG_ERROR(("ResetPreparedStmt(stmt indx[%d] handle: 0x%08X) FAILED\n" \
                               "Ignoring error....",
                               STMT_INDEX_GET_SERVICE_INFO, sqlite_stmt));
            }
            DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

            DBS_LOG_INFO1(("Num old services[%d]", num_service));

            /* Disable EIT for all old services */
            for (serv_loop = 0; serv_loop < num_service; serv_loop ++)
            {
                /* Disabling EIT collection will also delete events from event DB */
                if (SRVC_TYPE_NVOD_REFERENCE == old_serv_info[serv_loop].serv_type)
                {
                    status = APIDisableEitService(
                                    &old_serv_info[serv_loop].serv_ref, EIT_REF);
                }
#ifdef ENABLE_SKEVT_B_SCHEDULE
                else if (SRVC_TYPE_BROADCASTER_DOWNLOAD == old_serv_info[serv_loop].serv_type)
                {
                    continue;
                }
#endif
                else
                {
                    status = APIDisableEitService(
                                    &old_serv_info[serv_loop].serv_ref, EIT_SCHED);
                }
                if ((OK != status) && (EIT_SERVICE_NOT_ENABLED != status))
                {
                    DBS_LOG_ERROR(("Eit collection disabled for service [0x%04x.0x%04x.0x%04x]",
                                   old_serv_info[serv_loop].serv_ref.original_network_id,
                                   old_serv_info[serv_loop].serv_ref.transport_stream_id,
                                   old_serv_info[serv_loop].serv_ref.service_id));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
            }
            DP_Free(old_serv_info);
        }
    }
    return (return_status);
}

bool  DBS_DB_IsServiceTypeMatched(const SERVICE_REF *service_ref, DBS_DB_SERVICE_TYPE service_type)
{
    SYSTEM_STATUS   local_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
    int32_t         sqlite_status = SQLITE_ERROR;
    int32_t         system_flags = 0;
    bool            is_service_type_found = FALSE;

    DBS_DECLARE_FUNCTION("DBS_DB_IsServiceTypeMatched");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    if ((NULL == sql_stmt) || (service_ref == NULL))
    {
        DBS_LOG_ERROR(("Statement is NULL for 'STMT_INDEX_GET_SERVICE_INFO' or input is invalid"));
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                SERVICE_SELECT_BIND_INDEX_TRIPLET,
                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                    service_ref->original_network_id,
                    service_ref->transport_stream_id,
                    service_ref->service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X",
                sql_stmt,
                service_ref->original_network_id,
                service_ref->transport_stream_id,
                service_ref->service_id, sqlite_status));
    }
    else
    {
        sqlite_status = sqlite3_step(sql_stmt);
        if (SQLITE_ROW == sqlite_status)
        {
            system_flags = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_FLAGS);
            switch (service_type)
            {
                case DBS_DB_SERVICE_TYPE_IP:
                    if ((system_flags & BIT_SERVICE_IN_IP) == BIT_SERVICE_IN_IP)
                    {
                        is_service_type_found = TRUE;
                    }
                    break;
                case DBS_DB_SERVICE_TYPE_SAT:
                    if ((system_flags & BIT_SERVICE_IN_BAT) == BIT_SERVICE_IN_BAT)
                    {
                       is_service_type_found = TRUE;
                    }
                    break;
                default:
                    break;
            }
        }
        local_status = resetStatement(sql_stmt);
        if (!SYSTEM_STATUS_IS_OK(local_status))
        {
            DBS_LOG_ERROR(("ResetPreparedStmt(stmt indx[%d] handle: 0x%08X) FAILED\n" \
                           "Ignoring error....",
                           STMT_INDEX_GET_SERVICE_INFO, sql_stmt));
        }
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

    DBS_LOG_FN_EXIT(is_service_type_found);
    return (is_service_type_found);
}

SYSTEM_STATUS DBS_DB_SetAllServicePriority(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_SetAllServicePriority");
    DBS_LOG_FN_ENTRY();

    /* Set BIT_SERVICE_PRIMARY for all services */
    return_status = DBS_DB_UpdateSystemFlag(IGNORE_DB_SERVICE_TYPE,
                        IGNORE_SERVICE_TRIPLET,
                        IGNORE_FLAG_RESET,
                        BIT_SERVICE_PRIMARY);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_SetHybridService(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_SetHybridService");
    DBS_LOG_FN_ENTRY();

    /* Set Hybrid flag where more than 1 LCN present */
    return_status = updateSystemFlagByLCNCount(IGNORE_DB_SERVICE_TYPE,
                            IGNORE_FLAG_RESET, BIT_SERVICE_HYBRID, 2);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

#ifdef ENABLE_FEATURE_ENC
SYSTEM_STATUS DBS_DB_UpdateServiceMediaAndServiceKey(void * payload)
{
    SYSTEM_STATUS                       return_status = DP_API_STATUS_NOT_OK;
    DP_PL_RMD_SERVICE_LOGO_DB_UPDATED   *service_logo = NULL;
    UBYTE                               temp_buffer[SRV_QUERY_SIZE_1024] = {0};
    char                                path_buffer[SRV_QUERY_SIZE_256] = {0};
    char                                service_db[SRV_QUERY_SIZE_128] = {0};
    int32_t                             sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateServiceMediaAndServiceKey");
    DBS_LOG_FN_ENTRY();


    if (NULL == payload)
    {
        DBS_LOG_ERROR(("Payload is NULL"));
        return return_status;
    }

    do
    {
        /* Attach service_logo.db to service_db */
        service_logo = (DP_PL_RMD_SERVICE_LOGO_DB_UPDATED *)payload;

        if (MDM_ENC_API_ServiceLogoTocSupported())
        {
            /* Update Service logo toc table with the service logo received */
            snprintf((char*)temp_buffer, SRV_QUERY_SIZE_1024, "%s%s",
                    service_logo->db_file_path, service_logo->db_file_name);
            snprintf(service_db,
                    SRV_QUERY_SIZE_128,
                    "%s%s%s",
                    DP_DB_FOLDER_PATH, DP_SERVICE_DB_NAME, DP_DB_EXTENSION);
            MDM_ENC_API_ServiceLogoTocUpdateUrl(temp_buffer, service_db);
        }

        memset_s((void*)temp_buffer, SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);
        sprintf((char*)temp_buffer, "ATTACH DATABASE '%s%s' AS '%s'",
                service_logo->db_file_path, service_logo->db_file_name, DB_IBSI_SERVICE_LOGO_DB_ALIAS);

        snprintf((char*)f_rmd_service_logo.db_file_name, DP_DB_FILE_NAME_LENGTH, "%s", service_logo->db_file_name);
        snprintf((char*)f_rmd_service_logo.db_file_path, DP_DB_FILE_PATH_LENGTH, "%s", service_logo->db_file_path);

        DBS_LOG_INFO1(("Attach DB: [%s]", temp_buffer));

        DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        /* Attach will fail if the transaction in progress */
        DBS_DB_CommitTransaction(TRUE);

        sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], (char*)temp_buffer,
                                                        NULL, NULL, NULL);
        if (OK != sqlite_status)
        {
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
            break;
        }

        /* Update s_media,s_ServiceKey filed of service_db using s_base_url and s_partial_url from service_logo.db */

        /*QUERY : UPDATE SERVICE SET s_Media =( SELECT '[{"mimeType": "image/svg+xml","height": 70,"width": 70,"adult": false,"uri":"'
                 || Service_Logo_Base_Url.s_base_media_url || Service_Logo.s_partial_url || '","type": "inverted"},{
                 "mimeType": "image/svg+xml","height": 70,"width": 70,"adult": false,"uri":"' || Service_Logo_Base_Url.s_base_media_url
                 || Service_Logo.s_partial_url || '","type": "regular"}]' FROM Service_Logo INNER JOIN Service_Logo_Base_Url ON
                 Service_Logo_Base_Url.s_base_media_url_index = Service_Logo.s_base_media_url_index WHERE SERVICE.s_ServiceTriplet =
                 Service_Logo.s_service_triplet),
                 s_ServiceKey = (SELECT s_service_key FROM service_logo
                 WHERE  service.s_servicetriplet = service_logo.s_service_triplet)*/

        memset_s((void*)temp_buffer,SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);

#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
        /*Poster storage in xtvfs; query mechanism has to be http based rather than the file read*/
        sprintf(path_buffer, "%s", DP_POSTER_QUERY_PREFIX);
#else
        ENC_GetStoragePathOfChannelLogoDB(path_buffer);
        /* The path we get from ENC will have a /in the end. We also get a / from HE. So, -1 to compensate for that. */
        path_buffer[strnlen_s(path_buffer, SRV_QUERY_SIZE_256) - 1] = '\0';
#endif
        sprintf((char*)temp_buffer, SQL_STMT_UPDATE_SERVICE_MEDIA_AND_SERVICE_KEY, path_buffer, path_buffer);

        DBS_LOG_INFO1(("Update s_media and s_serviceKey: [%s]", temp_buffer));

        sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], (char*)temp_buffer,
                                                        NULL, NULL, NULL);
        if (OK != sqlite_status)
        {
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
            /* Don't break from here. As attach is success, detach has to be done*/
        }

        /* Detach service_logo.db to service_db */
        memset_s((void*)temp_buffer,SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);
        sprintf((char*)temp_buffer, "DETACH DATABASE '%s'", DB_IBSI_SERVICE_LOGO_DB_ALIAS);

        DBS_LOG_INFO1(("Detach DB: [%s]", temp_buffer));

        sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE], (char*)temp_buffer,
                                                        NULL, NULL, NULL);
        if (OK != sqlite_status)
        {
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
            break;
        }

        return_status = DP_API_STATUS_OK;

    }while(0);

    DBS_DB_BeginTransaction();

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}
#endif
SYSTEM_STATUS DBS_DB_UpdateServiceInActiveProfile(BOOLEAN is_set_service_in_active_profile_bit)
{
    SERVICE_STMT_HANDLE_INDEX sql_stmt_hndl_indx = 0;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateServiceInActiveProfile");
    DBS_LOG_FN_ENTRY();

    if(is_set_service_in_active_profile_bit == TRUE)
    {
        sql_stmt_hndl_indx = STMT_INDEX_SET_SERVICE_IN_ACTIVE_PROFILE;
    }
    else
    {
        sql_stmt_hndl_indx = STMT_INDEX_RESET_SERVICE_IN_ACTIVE_PROFILE;
    }

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    DBS_DB_BeginTransaction();

    if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                            sql_stmt_hndl_indx))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[sql_stmt_hndl_indx],
                return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    DBS_DB_CommitTransaction(TRUE);
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    return return_status;
}

static SYSTEM_STATUS UpdateServiceInActiveProfile(SEK_UPDATE_EVENT_TYPE update_event, DP_SEK_CHANNEL_LIST_PL *sek_channel_list_payload)
{
    sqlite3_stmt *sql_stmt = NULL;
    SERVICE_STMT_HANDLE_INDEX sql_stmt_hndl_indx = 0;
    int32_t sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("UpdateServiceInActiveProfile");
    DBS_LOG_FN_ENTRY();

    sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_IN_ACTIVE_PROFILE_BY_LCN];
    sql_stmt_hndl_indx = STMT_INDEX_UPDATE_SERVICE_IN_ACTIVE_PROFILE_BY_LCN;

    do
    {
        if(NULL == sql_stmt)
        {
            DBS_LOG_ERROR(("Failed to find the SQL statement to execute"));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
        {
            DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt [%p]",
                           sql_stmt));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                                SERVICE_UPDATE_SERVICE_IN_ACTIVE_PROFILE_BIND_INDEX_LCN, (int)sek_channel_list_payload->svc_lcn))))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, lcn_value: %d) " \
                "failed with 0x%08X", sql_stmt, sek_channel_list_payload->svc_lcn, sqlite_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                    sql_stmt_hndl_indx))))
        {
            DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                    sql_stmt, return_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
    }while(0);

    return return_status;
}

static SYSTEM_STATUS handleSekUpdateData(SEK_UPDATE_EVENT_TYPE update_event, DP_SEK_LCN_UPDATE_PL *sek_lcn_array)
{
    int32_t lcn_bind_index = 0;
    sqlite3_stmt *sql_stmt = NULL;
    SERVICE_STMT_HANDLE_INDEX sql_stmt_hndl_indx = 0;
    int32_t sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("handleSekUpdateData");
    DBS_LOG_FN_ENTRY();

    if(update_event == SEK_UPDATE_EVENT_TYPE_SEK)
    {
        DBS_LOG_INFO1(("Update type SEK_UPDATE_EVENT_TYPE_SEK"));
        sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SEK_BY_LCN];
        lcn_bind_index = SERVICE_UPDATE_SEK_BY_LCN_BIND_INDEX_LCN;
        sql_stmt_hndl_indx = STMT_INDEX_UPDATE_SEK_BY_LCN;
    }
    else if(update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
    {
        DBS_LOG_INFO1(("Update type SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI"));
        sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_MEDIA_BY_LCN];
        lcn_bind_index = SERVICE_UPDATE_MEDIA_BY_LCN_BIND_INDEX_LCN;
        sql_stmt_hndl_indx = STMT_INDEX_UPDATE_MEDIA_BY_LCN;
    }

    do
    {
        if(NULL == sql_stmt)
        {
            DBS_LOG_ERROR(("Failed to find the SQL statement to execute"));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
        {
            DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt [%p]",
                           sql_stmt));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }

        if(update_event == SEK_UPDATE_EVENT_TYPE_SEK)
        {
            if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                        SERVICE_UPDATE_SEK_BY_LCN_BIND_INDEX_SEK, sek_lcn_array->update_data.sek_value))))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, sek_value: %d) " \
                    "failed with 0x%08X", sql_stmt, sek_lcn_array->update_data.sek_value, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }

        if ((update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI) &&
                    (sek_lcn_array->update_data.service_logo_url != NULL))
        {
            if(SQLITE_OK != (sqlite_status = sqlite3_bind_text(sql_stmt,
                        SERVICE_UPDATE_MEDIA_BY_LCN_BIND_INDEX_MEDIA, sek_lcn_array->update_data.service_logo_url,
                            strnlen_s(sek_lcn_array->update_data.service_logo_url, MAX_SEK_UPDATE_MEDIA_FILED_LENGTH), SQLITE_TRANSIENT)))
            {
                DBS_LOG_FATAL(("service_logo_url(stmt handle: 0x%08X, sek_lcn_array->update_data.service_logo_url: %s) " \
                    "failed with 0x%08X", sql_stmt, sek_lcn_array->update_data.service_logo_url, sqlite_status));
                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
        }

        if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                                lcn_bind_index, sek_lcn_array->svc_lcn))))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, lcn_value: %d) " \
                "failed with 0x%08X", sql_stmt, sek_lcn_array->svc_lcn, sqlite_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                    sql_stmt_hndl_indx))))
        {
            DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                    sql_stmt, return_status));
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
    }while(0);

    return return_status;
}

static SYSTEM_STATUS handleSekChannelListData(SEK_UPDATE_EVENT_TYPE update_event, DP_SEK_CHANNEL_LIST_PL *sek_channel_list_payload)
{
    sqlite3_stmt *sql_stmt = f_service_prepared_stmts[STMT_INDEX_INSERT_INTO_SERVICE];
    int32_t sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    sqlite_int64    serv_triplet = 0;

    DBS_DECLARE_FUNCTION("handleSekChannelListData");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO1(("Update type SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST"));

    serv_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                        sek_channel_list_payload->serv_ref.original_network_id,
                                        sek_channel_list_payload->serv_ref.transport_stream_id,
                                        sek_channel_list_payload->serv_ref.service_id);
    if(NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Failed to find the SQL statement to execute"));
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt [%p]",
                       sql_stmt));
    }
    else if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                     SERVICE_COL_INSERT_SERVICE_KEY, sek_channel_list_payload->sek_value))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, sek_value: %d) " \
            "failed with 0x%08X", sql_stmt, sek_channel_list_payload->sek_value, sqlite_status));
    }
    else if((NULL != sek_channel_list_payload->service_logo_url ) && SQLITE_OK != (sqlite_status = sqlite3_bind_text(sql_stmt,
                    SERVICE_COL_INSERT_MEDIA, sek_channel_list_payload->service_logo_url,
                        strnlen_s(sek_channel_list_payload->service_logo_url, MAX_SEK_UPDATE_MEDIA_FILED_LENGTH), SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("service_logo_url(stmt handle: 0x%08X, sek_lcn_array->update_data.service_logo_url: %s) " \
            "failed with 0x%08X", sql_stmt, sek_channel_list_payload->service_logo_url, sqlite_status));
    }
    else if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                            SERVICE_COL_INSERT_LCN, sek_channel_list_payload->svc_lcn))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, lcn_value: %d) " \
            "failed with 0x%08X", sql_stmt, sek_channel_list_payload->svc_lcn, sqlite_status));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                        sql_stmt,
                        SERVICE_COL_INSERT_TRIPLET,
                        serv_triplet)))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                sek_channel_list_payload->serv_ref.original_network_id,
                                sek_channel_list_payload->serv_ref.transport_stream_id,
                                sek_channel_list_payload->serv_ref.service_id, sqlite_status));
    }
    else if(SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                        sql_stmt,
                        SERVICE_COL_INSERT_TYPE,
                        sek_channel_list_payload->service_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, delivery_type: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                sek_channel_list_payload->service_type, sqlite_status));
    }
    else if(SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_INSERT_NAME,
                                (const char*)sek_channel_list_payload->service_name,
                                (int)strnlen_s(sek_channel_list_payload->service_name, MAX_SERVICE_NAME),
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_name: [%s]) " \
            "failed with 0x%08X",
                sql_stmt,
                sek_channel_list_payload->service_name, sqlite_status));
    }
    else if(SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                        sql_stmt,
                        SERVICE_COL_INSERT_FLAGS,
                        (uint32_t)DBS_DB_GetSystemFlagFromDBServiceType(sek_channel_list_payload->db_service_type))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, DB service type: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                sek_channel_list_payload->db_service_type, sqlite_status));
    }
    else if((NULL != sek_channel_list_payload->app_info) && SQLITE_OK != (sqlite_status = sqlite3_bind_text(sql_stmt,
                    SERVICE_COL_INSERT_APP_INFO, sek_channel_list_payload->app_info,
                        (int)sek_channel_list_payload->app_info_len, SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("app_info(stmt handle: 0x%08X, sek_lcn_array->update_data.app_info: %s) " \
            "failed with 0x%08X", sql_stmt, sek_channel_list_payload->app_info, sqlite_status));
    }
    else if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                            SERVICE_COL_INSERT_FLAGS_2, sek_channel_list_payload->service_in_active_profile))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, service_in_active_profile: %d) " \
            "failed with 0x%08X", sql_stmt, sek_channel_list_payload->service_in_active_profile, sqlite_status));
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(STMT_INDEX_INSERT_INTO_SERVICE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    return return_status;
}

SYSTEM_STATUS DBS_DB_UpdateMediaAndServiceKeyByLCN(void * payload)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    DP_PL_SERVICE_SEK_UPDATE_BY_LCN *sek_update_payload = NULL;
    DP_SEK_CHANNEL_LIST_PL *sek_channel_list_payload = NULL;
    DP_SEK_LCN_UPDATE_PL *sek_lcn_array = NULL;
    int32_t counter = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateMediaAndServiceKeyByLCN");
    DBS_LOG_FN_ENTRY();

    do
    {
        if (NULL == payload)
        {
            DBS_LOG_ERROR(("Payload is NULL"));
            break;
        }

        sek_update_payload = (DP_PL_SERVICE_SEK_UPDATE_BY_LCN *) *(DP_PL_SERVICE_SEK_UPDATE_BY_LCN **)payload;
        if(sek_update_payload == NULL)
        {
            DBS_LOG_ERROR(("SEK UPDATE Payload is NULL"));
            break;
        }

        if((sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_SEK)
            || (sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
        {
            sek_lcn_array = sek_update_payload->sek_update_data.sek_lcn_array;
            if(sek_lcn_array == NULL)
            {
                DBS_LOG_ERROR(("SEK UPDATE Payload LCN array is NULL"));
                break;
            }
        }
        else if((sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
             || (sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
        {
            sek_channel_list_payload = sek_update_payload->sek_update_data.sek_channel_list_array;
            if(sek_channel_list_payload == NULL)
            {
                DBS_LOG_ERROR(("SEK UPDATE Payload Channel list array is NULL"));
                break;
            }
        }
        else
        {
            DBS_LOG_ERROR(("SEK UPDATE invalid update event"));
            break;
        }

        if(sek_update_payload->number_of_services > 0U)
        {
            DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
            DBS_DB_BeginTransaction();

            for(counter = 0; counter < sek_update_payload->number_of_services; counter++)
            {
                if((sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_SEK)
                    || (sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
                {
                    if(!SYSTEM_STATUS_IS_OK(return_status = handleSekUpdateData(sek_update_payload->update_event, sek_lcn_array)))
                    {
                        DBS_LOG_ERROR(("SEK UPDATE Payload Bindings have failed"));
                        break;
                    }
                    sek_lcn_array++;
                }
                else if(sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
                {
                    if(!SYSTEM_STATUS_IS_OK(return_status = handleSekChannelListData(sek_update_payload->update_event, sek_channel_list_payload)))
                    {
                        DBS_LOG_ERROR(("SEK UPDATE Channel list Bindings have failed"));
                        break;
                    }
                    sek_channel_list_payload++;
                }
                else if(sek_update_payload->update_event == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST)
                {
                    if(!SYSTEM_STATUS_IS_OK(return_status = UpdateServiceInActiveProfile(sek_update_payload->update_event, sek_channel_list_payload)))
                    {
                        DBS_LOG_ERROR(("SEK UPDATE Profile valid Bindings have failed"));
                        break;
                    }
                    sek_channel_list_payload++;
                }
            }

            DBS_DB_CommitTransaction(TRUE);

            DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

            /*Update the result through update_finished callback*/
            if(SYSTEM_STATUS_IS_OK(return_status))
            {
                sek_update_payload->update_finished(SEK_UPDATE_STATUS_SUCCESS, sek_update_payload->user_data);
            }
            else if(counter != 0 && counter < sek_update_payload->number_of_services)
            {
                sek_update_payload->update_finished(SEK_UPDATE_STATUS_PARTIAL_SUCCESS, sek_update_payload->user_data);
            }
            else
            {
                sek_update_payload->update_finished(SEK_UPDATE_STATUS_FAILURE, sek_update_payload->user_data);
            }
        }
    }while(0);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_BATInsert(
                    DBS_SERVICE_INFO * service_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_INSERT_INTO_SERVICE];
    sqlite_int64    serv_triplet = 0;
    int32_t         sqlite_status = SQLITE_ERROR;
    USHORT          provider_length = 0;

    APIStrLen((const UBYTE *)service_info->service_provider, &provider_length);

    DBS_DECLARE_FUNCTION("DBS_DB_BATInsert");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    serv_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_info->serv_ref.original_network_id,
                                    service_info->serv_ref.transport_stream_id,
                                    service_info->serv_ref.service_id);

    /* Set status as OK as it is required for setting cmdc service id case below */
    return_status = DP_API_STATUS_OK;

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_INSERT_INTO_SERVICE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_COL_INSERT_TRIPLET,
                                serv_triplet)))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->serv_ref.original_network_id,
                                service_info->serv_ref.transport_stream_id,
                                service_info->serv_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_INSERT_TYPE,
                                service_info->serv_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, serv_type: %d) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->serv_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_INSERT_COMPONENT_TYPE,
                                service_info->component_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, serv_type: %d) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->component_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_INSERT_LCN,
                                service_info->pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->pseudo_ch, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_INSERT_DISPLAY_ORDER,
                                service_info->display_order)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, display_order: %d) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->display_order, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(DP_API_STATUS_OK != bindServiceNameAndPriceInfo(service_info, sql_stmt, SERVICE_COL_INSERT_NAME, SERVICE_COL_INSERT_PRICE))
    {
        DBS_LOG_FATAL(("bindServiceNameAndPriceInfo failed, service_info->service_name: [%s]) ", service_info->service_name));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_INSERT_DELIVERY_TYPE,
                                service_info->delivery_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, delivery_type: %d) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->delivery_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_INSERT_FLAGS,
                                service_info->system_flags)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flags: 0x%08X) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->system_flags, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (NULL != service_info->cmdc_service_id)
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_INSERT_SERVICE_ID,
                                (const char *)service_info->cmdc_service_id,
                                service_info->cmdc_service_id_length,
                                SQLITE_TRANSIENT)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_id: [%s]) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->cmdc_service_id, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    if (DP_API_STATUS_OK == return_status)
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_INSERT_PROVIDER,
                                (const char*)service_info->service_provider,
                                (int)provider_length,
                                SQLITE_TRANSIENT)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_provider: [%s]) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                service_info->service_provider, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_INSERT_EPG_INFO_BIT,
                                    service_info->epg_info_bit)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, epg_info_bit: %d) " \
                                    "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->epg_info_bit, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_INSERT_DESC_INDEX,
                                    service_info->descriptor_index)))
        {
            DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, descriptor_index: %d) " \
                                    "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->descriptor_index, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if ((NULL != service_info->media_obj) && (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_INSERT_MEDIA,
                                (const char*)service_info->media_obj,
                                service_info->media_obj_length,
                                SQLITE_TRANSIENT))))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, media_obj: [%s]) " \
                                    "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->media_obj, sqlite_status));

            return_status = DP_API_STATUS_NOT_OK;
        }
            else if ((NULL != service_info->drm_attributes_obj) && (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_INSERT_DRM_ATTRIB,
                                (const char*)service_info->drm_attributes_obj,
                                service_info->drm_attributes_obj_length,
                                SQLITE_TRANSIENT))))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, drm_attributes_obj: [%s]) " \
                            "failed with 0x%08X",
                            sql_stmt,
                            service_info->drm_attributes_obj, sqlite_status));

            return_status = DP_API_STATUS_NOT_OK;
        }
        else if ((NULL != service_info->service_equivalence_key) &&
                 (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                    sql_stmt,
                                    SERVICE_COL_INSERT_EQUIVALENCE_KEY,
                                    (const char *)service_info->service_equivalence_key,
                                    service_info->service_equivalence_key_length,
                                    SQLITE_TRANSIENT))))
        {
                DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_equivalence_key: [%s]) " \
                               "failed with 0x%08X",
                                sql_stmt,
                                service_info->service_equivalence_key, sqlite_status));
                    /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    sql_stmt,
                                    SERVICE_COL_INSERT_FLAGS_2,
                                    service_info->system_flags_2)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int64(stmt handle: 0x%08X, system_flags_2: 0x%X) " \
                                    "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->system_flags_2, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_INSERT_DELIVERY_ID,
                                    service_info->delivery_id)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flags_2: 0x%X) " \
                                    "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->delivery_id, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if ((NULL != service_info->app_info_obj) && (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_INSERT_APP_INFO,
                                (const char*)service_info->app_info_obj,
                                service_info->app_info_obj_length,
                                SQLITE_TRANSIENT))))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, app_info_obj: [%s]) " \
                                    "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->app_info_obj, sqlite_status));

            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = stepAndResetStatement(
                                STMT_INDEX_INSERT_INTO_SERVICE);
            /* Insert constraint check */
            if (DP_API_STATUS_INVALID_PARAMETER == return_status)
            {
                DBS_LOG_WARN(("stepAndResetStatement(stmt handle: 0x%08X) return " \
                                        "'DP_API_STATUS_INVALID_PARAMETER'",
                                        sql_stmt));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_INVALID_PARAMETER;
            }
            else if (!SYSTEM_STATUS_IS_OK(return_status))
            {
                DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                                        sql_stmt,
                                        return_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }
    }
    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    if (NULL != service_info->app_info_obj)
    {
        service_info->app_info_obj_length = 0U;
        DP_Free(service_info->app_info_obj);
        service_info->app_info_obj = NULL;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE db_service_type,
                                      sqlite_int64        service_triplet,
                                      uint32_t            system_flag_to_reset,
                                      uint32_t            system_flag_to_set)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateSystemFlag");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if ((NULL == sql_stmt) ||
        ((db_service_type != IGNORE_DB_SERVICE_TYPE) &&
        (db_service_type != DBS_DB_SERVICE_TYPE_SAT) &&
        (db_service_type != DBS_DB_SERVICE_TYPE_IP) &&
        (db_service_type != DBS_DB_SERVICE_TYPE_ONS_SEARCH) &&
        (db_service_type != DBS_DB_SERVICE_TYPE_ONS_STORED)))
    {
        DBS_LOG_ERROR(("Statement not prepared for '%d' or db_service_type %d is"
                " not valid", STMT_INDEX_UPDATE_SERVICE_TABLE, db_service_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((system_flag_to_reset != IGNORE_FLAG_RESET) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    SERVICE_COL_UPDATE_FLAGS_RETAIN, ~system_flag_to_reset))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flag_to_reset: 0x%08X) " \
            "failed with 0x%08X", sql_stmt, ~system_flag_to_reset, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((system_flag_to_set != IGNORE_FLAG_SET) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    SERVICE_COL_UPDATE_FLAGS_SET, system_flag_to_set))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flag_to_set: 0x%08X) " \
            "failed with 0x%08X", sql_stmt, system_flag_to_set, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((service_triplet != IGNORE_SERVICE_TRIPLET) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                    SERVICE_UPDATE_BIND_INDEX_TRIPLET, service_triplet))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, service_triplet: %llu) " \
            "failed with 0x%08X", sql_stmt, service_triplet, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((db_service_type != IGNORE_DB_SERVICE_TYPE) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    SERVICE_UPDATE_BIND_INDEX_FLAGS_WHICH_SET,
                    DBS_DB_GetSystemFlagFromDBServiceType(db_service_type)))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, service_mask: 0x%08X) " \
            "failed with 0x%08X", sql_stmt,
            DBS_DB_GetSystemFlagFromDBServiceType(db_service_type),
            sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS updateSystemFlagByLCNCount(DBS_DB_SERVICE_TYPE db_service_type,
                                                uint32_t            system_flag_to_reset,
                                                uint32_t            system_flag_to_set,
                                                uint16_t            lcn_count)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3_stmt        *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SYSTEM_FLAG_BY_LCN_COUNT];

    DBS_DECLARE_FUNCTION("updateSystemFlagByLCNCount");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SYSTEM_FLAG_BY_LCN_COUNT'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((system_flag_to_reset != IGNORE_FLAG_RESET) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    1, ~system_flag_to_reset))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flag_to_reset: 0x%08X) " \
            "failed with 0x%08X", sql_stmt, ~system_flag_to_reset, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((system_flag_to_set != IGNORE_FLAG_SET) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    2, system_flag_to_set))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flag_to_set: 0x%08X) " \
            "failed with 0x%08X", sql_stmt, system_flag_to_set, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt, 3, lcn_count)))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, lcn_count(%d) " \
            "failed with 0x%08X", sql_stmt, lcn_count, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((db_service_type != IGNORE_DB_SERVICE_TYPE) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    4, DBS_DB_GetSystemFlagFromDBServiceType(db_service_type)))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, service_mask: 0x%08X) " \
            "failed with 0x%08X", sql_stmt,
            DBS_DB_GetSystemFlagFromDBServiceType(db_service_type),
            sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SYSTEM_FLAG_BY_LCN_COUNT))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS bindServiceNameAndPriceInfo(DBS_SERVICE_INFO *service_info,
                                                sqlite3_stmt    *sql_stmt,
                                                int32_t service_name_bind_index,
                                                int32_t price_info_bind_index)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    USHORT          name_length = 0;
    USHORT          price_info_length = 0;
    char            service_name[MAX_SERVICE_NAME];
    char            price_info[MAX_PRICE_INFO];

    DBS_DECLARE_FUNCTION("bindServiceNameAndPriceInfo");
    DBS_LOG_FN_ENTRY();

    if (TRUE == g_dbs_configurations.is_price_info_expected_from_service_name)
    {
        memset_s((void*)service_name,MAX_SERVICE_NAME, 0, MAX_SERVICE_NAME);
        memset_s((void*)price_info,MAX_PRICE_INFO, 0, MAX_PRICE_INFO);
        DBS_UTIL_ParsePriceInfoAndNameFromServiceName(service_info->service_name,
                                                        service_name, price_info, &name_length, &price_info_length);

        if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                        sql_stmt,
                                        service_name_bind_index,
                                        (const char*)service_name,
                                        (int)name_length,
                                        SQLITE_TRANSIENT)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_name: [%s]) " \
                "failed with 0x%08X",
                    sql_stmt,
                    service_name, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                        sql_stmt,
                                        price_info_bind_index,
                                        (const char*)price_info,
                                        (int)price_info_length,
                                        SQLITE_TRANSIENT)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, price_info: [%s]) " \
                "failed with 0x%08X",
                    sql_stmt,
                    price_info, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

    }
    else
    {
        APIStrLen((const UBYTE *)service_info->service_name, &name_length);
        if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                        sql_stmt,
                                        service_name_bind_index,
                                        (const char*)service_info->service_name,
                                        (int)name_length,
                                        SQLITE_TRANSIENT)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_info->service_name: [%s]) " \
                "failed with 0x%08X",
                    sql_stmt,
                    service_name, sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_UpdateCMDCServiceID(
                        char        *cmdc_service_id,
                        ULONG       cmdc_service_id_length,
                        SERVICE_REF service_reference)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateCMDCServiceID");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_INFO1(("cmdc_service_id : %s ",cmdc_service_id));

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_UPDATE_SERVICE_ID,
                                (const char*)cmdc_service_id,
                                cmdc_service_id_length,
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, cmdc_service_id: %s) " \
            "failed with 0x%08X",
                sql_stmt,
                cmdc_service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_reference.original_network_id,
                                    service_reference.transport_stream_id,
                                    service_reference.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X",
                sql_stmt,
                service_reference.original_network_id,
                service_reference.transport_stream_id,
                service_reference.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_UpdateDeliveryType(
                        uint16_t    nw_id,
                        uint16_t    ts_id,
                        uint8_t     delivery_type)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3_stmt        *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE_BY_TRIPLET_MASK];

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateDeliveryType");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE_BY_TRIPLET_MASK'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                                SERVICE_COL_UPDATE_DELIVERY_TYPE, delivery_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, delivery_type: %d) " \
            "failed with 0x%08X", sql_stmt, delivery_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    /* Set priority for all services where BAT field is set */
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                                SERVICE_COL_UPDATE_LAST,
                                TS_ID_MASK | NW_ID_MASK)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int64(stmt handle: 0x%08X, ts_mask: %llu) " \
            "failed with 0x%08X", sql_stmt, TS_ID_MASK | NW_ID_MASK, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                                SERVICE_COL_UPDATE_LAST + 1,
                                DP_GET_SERVICE_TRIPLET(nw_id, ts_id, 0))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int64(stmt handle: 0x%08X, triplet: %llu) " \
            "failed with 0x%08X", sql_stmt,
                DP_GET_SERVICE_TRIPLET(nw_id, ts_id, 0), sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE_BY_TRIPLET_MASK))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_InsertCMDCServInfo(
                            DBS_SERVICE_INFO * service_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_InsertCMDCServInfo");
    DBS_LOG_FN_ENTRY();

    /* Insert constraint check */
    if (DP_API_STATUS_INVALID_PARAMETER == (return_status = DBS_DB_BATInsert(service_info)))
    {
        DBS_LOG_WARN(("Invalid param & BAT insert failed ONID:%u TSID:%u SID:%u",
                                            service_info->serv_ref.original_network_id,
                                            service_info->serv_ref.transport_stream_id,
                                            service_info->serv_ref.service_id));

        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status)))
    {
        DBS_LOG_ERROR(("DBS_DB_BATInsert() failed with 0x%08X",
            return_status));

        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_UpdateCMDCServInfo(DBS_SERVICE_INFO *service_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];
    USHORT          name_length = 0;

    APIStrLen((const UBYTE *)service_info->service_name, &name_length);

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateCMDCServInfo");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_UPDATE_SERVICE_ID,
                                (const char*)service_info->cmdc_service_id,
                                service_info->cmdc_service_id_length,
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, cmdc_service_id: [%s]) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->cmdc_service_id, sqlite_status));
        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_COL_UPDATE_DESCRIPTION,
                                (const char*)service_info->serv_descr,
                                service_info->serv_descr_length,
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, serv_descr: [%s]) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->serv_descr, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
        if (NULL != service_info->media_obj)
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_MEDIA,
                                    (const char*)service_info->media_obj,
                                    service_info->media_obj_length,
                                    SQLITE_TRANSIENT)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, media_obj: [%s]) " \
                    "failed with 0x%08X",
                        sql_stmt,
                        service_info->media_obj, sqlite_status));

                return_status = DP_API_STATUS_NOT_OK;
            }
        }

        if (  (SYSTEM_STATUS_IS_OK(return_status)) &&
              (NULL != service_info->drm_attributes_obj))
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_DRM_ATTRIB,
                                    (const char*)service_info->drm_attributes_obj,
                                    service_info->drm_attributes_obj_length,
                                    SQLITE_TRANSIENT)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, drm_attributes_obj: [%s]) " \
                    "failed with 0x%08X",
                        sql_stmt,
                        service_info->drm_attributes_obj, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }

        if (SYSTEM_STATUS_IS_OK(return_status))
        {
            if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_FLAGS_RETAIN,
                                    RETAIN_FLAGS_CMDC_UPDATE)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, retain_flags: 0x%08X) " \
                    "failed with 0x%08X", sql_stmt, RETAIN_FLAGS_CMDC_UPDATE, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_FLAGS_SET,
                                    service_info->system_flags)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flags: 0x%08X) " \
                    "failed with 0x%08X",
                        sql_stmt,
                        service_info->system_flags, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                        sql_stmt,
                                        SERVICE_COL_UPDATE_NAME,
                                        (const char*)service_info->service_name,
                                        (int)name_length,
                                        SQLITE_TRANSIENT)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_name: [%s]) " \
                    "failed with 0x%08X",
                        sql_stmt,
                        service_info->service_name, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if ((NULL != service_info->service_equivalence_key) &&
                     (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                        sql_stmt,
                                        SERVICE_COL_UPDATE_EQUIVALENCE_KEY,
                                        (const char *)service_info->service_equivalence_key,
                                        service_info->service_equivalence_key_length,
                                        SQLITE_TRANSIENT))))
            {
                    DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, service_equivalence_key: [%s]) " \
                                   "failed with 0x%08X",
                                    sql_stmt,
                                    service_info->service_equivalence_key, sqlite_status));
                    return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_FLAGS_2,
                                    service_info->system_flags_2)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flags_2: %llu) " \
                               "failed with 0x%08X",
                               sql_stmt,
                               service_info->system_flags_2, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_TYPE,
                                    service_info->serv_type)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, s_Type: %u) " \
                               "failed with 0x%08X",
                               sql_stmt,
                               service_info->serv_type, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_LCN,
                                    service_info->pseudo_ch)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, s_LCN: %u) " \
                               "failed with 0x%08X",
                               sql_stmt,
                               service_info->pseudo_ch, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_DISPLAY_ORDER,
                                    service_info->display_order)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, s_DisplayOrder: %u) " \
                               "failed with 0x%08X",
                               sql_stmt,
                               service_info->display_order, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                    sql_stmt,
                                    SERVICE_COL_UPDATE_DELIVERY_TYPE,
                                    service_info->delivery_type)))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, s_DeliveryType: %u) " \
                               "failed with 0x%08X",
                               sql_stmt,
                               service_info->delivery_type, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    sql_stmt,
                                    SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                    (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_info->serv_ref.original_network_id,
                                    service_info->serv_ref.transport_stream_id,
                                    service_info->serv_ref.service_id))))
            {
                DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
                    "failed with 0x%08X",
                        sql_stmt,
                        service_info->serv_ref.original_network_id,
                        service_info->serv_ref.transport_stream_id,
                        service_info->serv_ref.service_id, sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
            {
                DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                        sql_stmt,
                        return_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }
    }
    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_InsertDelivery(
                        SERVICE_REF *   serv_ref,
                        uint32_t        delivery_type,
                        char *          delivery,
                        uint32_t        delivery_length)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_InsertDelivery");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY])
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_INSERT_DELIVERY'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                                1,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    serv_ref->original_network_id,
                                    serv_ref->transport_stream_id,
                                    serv_ref->service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                serv_ref->original_network_id,
                serv_ref->transport_stream_id,
                serv_ref->service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                                2,
                                delivery_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, delivery_type: %d) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                delivery_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                                3,
                                delivery,
                                delivery_length,
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_blob(stmt handle: 0x%08X, delivery_length: %d) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                delivery_length, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                            STMT_INDEX_INSERT_DELIVERY))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_DELIVERY],
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_DeleteDelivery(DBS_DB_SERVICE_TYPE db_service_type,
                                    sqlite_int64        service_triplet,
                                    bool                delete_old_delivery)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_DELETE_DELIVERY];

    DBS_DECLARE_FUNCTION("DBS_DB_DeleteDelivery");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_INFO1(("db_service_type: %X service_triplet: %llu "
            "delete_old_delivery: %d", db_service_type, service_triplet,
            delete_old_delivery));

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_DELETE_DELIVERY'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((IGNORE_SERVICE_TRIPLET != service_triplet) && (SQLITE_OK !=
            (sqlite_status = sqlite3_bind_int64(sql_stmt, 1, service_triplet))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle:0x%08X, "
            "service_triplet:%llu failed with 0x%08X", sql_stmt,
            service_triplet, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((IGNORE_DB_SERVICE_TYPE != db_service_type) && (SQLITE_OK !=
            (sqlite_status = sqlite3_bind_int(sql_stmt, 2,
                DBS_DB_GetSystemFlagFromDBServiceType(db_service_type)))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, service_mask: %d) " \
            "failed with 0x%08X", sql_stmt,
            DBS_DB_GetSystemFlagFromDBServiceType(db_service_type), sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((TRUE == delete_old_delivery) && (SQLITE_OK != (sqlite_status =
                sqlite3_bind_int(sql_stmt, 3, BIT_SERVICE_NEW))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, BIT_SERVICE_NEW: %d) " \
            "failed with 0x%08X", sql_stmt, BIT_SERVICE_NEW, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                            STMT_INDEX_DELETE_DELIVERY))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_Insert_Genre(
                        uint16_t pseudo_ch,
                        uint16_t genre_value)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_Insert_Genre");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == f_service_prepared_stmts[STMT_INDEX_INSERT_GENRE])
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_INSERT_GENRE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_service_prepared_stmts[STMT_INDEX_INSERT_GENRE],
                                1,
                                pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_GENRE],
                pseudo_ch, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_service_prepared_stmts[STMT_INDEX_INSERT_GENRE],
                                2,
                                genre_value)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, genre_value: %d) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_GENRE],
                genre_value, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_INSERT_GENRE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_GENRE],
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_DeleteGenreByLCN(uint16_t pseudo_ch)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_DELETE_GENRE];

    DBS_DECLARE_FUNCTION("DBS_DB_DeleteGenreByLCN");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_DELETE_GENRE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt, 3, pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                pseudo_ch, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_GENRE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_DeleteSDTGenre(
                        uint16_t original_network_id,
                        uint16_t transport_stream_id)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_DELETE_GENRE];

    DBS_DECLARE_FUNCTION("DBS_DB_DeleteSDTGenre");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_DELETE_GENRE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                                1, TS_ID_MASK | NW_ID_MASK)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int64(stmt handle: 0x%08X, on_id: %d) " \
            "failed with 0x%08X", sql_stmt, original_network_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                                2, DP_GET_SERVICE_TRIPLET(original_network_id, transport_stream_id, 0))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, ts_id: %d) " \
            "failed with 0x%08X", sql_stmt, transport_stream_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_GENRE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

/* This function deletes the Genre of old or all of db_service_type */
SYSTEM_STATUS DBS_DB_DeleteGenre(DBS_DB_SERVICE_TYPE    db_service_type,
                                 bool                   is_old_genre)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_DELETE_GENRE];
    uint32_t        service_mask = DBS_DB_GetSystemFlagFromDBServiceType(db_service_type);

    DBS_DECLARE_FUNCTION("DBS_DB_DeleteGenre");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_DELETE_GENRE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    /* Only specific services genre has to be deleted */
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt, 4, service_mask)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, service_mask: %d) " \
            "failed with 0x%08X", sql_stmt, service_mask, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((TRUE == is_old_genre) && (SQLITE_OK != (sqlite_status =
                sqlite3_bind_int(sql_stmt, 5, BIT_SERVICE_NEW))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, BIT_SERVICE_NEW: %d) " \
            "failed with 0x%08X", sql_stmt, BIT_SERVICE_NEW, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_GENRE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS updateFavorite(
                        SERVICE_STMT_HANDLE_INDEX   stmt_index,
                        uint16_t                    pseudo_ch,
                        uint8_t                     user_id,
                        uint16_t                    sequence_number)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[stmt_index];

    DBS_DECLARE_FUNCTION("updateFavorite");

    if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                1,
                                pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                pseudo_ch, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                2,
                                user_id)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, user_id: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                user_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                3,
                                sequence_number)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, sequence_number: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                sequence_number, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(stmt_index))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    return (return_status);
}

SYSTEM_STATUS DBS_DB_FAVInsert(
                    uint16_t    pseudo_ch,
                    uint8_t     user_id,
                    uint16_t    sequence_number)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_FAVInsert");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == f_service_prepared_stmts[STMT_INDEX_INSERT_FAV_INFO])
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_INSERT_FAV_INFO'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = updateFavorite(
        STMT_INDEX_INSERT_FAV_INFO, pseudo_ch, user_id, sequence_number))))
    {
        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_FAVDelete(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_FAVDelete");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_FAV_INFO))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_DELETE_FAV_INFO],
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_FAVUpdate(
                    uint16_t    pseudo_ch,
                    uint8_t     user_id,
                    uint16_t    sequence_number)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_FAVUpdate");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == f_service_prepared_stmts[STMT_INDEX_UPDATE_FAV_INFO])
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_FAV_INFO'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = updateFavorite(
                    STMT_INDEX_UPDATE_FAV_INFO,
                    pseudo_ch,
                    user_id,
                    sequence_number))))
    {
        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_BLKInsert(uint16_t pseudo_ch)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_BLKInsert");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == f_service_prepared_stmts[STMT_INDEX_INSERT_BLK_INFO])
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_INSERT_BLK_INFO'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_service_prepared_stmts[STMT_INDEX_INSERT_BLK_INFO],
                                1,
                                pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_BLK_INFO],
                pseudo_ch, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_INSERT_BLK_INFO))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_INSERT_BLK_INFO],
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_BLKDelete(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_BLKDelete");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_BLK_INFO))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_DELETE_BLK_INFO],
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_ConnectedBLKInsert(SERVICE_LIST_BLOCKED *service_list)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3_stmt        *sql_stmt = f_service_prepared_stmts[STMT_INDEX_INSERT_CONNECTED_BLK_INFO];
    uint16_t            service_idx = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_ConnectedBLKInsert");
    DBS_LOG_FN_ENTRY();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_INSERT_CONNECTED_BLK_INFO'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if ((NULL == service_list) || (0 == service_list->no_of_services) || (NULL == service_list->pseudo_ch))
    {
        DBS_LOG_ERROR(("ILLEGAL input passed for service_list or service_list->pseudo_ch"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        DBS_DB_BeginTransaction();

        for (service_idx = 0; service_idx < service_list->no_of_services; service_idx ++)
        {
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
            {
                DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                        sql_stmt,
                                        1,
                                        service_list->pseudo_ch[service_idx])))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
                    "failed with 0x%08X", sql_stmt, service_list->pseudo_ch[service_idx], sqlite_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
            else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                        STMT_INDEX_INSERT_CONNECTED_BLK_INFO))))
            {
                DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                        sql_stmt, return_status));

                /* This statement is to avoid empty block in case of release mode */
                return_status = DP_API_STATUS_NOT_OK;
            }
        }
        DBS_DB_CommitTransaction(TRUE);
        DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        DBS_LOG_INFO1(("return_status[%X] no_of_services[%d]", return_status, service_list->no_of_services));
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_ConnectedBLKDelete(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_ConnectedBLKDelete");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_CONNECTED_BLK_INFO))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_DELETE_CONNECTED_BLK_INFO],
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_ConnectedBLKDeleteByLCN(uint16_t pseudo_ch)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_ConnectedBLKDeleteByLCN");
    DBS_LOG_FN_ENTRY();
    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == f_service_prepared_stmts[STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN])
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN'"));
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                f_service_prepared_stmts[STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN],
                                1,
                                pseudo_ch)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch: %d) " \
            "failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN],
                pseudo_ch, sqlite_status));
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                f_service_prepared_stmts[STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN],
                return_status));
    }
    else
    {
        DBS_LOG_INFO1(("Successfully removed LCN:%d from CONNECTED_BLOCKED table, status: 0x%08X", pseudo_ch, return_status));
    }

    DBS_DB_CommitTransaction(TRUE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_UpdateHybridAndPriorityFlags(DBS_DB_SERVICE_TYPE db_service_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateHybridAndPriorityFlags");
    DBS_LOG_FN_ENTRY();

    if (DBS_SERVICE_SOURCE_BAT == g_dbs_configurations.default_listing_preference)
    {
        /* Set priority for all services where BAT field is set */
        if (SYSTEM_STATUS_IS_OK(return_status = DBS_DB_UpdateSystemFlag(
                DBS_DB_SERVICE_TYPE_SAT, IGNORE_SERVICE_TRIPLET,
                IGNORE_FLAG_RESET, BIT_SERVICE_PRIMARY)))
        {
            /* Set priority for ip services where LCN is unique */
            if (SYSTEM_STATUS_IS_OK(return_status = updateSystemFlagByLCNCount(
                    DBS_DB_SERVICE_TYPE_IP, IGNORE_FLAG_RESET, BIT_SERVICE_PRIMARY, 1)))
            {
                /* Reset the priority of ip service whose lcn is there in BAT */
                return_status = updateSystemFlagByLCNCount(DBS_DB_SERVICE_TYPE_IP,
                        BIT_SERVICE_PRIMARY, IGNORE_FLAG_SET, 2);
            }
        }
    }
    else if (DBS_SERVICE_SOURCE_CMDC == g_dbs_configurations.default_listing_preference)
    {
        /* Set priority for all services where IP field is set */
        if (SYSTEM_STATUS_IS_OK(return_status = DBS_DB_UpdateSystemFlag(
                DBS_DB_SERVICE_TYPE_IP, IGNORE_SERVICE_TRIPLET,
                IGNORE_FLAG_RESET, BIT_SERVICE_PRIMARY)))
        {
            /* Set priority for BAT services where LCN is unique */
            if (SYSTEM_STATUS_IS_OK(return_status = updateSystemFlagByLCNCount(
                    DBS_DB_SERVICE_TYPE_SAT, IGNORE_FLAG_RESET, BIT_SERVICE_PRIMARY, 1)))
            {
                /* Reset the priority of BAT service whose lcn is there in IP */
                return_status = updateSystemFlagByLCNCount(DBS_DB_SERVICE_TYPE_SAT,
                        BIT_SERVICE_PRIMARY, IGNORE_FLAG_SET, 2);
            }
        }
    }
    else if (DBS_SERVICE_SOURCE_ALL == g_dbs_configurations.default_listing_preference)
    {
        /* Set primary flag for all the services */
        return_status = DBS_DB_SetAllServicePriority();
    }

    if (SYSTEM_STATUS_IS_OK(return_status))
    {
        /* Query to set the hybrid bit */
        return_status = DBS_DB_SetHybridService();
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_EnableAllEITScheduleInfo(void)
{
    STATUS                  status          = ERROR;
    SYSTEM_STATUS           return_status   = DP_API_STATUS_OK;
    int32_t                 sqlite_status   = SQLITE_ERROR;
    DBS_BASIC_SERVICE_INFO  *serv_info      = NULL;
    sqlite3_stmt            *sql_stmt    = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
    sqlite_int64           service_triplet = 0;
    DBS_SERVICE_INFO        svc_info        = {{0}, 0};
    uint16_t                num_service     = 0;
    uint16_t                serv_loop       = 0;
    uint16_t                service_count   = 0;
    DBS_GET_NUM_SERVICE_FILTER  filter = {{0},};

    DBS_DECLARE_FUNCTION("DBS_DB_EnableAllEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    status = APICommenceScheduleOrder(); /* speeds up channel access */
    if (OK == status)
    {
        filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET |
                                    SERVICE_FETCH_MASK_FLAGS_WHICH_NOT_SET;
        filter.flags_which_set = BIT_SERVICE_IN_BAT;
        filter.flags_which_not_set = BIT_EIT_ENABLE_STATUS_SAT;
        DBS_DB_GetNumberOfService(&filter, &service_count);

        DBS_LOG_INFO1(("Num EIT disabled SAT services:%d", service_count));
        if (service_count > 0)
        {
            serv_info = (DBS_BASIC_SERVICE_INFO *)DP_Malloc(
                                service_count * sizeof(DBS_BASIC_SERVICE_INFO));
            if (NULL != serv_info)
            {
                DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);
                if (NULL == sql_stmt)
                {
                    DBS_LOG_ERROR(("Statement is NULL"));
                }
                else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
                {
                    DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                                   sql_stmt));
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                            SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_SET,
                            DBS_DB_GetSystemFlagFromDBServiceType(DBS_DB_SERVICE_TYPE_SAT))))
                {
                    DBS_LOG_ERROR(("Failed to bind int to stmt[%p], @ index[%d], val[%d]",
                                   sql_stmt, SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_SET,
                                   DBS_DB_GetSystemFlagFromDBServiceType(DBS_DB_SERVICE_TYPE_SAT)));
                }
                else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                            SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_NOT_SET, BIT_EIT_ENABLE_STATUS_SAT)))
                {
                    DBS_LOG_ERROR(("Failed to bind int to stmt[%p], @ index[%d], val[%d]",
                                   sql_stmt, SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_NOT_SET, BIT_EIT_ENABLE_STATUS_SAT));
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                    while ((num_service < service_count) &&
                           (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_stmt))))
                    {
                        service_triplet = sqlite3_column_int64(sql_stmt, SERVICE_SELECT_COL_TRIPLET);
                        DP_GET_SERVICE_REF(service_triplet,
                                (&serv_info[num_service].serv_ref));

                        serv_info[num_service].serv_type = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_TYPE);
                        serv_info[num_service].system_flags = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_FLAGS);
                        num_service ++;
                    }
                    DP_SQLITE3_RESET(sql_stmt);
                }
                DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

                /* Enable EIT for all the services */
                for (serv_loop = 0; serv_loop < num_service; serv_loop ++)
                {
                    svc_info.serv_ref = serv_info[serv_loop].serv_ref;
                    svc_info.serv_type = serv_info[serv_loop].serv_type;
                    svc_info.system_flags = serv_info[serv_loop].system_flags;

                    DBS_EnableAllEITScheduleInfo(&svc_info);
                }
                DP_Free(serv_info);
            }
        }

        /* Update EIT enable status for SAT services */
        DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_SAT,
                IGNORE_SERVICE_TRIPLET, IGNORE_FLAG_RESET,
                BIT_EIT_ENABLE_STATUS_SAT);

        updateOnLanguageChange();

        /* Set EIT loading stage and EIT enable status for IP services */
        DBS_DB_UpdateSystemFlag(DBS_DB_SERVICE_TYPE_IP, IGNORE_SERVICE_TRIPLET, BIT_EIT_LOADING_STAGE,
                 ((CDB_LD_CAL_SCHEDULE_EITSC << EIT_LOADING_STAGE_BIT_POSITION) |BIT_EIT_ENABLE_STATUS_IP));

        APIFinishScheduleOrder();
    }


    /* Updating the cache service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_DisableAllEITScheduleInfo(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_DisableAllEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

    /* Disable SAT services schedule info */
    return_status = DBS_DB_UpdateSystemFlag(
                        DBS_DB_SERVICE_TYPE_SAT,
                        IGNORE_SERVICE_TRIPLET,
                        BIT_EIT_ENABLE_STATUS_SAT,
                        IGNORE_FLAG_SET);

    /* Disable IP services schedule info */
    return_status = DBS_DB_UpdateSystemFlag(
                        DBS_DB_SERVICE_TYPE_IP,
                        IGNORE_SERVICE_TRIPLET,
                        BIT_EIT_ENABLE_STATUS_IP,
                        IGNORE_FLAG_SET);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_DisableEITScheduleInfo(uint8_t delivery_tag)
{
    SYSTEM_STATUS       return_status   = DP_API_STATUS_OK;
    DBS_DB_SERVICE_TYPE db_service_type = DBS_DB_SERVICE_TYPE_SAT;
    uint32_t            system_flag     = BIT_EIT_ENABLE_STATUS_SAT;

    DBS_DECLARE_FUNCTION("DBS_DB_DisableEITScheduleInfo");
    DBS_LOG_FN_ENTRY();

#ifdef FEATURE_HYBRID_SERVICE_LIST
    if (delivery_tag == IP_DELIVERY_TAG)
    {
        db_service_type = DBS_DB_SERVICE_TYPE_IP;
        system_flag = BIT_EIT_ENABLE_STATUS_IP;
    }
#endif

    return_status = DBS_DB_UpdateSystemFlag(db_service_type,
                        IGNORE_SERVICE_TRIPLET, system_flag, IGNORE_FLAG_SET);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_ONSFlushScanList(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    uint16_t        old_service_count = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_ONSFlushScanList");
    DBS_LOG_FN_ENTRY();

    DBS_DB_BeginTransaction();

    /* Remove scan flag if both scan and persist flag set else
     * remove new flag (to delete based on new flag) when only scan flag set
     *
     * Delivery type is none bcz to flush all scanned list
     */
    return_status = DBS_DB_ONSResetService(DBS_DB_SERVICE_TYPE_ONS_SEARCH,
                            SERVICE_DELIVERY_TYPE_NONE);

    DBS_DB_RemoveService(DBS_DB_SERVICE_TYPE_ONS_SEARCH,
            TRUE, &old_service_count);

    /* Updating the cache service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT (return_status);
    return (return_status);
}


SYSTEM_STATUS DBS_DB_ResetDb(DBS_DB_SERVICE_TYPE  db_service_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_ResetDB");
    DBS_LOG_FN_ENTRY();

    DBS_DB_BeginTransaction();

    return_status = DBS_DB_RemoveService(db_service_type, FALSE, NULL);

    /* Updating the service entries into actual db */
    DBS_DB_CommitTransaction(TRUE);

    DBS_LOG_FN_EXIT (return_status);
    return (return_status);
}


SYSTEM_STATUS DBS_DB_OpenDB(
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
    STATUS          status = ERROR;
    uint32_t        sqlite_flags = 0;
    char            temp_buffer[128] = {0};

    DBS_DECLARE_FUNCTION("DBS_DB_OpenDB");
    DBS_LOG_FN_ENTRY();

    DBS_LOG_PARAMS(("access_type: %d", access_type));

    switch (access_type)
    {
        case DBC_DB_ACCESS_TYPE_READ:
            sqlite_flags = SQLITE_OPEN_READONLY;
            break;

        case DBC_DB_ACCESS_TYPE_WRITE:
        case DBC_DB_ACCESS_TYPE_UPDATE:
        case DBC_DB_ACCESS_TYPE_DELETE:
        case DBC_DB_ACCESS_TYPE_VACUUM:
        case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
            sqlite_flags = SQLITE_OPEN_READWRITE;
            break;

        default:
            DBS_LOG_ERROR(("Invalid access type: %d", access_type));
            return_status = DP_API_STATUS_NOT_OK;
            break;
    }

    /* Prepare the database file name */
    sprintf(temp_buffer, "%s%s%s", DP_DB_FOLDER_PATH, DP_SERVICE_DB_NAME, DP_DB_EXTENSION);

    DBS_LOG_INFO1(("db_file_name [%s]", temp_buffer));

    /*
     * IMPORTANT!!! Make sure the database is locked before
     *  making call to this fucntion
     */
    if (!SYSTEM_STATUS_IS_OK(return_status))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (OK != (status = DBE_OpenDBAndSetPragma(
                                                temp_buffer,
                                                db_handle,
                                                sqlite_flags,
                                                g_dbs_configurations.db_page_cache_size)))
    {
        DBS_LOG_FATAL(("DBE_OpenDBAndSetPragma(db_file_name: [%s]) failed with 0x%08X",
            temp_buffer, status));

        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    /* for pcLint warning */
    status = status;

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_WalCheckPoint(void)
{
    sqlite3 **          sqlite_db_handle = &f_service_db_handles[DB_HANDLE_INDEX_WRITE];
    int32_t             sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    char *              sqlite_message = NULL;

    DBS_DECLARE_FUNCTION("DBS_DB_WalCheckPoint");
    DBS_LOG_FN_ENTRY();

    sqlite_status = sqlite3_exec( *sqlite_db_handle,
                                  "PRAGMA wal_checkpoint;",
                                  NULL,
                                  NULL,
                                  &sqlite_message);
    if (SQLITE_OK != sqlite_status)
    {
        DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, 'PRAGMA wal_checkpoint;') " \
                "failed with 0x%08X [%s]", sqlite_db_handle, sqlite_status, sqlite_message));
    }
    else
    {
        DBS_LOG_INFO1(("sqlite3_exec PRAGMA wal_checkpoint; Done!! ) "));
        return_status = DP_API_STATUS_OK;
    }
    sqlite3_free(sqlite_message);
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS openDBS(uint32_t db_index)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3 **          sqlite_db_handle = &f_service_db_handles[db_index];
    char *              sqlite_message = NULL;
    char                temp_buffer[64];
    char                cache_size_buffer[64];
    char                journal_mode_query[DP_JOURNAL_MODE_QUERY_LEN] = {0};
#ifdef FEATURE_MULTI_PROC_SYSTEM
    char                auto_checkpoint_query[DP_AUTO_CHECKPOINT_QUERY_LEN] = {0};
#endif /* FEATURE_MULTI_PROC_SYSTEM */

    DBS_DECLARE_FUNCTION("openDBS");
    DBS_LOG_FN_ENTRY();
    DBS_LOG_PARAMS(("db_index: %d, sqlite_db_handle: 0x%08X", db_index, sqlite_db_handle));

    sprintf(temp_buffer, "%s%s%s", DP_DB_FOLDER_PATH, DP_SERVICE_DB_NAME, DP_DB_EXTENSION);

    sprintf(cache_size_buffer,
            "PRAGMA cache_size=%ld;",
            (LONG)g_dbs_configurations.db_page_cache_size);

#ifdef FEATURE_MULTI_PROC_SYSTEM
    snprintf(auto_checkpoint_query, DP_AUTO_CHECKPOINT_QUERY_LEN,
                        "PRAGMA wal_autocheckpoint=%ld;",
                        (LONG)g_dbs_configurations.db_wal_auto_check_point_size);
#endif /* FEATURE_MULTI_PROC_SYSTEM */

    DP_GET_JOURNAL_MODE_QUERY(journal_mode_query);
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_SQLITE3_OPEN_V2(
                                (const char *)temp_buffer,
                                &f_service_db_handles[db_index],
                                (SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE),
                                (const char *)DP_DB_VFX_IDENTIFIER)))
    {
        DBS_LOG_FATAL(("sqlite3_open_v2(SERVICE_DB_NAME:[%s], SERVICE_DB_VFS_IDENTIFIER:[%s]) " \
            "failed with 0x%08X", temp_buffer, DP_DB_VFX_IDENTIFIER, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            "PRAGMA read_uncommitted=true;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        sqlite3_free(sqlite_message);
        DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, 'PRAGMA read_uncommitted=true;') " \
            "failed with 0x%08X [%s]", sqlite_db_handle, sqlite_status, sqlite_message));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            cache_size_buffer,
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        sqlite3_free(sqlite_message);
        DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, %s) failed with "
            "0x%08X [%s]", sqlite_db_handle, cache_size_buffer, sqlite_status, sqlite_message));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            journal_mode_query,
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        sqlite3_free(sqlite_message);
        DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, %s) " \
            "failed with 0x%08X [%s]", sqlite_db_handle, sqlite_status, journal_mode_query, sqlite_message));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            "PRAGMA synchronous=OFF;",
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        sqlite3_free(sqlite_message);
        DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, 'PRAGMA synchronous=OFF;') " \
            "failed with 0x%08X [%s]", sqlite_db_handle, sqlite_status, sqlite_message));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#ifdef FEATURE_MULTI_PROC_SYSTEM
    else if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                            *sqlite_db_handle,
                                            auto_checkpoint_query,
                                            NULL,
                                            NULL,
                                            &sqlite_message)))
    {
        sqlite3_free(sqlite_message);
        DBS_LOG_FATAL(("sqlite3_exec(sqlite_db_handle: 0x%08X, %s) " \
            "failed with 0x%08X [%s]", sqlite_db_handle, sqlite_status, auto_checkpoint_query, sqlite_message));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
#endif /* FEATURE_MULTI_PROC_SYSTEM */
    else
    {
        return_status = DP_API_STATUS_OK;
    }
    DBS_LOG_FN_EXIT (return_status);
    return (return_status);
}

static sqlite3 * getDBhandle(SERVICE_STMT_HANDLE_INDEX stmt_index)
{
    sqlite3 * sqlite_db_handle = NULL;

    switch (stmt_index)
    {
        case STMT_INDEX_GET_NUMBER_OF_SERVICE:
        case STMT_INDEX_GET_SERVICE_INFO:
        case STMT_INDEX_GET_SERVICE_INFO_BY_TRIPLET_MASK:
        case STMT_INDEX_GET_CMDC_SERVICE_ID_LIST:
            sqlite_db_handle = f_service_db_handles[DB_HANDLE_INDEX_READ];
            break;

        case STMT_INDEX_INSERT_INTO_SERVICE:
        case STMT_INDEX_UPDATE_SERVICE_TABLE:
        case STMT_INDEX_UPDATE_SERVICE_TABLE_BY_TRIPLET_MASK:
        case STMT_INDEX_UPDATE_SYSTEM_FLAG_BY_LCN_COUNT:
        case STMT_INDEX_GET_AND_UPDATE_LOADING_STAGE:
        case STMT_INDEX_ONS_RESET_SERVICES:
        case STMT_INDEX_DELETE_SERVICE:
        case STMT_INDEX_INSERT_DELIVERY:
        case STMT_INDEX_DELETE_DELIVERY:
        case STMT_INDEX_INSERT_GENRE:
        case STMT_INDEX_DELETE_GENRE:
        case STMT_INDEX_UPDATE_SEK_BY_LCN:
        case STMT_INDEX_UPDATE_MEDIA_BY_LCN:
        case STMT_INDEX_INSERT_FAV_INFO:
        case STMT_INDEX_UPDATE_FAV_INFO:
        case STMT_INDEX_DELETE_FAV_INFO:
        case STMT_INDEX_INSERT_BLK_INFO:
        case STMT_INDEX_DELETE_BLK_INFO:
        case STMT_INDEX_UPDATE_VIEWED_DURATION:
        case STMT_INDEX_INSERT_CONNECTED_BLK_INFO:
        case STMT_INDEX_DELETE_CONNECTED_BLK_INFO:
        case STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN:
        case STMT_INDEX_RESET_SERVICE_IN_ACTIVE_PROFILE:
        case STMT_INDEX_SET_SERVICE_IN_ACTIVE_PROFILE:
        case STMT_INDEX_UPDATE_SERVICE_IN_ACTIVE_PROFILE_BY_LCN:
            sqlite_db_handle = f_service_db_handles[DB_HANDLE_INDEX_WRITE];
            break;

        default:
            break;
    }
    return sqlite_db_handle;
}

static SYSTEM_STATUS prepareStatements(void)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3 *           sqlite_db_handle = NULL;
    char *              sqlite_message = NULL;
    uint16_t            loop_index;
    char                *sql_stmt = NULL;

    DBS_DECLARE_FUNCTION("prepareStatements");
    DBS_LOG_FN_ENTRY();

    for (loop_index = 0; loop_index < MAX_SERVICE_STMT_INDEX; loop_index++)
    {
        switch (loop_index)
        {
            case STMT_INDEX_GET_NUMBER_OF_SERVICE:
                sql_stmt = SQL_STMT_GET_NUMBER_OF_SERVICE;
                break;

            case STMT_INDEX_GET_SERVICE_INFO:
                sql_stmt = SQL_STMT_GET_SERVICE_INFO_BASIC;
                break;

            case STMT_INDEX_GET_SERVICE_INFO_BY_TRIPLET_MASK:
                sql_stmt = SQL_STMT_GET_SERVICE_INFO_BY_TRIPLET_MASK;
                break;

            case STMT_INDEX_GET_CMDC_SERVICE_ID_LIST: // Prepared dynamically
                sql_stmt = NULL;
                break;

            case STMT_INDEX_INSERT_INTO_SERVICE:
                sql_stmt = SQL_STMT_INSERT_INTO_SERVICE;
                break;

            case STMT_INDEX_UPDATE_SERVICE_TABLE:
                sql_stmt = SQL_STMT_UPDATE_SERVICE_TABLE;
                break;

            case STMT_INDEX_UPDATE_SERVICE_TABLE_BY_TRIPLET_MASK:
                sql_stmt = SQL_STMT_UPDATE_SERVICE_TABLE_BY_TRIPLET_MASK;
                break;

            case STMT_INDEX_UPDATE_SYSTEM_FLAG_BY_LCN_COUNT:
                sql_stmt = SQL_STMT_UPDATE_SYSTEM_FLAG_IN_SERVICE_TABLE_BY_LCN_COUNT;
                break;

            case STMT_INDEX_GET_AND_UPDATE_LOADING_STAGE:
                sql_stmt = SQL_STMT_GET_AND_UPDATE_LOADING_STAGE;
                break;

            case STMT_INDEX_ONS_RESET_SERVICES:
                sql_stmt = SQL_STMT_ONS_RESET_SERVICE;
                break;

            case STMT_INDEX_DELETE_SERVICE:
                sql_stmt = SQL_STMT_DELETE_SERVICE;
                break;

            case STMT_INDEX_INSERT_FAV_INFO:
                sql_stmt = SQL_STMT_INSERT_FAV_INFO;
                break;

            case STMT_INDEX_UPDATE_FAV_INFO:
                sql_stmt = SQL_STMT_UPDATE_FAV_INFO;
                break;

            case STMT_INDEX_DELETE_FAV_INFO:
                sql_stmt = SQL_STMT_INDEX_DELETE_FAV_INFO;
                break;

            case STMT_INDEX_INSERT_BLK_INFO:
                sql_stmt = SQL_STMT_INSERT_BLK_INFO;
                break;

            case STMT_INDEX_DELETE_BLK_INFO:
                sql_stmt = SQL_STMT_DELETE_BLK_INFO;
                break;

            case STMT_INDEX_INSERT_GENRE:
                sql_stmt = SQL_STMT_INSERT_GENRE;
                break;

            case STMT_INDEX_DELETE_GENRE:
                sql_stmt = SQL_STMT_DELETE_GENRE;
                break;

            case STMT_INDEX_INSERT_DELIVERY:
                sql_stmt = SQL_STMT_INSERT_DELIVERY;
                break;

            case STMT_INDEX_DELETE_DELIVERY:
                sql_stmt = SQL_STMT_DELETE_DELIVERY;
                break;

            case STMT_INDEX_UPDATE_SEK_BY_LCN:
                sql_stmt = SQL_STMT_UPDATE_SERVICE_KEY_BY_LCN;
                break;

            case STMT_INDEX_UPDATE_MEDIA_BY_LCN:
                sql_stmt = SQL_STMT_UPDATE_MEDIA_BY_LCN;
                break;

            case STMT_INDEX_UPDATE_VIEWED_DURATION:
                sql_stmt = SQL_STMT_UPDATE_VIEWED_DURATION;
                break;

            case STMT_INDEX_INSERT_CONNECTED_BLK_INFO:
                sql_stmt = SQL_STMT_INSERT_CONNECTED_BLK_INFO;
                break;

            case STMT_INDEX_DELETE_CONNECTED_BLK_INFO:
                sql_stmt = SQL_STMT_DELETE_CONNECTED_BLK_INFO;
                break;

            case STMT_INDEX_DELETE_CONNECTED_BLK_BY_LCN:
                sql_stmt = SQL_STMT_DELETE_CONNECTED_BLK_BY_LCN;
                break;

            case STMT_INDEX_RESET_SERVICE_IN_ACTIVE_PROFILE:
                sql_stmt = SQL_STMT_RESET_SYSTEM_FLAGS_2_SERVICE_IN_ACTIVE_PROFILE;
                break;

            case STMT_INDEX_SET_SERVICE_IN_ACTIVE_PROFILE:
                sql_stmt = SQL_STMT_SET_SYSTEM_FLAGS_2_SERVICE_IN_ACTIVE_PROFILE;
                break;

            case STMT_INDEX_UPDATE_SERVICE_IN_ACTIVE_PROFILE_BY_LCN:
                sql_stmt = SQL_STMT_UPDATE_SYSTEM_FLAGS_2_SERVICE_IN_ACTIVE_PROFILE_BY_LCN;
                break;

            default:
                DBS_LOG_FATAL(("Invalid loop index: %d", loop_index));
                return_status = DP_API_STATUS_NOT_OK;
                sql_stmt = NULL;
                break;
        }

        /* Get the DB handles based on Read/Write operation */
        sqlite_db_handle = getDBhandle(loop_index);

        if (NULL == sqlite_db_handle)
        {
            DBS_LOG_FATAL(("sqlite_db_handle: %X is NULL", sqlite_db_handle));
            break;
        }
        else if ((NULL != sql_stmt) &&
                (SQLITE_OK != (sqlite_status = DP_SQLITE3_PREPARE_V2(sqlite_db_handle,
                                                       (const char *)sql_stmt,
                                                       -1,
                                                       &f_service_prepared_stmts[loop_index],
                                                       (const char **)&sqlite_message))))
        {
            DBS_LOG_FATAL(("sqlite3_prepare_v2(sqlite_db_handle: 0x%08X, " \
                "sql_stmt: [%s], loop_index: %d) failed with 0x%08X [%s]",
                sqlite_db_handle, sql_stmt, loop_index, sqlite_status, sqlite_message));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
            break;
        }
        else
        {
            DBS_LOG_INFO1(("status: %d loop(%02d) handle: 0x%08X sql_stmt: [%s]",
                sqlite_status, (loop_index + 1), f_service_prepared_stmts[loop_index],
                (sql_stmt != NULL) ? sql_stmt : ""));
        }
    }
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS stepAndResetStatement(SERVICE_STMT_HANDLE_INDEX stmt_index)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS       local_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3_stmt       *sqlite_statement = f_service_prepared_stmts[stmt_index];
    sqlite3            *db_handle = getDBhandle(stmt_index);

    DBS_DECLARE_FUNCTION("stepAndResetStatement");
    DBS_LOG_FN_ENTRY();

    if ((NULL == db_handle) || (NULL == sqlite_statement))
    {
        DBS_LOG_ERROR(("db_handle: %X or sqlite_statement: %X is NULL",
            db_handle, sqlite_statement));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        sqlite_status = sqlite3_step(sqlite_statement);
        if (SQLITE_CONSTRAINT == sqlite_status)
        {
            DBS_LOG_WARN(("sqlite3_step(stmt handle: 0x%08X) return 'SQLITE_CONSTRAINT'",
                    sqlite_statement));

            return_status = DP_API_STATUS_INVALID_PARAMETER;
        }
        else if ((SQLITE_DONE != sqlite_status) && (SQLITE_ROW != sqlite_status))
        {
            DBS_LOG_FATAL(("sqlite3_step(stmt handle: 0x%08X) failed with 0x%08X",
                    sqlite_statement,
                    sqlite_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;
        }

        local_status = resetStatement(sqlite_statement);

        DBS_LOG_INFO3(("SERVICE db pstmt[%d] reset status[0x%x]",
                       stmt_index, local_status));
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SERVICE_DELIVERY_TYPE DBS_DB_GetServiceDeliveryType(
                                uint8_t delivery_tag)
{
    SERVICE_DELIVERY_TYPE srv_delivery_type = SERVICE_DELIVERY_TYPE_NONE;

    switch (delivery_tag)
    {
        case SATELLITE_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_SAT;
            break;

        case CABLE_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_CABLE;
            break;

        case TERRESTRIAL_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_TERRESTRIAL;
            break;

        case T2_TERRESTRIAL_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_TERRESTRIAL2;
            break;

        case ISDBTb_DELIVERY_TAG:
            srv_delivery_type = SERVICE_DELIVERY_TYPE_ISDB_TERRESTRIAL;
            break;

        case IP_DELIVERY_TAG:
            /* Should we make it SERVICE_DELIVERY_TYPE_IP_EX */
            srv_delivery_type = SERVICE_DELIVERY_TYPE_IP;
            break;

        default:
            break;
    }

    return srv_delivery_type;
}

DBS_DB_SERVICE_TYPE DBS_DB_GetDBServiceTypeFromDeliveryType(SERVICE_DELIVERY_TYPE serv_type)
{
    DBS_DB_SERVICE_TYPE db_service_type = DBS_DB_SERVICE_TYPE_INVALID;

    switch (serv_type)
    {
        case SERVICE_DELIVERY_TYPE_SAT:
        case SERVICE_DELIVERY_TYPE_CABLE:
        {
            db_service_type = DBS_DB_SERVICE_TYPE_SAT;
        }
        break;

        case SERVICE_DELIVERY_TYPE_IP:
        case SERVICE_DELIVERY_TYPE_IP_EX:
        {
            db_service_type = DBS_DB_SERVICE_TYPE_IP;
        }
        break;

        default:
            break;
    }

    return db_service_type;
}

DBS_DB_SERVICE_TYPE DBS_DB_GetDBServiceTypeFromDeliveryTag(
                                uint8_t delivery_tag)
{
    DBS_DB_SERVICE_TYPE db_service_type = DBS_DB_SERVICE_TYPE_INVALID;

    switch (delivery_tag)
    {
        case SATELLITE_DELIVERY_TAG:
        case CABLE_DELIVERY_TAG:
            db_service_type = DBS_DB_SERVICE_TYPE_SAT;
            break;

        case IP_DELIVERY_TAG:
            db_service_type = DBS_DB_SERVICE_TYPE_IP;
            break;

        default:
            break;
    }

    return db_service_type;
}

ULONG DBS_DB_GetSystemFlagFromDBServiceType(
                            DBS_DB_SERVICE_TYPE db_service_type)
{
    ULONG system_flag = 0;

    if (DBS_DB_SERVICE_TYPE_SAT & db_service_type )
    {
        system_flag |= BIT_SERVICE_IN_BAT;
    }

    if (DBS_DB_SERVICE_TYPE_IP & db_service_type)
    {
        system_flag |= BIT_SERVICE_IN_IP;
    }
    if (DBS_DB_SERVICE_TYPE_ONS_SEARCH & db_service_type)
    {
        system_flag |= BIT_IN_3RD_PARTY_SCAN;
    }
    if (DBS_DB_SERVICE_TYPE_ONS_STORED & db_service_type)
    {
        system_flag |= BIT_IN_3RD_PARTY_PERSIST_SERVICE;
    }
    return system_flag;
}

static SYSTEM_STATUS updateOnLanguageChange(void)
{
    sqlite3_stmt *          service_prepared_stmt = NULL;
    int32_t                 sqlite_status = SQLITE_ERROR;
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    ULONG                   system_flag = 0U;
    DBS_SERVICE_INFO        service_info = {{0}};
    sqlite_int64            service_triplet     = 0;

    DBS_DECLARE_FUNCTION("updateOnLanguageChange");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    service_prepared_stmt = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];

    /* prepare stmt only once */
    if(NULL != service_prepared_stmt)
    {
        system_flag = DBS_DB_GetSystemFlagFromDBServiceType(DBS_DB_SERVICE_TYPE_SAT);

        if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(service_prepared_stmt)))
        {
            DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", service_prepared_stmt));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                service_prepared_stmt, SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_SET, system_flag)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, delivery_type: %d) " \
                                    "failed with 0x%08X",
                                    service_prepared_stmt,
                                    DBS_DB_SERVICE_TYPE_SAT,
                                    sqlite_status));

            DP_SQLITE3_FINALIZE(service_prepared_stmt);

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            while(SQLITE_ROW == sqlite3_step(service_prepared_stmt))
            {
                /* reset all the variables value as Zero */
                memset(&service_info, 0x00, sizeof(DBS_SERVICE_INFO));

                /* retrieve only service triplet from service_db */
                service_triplet = sqlite3_column_int64(service_prepared_stmt, SERVICE_SELECT_COL_TRIPLET);
                DP_GET_SERVICE_REF(service_triplet, (&(service_info.serv_ref)));

                DBS_LOG_INFO3(("DVB Services ONID:%u TSID:%u SID:%u",
                                service_info.serv_ref.original_network_id,
                                service_info.serv_ref.transport_stream_id,
                                service_info.serv_ref.service_id));

                if (!SYSTEM_STATUS_IS_OK((return_status = DBS_SDT_GetServiceName(&service_info))))
                {
                    DBS_LOG_WARN(("DBS_SDT_PopulateSDTData() failed with 0x%08X", return_status));
                }
                else if (!SYSTEM_STATUS_IS_OK(return_status = updateServiceName(&service_info)))
                {
                    DBS_LOG_WARN(("DBS_DB_UpdateSDTInfo() failed with 0x%08X", return_status));
                }
                else
                {
                    /* kept to avoid pc lint warning */
                    return_status = DP_API_STATUS_OK;
                }
            }

            DBS_LOG_INFO3(("Record Read Over "));

            /* reset the stmt once all record read is over. so that sqlite will fetch again first record
                        when user does language change again */
            DP_SQLITE3_RESET(service_prepared_stmt);
        }
    }
    else
    {
        DBS_LOG_ERROR(("prepare stmt is NULL index:%u", STMT_INDEX_GET_SERVICE_INFO));
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static SYSTEM_STATUS updateServiceName(DBS_SERVICE_INFO *service_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];

    DBS_DECLARE_FUNCTION("updateServiceName");

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(DP_API_STATUS_OK != bindServiceNameAndPriceInfo(service_info, sql_stmt, SERVICE_COL_UPDATE_NAME, SERVICE_COL_UPDATE_PRICE))
    {
        DBS_LOG_FATAL(("bindServiceNameAndPriceInfo failed, service_info->service_name: [%s]) ", service_info->service_name));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_info->serv_ref.original_network_id,
                                    service_info->serv_ref.transport_stream_id,
                                    service_info->serv_ref.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X",
                sql_stmt,
                service_info->serv_ref.original_network_id,
                service_info->serv_ref.transport_stream_id,
                service_info->serv_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    return return_status;
}

static SYSTEM_STATUS getServiceInfo(DBS_GET_SERVICE_INFO_FILTER *filter,
                                    DBS_SERVICE_INFO            *svc_info,
                                    SERVICE_CALLBACK            clbk_fn,
                                    void                        *user_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3_stmt        *sql_stmt = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
    sqlite_int64        service_triplet = 0LLU;
    DBS_SERVICE_INFO    service_info_local = {{0}};
    DBS_SERVICE_INFO    *service_info = NULL;
    UBYTE               *text_field = NULL;
    USHORT              str_length = 0;

    DBS_DECLARE_FUNCTION("getServiceInfo");

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    if (NULL != svc_info)
    {
        service_info = svc_info;
    }
    else
    {
        service_info = &service_info_local;
    }

    if ((NULL == filter) || (NULL == sql_stmt))
    {
        DBS_LOG_ERROR(("Input is NULL or Statement not prepared for "
            "'STMT_INDEX_GET_SERVICE_INFO'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (((filter->fetch_type_mask & SERVICE_FETCH_MASK_TRIPLET) > 0) &&
        (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                SERVICE_SELECT_BIND_INDEX_TRIPLET,
                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                    filter->serv_ref.original_network_id,
                    filter->serv_ref.transport_stream_id,
                    filter->serv_ref.service_id)))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X", sql_stmt,
                filter->serv_ref.original_network_id,
                filter->serv_ref.transport_stream_id,
                filter->serv_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (((filter->fetch_type_mask & SERVICE_FETCH_MASK_LCN) > 0) &&
        (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                SERVICE_SELECT_BIND_INDEX_LCN, filter->lcn))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, pseudo_ch(%d)) " \
            "failed with 0x%08X", sql_stmt, filter->lcn, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (((filter->fetch_type_mask & SERVICE_FETCH_MASK_FLAGS_WHICH_SET) > 0) &&
        (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_SET, filter->flags_which_set))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, flags_which_set: %d) " \
            "failed with 0x%08X", sql_stmt, filter->flags_which_set, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (((filter->fetch_type_mask & SERVICE_FETCH_MASK_FLAGS_WHICH_NOT_SET) > 0) &&
        (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                SERVICE_SELECT_BIND_INDEX_FLAGS_WHICH_NOT_SET, filter->flags_which_not_set))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, flags_which_not_set: %d) " \
            "failed with 0x%08X", sql_stmt, filter->flags_which_not_set, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        while (SQLITE_ROW == sqlite3_step(sql_stmt))
        {
            service_triplet = sqlite3_column_int64(sql_stmt,
                                                SERVICE_SELECT_COL_TRIPLET);
            DP_GET_SERVICE_REF(service_triplet, (&service_info->serv_ref));

            service_info->pseudo_ch = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_LCN);
            service_info->serv_type = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_TYPE);
            service_info->display_order = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_DISPLAY_ORDER);
            service_info->system_flags = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_FLAGS);
            service_info->descriptor_index = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_DESC_INDEX);
            service_info->delivery_type = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_DELIVERY_TYPE);
            service_info->component_type = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_COMPONENT_TYPE);
            service_info->system_flags_2 = sqlite3_column_int64(sql_stmt,
                                                SERVICE_SELECT_COL_FLAGS_2);
            text_field = (UBYTE *)sqlite3_column_text(sql_stmt,
                                        SERVICE_SELECT_COL_NAME);
            if (NULL != text_field)
            {
                str_length = sqlite3_column_bytes(sql_stmt,
                                        SERVICE_SELECT_COL_NAME);
                str_length = (str_length >= MAX_SERVICE_NAME) ?
                                    (MAX_SERVICE_NAME - 1) : str_length;

                memcpy(service_info->service_name, text_field, str_length);
                service_info->service_name[str_length] = '\0';
            }

            /* Copy the CMDC service id information */
            if (NULL != service_info->cmdc_service_id)
            {
                text_field = (UBYTE *)sqlite3_column_text(sql_stmt,
                                        SERVICE_SELECT_COL_SERVICE_ID);
                if (NULL != text_field)
                {
                    str_length = sqlite3_column_bytes(sql_stmt,
                                        SERVICE_SELECT_COL_SERVICE_ID);

                    str_length = (str_length >= service_info->cmdc_service_id_length) ?
                                    (service_info->cmdc_service_id_length - 1) : str_length;

                    memcpy(service_info->cmdc_service_id, text_field, str_length);
                    service_info->cmdc_service_id_length = str_length;
                }
                else
                {
                    service_info->cmdc_service_id_length = 0;
                }
            }

            if (NULL != clbk_fn)
            {
                sqlite_status = clbk_fn(service_info, user_info);
                if (SQLITE_DONE == sqlite_status)
                {
                    return_status = DP_API_STATUS_OK;
                    break;
                }
            }
            else
            {
                return_status = DP_API_STATUS_OK;
                break;
            }
        }
        resetStatement(sql_stmt);
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    return return_status;
}

SYSTEM_STATUS DBS_DB_GetServiceInfo(DBS_GET_SERVICE_INFO_FILTER *filter,
                                    DBS_SERVICE_INFO            *svc_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_GetServiceInfo");
    DBS_LOG_FN_ENTRY();

    return_status = getServiceInfo(filter, svc_info, NULL, NULL);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_GetServiceInfoCb(DBS_GET_SERVICE_INFO_FILTER *filter,
                                      SERVICE_CALLBACK            clbk_fn,
                                      void                        *user_info)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DBS_DECLARE_FUNCTION("DBS_DB_GetServiceInfoCb");
    DBS_LOG_FN_ENTRY();

    return_status = getServiceInfo(filter, NULL, clbk_fn, user_info);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_GetLoadingStage(SERVICE_REF  service_ref,
                                     ULONG        *loading_stage)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
    ULONG           system_flags = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_GetLoadingStage");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_GET_SERVICE_INFO'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                SERVICE_SELECT_BIND_INDEX_TRIPLET,
                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                    service_ref.original_network_id,
                    service_ref.transport_stream_id,
                    service_ref.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X", sql_stmt,
                service_ref.original_network_id,
                service_ref.transport_stream_id,
                service_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_stmt)))
        {
            system_flags = sqlite3_column_int(sql_stmt, SERVICE_SELECT_COL_FLAGS);
            *loading_stage = (system_flags & BIT_EIT_LOADING_STAGE) >> EIT_LOADING_STAGE_BIT_POSITION;

            return_status = DP_API_STATUS_OK;
        }
        resetStatement(sql_stmt);
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_SetLoadingStage(
                        SERVICE_REF service_ref,
                        ULONG       loading_stage)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];

    DBS_DECLARE_FUNCTION("DBS_DB_SetLoadingStage");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                SERVICE_COL_UPDATE_FLAGS_RETAIN, ~BIT_EIT_LOADING_STAGE)))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, loading_stage: %d) " \
            "failed with 0x%08X", sql_stmt, loading_stage, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_SET,
                                (loading_stage << EIT_LOADING_STAGE_BIT_POSITION))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int(stmt handle: 0x%08X, flags: %d) " \
            "failed with 0x%08X", sql_stmt, (loading_stage << EIT_LOADING_STAGE_BIT_POSITION), sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_ref.original_network_id,
                                    service_ref.transport_stream_id,
                                    service_ref.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X", sql_stmt,
                service_ref.original_network_id,
                service_ref.transport_stream_id,
                service_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_GetAndUpdateLoadingStage(
                                SERVICE_REF service_ref,
                                ULONG       eit_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_GET_AND_UPDATE_LOADING_STAGE];

    DBS_DECLARE_FUNCTION("DBS_DB_GetLoadingStage");
    DBS_LOG_FN_ENTRY();

    /*
     * Note: Transaction is not taken here as only one write happens here
     */
    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_GET_AND_UPDATE_LOADING_STAGE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int( sql_stmt, 1, eit_type)))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int stmt handle: 0x%08X, eit_type:%u failed with 0x%08X",
                sql_stmt, eit_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                2,
                                (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    service_ref.original_network_id,
                                    service_ref.transport_stream_id,
                                    service_ref.service_id))))
    {
        DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X", sql_stmt,
                service_ref.original_network_id,
                service_ref.transport_stream_id,
                service_ref.service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                    STMT_INDEX_GET_AND_UPDATE_LOADING_STAGE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static STATUS prepareCMDCServiceIdListStmt(sqlite3_stmt **sql_stmt,
                                           USHORT       req_num_services)
{
    STATUS  status = ERROR;
    int     sqlite_status = SQLITE_ERROR;
    USHORT  query_length = 0;
    USHORT  loop_idx = 0;
    UBYTE   sql_query[MAX_SERVICE_QUERY_SIZE]    = {0};
    char    *sqlite_message = NULL;

    query_length += snprintf((char *)&sql_query[query_length],
                             MAX_SERVICE_QUERY_SIZE,
                             "SELECT s_ServiceID FROM SERVICE WHERE ");

    query_length += snprintf((char *)&sql_query[query_length],
                             (MAX_SERVICE_QUERY_SIZE - query_length),
                             "(");
    while (loop_idx < req_num_services)
    {
        query_length += snprintf((char *)&sql_query[query_length],
                                 (MAX_SERVICE_QUERY_SIZE - query_length),
                                 "s_ServiceTriplet = ? OR ");
        loop_idx ++;
    }

    /* Remove the last OR */
    query_length -= strlen(" OR ");

    query_length += snprintf((char *)&sql_query[query_length],
                             (MAX_SERVICE_QUERY_SIZE - query_length),
                             ")");
    sql_query[query_length] = '\0';

    if (SQLITE_OK == (sqlite_status = DP_SQLITE3_PREPARE_V2(
                            getDBhandle(STMT_INDEX_GET_CMDC_SERVICE_ID_LIST),
                            (const char *)sql_query,
                            -1,
                            sql_stmt,
                            (const char **)&sqlite_message)))
    {
        status = OK;
    }
    return status;
}

SYSTEM_STATUS DBS_DB_GetCMDCServiceIdList(
                    ULONG                   no_of_services,
                    SERVICE_REF             *service_triplet_list,
                    CMDC_SERVICE_ID_LIST    *service_id_list)
{
    STATUS          status = OK;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *pstmt = f_service_prepared_stmts[STMT_INDEX_GET_CMDC_SERVICE_ID_LIST];
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite_int64    service_triplet = 0;
    UBYTE           *text_field = NULL;
    USHORT          str_length = 0;
    USHORT          loop_idx = 0;
    USHORT          max_num_services = EPGE_MAX_GRID_SERVICES;
    USHORT          req_num_services = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_GetCMDCServiceIdList");
    DBS_LOG_FN_ENTRY();

    if ((NULL == service_triplet_list) || (NULL == service_id_list))
    {
        DBS_LOG_ERROR(("Inavild Parameters"));
        ret_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else if (no_of_services > max_num_services)
    {
        /*
         * Statement will be prepared and used for current instance
         * and freed once done
         */
        req_num_services = no_of_services;
        status = prepareCMDCServiceIdListStmt(&pstmt, req_num_services);
        DBS_LOG_INFO1(("temp statement: 0x%X for num_service: %d",
                pstmt, req_num_services));
    }
    else
    {
        /* Statement will be prepared for max_num_services and kept in
         * STMT_INDEX_GET_CMDC_SERVICE_ID_LIST for further use
         */
        req_num_services = max_num_services;
        if (pstmt == NULL)
        {
            status = prepareCMDCServiceIdListStmt(&pstmt, req_num_services);
            f_service_prepared_stmts[STMT_INDEX_GET_CMDC_SERVICE_ID_LIST] = pstmt;
        }
    }

    if ((NULL == pstmt) || (OK != status))
    {
        DBS_LOG_ERROR(("Failed to prepare statement"));
        ret_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

        /* Binding the service triplet for the passed services */
        for (loop_idx = 0; loop_idx < req_num_services; loop_idx ++)
        {
            if (loop_idx < no_of_services)
            {
                service_triplet = DP_GET_SERVICE_TRIPLET(
                                        service_triplet_list[loop_idx].original_network_id,
                                        service_triplet_list[loop_idx].transport_stream_id,
                                        service_triplet_list[loop_idx].service_id);
            }
            else /* Resetting the rest of services with INVALID triplet */
            {
                service_triplet = 0LLU;
            }
            sqlite_status = sqlite3_bind_int64(pstmt, (loop_idx + 1), service_triplet);
        }

        service_id_list->index = 0;
        while (SQLITE_ROW == (sqlite_status = sqlite3_step(pstmt)))
        {
            text_field = (UBYTE *)sqlite3_column_text(pstmt, 0);
            if (NULL != text_field)
            {
                str_length = sqlite3_column_bytes(pstmt, 0);
                str_length = (str_length > DP_MAX_CMDC_SERVICE_ID_LENGTH) ?
                                    DP_MAX_CMDC_SERVICE_ID_LENGTH : str_length;

                if (NULL != service_id_list->cmdc_service_list[service_id_list->index])
                {
                    memcpy(service_id_list->cmdc_service_list[service_id_list->index],
                           text_field,
                           str_length);

                    service_id_list->cmdc_service_id_length[service_id_list->index] = str_length;

                    DBS_LOG_INFO1(("service_idx[%d] cmdc_id[%s]",
                        service_id_list->index,
                        service_id_list->cmdc_service_list[service_id_list->index]));
                }
                ++ service_id_list->index;
            }
            else
            {
                service_id_list->cmdc_service_id_length[service_id_list->index] = 0;
                ++ service_id_list->index;
            }
        }
        DP_SQLITE3_RESET(pstmt);

        if (no_of_services > max_num_services)
        {
            DP_SQLITE3_FINALIZE(pstmt);
            DBS_LOG_INFO1(("Finalizing the temp statement"));
        }
        DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
        ret_status = DP_API_STATUS_OK;
    }

    DBS_LOG_FN_EXIT(ret_status);
    return (ret_status);
}

static SYSTEM_STATUS resetStatement(sqlite3_stmt *sqlite_stmt)
{
    SYSTEM_STATUS       ret_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("resetStatement");

    /* Try resetting & clearing bindings, ignore any errors */
    if (SQLITE_OK != (sqlite_status = DP_SQLITE3_RESET(sqlite_stmt)))
    {
        DBS_LOG_WARN(("sqlite3_reset(sqlite_statement: 0x%08X) return 0x%08X" \
                      "error [0x%08X] !!!", sqlite_stmt, sqlite_status, sqlite_status));
    }
    /* Clear bindings if any */
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sqlite_stmt)))
    {
        DBS_LOG_WARN(("sqlite3_clear_bindings(sqlite_statement: 0x%08X) return 0x%08X" \
                      "error [0x%08X] !!!", sqlite_stmt, sqlite_status, sqlite_status));
    }
    else
    {
        /* This is required to avoid empty if block in release build */
        ret_status = DP_API_STATUS_OK;
    }

    return (ret_status);
}

STATUS DBS_DB_BeginTransaction(void)
{
    STATUS  status = OK;
    int32_t sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_BeginTransaction");

    if ((f_num_entry_committed == 0) &&
        (g_dbs_configurations.max_cache_service_to_commit > 0))
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                f_service_db_handles[DB_HANDLE_INDEX_WRITE],
                                SQL_BEGIN_TRANSACTION,
                                NULL, NULL, NULL)))
        {
            DBS_LOG_WARN(("sqlite3_exec('BEGIN TRANSACTION') failed with 0x%08X [%s]",
                    sqlite_status, sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
    }
    f_num_entry_committed ++;
    return status;
}

STATUS DBS_DB_CommitTransaction(BOOLEAN forced)
{
    STATUS  status = OK;
    int32_t sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_CommitTransaction");

    if ((f_num_entry_committed > 0) && (g_dbs_configurations.max_cache_service_to_commit > 0) &&
        ((TRUE == forced) || (f_num_entry_committed >= g_dbs_configurations.max_cache_service_to_commit)))
    {
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                f_service_db_handles[DB_HANDLE_INDEX_WRITE],
                                SQL_COMMIT_TRANSACTION,
                                NULL, NULL, NULL)))
        {
            DBS_LOG_WARN(("sqlite3_exec('COMMIT TRANSACTION') failed with 0x%08X [%s]",
                sqlite_status, sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));

            status = ERROR;
        }
        else
        {
            status = OK;
        }
        f_num_entry_committed = 0;
    }
    return status;
}

sqlite3_stmt *DBS_DB_ONSGetStoredStmt(void)
{
    return f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
}

SYSTEM_STATUS DBS_DB_ONSUpdateInfo(sqlite_int64 service_triplet,
                                   ULONG        system_flags,
                                   USHORT       display_order,
                                   USHORT       lcn,
                                   USHORT       descriptor_index)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt     = f_service_prepared_stmts[STMT_INDEX_UPDATE_SERVICE_TABLE];

    DBS_DECLARE_FUNCTION("DBS_DB_ONSUpdateInfo");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_SERVICE_TABLE'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_DISPLAY_ORDER,
                                display_order)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(sql_stmt handle: 0x%08X, display_order: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                display_order, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_LCN,
                                lcn)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(sql_stmt handle: 0x%08X, lcn: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                lcn, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_DESC_INDEX,
                                descriptor_index)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(sql_stmt handle: 0x%08X, descriptor_index: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                lcn, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    /* Reset the system flags and update with the new value */
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_RETAIN, 0)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(sql_stmt handle: 0x%08X, system_flags: %d) " \
            "failed with 0x%08X", sql_stmt, 0, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                SERVICE_COL_UPDATE_FLAGS_SET,
                                system_flags)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(sql_stmt handle: 0x%08X, system_flags: %d) " \
            "failed with 0x%08X",
                sql_stmt,
                system_flags, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                sql_stmt,
                                SERVICE_UPDATE_BIND_INDEX_TRIPLET,
                                service_triplet)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(sql_stmt handle: 0x%08X, triplet: %llu) " \
            "failed with 0x%08X",
                sql_stmt,
                service_triplet, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_UPDATE_SERVICE_TABLE))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(sql_stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt,
                return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_ONSResetService(DBS_DB_SERVICE_TYPE db_service_type,
    SERVICE_DELIVERY_TYPE serv_del_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    ULONG           system_flag   = 0;
    sqlite3_stmt    *sql_stmt     = f_service_prepared_stmts[STMT_INDEX_ONS_RESET_SERVICES];

    DBS_DECLARE_FUNCTION("DBS_DB_ONSResetService");
    DBS_LOG_FN_ENTRY();

    system_flag = DBS_DB_GetSystemFlagFromDBServiceType(db_service_type);

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_DB_BeginTransaction();

    if (NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_ONS_RESET_SERVICES'"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                1,
                                system_flag)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flag: %u) " \
            "failed with 0x%08X",
                sql_stmt,
                system_flag, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int(
                                sql_stmt,
                                2,
                                serv_del_type)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, serv_del_type: %u) " \
            "failed with 0x%08X",
                sql_stmt,
                serv_del_type, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_ONS_RESET_SERVICES))))
    {
        DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                sql_stmt, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }

    DBS_DB_CommitTransaction(FALSE);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

SYSTEM_STATUS DBS_DB_GetCMDCServiceRef(SERVICE_REF  *service_ref,
                                       UBYTE        *cmdc_service_id)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO];
    sqlite_int64    service_triplet = 0LLU;

    DBS_DECLARE_FUNCTION("DBS_DB_GetCMDCServiceRef");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    if ((NULL == sql_stmt) || (NULL == service_ref) || (NULL == cmdc_service_id))
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_GET_SERVICE_INFO' or i/p is NULL"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_text(
                                sql_stmt,
                                SERVICE_SELECT_BIND_INDEX_SERVICE_ID,
                                (const char*)cmdc_service_id,
                                strlen((const char*)cmdc_service_id),
                                SQLITE_TRANSIENT)))
    {
        DBS_LOG_FATAL(("sqlite3_bind_text(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
            "failed with 0x%08X", sql_stmt,
                service_ref->original_network_id,
                service_ref->transport_stream_id,
                service_ref->service_id, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_stmt)))
        {
            service_triplet = sqlite3_column_int64(sql_stmt, SERVICE_SELECT_COL_TRIPLET);
            DP_GET_SERVICE_REF(service_triplet, service_ref);

            return_status = DP_API_STATUS_OK;
        }
        resetStatement(sql_stmt);
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

static sqlite_uint64 getTripletMaskFromServiceRef(SERVICE_REF serv_ref)
{
    sqlite_uint64   triplet_mask = 0;

    if (serv_ref.original_network_id != 0)
    {
        triplet_mask |= NW_ID_MASK;
    }
    if (serv_ref.transport_stream_id != 0)
    {
        triplet_mask |= TS_ID_MASK;
    }
    if (serv_ref.service_id != 0)
    {
        triplet_mask |= SERVICE_ID_MASK;
    }
    return triplet_mask;
}

SYSTEM_STATUS DBS_DB_GetServiceByTripletMask(SERVICE_REF        service_ref,
                                             SERVICE_CALLBACK   clbk_fn,
                                             void               *user_info)
{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt        *sql_stmt     = f_service_prepared_stmts[STMT_INDEX_GET_SERVICE_INFO_BY_TRIPLET_MASK];
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite_int64        service_triplet = 0;
    DBS_SERVICE_INFO    service_info = {{0}};

    DBS_DECLARE_FUNCTION("DBS_DB_GetServiceByTripletMask");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    if ((NULL == sql_stmt) || (NULL == clbk_fn))
    {
        DBS_LOG_ERROR(("Statement is NULL for 'STMT_INDEX_GET_SERVICE_INFO_BY_TRIPLET_MASK'"
                " or clbk_fn is NULL"));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]", sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                                1, getTripletMaskFromServiceRef(service_ref))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int64(stmt handle: 0x%08X, triplet_mask: %llu) " \
            "failed with 0x%08X", sql_stmt, getTripletMaskFromServiceRef(service_ref),
            sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(sql_stmt,
                                2, DP_GET_SERVICE_TRIPLET(service_ref.original_network_id,
                                        service_ref.transport_stream_id,
                                        service_ref.service_id))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, ts_id: %d) " \
            "failed with 0x%08X", sql_stmt, DP_GET_SERVICE_TRIPLET(
                service_ref.original_network_id,
                service_ref.transport_stream_id,
                service_ref.service_id), sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;

        while (SQLITE_ROW == sqlite3_step(sql_stmt))
        {
            service_triplet = sqlite3_column_int64(sql_stmt,
                                                SERVICE_SELECT_COL_TRIPLET);
            DP_GET_SERVICE_REF(service_triplet, (&service_info.serv_ref));

            service_info.pseudo_ch = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_LCN);
            service_info.serv_type = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_TYPE);
            service_info.display_order = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_DISPLAY_ORDER);
            service_info.system_flags = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_FLAGS);
            service_info.descriptor_index = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_DESC_INDEX);
            service_info.delivery_type = sqlite3_column_int(sql_stmt,
                                                SERVICE_SELECT_COL_DELIVERY_TYPE);
            sqlite_status = clbk_fn(&service_info, user_info);
            if (SQLITE_DONE == sqlite_status)
            {
                return_status = DP_API_STATUS_OK;
                break;
            }
        }
        resetStatement(sql_stmt);
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}

SYSTEM_STATUS DBS_DB_GetNumberOfService(DBS_GET_NUM_SERVICE_FILTER  *filter,
                                        uint16_t                    *service_count)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *sql_stmt = f_service_prepared_stmts[STMT_INDEX_GET_NUMBER_OF_SERVICE];
    int32_t         sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_GetNumberOfService");
    DBS_LOG_FN_ENTRY();

    DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

    if ((NULL == filter) || (NULL == service_count) || (NULL == sql_stmt))
    {
        DBS_LOG_ERROR(("filter is [%p] or service_count is [%p] or Statement "
            "not prepared for 'stmt_index %d'", filter, service_count,
            STMT_INDEX_GET_NUMBER_OF_SERVICE));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
    {
        DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                       sql_stmt));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (((filter->fetch_type_mask & SERVICE_FETCH_MASK_FLAGS_WHICH_SET) > 0) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    GET_NUM_SERVICE_BIND_INDEX_FLAGS_WHICH_SET,
                    filter->flags_which_set))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, flags_which_set: %lu) " \
            "failed with 0x%08X", sql_stmt, filter->flags_which_set, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (((filter->fetch_type_mask & SERVICE_FETCH_MASK_FLAGS_WHICH_NOT_SET) > 0) &&
                (SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                    GET_NUM_SERVICE_BIND_INDEX_FLAGS_WHICH_NOT_SET,
                    filter->flags_which_not_set))))
    {
        DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, flags_which_not_set: %lu) " \
            "failed with 0x%08X", sql_stmt, filter->flags_which_not_set, sqlite_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (SQLITE_ROW == (sqlite_status = sqlite3_step(sql_stmt)))
        {
            return_status = DP_API_STATUS_OK;
            *service_count = (uint16_t)sqlite3_column_int(sql_stmt, 0);
        }
        resetStatement(sql_stmt);
        DBS_LOG_INFO1(("*service_count[%d]", *service_count));
    }
    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS deleteService(DBS_DB_SERVICE_TYPE db_service_type,
                                   bool                is_old_service)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    sqlite3_stmt    *pstmt = f_service_prepared_stmts[STMT_INDEX_DELETE_SERVICE];
    int32_t         sqlite_error = SQLITE_ERROR;
    uint32_t        service_mask = 0;

    DBS_DECLARE_FUNCTION("deleteService");

    if (NULL == pstmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'stmt_index %d'",
                STMT_INDEX_DELETE_SERVICE));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        service_mask = DBS_DB_GetSystemFlagFromDBServiceType(db_service_type);
        if (SQLITE_OK != (sqlite_error = sqlite3_bind_int(pstmt, 1, service_mask)))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, service_mask: %u) " \
                "failed with 0x%08X", pstmt, service_mask, sqlite_error));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if ((is_old_service == TRUE) && (SQLITE_OK != (sqlite_error =
                    sqlite3_bind_int(pstmt, 2, BIT_SERVICE_NEW))))
        {
            DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, system_flag: %u) " \
                "failed with 0x%08X", pstmt, BIT_SERVICE_NEW, sqlite_error));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(
                                STMT_INDEX_DELETE_SERVICE))))
        {
            DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                    pstmt, return_status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }
    return return_status;
}

SYSTEM_STATUS DBS_DB_RemoveService(DBS_DB_SERVICE_TYPE  db_service_type,
                                   bool                 is_old_service,
                                   uint16_t             *old_service_count)
{
    SYSTEM_STATUS               return_status = DP_API_STATUS_NOT_OK;
    DBS_GET_NUM_SERVICE_FILTER  filter = {{0},};

    DBS_DECLARE_FUNCTION("DBS_DB_RemoveService");
    DBS_LOG_FN_ENTRY();

    if ((NULL == old_service_count) && (TRUE == is_old_service))
    {
        DBS_LOG_ERROR(("old_service_count is NULL"));
        return return_status;
    }

    DBS_LOG_INFO1(("db_service_type:%X is_old_service: %d",
            db_service_type, is_old_service));

    /* Disable EIT for the old services */
    if (TRUE == is_old_service)
    {
        filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET |
                                    SERVICE_FETCH_MASK_FLAGS_WHICH_NOT_SET;
        filter.flags_which_set = DBS_DB_GetSystemFlagFromDBServiceType(db_service_type);
        filter.flags_which_not_set = BIT_SERVICE_NEW;
        return_status = DBS_DB_GetNumberOfService(&filter, old_service_count);
        if (*old_service_count > 0)
        {
            if ((DBS_DB_SERVICE_TYPE_SAT & db_service_type) ||
                (DBS_DB_SERVICE_TYPE_IP & db_service_type))
            {
                disableOldServiceEit(db_service_type, *old_service_count);
            }
        }
    }
    return_status = DBS_DB_DeleteGenre(db_service_type, is_old_service);

    return_status |= DBS_DB_DeleteDelivery(db_service_type,
                            IGNORE_SERVICE_TRIPLET, is_old_service);

    return_status |= deleteService(db_service_type, is_old_service);

    DBS_LOG_FN_EXIT(return_status);
    return return_status;
}

#ifdef ENABLE_UPDATE_VIEWED_DURATION
SYSTEM_STATUS DBS_DB_UpdateViewedDuration(SERVICE_VIEWED_INFO *viewed_info)

{
    SYSTEM_STATUS       return_status = DP_API_STATUS_NOT_OK;
    int32_t             sqlite_status = SQLITE_ERROR;
    sqlite3_stmt        *sql_stmt = f_service_prepared_stmts[STMT_INDEX_UPDATE_VIEWED_DURATION];
    SERVICE_VIEWED_DURATION *new_duration = NULL;
    sqlite_int64    serv_triplet = 0;
    int32_t counter = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateViewedDuration");
    DBS_LOG_FN_ENTRY();

    if(NULL == sql_stmt)
    {
        DBS_LOG_ERROR(("Statement not prepared for 'STMT_INDEX_UPDATE_VIEWED_DURATION'"));
        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(viewed_info->no_of_services == 0U)
    {
        return_status = DP_API_STATUS_OK;
    }
    else if (NULL == viewed_info->new_duration)
    {
        DBS_LOG_ERROR(("Invalid input parameter"));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        new_duration = viewed_info->new_duration;
        DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_WRITE);

        DBS_DB_BeginTransaction();

        for(counter = 0; counter < viewed_info->no_of_services; counter++)
        {
            serv_triplet = (sqlite_int64)DP_GET_SERVICE_TRIPLET(
                                    new_duration[counter].service_reference.original_network_id,
                                    new_duration[counter].service_reference.transport_stream_id,
                                    (sqlite_int64)new_duration[counter].service_reference.service_id);
            if (SQLITE_OK != (sqlite_status = DP_SQLITE3_CLEAR_BINDINGS(sql_stmt)))
            {
                DBS_LOG_ERROR(("Failed to sqlite3_clear_bindings to stmt[%p]",
                               sql_stmt));
                break;
            }
            else if ((SQLITE_OK != (sqlite_status = sqlite3_bind_int(sql_stmt,
                            SERVICE_UPDATE_VIEWED_DURATION_BIND_INDEX_DURATION, (int)new_duration[counter].duration ))))
            {
                DBS_LOG_FATAL(("sqlite3_bind_int(stmt handle: 0x%08X, viewed_duration: %d) " \
                    "failed with 0x%08X", sql_stmt, new_duration[counter].duration, sqlite_status));
                break;
            }
            else if (SQLITE_OK != (sqlite_status = sqlite3_bind_int64(
                                    sql_stmt,
                                    SERVICE_UPDATE_VIEWED_DURATION_BIND_INDEX_TRIPPLET,serv_triplet)))
            {
                DBS_LOG_FATAL (("sqlite3_bind_int64(stmt handle: 0x%08X, DP_GET_SERVICE_TRIPLET(%d.%d.%d)) " \
                                "failed with 0x%08X",
                                sql_stmt,
                                new_duration[counter].service_reference.original_network_id,
                                new_duration[counter].service_reference.transport_stream_id,
                                new_duration[counter].service_reference.service_id, sqlite_status));
                break;
            }
            else if (!SYSTEM_STATUS_IS_OK((return_status = stepAndResetStatement(STMT_INDEX_UPDATE_VIEWED_DURATION))))
            {
                DBS_LOG_FATAL(("stepAndResetStatement(stmt handle: 0x%08X) failed with 0x%08X",
                                sql_stmt,
                                return_status));

                return_status = DP_API_STATUS_NOT_OK;
                break;
            }
            else
            {
                return_status = DP_API_STATUS_OK;
            }
        }
        DBS_DB_CommitTransaction(TRUE);
        DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_WRITE);
    }

    DBS_LOG_FN_EXIT(return_status);
    return (return_status);
}
#endif

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
SYSTEM_STATUS DBS_DB_IsServiceListAvailable(bool *pIsServiceListAvailable)
{
    SYSTEM_STATUS   sstatus = DP_API_STATUS_NOT_OK;
    uint16_t num_services = 0;
    DBS_GET_NUM_SERVICE_FILTER filter = {{0},};

    DBS_DECLARE_FUNCTION("DBS_DB_IsServiceListAvailable");
    DBS_LOG_FN_ENTRY();

    if(NULL != pIsServiceListAvailable)
    {
        *pIsServiceListAvailable = false;

        filter.fetch_type_mask = SERVICE_FETCH_MASK_FLAGS_WHICH_SET;
        filter.flags_which_set = BIT_SERVICE_IN_BAT | BIT_SERVICE_PRIMARY ;

        sstatus = DBS_DB_GetNumberOfService(&filter,(uint16_t *)&num_services);

        if(SYSTEM_STATUS_IS_OK(sstatus))
        {
            DBS_LOG_INFO1(("num_services = %d", num_services));

            if(num_services > 0)
            {
                *pIsServiceListAvailable = true;
            }
        }
        else
        {
            DBS_LOG_ERROR(("DBS_DB_GetNumberOfService() returned sstatus=0x%x",sstatus));
        }
    }

    DBS_LOG_FN_EXIT(sstatus);
    return sstatus;
}
#endif

SYSTEM_STATUS DBS_DB_UpdateMedia(void)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_OK;
#ifdef ENABLE_FEATURE_ENC
    UBYTE           temp_buffer[SRV_QUERY_SIZE_1024] = {0};
    char            path_buffer[SRV_QUERY_SIZE_256] = {0};
    char            service_db[DP_DB_FOLDER_PATH_LEN] = {0};
    int32_t         sqlite_status = SQLITE_ERROR;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateMedia");

    if (MDM_ENC_API_ServiceLogoTocSupported())
    {
        return_status = DP_API_STATUS_NOT_OK;

        /* Update LCN/Triplet if any changes */
        snprintf(service_db,
                DP_DB_FOLDER_PATH_LEN,
                "%s%s%s",
                DP_DB_FOLDER_PATH, DP_SERVICE_DB_NAME, DP_DB_EXTENSION);
        MDM_ENC_API_ServiceLogoTocUpdateServiceInfo(service_db);

#ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
        /*Poster storage in xtvfs; query mechanism has to be http based rather than the file read*/
        snprintf(path_buffer, SRV_QUERY_SIZE_256, "%s", DP_POSTER_QUERY_PREFIX);
#else
        ENC_GetStoragePathOfChannelLogoDB(path_buffer);
        /* The path we get from ENC will have a /in the end. We also get a / from HE. So, -1 to compensate for that. */
        path_buffer[strnlen_s(path_buffer, SRV_QUERY_SIZE_256) - 1] = '\0';
#endif

        /* Attach will fail if the transaction in progress */
        DBS_DB_CommitTransaction(TRUE);

        snprintf((char *)temp_buffer,
                SRV_QUERY_SIZE_1024,
                "ATTACH DATABASE '%s/%s' AS '%s'",
                path_buffer,
                ENC_SERVICE_LOGO_TOC_DB_NAME,
                DB_ALIAS_SERVICE_LOGO_TOC);
        DBS_LOG_INFO1(("Attach DB: sqlite_status:%d query:%s", sqlite_status, temp_buffer));
        if (SQLITE_OK != (sqlite_status = sqlite3_exec(
                                f_service_db_handles[DB_HANDLE_INDEX_WRITE],
                                (char *)temp_buffer, NULL, NULL, NULL)))
        {
            return_status = DP_API_STATUS_NOT_OK;
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d] ERRMSG[%s]",
                temp_buffer, sqlite_status, sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
        }
        else
        {
            memset_s((void*)temp_buffer, SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);
            snprintf((char *)temp_buffer,
                    SRV_QUERY_SIZE_1024,
                    SQL_STMT_UPDATE_SERVICE_MEDIA,
                    path_buffer);
            sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE],
                                (char *)temp_buffer, NULL, NULL, NULL);
            DBS_LOG_INFO1(("Update s_Media: sqlite_status:%d query:%s", sqlite_status, temp_buffer));

            /* not checking sqlite_status. DETACH has to be done eventhough failed */

            memset_s((void*)temp_buffer,SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);
            snprintf((char *)temp_buffer,
                    SRV_QUERY_SIZE_1024,
                    "DETACH DATABASE '%s'",
                    DB_ALIAS_SERVICE_LOGO_TOC);
            sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_WRITE],
                                (char *)temp_buffer, NULL, NULL, NULL);
            DBS_LOG_INFO1(("Detach DB: status[%d] query[%s]", sqlite_status, temp_buffer));

            if (SQLITE_OK == sqlite_status)
            {
                return_status = DP_API_STATUS_OK;
            }
        }
        DBS_DB_BeginTransaction();
    }
#endif /* ENABLE_FEATURE_ENC */
    return return_status;
}

SYSTEM_STATUS DBS_DB_GetServiceLogoFilePath(DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file)
{
    SYSTEM_STATUS                       return_status = DP_API_STATUS_NOT_OK;
    UBYTE                               temp_buffer[SRV_QUERY_SIZE_1024] = {0};
    int32_t                             sqlite_status = SQLITE_ERROR;
    unsigned long long triplet = 0;

    DBS_DECLARE_FUNCTION("DBS_DB_UpdateServiceMediaAndServiceKey");
    DBS_LOG_FN_ENTRY();

    if (NULL == logo_file || (strnlen_s(f_rmd_service_logo.db_file_path, DP_DB_FILE_PATH_LENGTH) == 0) ||
        (strnlen_s(f_rmd_service_logo.db_file_name, DP_DB_FILE_NAME_LENGTH) == 0))
    {
        DBS_LOG_ERROR(("Failed as either logo_file[%x] is NULL or service logo db path is empty", logo_file));
        return return_status;
    }

    do
    {
        /* Attach service_logo.db to service_db */
        memset_s((void*)temp_buffer, (rsize_t)SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);
        sprintf((char*)temp_buffer, "ATTACH DATABASE '%s%s' AS '%s'",
                f_rmd_service_logo.db_file_path, f_rmd_service_logo.db_file_name, DB_IBSI_SERVICE_LOGO_DB_ALIAS);

        DBS_LOG_INFO1(("Attach DB: [%s]", temp_buffer));

        DBS_AcquireDBAccess(DBC_DB_ACCESS_TYPE_READ);

        sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_READ], (char*)temp_buffer,
                                                        NULL, NULL, NULL);
        if (OK != sqlite_status)
        {
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_WRITE])));
            break;
        }

        memset_s((void*)temp_buffer,(rsize_t)SRV_QUERY_SIZE_1024, 0, (rsize_t)SRV_QUERY_SIZE_1024);

        triplet = FORM_TRIPLET(logo_file->serv_ref.original_network_id,
                logo_file->serv_ref.transport_stream_id, logo_file->serv_ref.service_id);

        snprintf((char*)temp_buffer, SRV_QUERY_SIZE_1024,"%s%lld", SQL_STMT_GET_LOGO_POSTER_FROM_TRIPLET, triplet);

        DBS_LOG_INFO1(("Get service logo query:[%s]", temp_buffer));

        sqlite_status = sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_READ], (char*)temp_buffer,
                                                        serviceLogoFromTripletCallback, (void *)logo_file, NULL);
        if (OK != sqlite_status)
        {
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_READ])));
            /* Don't break from here. As attach is success, detach has to be done*/
        }

        /* Detach service_logo.db to service_db */
        memset_s((void*)temp_buffer,SRV_QUERY_SIZE_1024, 0, SRV_QUERY_SIZE_1024);
        sprintf((char*)temp_buffer, "DETACH DATABASE '%s'", DB_IBSI_SERVICE_LOGO_DB_ALIAS);

        DBS_LOG_INFO1(("Detach DB: [%s]", temp_buffer));

        sqlite_status |= sqlite3_exec(f_service_db_handles[DB_HANDLE_INDEX_READ], (char*)temp_buffer,
                                                        NULL, NULL, NULL);
        if (OK != sqlite_status)
        {
            DBS_LOG_FATAL(("sqlite3_exec(query: [%s]) failed with STATUS[%d]"
                "ERRMSG[%s]", temp_buffer, sqlite_status,
                sqlite3_errmsg(f_service_db_handles[DB_HANDLE_INDEX_READ])));
            break;
        }

        return_status = DP_API_STATUS_OK;

    }while(0);

    DBS_ReleaseDBAccess(DBC_DB_ACCESS_TYPE_READ);
    DBS_LOG_FN_EXIT(return_status);
    return (return_status);

}

static int serviceLogoFromTripletCallback(void *pArg, int  num_line, char **parameter_array, char **param)
{
    char                                path_buffer[SRV_QUERY_SIZE_256] = {0};
    DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER *logo_file = (DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER*)pArg;

    if (NULL != parameter_array[0] && logo_file != NULL)
    {
        ENC_GetStoragePathOfChannelLogoDB(path_buffer);
        /* The path we get from ENC will have a /in the end. We also get a / from HE. So, -1 to compensate for that. */
        path_buffer[strnlen_s(path_buffer, (size_t)SRV_QUERY_SIZE_256) - 1] = '\0';

        snprintf((char *)logo_file->logo_file_path, DBS_DB_SERVICE_LOGO_MAX_LEN, "%s%s", path_buffer, (parameter_array[0]));
        DBS_LOG_INFO1(("Retrieved Poster file path:%s",logo_file->logo_file_path));
    }
    else
    {
        DBS_LOG_ERROR(("Failed as null ptr, logo_file[%x] parameter_array[0]:%x", logo_file, parameter_array[0]));
    }
    return 0;
}

#ifdef __cplusplus

}

#endif

