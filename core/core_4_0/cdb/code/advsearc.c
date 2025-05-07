/*****************************************************************************
*  Copyright (c) 2003  : NDS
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
*  File Name           :
*  Author              : Karthick R
*  Creation Date       :
*
*  Description         :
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
#include "coretask.h"
#include "coredbg.h"
#include "bfs.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "cdb.h"
#include "dbengine_api.h"

/* Intramodule includes */
#include "cdbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#include "advsearc.h"


/************** Static function Declarations START*****************************/
static STATUS CDBAdvPrepareTableStmts (void);
static STATUS CDBAdvOpenDB(BOOLEAN create_flag);
static void CDBAdvCloseDb(void);
static STATUS CDB_ADV_StartupDb(CDB_CONFIG *cdb_conf);
static STATUS CDB_ADV_ShutDownDb(void);
static void CDB_ADV_DoVacuum(USHORT num_of_serv);
static STATUS CDB_ADV_DropSynopsis(USHORT num_of_serv, USHORT day_index);
static STATUS CDB_ADV_DiscardEventsFromDB(USHORT serv_index, UBYTE bit, UBYTE start_day, UBYTE end_day);
static STATUS CDB_ADV_SearchEvents(CDB_SEARCH_PARAMS *param, void *rowid_list, USHORT *num_row_ids);
static void CDB_ADV_CancelSearch(void);
static STATUS CDB_ADV_GetSearchResults (void *row_id_list, USHORT cur_row, USHORT *get_n_items, void *search_results, cdb_ct_callback callBack);
static STATUS CDB_ADV_DropDB(USHORT day_index);
/************** Static function Declarations START*****************************/

static CDB_SCHEMA_CLASS adv_schema_methods =
{
    CDB_ADV_StartupDb,
    CDB_ADV_ShutDownDb,
    NULL,
    NULL,
    CDB_ADV_DiscardEventsFromDB,
    NULL,
    CDB_InitSearchResultBuffer,
    CDB_FreeSearchResultBuffer,
    CDB_ADV_CancelSearch,
    CDB_ADV_SearchEvents,
    CDB_ADV_GetSearchResults,
    CDBSearchResultsCB,
    CDB_ADV_DoVacuum,
    CDB_ADV_DropSynopsis,
    CDB_ADV_DropDB,
#ifdef EITSC_FLASH_STORAGE    
    NULL,
    NULL,
#endif
};


static DBENGINE_API_DbContext* f_cdb_adv_handle[CDB_EI_MAX_NUMBER_OF_DAYS];

static CDB_CONFIG f_cdb_adv_config;

/* Schema for Advanced search */
static const char *EIT_ADVSRCH_SCHEMA[] = {
    "CREATE TABLE evttbl_%d(e_id INTEGER,e_name TEXT,e_gcre INTEGER,e_sday INTEGER,e_duration INTEGER,e_synp TEXT);",

    "INSERT OR REPLACE INTO evttbl_%d(ROWID,e_id,e_name,e_gcre,e_sday,e_duration,e_synp) VALUES(:A,:B,:C,:D,:E,:F,:G);",

    "SELECT ROWID,* FROM evttbl_%d WHERE ROWID=:A;",

    "DELETE FROM evttbl_%d WHERE ROWID>=:A AND ROWID<:B;",

    "DELETE FROM evttbl_%d;",

    NULL
};

static const char *VACUUM_STMT_BY_SERV =
    "INSERT INTO evttbl_%d(ROWID,e_id,e_name,e_gcre,"
    "e_sday,e_duration,e_synp)"
    " SELECT ROWID, * FROM MAIN_DB.evttbl_%d WHERE ROWID>=%d AND ROWID<%d;";

static const char *DROP_SYNOP_BY_SERV_STMT =
    "INSERT INTO evttbl_%d(ROWID,e_id,e_name,e_gcre,"
    "e_sday,e_duration)"
    " SELECT ROWID,e_id,e_name,e_gcre,e_sday,e_duration FROM MAIN_DB.evttbl_%d WHERE ROWID>=%d AND ROWID<%d;";


