/******************************************************************************
 *                                                                            *
 * Copyright (c) Synamedia Limited 2020                                       *
 *                                                                            *
 * P R O P R I E T A R Y & C O N F I D E N T I A L                            *
 *                                                                            *
 * The copyright of this code and related documentation together with         *
 * any other associated intellectual property rights are vested in            *
 * Synamedia Limited and may not be used except in accordance with the terms  *
 * of the licence that you have entered into with Synamedia Limited.          *
 * Use of this material without an express license from Synamedia Limited     *
 * shall be an infringement of copyright and any other intellectual           *
 * property rights that may be incorporated with this material.               *
 *                                                                            *
 ******************************************************************************
 *
 *  Project Name          : EVO MDM
 *  Task/Module Name      : ENC
 *  File Name             : enc_service_logo_toc.c
 *  Author                : Devendhiran Subbaiah
 *  Originated            : 17/11/2020
 *
 *  Description           : This module maintains ServiceLogoIndex table inside
 *                          service_logo_toc.db to manage Service logo from
 *                          multiple source.
 *
 *                          Feature is controled via MDM_ENC_SERVICE_LOGO_TOC
 *                          and a boolean flag, ENC_SERVICE_LOGO_TOC_USED
 *                          from enc.cfg
 *
 ******************************************************************************/
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <errno.h>
#include <unistd.h>
#include <nds/xstd.h>

/* Generic includes */
#include "type.h"
#include "device.h"
#include "xtvtypes.h"
#include "x37_common.h"

/* CMCF includes */
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemutil_thread.h"
#include "sam.h"

/* API includes */
#include "apitype.h"
#include "apimdm.h"
#include "apimhc.h"
#include "apiofs.h"

#include "dbengine_api.h"
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_storage.h"
#include "mdm_api_common.h"
#include "enc_internal.h"
#include "enc_toc_sqlite.h"
#include "enc_service_logo_toc.h"

#ifdef DEBUG_BUILD
#undef MDM_LOG_ERROR
#define MDM_LOG_ERROR(params)   printf("enc_service_logo_toc.c %d> <%s> <ERR> ", __LINE__, __FUNCTION__); printf params; printf("\n");
#undef MDM_LOG_FATAL
#define MDM_LOG_FATAL(params)   printf("enc_service_logo_toc.c %d> <%s> <FTL> ", __LINE__, __FUNCTION__); printf params; printf("\n");
#undef MDM_LOG_INFO1
#define MDM_LOG_INFO1(params)  printf("enc_service_logo_toc.c %d> <%s> ", __LINE__, __FUNCTION__); printf params; printf("\n");
#undef MDM_LOG_WARN
#define MDM_LOG_WARN(params)   printf("enc_service_logo_toc.c %d> <%s> <WRN> ", __LINE__, __FUNCTION__); printf params; printf("\n");
#endif

/********* Local macro Declarations **************/
/* Joining Service_Logo_Base_Url table in Service_Logo to get URL*/
#define FROM_SERVICE_LOGO "FROM Service_Logo LEFT JOIN Service_Logo_Base_Url ON "\
    "Service_Logo.s_base_media_url_index = Service_Logo_Base_Url.s_base_media_url_index"

#define SERVICE_ID_FROM_SERVICE         "(s_ServiceTriplet&281470681743360 >> 32)"
#define SERVICE_ID_FROM_SERVICE_LOGO    "(s_service_triplet&281470681743360 >> 32)"

/* ServiceLogoIndex Table create statement */
#define ENC_SERVICE_LOGO_TOC_TABLE_CREATE \
    "CREATE TABLE IF NOT EXISTS "ENC_SERVICE_LOGO_INDEX_TABLE"(lcn INTEGER PRIMARY KEY, "\
        "s_service_id INTEGER, s_preference INTEGER, "\
        "s_tag TEXT, s_sensara_poster_url TEXT, s_mhc_logo_url TEXT);"

/* Insert new entries to ServiceLogoIndex received from Service_Logo(MHC logo) */
#define ENC_SERVICE_LOGO_INDEX_TABLE_INSERT \
    "INSERT INTO "ENC_SERVICE_LOGO_INDEX_TABLE"(lcn, s_service_id, s_preference, s_mhc_logo_url) "\
        "SELECT s_LCN, s_ServiceTriplet, 0, (s_base_media_url || s_partial_url) "FROM_SERVICE_LOGO\
        " LEFT JOIN SERVICE ON s_service_triplet = s_ServiceTriplet WHERE NOT EXISTS "\
        "(SELECT lcn FROM "ENC_SERVICE_LOGO_INDEX_TABLE" WHERE lcn = s_LCN) AND s_service_triplet = s_ServiceTriplet"

