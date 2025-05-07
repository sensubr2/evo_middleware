/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &     C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB
*  File Name           : azsearch.h
*  Author              : Karthickr
*  Creation Date       :
*
*  Description         : AZ Search schema
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "assert.h"
#include "system_common.h"

/* API includes */
#include "apitype.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "apidbm.h"
#include "api_cmm.h"
#include "apisienq.h"

/* Intermodule includes */
#include "coredbg.h"
#include "bfs.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#include "dbengine_api.h"

/* Intramodule includes */
#include "dbconfig.h"
#include "cdbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#include "azsearch.h"

#define CDB_AZ_MAX_EVENT_NAME_LENGTH        (2)

/************** Static function Declarations START*****************************/
static STATUS CDB_AZ_StartupDb(CDB_CONFIG *cdb_conf);
static STATUS CDB_AZ_ShutDownDb(void);
static void CDB_AZ_DoVacuum(USHORT num_of_serv);
static STATUS CDB_AZ_DiscardEventsFromDB(USHORT serv_index, UBYTE bit, UBYTE start_day, UBYTE end_day);
static STATUS CDB_AZ_SearchEvents(CDB_SEARCH_PARAMS *param, void *rowid_list, USHORT *num_row_ids);
static void CDB_AZ_CancelSearch(void);
static STATUS CDB_AZ_GetSearchResults (void *row_id_list, USHORT cur_row,  USHORT *get_n_items, void *search_results, cdb_ct_callback callback);
static STATUS CDB_AZ_DropDB(USHORT day_index);
/************** Static function Declarations END*****************************/



static CDB_SCHEMA_CLASS az_schema_methods =
{
    CDB_AZ_StartupDb,
    CDB_AZ_ShutDownDb,
    NULL,
    NULL,
    CDB_AZ_DiscardEventsFromDB,
    NULL,
    CDB_InitSearchResultBuffer,
    CDB_FreeSearchResultBuffer,
    CDB_AZ_CancelSearch,
    CDB_AZ_SearchEvents,
    CDB_AZ_GetSearchResults,
    CDBSearchResultsCB,
    CDB_AZ_DoVacuum,
    NULL,
    CDB_AZ_DropDB,
#ifdef EITSC_FLASH_STORAGE    
    NULL,
    NULL,
#endif
};


static CDB_CONFIG f_cdb_az_config;
static DBENGINE_API_DbContext*	f_cdb_az_handle[CDB_EI_MAX_NUMBER_OF_DAYS];

/* Schema for AZ search */
static const char *EIT_AZ_SCHEMA[] = {
    "CREATE TABLE evttbl_%d(e_id INTEGER,e_name TEXT,e_gcre INTEGER,e_sday INTEGER);",

    "INSERT OR REPLACE INTO evttbl_%d(ROWID,e_id,e_name,e_gcre,e_sday) VALUES(:A,:B,:C,:D,:E);",

    "SELECT ROWID,* FROM evttbl_%d WHERE ROWID=:A;",

    "DELETE FROM evttbl_%d WHERE ROWID>=:A AND ROWID<:B;",

    "DELETE FROM evttbl_%d;",

    NULL
};

/* vacuum statement */
static const char *VACUUM_STMT_BY_SERV =
    "INSERT INTO evttbl_%d(ROWID,e_id,e_name,e_gcre,e_sday) SELECT ROWID, * FROM MAIN_DB.evttbl_%d WHERE ROWID>=%d AND ROWID<%d;";

/* list of Prepare statement */
static DBENGINE_API_Stmt *f_az_insert_stmt[CDB_EI_MAX_NUMBER_OF_DAYS];
static DBENGINE_API_Stmt *f_az_select_stmt[CDB_EI_MAX_NUMBER_OF_DAYS];
static DBENGINE_API_Stmt *f_az_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS];



void CDBAzGetSchemaMethods(CDB_SCHEMA_CLASS** methods)
{
    *methods = &az_schema_methods;
}