static DBENGINE_API_Stmt *f_adv_insert_stmt[CDB_EI_MAX_NUMBER_OF_DAYS];
static DBENGINE_API_Stmt *f_adv_select_stmt[CDB_EI_MAX_NUMBER_OF_DAYS];
static DBENGINE_API_Stmt *f_adv_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS];

/*******************************************************************************
 *
 *  Function Name : CDBAdvGetSchemaMethods
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
void CDBAdvGetSchemaMethods(CDB_SCHEMA_CLASS** methods)
{
    *methods = &adv_schema_methods;
}

/*******************************************************************************
 *
 *  Function Name : CDBAdvPrepareTableStmts
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static STATUS CDBAdvPrepareTableStmts (void)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    STATUS ret_status = OK;
    char query_string[CDB_QUERY_MAX_LENGTH] = {0};
    USHORT  day_index = 0;

    /* prepare the INSERT statement here itself */
    sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_INSERT_INTO_TABLE], 0);

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], (char*)query_string, -1, &f_adv_insert_stmt[day_index], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvPrepareTableStmts", "DBENGINE_API_Prepare [%u] Failed with 0x%x", day_index, status));
            ret_status = (STATUS)E_CDB_SCHEMA_CREATE_FAILED;
            break;
        }
    }

    /* prepare the SELECT statement here itself */
    sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_SELECT_FROM_TABLE], 0);
    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], (char*)query_string, -1, &f_adv_select_stmt[day_index], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvPrepareTableStmts", "DBENGINE_API_Prepare [%u] Failed with 0x%x", day_index, status));
            ret_status = (STATUS)E_CDB_SCHEMA_CREATE_FAILED;
            break;
        }
    }

    /* prepare the DELETE statement here itself */
    sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_DELETE_FROM_TABLE], 0);

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], (char*)query_string, -1, &f_adv_delete_stmt[day_index], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvPrepareTableStmts", "DBENGINE_API_Prepare [%u] Failed with 0x%x", day_index, status));
            ret_status = (STATUS)E_CDB_SCHEMA_CREATE_FAILED;
            break;
        }
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CDBAdvOpenDB
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static STATUS CDBAdvOpenDB(BOOLEAN create_flag)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    STATUS ret_status = OK;
    char query_string[GRID_TABLE_QUERY_SIZE] = {0};
    USHORT  day_index = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    if (create_flag == TRUE)
    {
        /* Prepare Table Creation statement here itself as it is common for all the days */
        sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_CREATE_TABLE], 0);
    }

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; ++day_index)
    {
        /* Prepare the database file name */
        sprintf ((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

        /* Open the daywise database */
        status = DBENGINE_API_Open(db_file_name, (DBENGINE_API_DbContext **)&f_cdb_adv_handle[day_index]);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvOpenDB", "DBENGINE_API_Open [%u] Failed with 0x%x", day_index, status));
            break;
        }

        status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvOpenDB", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }


        status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvOpenDB", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }


        if (create_flag == TRUE)
        {
            /* Create table */
            status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvOpenDB", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
                break;
            }
        }
    }

    ret_status = DBEERR_TO_CDBERR(status);

    if (OK == ret_status)
    {
        ret_status = CDBAdvPrepareTableStmts();
    }

    CDB_Unlock();

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDBAdvCloseDb
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static void CDBAdvCloseDb(void)
{
    UBYTE   day_index = 0;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; ++day_index)
    {
        status = DBENGINE_API_Finalize(f_adv_insert_stmt[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvCloseDb", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
        }
        f_adv_insert_stmt[day_index] = NULL;

        status = DBENGINE_API_Finalize(f_adv_select_stmt[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvCloseDb", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
        }
        f_adv_select_stmt[day_index] = NULL;


        status = DBENGINE_API_Finalize(f_adv_delete_stmt[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvCloseDb", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
        }
        f_adv_delete_stmt[day_index] = NULL;

        status = DBENGINE_API_Close((DBENGINE_API_DbContext *)f_cdb_adv_handle[day_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDBAdvCloseDb", "DBENGINE_API_Close [%u] Failed with 0x%x", day_index, status));
        }
        f_cdb_adv_handle[day_index]  = NULL;
    }

    CDB_Unlock();
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_DoVacuum
 *  Description   : run vacuum on advance search schema tables
 *
 *
 *  Parameters    : num_of_serv - no of services present in the tables.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static void CDB_ADV_DoVacuum(USHORT num_of_serv)
{
    char query_string[GRID_TABLE_QUERY_SIZE] = {0};
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    UBYTE   day_index = 0;
    USHORT  serv_list_index;
    int row_begin;
    int row_end;
    DBENGINE_API_DbContext *db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* Close all the databases before running vacuum */
    CDBAdvCloseDb();

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; ++day_index)
    {
        db_handle = NULL;

        sprintf ((char*)v_db_file_name, "%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf ((char*)v_db_file_name_actual, "v_%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        status = DBENGINE_API_Open(v_db_file_name, &db_handle);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Open [%u] Failed with 0x%x", day_index, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }


        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }

        sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_CREATE_TABLE], 0);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
            break;
        }

        sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB;", db_file_name);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
        }

        for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
        {
            row_begin   = (int)(CDB_ROWID_DAY_START_MASK | (serv_list_index & CDB_SERV_INDEX_MASK));
            row_end     = (int)(CDB_ROWID_DAY_END_MASK | (serv_list_index & CDB_SERV_INDEX_MASK));

            sprintf((char *)query_string, VACUUM_STMT_BY_SERV, 0, 0, row_begin, row_end);

            status = DBENGINE_API_Exec(db_handle,query_string,NULL,NULL,NULL);

            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DoVacuum", "VACUUM_BY_SERV_STMT [%s] Failed with 0x%x", db_file_name, status));
            }
        }

        sprintf((char *)query_string, "DETACH MAIN_DB;");

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

        if (DBENGINE_API_STATUS_OK != status)
        {
            /* DETACH Database should not fail. Investigate if it fails */
            status = DBENGINE_API_STATUS_OK;
        }

        status = DBENGINE_API_Close(db_handle);

        if (DBENGINE_API_STATUS_OK != status)
        {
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
                /* Close Database should not fail. Investigate if it fails */
                status = DBENGINE_API_STATUS_OK;
            }
        }

        BFS_API_Delete(v_db_file_name_actual);
    }

    CDB_Unlock();

    (void)CDBAdvOpenDB(FALSE);
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_DropSynopsis
 *  Description   : drop the synopsis for the given day.
 *
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS CDB_ADV_DropSynopsis(USHORT num_of_serv, USHORT day_index)
{
    char query_string[GRID_TABLE_QUERY_SIZE] = {0};
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT  serv_list_index;
    int row_begin;
    int row_end;

    sprintf ((char*)db_file_name, "%s%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    sprintf ((char*)db_file_name_actual, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

    /* Close the day database before droping synopsis */
    CDB_Lock();

    status = DBENGINE_API_Finalize(f_adv_insert_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }

    f_adv_insert_stmt[day_index] = NULL;

    status = DBENGINE_API_Finalize(f_adv_delete_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }

    f_adv_delete_stmt[day_index] = NULL;

    status = DBENGINE_API_Finalize(f_adv_select_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }

    f_adv_select_stmt[day_index] = NULL;

    status = DBENGINE_API_Close((DBENGINE_API_DbContext *)f_cdb_adv_handle[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }

    f_cdb_adv_handle[day_index]  = NULL;


    sprintf ((char*)v_db_file_name, "%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    sprintf ((char*)v_db_file_name_actual, "v_%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    status = DBENGINE_API_Open(v_db_file_name, (DBENGINE_API_DbContext **)&db_handle);

    if (DBENGINE_API_STATUS_OK == status)
    {
        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);

        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);

        sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_CREATE_TABLE], 0);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

        if (DBENGINE_API_STATUS_OK == status)
        {
            sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB", db_file_name_actual);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

            if (DBENGINE_API_STATUS_OK == status)
            {
                status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);

                status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);

                for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
                {
                    row_begin   = (int)(CDB_ROWID_DAY_START_MASK | (serv_list_index & CDB_SERV_INDEX_MASK));
                    row_end     = (int)(CDB_ROWID_DAY_END_MASK | (serv_list_index & CDB_SERV_INDEX_MASK));

                    sprintf((char *)query_string, DROP_SYNOP_BY_SERV_STMT, 0, 0, row_begin, row_end);

                    status = DBENGINE_API_Exec(db_handle,query_string,NULL,NULL,NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "Drop synop [%s] Failed with 0x%x", db_file_name, status));
                    }
                }

                sprintf((char *)query_string, "DETACH MAIN_DB;");

                status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);

                if (DBENGINE_API_STATUS_OK == status)
                {
                    DBENGINE_API_Close(db_handle);

                    BFS_API_Delete(db_file_name_actual);
                    BFS_API_Rename(v_db_file_name_actual, db_file_name_actual);
                }
                else
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "Dettach on [%s] Failed with 0x%x", db_file_name, status));
                }
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "Attach DB [%s] Failed with 0x%x", db_file_name, status));
            }

        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "Create Table [%s] Failed with 0x%x", v_db_file_name, status));
        }

        if (DBENGINE_API_STATUS_OK != status)
        {
            DBENGINE_API_Close(db_handle);
            BFS_API_Delete(v_db_file_name_actual);
        }
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "Open DB [%s] Failed with 0x%x", v_db_file_name, status));
    }


    status = DBENGINE_API_Open(db_file_name, &f_cdb_adv_handle[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Open [%u] Failed with 0x%x", day_index, status));
    }

    status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
    status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], "PRAGMA cache_size=-1;", NULL, NULL, NULL);

    sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_INSERT_INTO_TABLE], 0);
    status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], query_string, -1, &f_adv_insert_stmt[day_index], (void*)0);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Prepare [%u] Failed with 0x%x", day_index, status));
    }

    sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_DELETE_FROM_TABLE], 0);
    status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], query_string, -1, &f_adv_delete_stmt[day_index], (void*)0);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Prepare [%u] Failed with 0x%x", day_index, status));
    }

    sprintf((char *)query_string, EIT_ADVSRCH_SCHEMA[ES_SELECT_FROM_TABLE], 0);
    status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], query_string, -1, &f_adv_select_stmt[day_index], (void*)0);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropSynopsis", "DBENGINE_API_Prepare [%u] Failed with 0x%x", day_index, status));
    }

    CDB_Unlock();
    
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_StartupDb
 *  Description   : starts up the advanced search schema database.
 *
 *
 *  Parameters    : cdb_conf.
 *  Changes       :
 *  Returns       : STATUS.
 *
 ******************************************************************************/