/* Update latest logo received from Service_Logo (MHC logo) based on service id */
#define ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_URL \
    "UPDATE "ENC_SERVICE_LOGO_INDEX_TABLE" SET "\
        "s_preference = (SELECT CASE WHEN s_mhc_logo_url IS NULL OR s_mhc_logo_url NOT LIKE "\
            "(s_base_media_url || s_partial_url) THEN 0 ELSE s_preference END "\
            FROM_SERVICE_LOGO " WHERE s_service_id = "SERVICE_ID_FROM_SERVICE_LOGO"),"\
        "s_mhc_logo_url = (SELECT CASE WHEN s_mhc_logo_url IS NULL OR s_mhc_logo_url NOT LIKE "\
            "(s_base_media_url || s_partial_url) THEN "\
            "(s_base_media_url || s_partial_url) ELSE s_mhc_logo_url END "\
            FROM_SERVICE_LOGO " WHERE s_service_id = "SERVICE_ID_FROM_SERVICE_LOGO") "\
        "WHERE s_service_id IN (SELECT "SERVICE_ID_FROM_SERVICE_LOGO" FROM Service_Logo)"

/* Update the new LCN to temporary value (negating the original value) */
#define ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN_TEMP \
    "UPDATE "ENC_SERVICE_LOGO_INDEX_TABLE" SET lcn=-lcn WHERE lcn IN (SELECT s_LCN FROM SERVICE JOIN "\
        ENC_SERVICE_LOGO_INDEX_TABLE" ON s_service_id = (s_ServiceTriplet&281470681743360>>32) "\
        "WHERE s_service_id = (s_ServiceTriplet&281470681743360>>32) AND lcn != s_LCN);"

/* Update LCN on BAT update when Service changes with LCN changes/reordering */
#define ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN \
    "UPDATE "ENC_SERVICE_LOGO_INDEX_TABLE" SET lcn = (SELECT CASE WHEN lcn != s_LCN THEN s_LCN ELSE lcn END FROM "\
        "SERVICE WHERE s_service_id = "SERVICE_ID_FROM_SERVICE") "\
        "WHERE s_service_id IN (SELECT "SERVICE_ID_FROM_SERVICE" FROM SERVICE)"

/* Update Service id on BAT update when Service Id changes for existing LCN */
#define ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_SERVICE_ID \
    "UPDATE "ENC_SERVICE_LOGO_INDEX_TABLE" SET s_service_id = (SELECT CASE WHEN (s_service_id IS NULL) OR "\
        "(s_service_id != "SERVICE_ID_FROM_SERVICE") THEN "SERVICE_ID_FROM_SERVICE" ELSE s_service_id END FROM SERVICE "\
        "WHERE lcn = s_LCN) WHERE lcn IN (SELECT s_LCN FROM SERVICE)"

/* Query to check whether the URL already present or not */
#define ENC_SERVICE_LOGO_INDEX_GET_ENTRY_FROM_MHC_LOGO  \
    "SELECT s_preference, s_sensara_poster_url FROM "ENC_SERVICE_LOGO_INDEX_TABLE" WHERE s_mhc_logo_url='%s'"

/* Query to get number of default posters configured */
#define ENC_SERVICE_LOGO_INDEX_GET_DEFAULT_POSTERS \
    "SELECT lcn, s_sensara_poster_url FROM "ENC_SERVICE_LOGO_INDEX_TABLE" WHERE s_preference=1 AND lcn>0"

/* Query to get number of overridden posters configured */
#define ENC_SERVICE_LOGO_INDEX_GET_OVERRIDDEN_POSTERS \
    "SELECT lcn, s_mhc_logo_url FROM "ENC_SERVICE_LOGO_INDEX_TABLE" WHERE s_preference=0 AND lcn>0"

#define MAX_DB_LEN                      (128)
#define QUERY_LEN                       (256)
#define ALIAS_SERVICE_DB                "DB_SERVICE"
#define ALIAS_SERV_LOGO_DB              "SER_LOGO"
#define ATTACH_DB                       "ATTACH DATABASE '%s' AS '%s'"
#define DETACH_DB                       "DETACH DATABASE '%s'"

#define GET_DB_NAME(db_index) \
            ((ENC_TOC_DB_INDEX_PRIMARY == db_index) ? \
                ENC_SERVICE_LOGO_TOC_DB_NAME : ENC_SERVICE_LOGO_TOC_BKUP_DB_NAME)

/********* Static Variable Declarations **************/
static DBENGINE_API_DbContext *f_db_handle[ENC_TOC_DB_INDEX_MAX];
static bool f_service_logo_toc_used = false;

/********* Static Functions **************/
static void ReadConfigFile(void);

static void OpenDBs(bool *is_primary_db_fine, bool *is_secondary_db_fine);

static MDM_ENC_STATUS FlushAndCreateDB(ENC_TOC_DB_INDEX db_index);

static MDM_ENC_STATUS FlushAndCreateDBs(void);

static MDM_ENC_STATUS HandleSchemaChangeAndPowerFailure(
                                            bool    is_primary_db_fine,
                                            bool    is_secondary_db_fine);

static MDM_ENC_STATUS ApplyUserVersion(void);

static int serviceLogoTocCallback(void *pArg,
                                  int  num_line,
                                  char **parameter_array,
                                  char **param);