/*******************************************************************************
 *
 *  Function Name : CDBAzPrepareTableStmts
 *  Description   : To prepare all the query statements
 *
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static STATUS CDBAzPrepareTableStmts (void)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int ret_status = OK;
    char query_string[CDB_QUERY_MAX_LENGTH];
    USHORT  day_index = 0;

    /* prepare the INSERT statement for all days */
    sprintf((char *)query_string, EIT_AZ_SCHEMA[ES_INSERT_INTO_TABLE], 0);

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)f_cdb_az_handle[day_index], (char*)query_string, -1, &f_az_insert_stmt[day_index], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            ret_status = (int)E_CDB_SCHEMA_CREATE_FAILED;
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzPrepareTableStmts", "Prepare insert statement (%u) failed with 0x%x", day_index, status));
            break;
        }
    }

    /* prepare the SELECT statement for all days */
    sprintf((char *)query_string, EIT_AZ_SCHEMA[ES_SELECT_FROM_TABLE], 0);
    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)f_cdb_az_handle[day_index], (char*)query_string, -1, &f_az_select_stmt[day_index], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            ret_status = (int)E_CDB_SCHEMA_CREATE_FAILED;
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzPrepareTableStmts", "Prepare select statement (%u) failed with 0x%x", day_index, status));
            break;
        }
    }

    /* prepare the DELETE statement for all days */
    sprintf((char *)query_string, EIT_AZ_SCHEMA[ES_DELETE_FROM_TABLE], 0);

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)f_cdb_az_handle[day_index], (char*)query_string, -1, &f_az_delete_stmt[day_index], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            ret_status = (int)E_CDB_SCHEMA_CREATE_FAILED;
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzPrepareTableStmts", "Prepare delete statement (%u) failed with 0x%x", day_index, status));
            break;
        }
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzPrepareTableStmts", "returns %u", status));
    return (STATUS)ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CDBAzOpenDB
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static STATUS CDBAzOpenDB(BOOLEAN create_flag)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int ret_status = OK;
    char query_string[GRID_TABLE_QUERY_SIZE] = {0};
    USHORT  day_index = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    if (create_flag == TRUE)
    {
        /* Prepare Table Creation statement here itself as it is common for all the days */
        sprintf((char *)query_string, EIT_AZ_SCHEMA[ES_CREATE_TABLE], 0);
    }

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
    {
        /* Prepare the database file name */
        sprintf ((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

        /* Open the daywise database */
        status = DBENGINE_API_Open(db_file_name, &f_cdb_az_handle[day_index]);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzOpenDB", "Open db (%u) failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_Exec(f_cdb_az_handle[day_index], "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzOpenDB", "journal mode off (%u) failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_Exec(f_cdb_az_handle[day_index], "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzOpenDB", "cache size (%u) failed with 0x%x", day_index, status));
        }

        if (create_flag == TRUE)
        {
            /* Create table */
            status = DBENGINE_API_Exec(f_cdb_az_handle[day_index], query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzOpenDB", "Table creation (%u) failed with 0x%x", day_index, status));
            }
        }
    }

    ret_status = DBEERR_TO_CDBERR(status);
    
    if (ret_status == OK)
    {
        ret_status = CDBAzPrepareTableStmts();
    }

    CDB_Unlock();

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzOpenDB", "returns %u", ret_status));
    return (STATUS)ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDBAzCloseDb
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static void CDBAzCloseDb(void)
{
    USHORT  day_index = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
    {
        status = (STATUS)DBENGINE_API_Finalize(f_az_insert_stmt[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzCloseDb", "finalize insert statement (%u) failed with 0x%x", day_index, status));
        }

        f_az_insert_stmt[day_index] = NULL;

        status = (STATUS)DBENGINE_API_Finalize(f_az_delete_stmt[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzCloseDb", "finalize delete statement (%u) failed with 0x%x", day_index, status));
        }
        f_az_delete_stmt[day_index] = NULL;

        status = (STATUS)DBENGINE_API_Finalize(f_az_select_stmt[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzCloseDb", "finalize select statement (%u) failed with 0x%x", day_index, status));
        }
        f_az_select_stmt[day_index] = NULL;

        status = (STATUS)DBENGINE_API_Close(f_cdb_az_handle[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAzCloseDb", "close db (%u) failed with 0x%x", day_index, status));
        }
        f_cdb_az_handle[day_index]  = NULL;
    }

    CDB_Unlock();
}


/*******************************************************************************
 *
 *  Function Name : CDB_AZ_DiscardEventsFromDB
 *  Description   : remove the event information from extended information
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_AZ_DiscardEventsFromDB(USHORT serv_index, UBYTE bit, UBYTE start_day, UBYTE end_day)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int ret_status = OK;
    char    query_string[CDB_QUERY_MAX_LENGTH];
    UBYTE   day_index = 0;

    bit  = bit;   /* To suppress pc-lint */

    sprintf((char *)query_string, "DELETE FROM evttbl_%d WHERE (ROWID & %u)=%d;", 0, CDB_SERV_INDEX_MASK, serv_index);

    for (day_index = (UBYTE)start_day;
        ((day_index <= (UBYTE)end_day) && (day_index < f_cdb_az_config.days_of_ei_to_store));
        day_index++)
    {
        if (f_cdb_az_handle[day_index] != NULL)
        {
            status = DBENGINE_API_Exec(f_cdb_az_handle[day_index], query_string, NULL, NULL, NULL);

            if (DBENGINE_API_STATUS_OK != status)
            {
                ret_status = (int)E_CDB_INTERNAL_ERROR;
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DiscardEventsFromDB", "del events (%u) failed with 0x%x", day_index, status));
                break;
            }
        }
    }

    return (STATUS)ret_status;
}


/*******************************************************************************
 *
 *    Function Name : CDB_AZ_DoVacuum
 *    Description   : run vacuum on program grid tables
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_AZ_DoVacuum(USHORT num_of_serv)
{
    char query_string[CDB_QUERY_MAX_LENGTH];
    USHORT  day_index = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    USHORT  serv_list_index;
    int row_begin;
    int row_end;

    /* Close all the databases before running vacuum */
    CDBAzCloseDb();

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
    {
        db_handle = NULL;

        /* Open a fresh db */
        sprintf ((char*)v_db_file_name, "%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf ((char*)v_db_file_name_actual, "v_%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

        status = DBENGINE_API_Open(v_db_file_name, &db_handle);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "open db (%u) failed with 0x%x", day_index, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "journal_mode (%u) failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "cache_size (%u) failed with 0x%x", day_index, status));
        }

        sprintf((char *)query_string, EIT_AZ_SCHEMA[ES_CREATE_TABLE], 0);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "create table (%u) failed with 0x%x", day_index, status));
            break;
        }

        sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB;", db_file_name);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

        if (DBENGINE_API_STATUS_OK != status)
        {
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "cache_size (%u) failed with 0x%x", day_index, status));
        }
        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "cache_size (%u) failed with 0x%x", day_index, status));
        }

        for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
        {

            row_begin   = (int)(CDB_ROWID_DAY_START_MASK | (serv_list_index & CDB_SERV_INDEX_MASK));
            row_end     = (int)(CDB_ROWID_DAY_END_MASK | (serv_list_index & CDB_SERV_INDEX_MASK));

            sprintf((char *)query_string, VACUUM_STMT_BY_SERV, 0, 0, row_begin, row_end);

            status = DBENGINE_API_Exec(db_handle,query_string,NULL,NULL,NULL);

            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "VACUUM_BY_SERV_STMT [%s] Failed with 0x%x", db_file_name, status));
            }
        }

        sprintf((char *)query_string, "DETACH MAIN_DB;");

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "detach main db (%u) failed with 0x%x", day_index, status));
            /* DETACH Database should not fail. Investigate if it fails */
            status = DBENGINE_API_STATUS_OK;

        }

        status = DBENGINE_API_Close(db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "close db (%u) failed with 0x%x", day_index, status));
            /* Close Database should not fail. Investigate if it fails */
            status = DBENGINE_API_STATUS_OK;

        }

        BFS_API_Delete(db_file_name);
        BFS_API_Rename(v_db_file_name_actual, db_file_name);
    }

    if (DBENGINE_API_STATUS_OK != status)
    {
        if (db_handle != NULL)
        {
            status = DBENGINE_API_Close(db_handle);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DoVacuum", "close db (%u) failed with 0x%x", day_index, status));
            }

            if (DBENGINE_API_STATUS_OK != status)
            {
                /* Close Database should not fail. Investigate if it fails */
                status = DBENGINE_API_STATUS_OK;
            }
        }

        BFS_API_Delete(v_db_file_name_actual);
    }

    CDB_Unlock();

    /* Open all the dbs again for use */
    (void)CDBAzOpenDB(FALSE);
}