static STATUS CDB_ADV_StartupDb(CDB_CONFIG *cdb_conf)
{
    STATUS status = (STATUS)E_CDB_INTERNAL_ERROR;


    if (cdb_conf != NULL)
    {
        f_cdb_adv_config = *cdb_conf;
        status = CDBAdvOpenDB(TRUE);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_StoreEvent
 *  Description   : Store the contents to table using prepared statements
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CDB_ADV_StoreEvent(UBYTE event_day, CDB_EVENT_TABLE_DATA *p_event_info)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int btree_key = 0;

    CDBGenerateRowId(p_event_info->service_ref_index,
        p_event_info->start_time,
        p_event_info->start_day,
        &btree_key);

    status = DBENGINE_API_BindInt(f_adv_insert_stmt[event_day], FIRST_ELEMENT, (int)btree_key);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_BindInt(f_adv_insert_stmt[event_day], SECOND_ELEMENT, (int)p_event_info->event_id);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_BindText(f_adv_insert_stmt[event_day],THIRD_ELEMENT, p_event_info->event_name, -1);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_BindInt(f_adv_insert_stmt[event_day], FOURTH_ELEMENT, (int)p_event_info->event_gcre);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_BindInt(f_adv_insert_stmt[event_day], FIFTH_ELEMENT, (int)p_event_info->start_day);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_BindInt(f_adv_insert_stmt[event_day], SIXTH_ELEMENT, (int)p_event_info->duration);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_BindText(f_adv_insert_stmt[event_day],SEVENTH_ELEMENT, p_event_info->synopsis, -1);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_Step(f_adv_insert_stmt[event_day]);

    if (status != DBENGINE_API_STATUS_DONE)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_Step [%u] Failed with 0x%x", event_day, status));
    }

    status = DBENGINE_API_Reset(f_adv_insert_stmt[event_day]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_StoreEvent", "DBENGINE_API_Reset [%u] Failed with 0x%x", event_day, status));
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_DiscardEventsFromDB
 *  Description   : remove the event information from extended information
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_ADV_DiscardEventsFromDB(USHORT serv_index, UBYTE bit, UBYTE start_day, UBYTE end_day)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int ret_status = OK;
    char    query_string[256];
    UBYTE   day_index = 0;

    bit = bit;

    sprintf((char *)query_string, "DELETE FROM evttbl_%d WHERE (ROWID & %u)=%d;", 0, CDB_SERV_INDEX_MASK, serv_index);

    for (day_index = start_day;
        ((day_index <= end_day) && (day_index < f_cdb_adv_config.days_of_ei_to_store));
        day_index++)
    {
        if (f_cdb_adv_handle[day_index] != NULL)
        {
            status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], query_string, NULL, NULL, NULL);

            if (DBENGINE_API_STATUS_OK != status)
            {
                ret_status = (int)E_CDB_INTERNAL_ERROR;
                break;
            }
        }
    }

    return (STATUS)ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_ShutDownDb
 *  Description   : shuts down the advanced search schema databases and deletes the db from file system
 *
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : STATUS.
 *
 ******************************************************************************/