static int serviceLogoTocCountCallback(void *pArg,
                                       int  num_line,
                                       char **parameter_array,
                                       char **param);

static int GetLengthOfVersionString(char *version_str);

/********* Exposed/Internal Functions **************/

/* Method to get the functionality/feature enabled status */
bool SERVICELOGO_TOC_IsSupported(void)
{
    return f_service_logo_toc_used;
}

/*
 * 1. Read config from enc.cfg, ENC_SERVICE_LOGO_TOC_USED.
 * 2. Open the DB and check for corruption.
 * 3. Create ServiceLogoIndex table if not exist(used in case of
 *      corruption recovery and DB file not found case).
 */
MDM_ENC_STATUS SERVICELOGO_TOC_OpenDb(void)
{
    MDM_ENC_STATUS  return_status = MDM_ENC_STATUS_OK;
    bool            is_primary_db_fine = false;
    bool            is_secondary_db_fine = false;

    MDM_DECLARE_FUNCTION("SERVICELOGO_TOC_OpenDb");
    MDM_LOG_FN_ENTRY();

    ReadConfigFile();

    if (false == f_service_logo_toc_used)
    {
        MDM_LOG_INFO1(("not supported"));
        MDM_LOG_FN_EXIT(return_status);
        return return_status;
    }

    OpenDBs(&is_primary_db_fine, &is_secondary_db_fine);

    /* Both DBs are corrupted or NOT available */
    if ((false == is_primary_db_fine) && (false == is_secondary_db_fine))
    {
        return_status = FlushAndCreateDBs();
    }
    else /* Handle Rool-forward, Roll-backward & Power failure recovery cases */
    {
        return_status = HandleSchemaChangeAndPowerFailure(
                            is_primary_db_fine, is_secondary_db_fine);
    }

    return_status = ApplyUserVersion();

    MDM_LOG_INFO1(("SERVICELOGO_TOC_OpenDb: return_status[%x]", return_status));
    MDM_LOG_FN_EXIT(return_status);
    return return_status;
}