/*******************************************************************************
 *
 *    Function Name : CDB_AZ_StartupDb
 *    Description   : start up the az search db
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_AZ_StartupDb(CDB_CONFIG *cdb_conf)
{
    STATUS      status = (STATUS)E_CDB_INTERNAL_ERROR;

    /* start up the az search db */
    if (cdb_conf != NULL)
    {
        f_cdb_az_config = *cdb_conf;
        status = CDBAzOpenDB(TRUE);
    }

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StartupDb", "returns %u", status));
    return status;
}

/*******************************************************************************
 *
 *    Function Name : CDB_AZ_ShutDownDb
 *    Description   : shuts down the az search db
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_AZ_ShutDownDb(void)
{
    UBYTE day_index;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    /* Close all the dbs */
    CDBAzCloseDb();

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; day_index++)
    {
        sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        /* Delete the db file */
        BFS_API_Delete(db_file_name);
    }

    memset (&f_cdb_az_config, 0 , sizeof(CDB_CONFIG));

    CDB_Unlock();

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_ShutDownDb", "shutdown az search"));

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_AZ_StoreEvent
 *  Description   : Store the contents to table using prepared statements
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_AZ_StoreEvent(UBYTE event_day, CDB_EVENT_TABLE_DATA *p_event_info)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int btree_key = 0;
    char event_name[CDB_AZ_MAX_EVENT_NAME_LENGTH + 1] = {0};

    CDBGenerateRowId(p_event_info->service_ref_index,
        p_event_info->start_time,
        p_event_info->start_day,
        &btree_key);

    memcpy(&event_name[0], &p_event_info->event_name[0], CDB_AZ_MAX_EVENT_NAME_LENGTH);

    status = DBENGINE_API_BindInt(f_az_insert_stmt[event_day], FIRST_ELEMENT, (int)btree_key);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }
    status = DBENGINE_API_BindInt(f_az_insert_stmt[event_day], SECOND_ELEMENT, (int)p_event_info->event_id);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }
    status = DBENGINE_API_BindText(f_az_insert_stmt[event_day],THIRD_ELEMENT, event_name, -1);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", event_day, status));
    }
    status = DBENGINE_API_BindInt(f_az_insert_stmt[event_day], FOURTH_ELEMENT, (int)p_event_info->event_gcre);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }
    status = DBENGINE_API_BindInt(f_az_insert_stmt[event_day], FIFTH_ELEMENT, (int)p_event_info->start_day);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }
    status = DBENGINE_API_Step(f_az_insert_stmt[event_day]);
    if (status != DBENGINE_API_STATUS_DONE)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_Step [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_Reset(f_az_insert_stmt[event_day]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_StoreEvent", "DBENGINE_API_Reset [%u] Failed with 0x%x", event_day, status));
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_AZ_SearchEvents
 *  Description   : to do search on the store events
 *
 *  Parameters    : param           - search parameters
 *                  query_buffer    - buffer to store the search query
 *                  rowid_list      - buffer to store the rowids
 *                  num_row_ids     - number of rows.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_AZ_SearchEvents(CDB_SEARCH_PARAMS *param, void *rowid_list, USHORT *num_row_ids)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT  day_index = 0;
    UBYTE  search_round;
    USHORT  query_len;
    char *limit;
    CDB_SELECT_ROWID_PAYLOAD    result;
    char query_buffer[CDB_QUERY_MAX_LENGTH]; 

    result.num_row_ids  = 0;
    result.row_id_list  = (int*)rowid_list;

    for (search_round = 0; ((search_round < CDB_MAX_SEARCH_ROUND) && (result.num_row_ids < *num_row_ids)); search_round++)
    {
        CDBBuildSearchStmt(param, search_round, query_buffer);

        query_len = (USHORT)strlen(query_buffer);
        limit = query_buffer + query_len;

        CDB_Lock();

        for (day_index = 0; ((day_index < f_cdb_az_config.days_of_ei_to_store) && (result.num_row_ids < *num_row_ids)); day_index++)
        {
            sprintf(limit, "LIMIT %u;", *num_row_ids - result.num_row_ids);

            /* start quering all  the database files */
            status = DBENGINE_API_Exec(f_cdb_az_handle[day_index], query_buffer, CDBSelectRowIDCB, (void*)&result, NULL);

            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_SearchEvents", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
            }
        }

        CDB_Unlock();
    }

    *num_row_ids = result.num_row_ids;

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_AZ_CancelSearch
 *  Description   : to cancel the current search on the store events
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_AZ_CancelSearch(void)
{
    USHORT  day_index = 0;

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; day_index++)
    {
        /* start quering all  the database files */
        DBENGINE_API_Interrupt(f_cdb_az_handle[day_index]);
    }

    CDB_Unlock();
}