static STATUS CDB_ADV_ShutDownDb(void)
{
    UBYTE day_index;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    CDBAdvCloseDb();

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; day_index++)
    {
        sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        BFS_API_Delete(db_file_name);
    }

    memset (&f_cdb_adv_config, 0 , sizeof(CDB_CONFIG));

    CDB_Unlock();

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_SearchEvents
 *  Description   : to do a search of events based on the search criteria.
 *
 *
 *  Parameters    : search params, buffer to generate the sql query based on search criteria and the buffer to store the search results.
 *  Changes       :
 *  Returns       : STATUS.
 *
 ******************************************************************************/
static STATUS CDB_ADV_SearchEvents(CDB_SEARCH_PARAMS *param, void *rowid_list, USHORT *num_row_ids)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT  day_index = 0;
    UBYTE  search_round;
    USHORT  query_len;
    char *limit;
    char query_buffer[CDB_QUERY_MAX_LENGTH]; 
    CDB_SELECT_ROWID_PAYLOAD    result;

    result.num_row_ids  = 0;
    result.row_id_list  = (int*)rowid_list;

    for (search_round = 0; ((search_round < CDB_MAX_SEARCH_ROUND) && (result.num_row_ids < *num_row_ids)); search_round++)
    {
        CDBBuildSearchStmt(param, search_round, query_buffer);

        query_len = (USHORT)strlen(query_buffer);
        limit = query_buffer + query_len;

        CDB_Lock();

        for (day_index = 0; ((day_index < f_cdb_adv_config.days_of_ei_to_store) && (result.num_row_ids < *num_row_ids)); day_index++)
        {
            sprintf(limit, "LIMIT %d;", *num_row_ids - result.num_row_ids);

            /* start quering all  the database files */
            status = DBENGINE_API_Exec(f_cdb_adv_handle[day_index], query_buffer, CDBSelectRowIDCB, (void*)&result, NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_SearchEvents", "DBENGINE_API_Exec [%u] Failed with 0x%x", day_index, status));
            }
        }

        CDB_Unlock();
    }

    *num_row_ids = result.num_row_ids;

    return (STATUS)OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_CancelSearch
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static void CDB_ADV_CancelSearch(void)
{
    USHORT  day_index = 0;

    CDB_Lock();

    for (day_index = 0; day_index < f_cdb_adv_config.days_of_ei_to_store; day_index++)
    {
        /* start quering all  the database files */
        DBENGINE_API_Interrupt(f_cdb_adv_handle[day_index]);
    }

    CDB_Unlock();
}