/* Update LCN/Triplet when BAT changes based on service_db */
MDM_ENC_STATUS SERVICELOGO_TOC_UpdateServiceInfo(char *service_db)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS       db_status = DBENGINE_API_STATUS_ERROR;
    ENC_TOC_DB_INDEX    db_index = ENC_TOC_DB_INDEX_MAX;
    char                query_buffer[QUERY_LEN] = {0};
    int                 num_lcn_updated = 0U;

    MDM_DECLARE_FUNCTION("SERVICELOGO_TOC_UpdateServiceInfo");
    MDM_LOG_FN_ENTRY();

    if (false == f_service_logo_toc_used)
    {
        MDM_LOG_INFO1(("not supported"));
        MDM_LOG_FN_EXIT(return_status);
        return return_status;
    }

    /* Update in both primary and backup db */
    for (db_index = ENC_TOC_DB_INDEX_PRIMARY; db_index < ENC_TOC_DB_INDEX_MAX; db_index ++)
    {
        /* 1. Attach service_db */
        snprintf(query_buffer, (size_t)QUERY_LEN, ATTACH_DB, service_db, ALIAS_SERVICE_DB);
        MDM_LOG_INFO1(("Attach DB:[%s]", query_buffer));

        if (DBENGINE_API_STATUS_OK == (db_status = DBENGINE_API_Exec(
                f_db_handle[db_index], query_buffer, NULL, NULL, NULL)))
        {
            /* 2. Update New LCN to temporary value to avoid UNIQUE constraint on PRIMARY KEY */
            if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                    f_db_handle[db_index],
                    (const char *)ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN_TEMP,
                    NULL,
                    NULL,
                    NULL)))
            {
                MDM_LOG_ERROR(("update failed: [0x%X] err_msg:%s query:%s", db_status,
                                ENC_TOC_DBErrorMsg(f_db_handle[db_index]),
                                ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN_TEMP));
                return_status = MDM_ENC_STATUS_NOT_OK;
            }

            /* Update the LCN only when it modified */
            if ((DBENGINE_API_STATUS_OK == DBENGINE_API_GetChanges(f_db_handle[db_index], &num_lcn_updated)) &&
                (num_lcn_updated > 0))
            {
                MDM_LOG_INFO1(("num_lcn_updated:[%d]", num_lcn_updated));
                /* 3. Update New LCN based on service id */
                if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                        f_db_handle[db_index],
                        (const char *)ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN,
                        NULL,
                        NULL,
                        NULL)))
                {
                    MDM_LOG_ERROR(("update failed: [0x%X] err_msg:%s query:%s", db_status,
                                    ENC_TOC_DBErrorMsg(f_db_handle[db_index]),
                                    ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN));
                    return_status = MDM_ENC_STATUS_NOT_OK;
                }
            }

            /* 4. Update service id based on LCN */
            if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                        f_db_handle[db_index],
                        (const char *)ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_SERVICE_ID,
                        NULL,
                        NULL,
                        NULL)))
            {
                MDM_LOG_ERROR(("update failed: [0x%X] err_msg:%s query:%s", db_status,
                                ENC_TOC_DBErrorMsg(f_db_handle[db_index]),
                                ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_SERVICE_ID));
                return_status = MDM_ENC_STATUS_NOT_OK;
            }

            MDM_LOG_INFO1(("ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN_TEMP query:[%s]", ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN_TEMP));
            MDM_LOG_INFO1(("ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN query:[%s]", ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_LCN));
            MDM_LOG_INFO1(("ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_SERVICE_ID query:[%s]", ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_SERVICE_ID));

            /* 5. Detach service_db even if any of above operation fails. */
            snprintf(query_buffer, (size_t)QUERY_LEN, DETACH_DB, ALIAS_SERVICE_DB);
            MDM_LOG_INFO1(("Detach DB:[%s]", query_buffer));
            if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                    f_db_handle[db_index], query_buffer, NULL, NULL, NULL)))
            {
                MDM_LOG_ERROR(("detach failed: [0x%X] err_msg:%s", db_status,
                                ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
                return_status = MDM_ENC_STATUS_NOT_OK;
            }
        }
        else
        {
            MDM_LOG_ERROR(("attach failed: [0x%X] err_msg:%s", db_status,
                            ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
            return_status = MDM_ENC_STATUS_NOT_OK;
        }
    }
    MDM_LOG_INFO1(("db_status[0x%X]", db_status));
    MDM_LOG_FN_EXIT(return_status);
    return return_status;
}

/*
 * 1. Attach service_logo (from path) received.
 * 2. Update ServiceLogoIndex table via ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_URL
 *      (update/remove) s_mhc_logo_url based on service_logo.
 * 3. Attach service_db (from path) received.
 * 4. Insert into ServiceLogoIndex table via ENC_SERVICE_LOGO_INDEX_TABLE_INSERT
 *      (add new entries).
 * 5. Detach service_db.
 * 6. Detach service_logo.
 */
MDM_ENC_STATUS SERVICELOGO_TOC_UpdateUrl(char *service_logo, char *service_db)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    SYSTEM_STATUS       db_status = DBENGINE_API_STATUS_ERROR;
    ENC_TOC_DB_INDEX    db_index = ENC_TOC_DB_INDEX_MAX;
    char                query_buffer[QUERY_LEN] = {0};

    MDM_DECLARE_FUNCTION("SERVICELOGO_TOC_UpdateUrl");
    MDM_LOG_FN_ENTRY();

    if (false == f_service_logo_toc_used)
    {
        MDM_LOG_INFO1(("not supported"));
        MDM_LOG_FN_EXIT(return_status);
        return return_status;
    }

    /* Update in both primary and backup db */
    for (db_index = ENC_TOC_DB_INDEX_PRIMARY; db_index < ENC_TOC_DB_INDEX_MAX; db_index ++)
    {
        /* 1. Attach service_logo DB */
        snprintf(query_buffer, (size_t)QUERY_LEN, ATTACH_DB, service_logo, ALIAS_SERV_LOGO_DB);
        MDM_LOG_INFO1(("Attach DB:[%s]", query_buffer));

        if (DBENGINE_API_STATUS_OK == (db_status = DBENGINE_API_Exec(
                f_db_handle[db_index], query_buffer, NULL, NULL, NULL)))
        {
            /* 2. Update ServiceLogoIndex table with new mhc logo url and preference if any changed */
            if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                        f_db_handle[db_index],
                        (const char *)ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_URL,
                        NULL,
                        NULL,
                        NULL)))
            {
                MDM_LOG_ERROR(("update failed: [0x%X] err_msg:%s query:%s", db_status,
                                ENC_TOC_DBErrorMsg(f_db_handle[db_index]),
                                ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_URL));
                return_status = MDM_ENC_STATUS_NOT_OK;
            }
            else
            {
                MDM_LOG_INFO1(("ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_URL success query[%s]", ENC_SERVICE_LOGO_INDEX_TABLE_UPDATE_URL));

                /* 3. Attach service_db (from path) received. */
                snprintf(query_buffer, (size_t)QUERY_LEN, ATTACH_DB, service_db, ALIAS_SERVICE_DB);
                MDM_LOG_INFO1(("Attach DB:[%s]", query_buffer));

                if (DBENGINE_API_STATUS_OK == (db_status = DBENGINE_API_Exec(
                        f_db_handle[db_index], query_buffer, NULL, NULL, NULL)))
                {
                    /* 4. Insert into ServiceLogoIndex table */
                    if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                                f_db_handle[db_index],
                                (const char *)ENC_SERVICE_LOGO_INDEX_TABLE_INSERT,
                                NULL,
                                NULL,
                                NULL)))
                    {
                        MDM_LOG_ERROR(("insert failed: [0x%X] err_msg:%s", db_status,
                                        ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
                        return_status = MDM_ENC_STATUS_NOT_OK;
                    }

                    MDM_LOG_INFO1(("ENC_SERVICE_LOGO_INDEX_TABLE_INSERT query:[%s]", ENC_SERVICE_LOGO_INDEX_TABLE_INSERT));

                    /* 5. Detach service_db even if any of above operation fails. */
                    snprintf(query_buffer, (size_t)QUERY_LEN, DETACH_DB, ALIAS_SERVICE_DB);
                    MDM_LOG_INFO1(("Detach DB:[%s]", query_buffer));
                    if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                            f_db_handle[db_index], query_buffer, NULL, NULL, NULL)))
                    {
                        MDM_LOG_ERROR(("detach failed: [0x%X] err_msg:%s", db_status,
                                        ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
                        return_status = MDM_ENC_STATUS_NOT_OK;
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("attach failed: [0x%X] err_msg:%s", db_status,
                                    ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
                    return_status = MDM_ENC_STATUS_NOT_OK;
                }
            }

            /* 6. Detach service_logo even if any of above operation fails. */
            snprintf(query_buffer, (size_t)QUERY_LEN, DETACH_DB, ALIAS_SERV_LOGO_DB);
            MDM_LOG_INFO1(("Detach DB:[%s]", query_buffer));
            if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                    f_db_handle[db_index], query_buffer, NULL, NULL, NULL)))
            {
                MDM_LOG_ERROR(("detach failed: [0x%X] err_msg:%s", db_status,
                                ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
                return_status = MDM_ENC_STATUS_NOT_OK;
            }
        }
        else
        {
            MDM_LOG_ERROR(("attach failed: [0x%X] err_msg:%s", db_status,
                            ENC_TOC_DBErrorMsg(f_db_handle[db_index])));
            return_status = MDM_ENC_STATUS_NOT_OK;
        }
    }
    MDM_LOG_INFO1(("db_status[0x%X]", db_status));
    MDM_LOG_FN_EXIT(return_status);
    return return_status;
}