/*******************************************************************************
 *
 *  Function Name : CDB_AZ_GetSearchResults
 *  Description   : to get the search result from the current search
 *
 *  Parameters    : row_id_list     - row id lists
 *                  get_n_items     - no of search results needed
 *                  search_results  - buffer to store the search results
 *                  callback        - callback functions.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_AZ_GetSearchResults (void *row_id_list, USHORT cur_row,  USHORT *get_n_items, void *search_results, cdb_ct_callback callback)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT row_index;
    DBENGINE_API_Stmt *selectRowid;
    char query_string[CDB_QUERY_MAX_LENGTH];
    USHORT day_index = 0;
    int result;
    int prev_result;
    int* result_list = (int*)row_id_list;
    int* cur_result = &result_list[cur_row];
    sprintf((char *)query_string, "SELECT ROWID,* FROM evttbl_%d WHERE ROWID=:A", 0);

    CDB_Lock();

    result      = 0;
    row_index   = 0;

    while (row_index < *get_n_items)
    {
        for (day_index = 0; day_index < f_cdb_az_config.days_of_ei_to_store; ++day_index)
        {
            /* Prepare statement once, as it has to be executed *get_n_items */
            status = DBENGINE_API_Prepare(f_cdb_az_handle[day_index], query_string, -1, &selectRowid, (void*)0);

            if (status == DBENGINE_API_STATUS_OK)
            {
                status = DBENGINE_API_BindInt(selectRowid, FIRST_ELEMENT, cur_result[row_index]);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_GetSearchResults", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                }
                prev_result = result;

                status = CDBQueryExecute(selectRowid, search_results, &result, callback);

                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_GetSearchResults", "CDBQueryExecute [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_Finalize(selectRowid);

                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_GetSearchResults", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
                }

                if (result != prev_result)
                {
                    break;
                }
            }
        }

        ++row_index;
    }

    *get_n_items    = (USHORT)result;

    CDB_Unlock();

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_AZ_DropDB
 *  Description   : to drop a day of db
 *
 *  Parameters    : day_index       - day to be dropped
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_AZ_DropDB(USHORT day_index)
{
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    CDB_Lock();

    status = DBENGINE_API_Finalize(f_az_insert_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DropDB", "finalize insert statement (%u) failed with 0x%x", day_index, status));
    }
    f_az_insert_stmt[day_index] = NULL;

    status = DBENGINE_API_Finalize(f_az_delete_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DropDB", "finalize del statement (%u) failed with 0x%x", day_index, status));
    }
    f_az_delete_stmt[day_index] = NULL;

    status = DBENGINE_API_Finalize(f_az_select_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DropDB", "finalize select statement (%u) failed with 0x%x", day_index, status));
    }
    f_az_select_stmt[day_index] = NULL;

    status = DBENGINE_API_Close(f_cdb_az_handle[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_AZ_DropDB", "finalize insert statement (%u) failed with 0x%x", day_index, status));
    }
    f_cdb_az_handle[day_index]  = NULL;

    sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    BFS_API_Delete(db_file_name);

    CDB_Unlock();

    return OK;
}