/*******************************************************************************
 *
 *  Function Name : CDB_ADV_GetSearchResults
 *  Description   : to get the resultant event info of the current search
 *                  databases
 *
 *  Parameters    : row_id_list     - list of row ids from the current search result.
 *                  get_n_items     - no of events required
 *                  search_results  - buffer to store the event info
 *                  callback        - callback funtion to process the results
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS CDB_ADV_GetSearchResults(void *row_id_list, USHORT cur_row, USHORT *get_n_items, void *search_results, cdb_ct_callback callback)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int row_index;
    DBENGINE_API_Stmt *selectRowid;
    char query_string[128] = {0};
    USHORT day_index = 0;
    int result;
    int* row_list = (int*)row_id_list;
    int* cur_result = &row_list[cur_row];

    sprintf((char *)query_string, "SELECT ROWID,* FROM evttbl_%d WHERE ROWID=:A", 0);

    CDB_Lock();

    row_index = 0;

    for (day_index = 0; ((day_index < f_cdb_adv_config.days_of_ei_to_store) && (row_index < *get_n_items)); ++day_index)
    {
        /* Prepare statement once, as it has to be executed *get_n_items */
        status = DBENGINE_API_Prepare(f_cdb_adv_handle[day_index], query_string, -1, &selectRowid, (void*)0);

        if (DBENGINE_API_STATUS_OK == status)
        {
            while (row_index < *get_n_items)
            {
                result  = row_index;

                DBENGINE_API_BindInt(selectRowid, FIRST_ELEMENT, cur_result[row_index]);

                status = CDBQueryExecute(selectRowid, search_results, &row_index, callback);

                if (result == row_index)
                {
                    break;
                }
            }

            status = DBENGINE_API_Finalize(selectRowid);
        }
    }

    *get_n_items    = (USHORT)row_index;

    CDB_Unlock();

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_ADV_DropDB
 *  Description   : drops a day of db
 *
 *
 *  Parameters    : day_index   - day to drop.
 *  Changes       :
 *  Returns       : STATUS.
 *
 ******************************************************************************/
static STATUS CDB_ADV_DropDB(USHORT day_index)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    CDB_Lock();

    status = DBENGINE_API_Finalize(f_adv_insert_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropDB", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }
    f_adv_insert_stmt[day_index] = NULL;

    status = DBENGINE_API_Finalize(f_adv_select_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropDB", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }
    f_adv_select_stmt[day_index] = NULL;

    status = DBENGINE_API_Finalize(f_adv_delete_stmt[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropDB", "DBENGINE_API_Finalize [%u] Failed with 0x%x", day_index, status));
    }
    f_adv_delete_stmt[day_index] = NULL;

    status = DBENGINE_API_Close((DBENGINE_API_DbContext *)f_cdb_adv_handle[day_index]);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_ADV_DropDB", "DBENGINE_API_Close [%u] Failed with 0x%x", day_index, status));
    }
    f_cdb_adv_handle[day_index]  = NULL;

    sprintf ((char*)db_file_name, "%s_%d.%s", CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    BFS_API_Delete(db_file_name);

    CDB_Unlock();

    return OK;
}