/* Check for the availability of MHC logo.
 * Expected existing_alternate_url as array of ENC_SERVICE_LOGO_TOC_MAX_URL_LEN size
 */
bool SERVICELOGO_TOC_IsMhcLogoExist(char                    *media_url,
                                    uint16_t                media_url_len,
                                    char                    *existing_alternate_url,
                                    DBENGINE_API_DbContext  *db_handle)
{
    SYSTEM_STATUS               db_status = DBENGINE_API_STATUS_ERROR;
    ENC_SERVICE_LOGO_TOC_RECORD toc_info = {0};
    char                        query_buffer[QUERY_LEN] = {0};
    bool                        logo_exist = false;

    MDM_DECLARE_FUNCTION("SERVICELOGO_TOC_IsMhcLogoExist");

    if (false == f_service_logo_toc_used)
    {
        return logo_exist;
    }

    snprintf(query_buffer,
            (size_t)QUERY_LEN,
            ENC_SERVICE_LOGO_INDEX_GET_ENTRY_FROM_MHC_LOGO,
            media_url);

    toc_info.sensara_url = existing_alternate_url;
    toc_info.sensara_url_len = ENC_SERVICE_LOGO_TOC_MAX_URL_LEN;
    db_status = DBENGINE_API_Exec(db_handle, query_buffer,
                    serviceLogoTocCallback, (void *)&toc_info, NULL);
    if ((DBENGINE_API_STATUS_OK == db_status) &&
        (ENC_LOGO_PREFERENCE_MHC != toc_info.preference))
    {
        /* Return true if alternate logo present corresponding to the MHC logo */
        logo_exist = true;
    }
    MDM_LOG_INFO1(("logo_exist[%d] preference[%d] media_url[%s] alternate_url[%s]",
        logo_exist, toc_info.preference, media_url, existing_alternate_url));
    return logo_exist;
}

/* Currently removed only version.txt.
 * On reboot fresh poster gets updated from /NDS/poster.
 * All the downloaded files from RMD remains in flash.
 */
MDM_ENC_STATUS SERVICELOGO_TOC_ResetInfo(void)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    ENC_STORAGE_INFO    storage_info = {0};
    UBYTE               version_file_name[MAX_DB_LEN] = {0};

    MDM_DECLARE_FUNCTION("SERVICELOGO_TOC_ResetInfo");
    MDM_LOG_FN_ENTRY();

    if (false == f_service_logo_toc_used)
    {
        MDM_LOG_INFO1(("not supported"));
        MDM_LOG_FN_EXIT(return_status);
        return return_status;
    }

    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

    snprintf((char *)version_file_name,
        (size_t)MAX_DB_LEN,
        "%sversion.txt",
        storage_info.info[1].path);

    if (remove((const char *)version_file_name) == -1)
    {
        return_status = MDM_ENC_STATUS_ERROR;
        MDM_LOG_FATAL(("Failed to remove the version.txt file, error: %s", strerror(errno)));
    }

    /* Delete downloaded service logo from storage */
    return_status = ENC_TOC_DeletePosters(MDM_ENC_STORAGE_STATUS_DOWNLOADED, MDM_ENC_ASSET_TYPE_SERVICE_POSTER);
    if (return_status != MDM_ENC_STATUS_OK)
    {
        MDM_LOG_FATAL(("Failed to delete posters: return_status: 0x%X", return_status));
    }
    else
    {
        return_status = ENC_TOC_DeleteRowsInIndexDB(MDM_ENC_STORAGE_STATUS_DOWNLOADED, MDM_ENC_ASSET_TYPE_SERVICE_POSTER);
        if (return_status != MDM_ENC_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to delete entries from TOC table: return_status: 0x%X", return_status));
        }
    }
    return return_status;
}

MDM_ENC_STATUS SERVICELOGO_TOC_GetDiagnosticsInfo(char *diaginfo_buffer, uint16_t buffer_size)
{
    ENC_STORAGE_INFO            storage_info = {0};
    char                        version_file_name[MAX_DB_LEN] = {0};
    FILE                        *fp = NULL;
    char                        *line = NULL;
    size_t                      len = 0;
    int                         buffer_index = 0;
    SYSTEM_STATUS               db_status = DBENGINE_API_STATUS_ERROR;
    ENC_SERVICE_LOGO_TOC_COUNT  toc_count = {0};

    if (false == f_service_logo_toc_used)
    {
        MDM_LOG_INFO1(("not supported"));
        MDM_LOG_FN_EXIT(MDM_ENC_STATUS_NOT_OK);
        return MDM_ENC_STATUS_NOT_OK;
    }

    MDM_LOG_INFO1(("SERVICELOGO_TOC_GetDiagnosticsInfo: buffer_size[%d]", buffer_size));

    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

    snprintf((char *)version_file_name,
        (size_t)MAX_DB_LEN,
        "%sversion.txt",
        storage_info.info[1].path);

    /* Get poster version info and fill in diaginfo_buffer */
    fp = fopen(version_file_name, "r");
    if (NULL != fp)
    {
        while (getline(&line, &len, fp) != -1)
        {
            if (line[0] != '#')
            {
                buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                        (size_t)(buffer_size - buffer_index),
                                        "**** POSTER INFO: version:%.*s",
                                        GetLengthOfVersionString(line),
                                        line);
                break;
            }
        }
        fclose(fp);
        fp = NULL;
    }

    /* Get Default poster details and fill in diaginfo_buffer */
    toc_count.base_path = (char *)storage_info.info[1].path;
    db_status = DBENGINE_API_Exec(f_db_handle[ENC_TOC_DB_INDEX_PRIMARY],
                    ENC_SERVICE_LOGO_INDEX_GET_DEFAULT_POSTERS,
                    serviceLogoTocCountCallback, (void *)&toc_count, NULL);
    if (DBENGINE_API_STATUS_OK == db_status)
    {
        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                (size_t)(buffer_size - buffer_index),
                                " DP:%d/%d",
                                toc_count.num_poster_available,
                                toc_count.num_poster_configured);
        MDM_LOG_INFO1(("Default posters: num_available[%d] num_configured[%d]",
            toc_count.num_poster_available, toc_count.num_poster_configured));
    }

    /* Get Overridden poster details and fill in diaginfo_buffer */
    toc_count.num_poster_configured = toc_count.num_poster_available = 0;
    db_status = DBENGINE_API_Exec(f_db_handle[ENC_TOC_DB_INDEX_PRIMARY],
                    ENC_SERVICE_LOGO_INDEX_GET_OVERRIDDEN_POSTERS,
                    serviceLogoTocCountCallback, (void *)&toc_count, NULL);
    if (DBENGINE_API_STATUS_OK == db_status)
    {
        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                (size_t)(buffer_size - buffer_index),
                                " OP:%d/%d ****",
                                toc_count.num_poster_available,
                                toc_count.num_poster_configured);
        MDM_LOG_INFO1(("Overridden posters: num_available[%d] num_configured[%d]",
            toc_count.num_poster_available, toc_count.num_poster_configured));
    }
    MDM_LOG_INFO1(("diaginfo_buffer:[%s] buffer_size[%d] buffer_filled[%d]",
            diaginfo_buffer, buffer_size, buffer_index));
    return MDM_ENC_STATUS_OK;
}

/********* static functions **************/
static void ReadConfigFile(void)
{
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    MDM_DECLARE_FUNCTION("ReadConfigFile");

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_OpenFile(
                        (char *)ENC_CONFIG_FILE, &config_handle))
    {
        MDM_LOG_FATAL(("Failed to open ENC config file"));
    }
    else if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetBooleanValue(
                        config_handle,
                        MDM_ENC_SERVICE_LOGO_TOC,
                        ENC_SERVICE_LOGO_TOC_USED,
                        &f_service_logo_toc_used))
    {
        f_service_logo_toc_used = false;
        MDM_LOG_INFO1(("Failed to read ENC_SERVICE_LOGO_TOC_USED, keeping"
            " default, f_service_logo_toc_used[%d]", f_service_logo_toc_used));
    }
    else
    {
        MDM_LOG_INFO1(("f_service_logo_toc_used[%d]", f_service_logo_toc_used));
        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
           MDM_LOG_FATAL(("Failed to close config file"));
        }
    }
}

static void OpenDBs(bool *is_primary_db_fine, bool *is_secondary_db_fine)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    ENC_TOC_DB_INDEX    db_index = ENC_TOC_DB_INDEX_MAX;

    /* Open DB's and check integrity */
    for (db_index = ENC_TOC_DB_INDEX_PRIMARY; db_index < ENC_TOC_DB_INDEX_MAX; db_index ++)
    {
        return_status = ENC_TOC_OpenDB(&(f_db_handle[db_index]), GET_DB_NAME(db_index));
        if (MDM_ENC_STATUS_OK == return_status)
        {
            return_status = ENC_TOC_CheckDBIntegrity(f_db_handle[db_index]);
        }

        if (MDM_ENC_STATUS_OK == return_status)
        {
            if (ENC_TOC_DB_INDEX_PRIMARY == db_index)
            {
                *is_primary_db_fine = true;
            }
            else if (ENC_TOC_DB_INDEX_BACKUP == db_index)
            {
                *is_secondary_db_fine = true;
            }
        }
    }
}

static MDM_ENC_STATUS FlushAndCreateDB(ENC_TOC_DB_INDEX db_index)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    ENC_STORAGE_INFO    storage_info = {0};
    UBYTE               db_file_name[MAX_DB_LEN] = {0};
    SYSTEM_STATUS       db_status = DBENGINE_API_STATUS_ERROR;

    MDM_DECLARE_FUNCTION("FlushAndCreateDB");

    if (NULL != f_db_handle[db_index])
    {
        ENC_TOC_CloseDB(f_db_handle[db_index]);
        f_db_handle[db_index] = NULL;
    }

    (void)ENC_RetrieveStorageConfigDetails(&storage_info);

    snprintf((char *)db_file_name,
        (size_t)MAX_DB_LEN,
        "%s%s",
        storage_info.info[1].path,
        GET_DB_NAME(db_index));

    if (remove((const char *)db_file_name) == -1)
    {
        MDM_LOG_FATAL(("Deletion of corrupted ServiceLogo TOC DB %s Failed %s",
                    db_file_name, strerror(errno)));
    }
    else
    {
        return_status = ENC_TOC_OpenDB(&(f_db_handle[db_index]), GET_DB_NAME(db_index));
    }
    MDM_LOG_INFO1(("%s reopened", GET_DB_NAME(db_index)));

    /* Create ServiceLogoIndex table */
    if (MDM_ENC_STATUS_OK == return_status)
    {
        if (DBENGINE_API_STATUS_OK != (db_status = DBENGINE_API_Exec(
                        f_db_handle[db_index],
                        (const char *)ENC_SERVICE_LOGO_TOC_TABLE_CREATE,
                        NULL,
                        NULL,
                        NULL)))
        {
            MDM_LOG_ERROR(("create table failed: [0x%X] err_msg:%s", db_status,
                            ENC_TOC_DBErrorMsg(f_db_handle[ENC_TOC_DB_INDEX_PRIMARY])));
            return_status = MDM_ENC_STATUS_NOT_OK;
        }
        else
        {
            return_status = MDM_ENC_STATUS_OK;
        }
    }
    return return_status;
}

static MDM_ENC_STATUS FlushAndCreateDBs(void)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    ENC_TOC_DB_INDEX    db_index = ENC_TOC_DB_INDEX_MAX;

    for (db_index = ENC_TOC_DB_INDEX_PRIMARY; db_index < ENC_TOC_DB_INDEX_MAX; db_index ++)
    {
        return_status = FlushAndCreateDB(db_index);
    }
    return return_status;
}

static MDM_ENC_STATUS HandleSchemaChangeAndPowerFailure(
                                            bool    is_primary_db_fine,
                                            bool    is_secondary_db_fine)
{
    MDM_ENC_STATUS      return_status = MDM_ENC_STATUS_OK;
    ENC_TOC_DB_INDEX    copy_from_db_index = ENC_TOC_DB_INDEX_MAX;
    ENC_TOC_DB_INDEX    copy_from_db_to = ENC_TOC_DB_INDEX_MAX;
    int32_t             new_user_version = ENC_SERVICE_LOGO_DB_SCHEMA_USER_VERSION;
    int32_t             user_version = 0;

    MDM_DECLARE_FUNCTION("HandleSchemaChangeAndPowerFailure");

    if (true == is_primary_db_fine)
    {
        /* Copy from primarty to secondary */
        copy_from_db_index = ENC_TOC_DB_INDEX_PRIMARY;
        copy_from_db_to = ENC_TOC_DB_INDEX_BACKUP;
    }
    else /* (false == is_primary_db_fine) - primary DB has got corrupted */
    {
         /* Copy from secondary to primary */
        copy_from_db_index = ENC_TOC_DB_INDEX_BACKUP;
        copy_from_db_to = ENC_TOC_DB_INDEX_PRIMARY;
    }

    MDM_LOG_INFO1(("copy_from_db_index[%d]", copy_from_db_index));

    return_status = ENC_TOC_GetUserVersion(f_db_handle[copy_from_db_index], &user_version);
    if ((MDM_ENC_STATUS_OK != return_status) || (0 == user_version) || (new_user_version != user_version))
    {
        /* !!! We've ONLY one db in our hand. And there are CRITICAL issues. !!
        Recreate when user_version is old. We don't handle migration as of now.
        So, Back to flush and recreate */
        ENC_TOC_CloseDB(f_db_handle[copy_from_db_index]);
        MDM_LOG_FATAL(("return_status = 0x%x Version=0x%x new_user_version=0x%x!!!", return_status, user_version, new_user_version));
        return_status = FlushAndCreateDBs();
    }
    else
    {
        if (true == is_primary_db_fine)
        {
            /* Since primary is fine, try to delete the backup database
            whether or not it exists and copy it from primary DB */
            /* This will open secondary DB file */
            return_status = FlushAndCreateDB(ENC_TOC_DB_INDEX_BACKUP);
        }
        else /* (FALSE == is_primary_db_fine) - primary DB has got corrupted */
        {
            /* To arrive here, secondary DB must be fine */
            return_status = FlushAndCreateDB(ENC_TOC_DB_INDEX_PRIMARY);
        }

        MDM_LOG_INFO1(("VERSION INFO: new_user_version[0x%x] user_version[0x%x]",
                    new_user_version, user_version));
        if (new_user_version != user_version)
        {
            /* Handle schema migration any */
            MDM_LOG_WARN(("schema has changed"));
        }

        return_status = DBENGINE_API_CopyDatabase(
                                f_db_handle[copy_from_db_index],
                                f_db_handle[copy_from_db_to]);
        MDM_LOG_INFO1(("DBENGINE_API_CopyDatabase: return_status[0x%X]", return_status));
        if (DBENGINE_API_STATUS_OK != return_status)
        {
            return_status = MDM_ENC_STATUS_ERROR;
        }
    }
    MDM_LOG_INFO1(("return_status[0x%X]", return_status));
    return return_status;
}

static MDM_ENC_STATUS ApplyUserVersion(void)
{
    MDM_ENC_STATUS   return_status = MDM_ENC_STATUS_OK;
    ENC_TOC_DB_INDEX db_index = ENC_TOC_DB_INDEX_MAX;
    int32_t          new_user_version = ENC_SERVICE_LOGO_DB_SCHEMA_USER_VERSION;

    for (db_index = ENC_TOC_DB_INDEX_PRIMARY;
         db_index < ENC_TOC_DB_INDEX_MAX;
         db_index ++)
    {
        return_status = ENC_TOC_UpdateUserVersion(
                                f_db_handle[db_index], new_user_version);
        if (MDM_ENC_STATUS_OK != return_status)
        {
            MDM_LOG_WARN(("Failed to update user version, db_index[%d]", db_index));
            /* Ignore error. Need to update version for all db */
        }
    }
    MDM_LOG_INFO1(("ApplyUserVersion: return_status[0x%X]", return_status));
    return return_status;
}

static int serviceLogoTocCallback(void *pArg,
                                  int  num_line,
                                  char **parameter_array,
                                  char **param)
{
    ENC_SERVICE_LOGO_TOC_RECORD *toc_info = pArg;

    toc_info->preference = atoi(parameter_array[0]);
    if ((NULL != parameter_array[1]) && (NULL != toc_info->sensara_url))
    {
        /* NULL already present in toc_info->sensara_url */
        strncpy(toc_info->sensara_url,
                parameter_array[1],
                (size_t)(toc_info->sensara_url_len - 1));
    }
    return 0;
}

static int serviceLogoTocCountCallback(void *pArg,
                                       int  num_line,
                                       char **parameter_array,
                                       char **param)
{
    ENC_SERVICE_LOGO_TOC_COUNT  *toc_info = pArg;
    char                        file_name[MAX_DB_LEN] = {0};
    struct stat                 st = {0};

    toc_info->num_poster_configured ++;
    if (NULL != parameter_array[1])
    {
        snprintf((char *)file_name,
                (size_t)MAX_DB_LEN,
                "%s%s",
                toc_info->base_path,
                (parameter_array[1] + 1));
        if (0 == stat(file_name, &st))
        {
            toc_info->num_poster_available ++;
        }
        else
        {
            MDM_LOG_INFO1(("Poster not available for LCN: %d filename:%s", parameter_array[0], parameter_array[1]));
        }
    }
    return 0;
}

/* Get length of the string until new line or \r */
static int GetLengthOfVersionString(char *version_str)
{
    int str_len = 0;

    while (version_str[str_len] != '\0' && version_str[str_len] != '\r')
    {
        str_len ++;
    }
    return str_len;
}

