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
*  Author              : LokeshB
*  Creation Date       :
*
*  Description         :
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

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
#include "apirtc.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "bfs.h"
#include "database.h"
#include "eitscan.h"
#include "eitsc.h"
#include "crcommon.h"
#include "rtc.h"
#include "crtimes.h"
#include "cdb.h"
#include "dbengine_api.h"

/* Intramodule includes */
#include "cdbconfig.h"
#include "dbconfig.h"
#include "cdbevent.h"
#include "cdbcomn.h"
#include "proggrid.h"
#include "cmi_cmm.h"
#include "crcommon.h"
#include "enqutils.h"

#define SHARED_MEMORY_FILE_PATH   "/mnt/ram/"
#define MIN_FILE_SIZE   (2048)

/************** Static Declarations START*****************************/
static STATUS CDB_PG_NGB_StartupDb(CDB_CONFIG *cdb_conf);
static STATUS CDB_PG_NGB_ShutDownDb(void);
static STATUS CDB_PG_NGB_StoreEvent(USHORT subtable_start_date, UBYTE storage_bit, UBYTE event_day, CDB_EVENT_TABLE_DATA *data);
static STATUS CDB_PG_NGB_GetDBSize(USHORT db_no, unsigned int *db_size);
static void   CDB_PG_NGB_DoVacuum(USHORT num_of_serv);
static STATUS CDB_PG_NGB_DropSynopsis(USHORT num_of_serv, USHORT day_index);
static STATUS CDB_PG_NGB_DropDB(USHORT day_index);
static void   CDB_PG_NGB_FinalizeTableStmts(USHORT db_index, USHORT tbl_indx);
static STATUS CDB_PG_NGB_DeleteData(USHORT serv_index, UBYTE storage_bit, UBYTE start_day, UBYTE end_day);
static void CDB_PG_NGB_GetMemoryStatus( ULONG* free_mem, ULONG *overhead_memory, UBYTE max_num_days );

static STATUS CDB_PG_NGB_SelectEvent_Stub(CDB_PG_EVENT_SEARCH *event_search);
static STATUS CDB_PG_NGB_SelectEventById_Stub(CDB_PG_EVENT_ID_SEARCH* event_desc);

#ifdef EITSC_FLASH_STORAGE
static STATUS CDB_PG_NGB_PrepareDbToStore (UBYTE day_index, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char *comp_file, ULONG *comp_db_size);
static STATUS CDB_PG_NGB_UpdateDbFile(UBYTE day_index, char *comp_file);
#endif
/*******************Static Declarations END*****************************/

static CDB_SCHEMA_CLASS pg_ngb_schema_methods =
{
    CDB_PG_NGB_StartupDb,
    CDB_PG_NGB_ShutDownDb,
    CDB_PG_NGB_StoreEvent,
    CDB_PG_GetDBDay,
    CDB_PG_NGB_DeleteData,
    CDB_PG_NGB_GetDBSize,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    CDB_PG_NGB_DoVacuum,
    CDB_PG_NGB_DropSynopsis,
    CDB_PG_NGB_DropDB,
#ifdef EITSC_FLASH_STORAGE
    CDB_PG_NGB_PrepareDbToStore,
    CDB_PG_NGB_UpdateDbFile,
#endif
#ifdef STORE_EITSC_ONLY_IN_CDB
    CDB_PG_NGB_SelectEvent_Stub,
    CDB_PG_NGB_SelectEventById_Stub,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
#if defined(OPPV_IDENTIFIER)
    NULL,
#endif
#ifdef SERIES_LINK
    NULL,
    NULL,
    NULL,
#endif
#ifdef DVB_EXTENDED_INFO_SUPPORT
    NULL,
#endif
    CDB_PG_NGB_GetMemoryStatus
#endif
};

/*lint -e786*/
static const char *NGB_PROGRAM_GRID_TABLE1_STMTS[] =
{
    /* Create table */
    "CREATE TABLE "             TABLE1_NAME     TABLE1_COLTYPES ";",

    /*Insert statement */
    "INSERT OR REPLACE INTO "   TABLE1_NAME     TABLE1_COLS,

    /*Select statement */
    NULL,

    /*Delete rows stmt */
    "DELETE FROM "              TABLE1_NAME     " WHERE (ROWID>:A) AND (ROWID<:B) AND ((ROWID&%d=:C) AND (ROWID&%d BETWEEN :D AND :E));",

    /* Delete Subtable crossover events*/
    "DELETE FROM "              TABLE1_NAME     " WHERE (ROWID>:A) AND (ROWID<:B) AND (ROWID&%d=:C);",

    /* Vaccum statement */
    "INSERT INTO "              TABLE1_NAME         TABLE1_COLS     " SELECT ROWID,* "
                                "FROM MAIN_DB."     TABLE1_NAME     " WHERE ROWID>=%d AND ROWID<%d;",

    /* Drop synopsis statement */
    "INSERT INTO "              TABLE1_NAME                 "("TABLE1_SYNOPDROPPED_COLS")"  " SELECT "
                                TABLE1_SYNOPDROPPED_COLS    " FROM MAIN_DB."    TABLE1_NAME     " WHERE ROWID>=%d AND ROWID<%d;",

    /*Select event from date and time*/
    NULL,


    /* Select event ID in the database */
    NULL,

    /* store in flash */
    NULL
};
/*lint +e786*/

CDB_TABLE_ATTRIBUTES    f_cdb_ngb_tables[NUM_OF_TABLES] =
{
    {TABLE1_NAME, (USHORT)CDB_TABLE1_NUMBER_OF_COLS,  NGB_PROGRAM_GRID_TABLE1_STMTS},
};

extern int f_num_of_tables[CDB_EI_MAX_NUMBER_OF_DAYS];

extern CDB_CONFIG   f_cdb_pg_config;

/* f_pg_search_insert_stmt & f_cdb_pg_search_handle not required here */

extern DBENGINE_API_DbContext* f_cdb_pg_handle[CDB_EI_MAX_NUMBER_OF_DAYS];

extern DBENGINE_API_Stmt *f_pg_insert_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
extern DBENGINE_API_Stmt *f_pg_delete_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];
extern DBENGINE_API_Stmt *f_pg_delete_stcrossover_stmt[CDB_EI_MAX_NUMBER_OF_DAYS][NUM_OF_TABLES];

/* f_pg_select_event_id_stmt & f_pg_select_from_date_stmt not required here */

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_GetSchemaMethods
 *  Description       : Callback function to fill CDB Search Result
 *                      CDB_SEARCH_RESULT for Program grid schema
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void CDB_PG_NGB_GetSchemaMethods(CDB_SCHEMA_CLASS** methods)
{
    /* program grid methods to use */
    *methods = &pg_ngb_schema_methods;
}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_NGB_PrepareTableStmts
 *    Description   : prepares all the required query statements in advance
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_PrepareTableStmts(USHORT day_index, USHORT tbl_indx)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char    query_string[CDB_QUERY_MAX_LENGTH];
    USHORT  col_indx  = 0;
    int chars_written = 0;

    /* NOTE! No Lock, Unlock should be put here */
    if(f_cdb_ngb_tables[tbl_indx].table_stmts[ES_INSERT_INTO_TABLE] != NULL)
    {
        /* prepare the INSERT statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_INSERT_INTO_TABLE]);
        chars_written += sprintf((char *)query_string + chars_written, " VALUES(");

        for(col_indx = 0; col_indx < f_cdb_ngb_tables[tbl_indx].num_of_cols; col_indx++)
        {
            chars_written += sprintf((char *)query_string + chars_written, ":%c,", 'A'+col_indx);
        }
        chars_written += sprintf((char *)query_string + chars_written -1, ");");
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_insert_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_PrepareTableStmts", "DBENGINE_API_Prepare [day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }

    if(f_cdb_ngb_tables[tbl_indx].table_stmts[ES_DELETE_FROM_TABLE] != NULL)
    {
        /* prepare the General DELETE statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_DELETE_FROM_TABLE],
                                        CDB_PG_STORAGE_BIT_MASK, CDB_PG_DAY_OFFSET_MASK);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_delete_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
           CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_PrepareTableStmts", "DBENGINE_API_Prepare Delete 03 events[day:%u][tbl:%u] Failed with 0x%x", day_index, tbl_indx, status));
        }
    }

    if(f_cdb_ngb_tables[tbl_indx].table_stmts[ES_DELETE_ALL_FROM_TABLE] != NULL)
    {
        /* prepare the DELETE STCO events statement */
        chars_written = 0;
        chars_written += sprintf((char *)query_string + chars_written, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_DELETE_ALL_FROM_TABLE],
                                        CDB_PG_DAYOFFSET_STOREBIT_MASK);
        status = DBENGINE_API_Prepare(f_cdb_pg_handle[day_index], (char*)query_string, -1, &f_pg_delete_stcrossover_stmt[day_index][tbl_indx], (void*)0);
        if (DBENGINE_API_STATUS_OK != status)
        {
           CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_PrepareTableStmts", "DBENGINE_API_Prepare Delete 47 events[day:%u][tbl:%u]Failed with 0x%x", day_index, tbl_indx, status));
        }
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_OpenDB
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_OpenDB(BOOLEAN create_flag, USHORT start_db_index, USHORT end_db_index)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    char query_string[GRID_TABLE_QUERY_SIZE];
    USHORT  db_index = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT tbl_indx = 0;

    /* IMPORTANT!!! Make sure the database is locked before making call to this fucntion*/
    for (db_index = start_db_index; (db_index < end_db_index) && (db_index < f_cdb_pg_config.days_of_ei_to_store); ++db_index)
    {
        /* Prepare the database file name */
        sprintf (db_file_name, "%s%s%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, db_index, CDB_FILE_NAME_EXTN);
        CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_OpenDB", "Open EIT database. Filename(%s)", db_file_name));

        /* Open the daywise database */
        status = DBENGINE_API_Open(db_file_name, (DBENGINE_API_DbContext **)&f_cdb_pg_handle[db_index]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_OpenDB", "DBENGINE_API_Open [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_Exec(f_cdb_pg_handle[db_index], "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_OpenDB", "jorunal off [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_Exec(f_cdb_pg_handle[db_index], "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_OpenDB", "cache size [%u] Failed with 0x%x", db_index, status));
        }

        if (create_flag == TRUE)
        {
            /* Always Create all tables */
            for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
            {
                sprintf(query_string, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

                status = DBENGINE_API_Exec(f_cdb_pg_handle[db_index], query_string, NULL,NULL,NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_OpenDB", "create table [%u][%u] Failed with 0x%x", db_index, tbl_indx, status));
                }
            }
        }
    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_CloseDb
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_CloseDb(BOOLEAN del_flag, USHORT start_db_index, USHORT end_db_index)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT db_index = 0;
    USHORT tbl_indx = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];

    /* IMPORTANT!!! Make sure the database is locked before making call to this fucntion*/

    for (db_index = start_db_index; (db_index < end_db_index) && (db_index < f_cdb_pg_config.days_of_ei_to_store); ++db_index)
    {
        for(tbl_indx = 0; tbl_indx < (USHORT)f_num_of_tables[db_index]; tbl_indx++)
        {
            CDB_PG_NGB_FinalizeTableStmts(db_index, tbl_indx);
        }

        /* After finalizing all prepared statements for this database, close the databvase */
        status  = DBENGINE_API_Close(f_cdb_pg_handle[db_index]);
        f_cdb_pg_handle[db_index]  = NULL;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CloseDb", "DBENGINE_API_Close [%u] Failed with 0x%x", db_index, status));
        }

        if(del_flag == TRUE)
        {
            sprintf ((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, db_index, CDB_FILE_NAME_EXTN);
            remove(db_file_name);
        }

    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_GetDBSize
 *  Description   : Finalise all the prepared statements and close all the
 *                  databases
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : none.
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_GetDBSize(USHORT db_no, unsigned int *db_size)
{
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    struct stat buf;

    sprintf ((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, db_no, CDB_FILE_NAME_EXTN);
    stat(db_file_name, &buf);
    *db_size = buf.st_size;
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_StoreEvent
 *  Description   : To store the event into program grid db on the given day
 *
 *  Parameters    : event_day       day the event belongs to
 *                  data            event data to store
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_StoreEvent(USHORT subtable_start_date, UBYTE storage_bit,
                                                                UBYTE event_day, CDB_EVENT_TABLE_DATA *data)
{
    SYSTEM_STATUS   status = DBENGINE_API_STATUS_OK;
    ULONG           end_time;
    int             btree_key = 0;
    UBYTE           element_no;
    USHORT          db_index;
    USHORT          db_id = 0;
    USHORT          syn_len = 0;
    USHORT          ev_namelen = 0;
    UBYTE           *synopsis = NULL;
    UBYTE           *ename = NULL;
    UBYTE           character_code = 0;

    db_index = CDB_PG_GetDBDay(event_day, subtable_start_date, data, &db_id);

    if ((data->start_time + data->duration) > END_OF_DAY)
    {
        end_time = (data->start_time + data->duration) % END_OF_DAY;
    }
    else
    {
        end_time = data->start_time + data->duration;
    }

    CDB_PG_GenerateRowId(storage_bit,
                        data->service_ref_index,
                        end_time,
                        (USHORT)db_id,
                        &btree_key);

    if ((DVB_GB2312_PRE == data->event_name[0]) || (DVB_UNICODE_PRE == data->event_name[0]))
    {
        character_code = data->event_name[0];   /*Copy the first byte character code of event name */

        /*Copy event name excluding the character code */
        ename = (UBYTE*)&data->event_name[1];
        if ( data->event_name_length > 0 )
        {
            ev_namelen = --data->event_name_length;
        }

        /* Copy event synopsis excluding the character code */
        synopsis = (UBYTE*)&data->synopsis[1];
        if ( data->event_synopsis_length > 0 )
        {
            syn_len = --data->event_synopsis_length;
        }
    }
    else
    {
        /* chop out the bytes if unicode, so that we can reframe */
        ename = (UBYTE*)(data->event_name);
        ev_namelen = data->event_name_length;

        /* chop out the bytes if unicode, so that we can reframe */
        synopsis = (UBYTE*)(data->synopsis);
        syn_len = data->event_synopsis_length;
    }

    CDB_Lock();

    if (f_pg_insert_stmt[db_index][TABLE1] != NULL)
    {
        status = DBENGINE_API_Reset(f_pg_insert_stmt[db_index][TABLE1]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_Reset [%u] Failed with 0x%x", db_index, status));
        }

        /* table fields starts from value 1 */
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], FIRST_ELEMENT, (int)btree_key);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], SECOND_ELEMENT, (int)data->event_id);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1],THIRD_ELEMENT, (char *)ename, ev_namelen);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], FOURTH_ELEMENT, (int)data->event_gcre);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        /*NOTE! Start date of event is in ULONG in the table data structure but while storing it converting to int*/
        /*Even on the retrieval of any event info, start_day is considered as USHORT*/
        /*So the actual type of start_day supported is USHORT*/
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], FIFTH_ELEMENT, (int)data->start_day);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], SIXTH_ELEMENT, (int)data->duration);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], SEVENTH_ELEMENT, (char *)synopsis, syn_len);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", event_day, status));
        }

        /*element_no should be equal to the last element in the query values binded plus one*/
        element_no  = SEVENTH_ELEMENT + 1;

#if defined(STORE_EITSC_ONLY_IN_CDB) && defined(DVB_EXTENDED_INFO_SUPPORT)
        /* CQ995495: Insert the extended synopsis into the first table, evttbl_0. */
        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], element_no, (char *)data->extended_synp, data->extended_info_length);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }
#endif

#ifdef OPPV_IDENTIFIER

        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->content_type);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], element_no, (char *)(data->oppv_content_identifier), 5);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }
#endif  /* OPPV_IDENTIFIER */

#ifdef SERIES_LINK
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->event_type);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_BindText(f_pg_insert_stmt[db_index][TABLE1], element_no, (char *)(data->event_typedata), data->typedata_length);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindText [%u] Failed with 0x%x", db_index, status));
        }
#endif /* SERIES_LINK */

        /* free ca mode */
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->free_ca_mode);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        /* Content Nibbles as found in DT_CONTENT descriptor as per DVB ISO300468 */
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->content_nibbles);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        /* User Nibbles as found in DT_CONTENT descriptor as per DVB ISO300468 */
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)data->user_nibbles);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        /* event character code */
        status = DBENGINE_API_BindInt(f_pg_insert_stmt[db_index][TABLE1], element_no, (int)character_code);
        ++element_no;
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_BindInt [%u] Failed with 0x%x", db_index, status));
        }

        status = DBENGINE_API_Step(f_pg_insert_stmt[db_index][TABLE1]);
        if (status != DBENGINE_API_STATUS_DONE)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_Step [%u][%u] Failed with 0x%x", db_index, TABLE1, status));
        }

        status = DBENGINE_API_Reset(f_pg_insert_stmt[db_index][TABLE1]);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_StoreEvent", "DBENGINE_API_Reset [%u] Failed with 0x%x", db_index, status));
        }

    }

    CDB_Unlock();

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_StartupDb
 *  Description   : starts up the program grid database
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_StartupDb(CDB_CONFIG *cdb_conf)
{
    STATUS      status = (STATUS)E_CDB_INTERNAL_ERROR;
    USHORT dbindx;
    USHORT tbl_indx;

    f_cdb_pg_config = *cdb_conf;

    CDB_Lock();

    status = CDB_PG_NGB_OpenDB(TRUE, (USHORT)0, (USHORT)f_cdb_pg_config.days_of_ei_to_store);

    for(dbindx = 0; dbindx < f_cdb_pg_config.days_of_ei_to_store; dbindx++)
    {
        f_num_of_tables[dbindx] = (int)NUM_OF_TABLES;
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[dbindx]; tbl_indx++)
        {
            CDB_PG_NGB_PrepareTableStmts(dbindx, tbl_indx);
        }
    }

    CDB_Unlock();

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_ShutDownDb
 *  Description   : shut down the pg db
 *
 *  Parameters    :
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_ShutDownDb(void)
{

    CDB_Lock();

    CDB_PG_NGB_CloseDb(TRUE, (USHORT)0, (USHORT)f_cdb_pg_config.days_of_ei_to_store);
    memset (&f_cdb_pg_config, 0, sizeof(CDB_CONFIG));

    CDB_Unlock();

    return OK;
}

/*****************[START] MEMORY RECOVEWRY RELATED FUNCTIONS *************************/

/*******************************************************************************
 *
 *    Function Name : CDB_PG_NGB_DoVacuum
 *    Description   : run vacuum on program grid tables
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static void CDB_PG_NGB_DoVacuum(USHORT num_of_serv)
{
    char query_string[GRID_TABLE_QUERY_SIZE];
    USHORT  day_index = 0;
    USHORT tbl_indx = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT  serv_list_index;
    int row_begin;
    int row_end;

    CDB_Lock();

    /* Close all the databases before running vacuum */
    CDB_PG_NGB_CloseDb(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);

    for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; ++day_index)
    {
        /* Prepare the database file name */
        sprintf ((char*)v_db_file_name, "%s%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf ((char*)v_db_file_name_actual, "%sv_%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

        status = DBENGINE_API_Open(v_db_file_name, &db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Open DB [%s] Failed with 0x%x", v_db_file_name, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "journal_mode off [%s] Failed with 0x%x", v_db_file_name, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "cache_size [%s] Failed with 0x%x", v_db_file_name, status));
        }

        /* Create all tables otherwise SQLITE calls will fail */
        for(tbl_indx = 0; tbl_indx < (int)NUM_OF_TABLES; tbl_indx++)
        {
            sprintf(query_string, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "create table [%u] Failed with 0x%x", day_index, status));
                break;
            }
        }

        sprintf((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB;", db_file_name);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Attaching [%s] Failed with 0x%x", db_file_name, status));
            break;
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Journal OFF [%s] Failed with 0x%x", v_db_file_name, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "CACHE Size [%s] Failed with 0x%x", v_db_file_name, status));
        }

        for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
        {
            /* All rows for this service in this database irrespective of storage bit*/
            row_begin = (int)((serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);
            row_end = (int)(((serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);

            /* Perform Vaccum */
            for(tbl_indx = 0; tbl_indx < (int)NUM_OF_TABLES; tbl_indx++)
            {
                if(f_cdb_ngb_tables[tbl_indx].table_stmts[ES_VACCUM] != NULL)
                {
                    sprintf((char*)query_string, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_VACCUM], row_begin, row_end);

                    status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "VACUUM_BY_SERV_STMT [%s] Failed with 0x%x", db_file_name, status));
                    }
                }
            }
        }

        sprintf((char *)query_string, "DETACH MAIN_DB;");

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            /* DETACH Database should not fail. Investigate if it fails */
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Detach [%s] Failed with 0x%x", v_db_file_name, status));
        }

        status = DBENGINE_API_Close(db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            /* Close Database should not fail. Investigate if it fails */
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Close db [%s] Failed with 0x%x", v_db_file_name, status));
        }

        /*Assign db_handle to NULL sincle the handle has been closed and doesnot hold a valid file pointer*/
        db_handle = NULL;

        remove(db_file_name);
        rename(v_db_file_name_actual, db_file_name);
    }

    if (DBENGINE_API_STATUS_OK != status)
    {
        /* virtual file still exists in the system; delete this file */
        if (db_handle != NULL)
        {
            if (OK != DBENGINE_API_Close(db_handle))
            {
                /* Close Database should not fail. Investigate if it fails */
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DoVacuum", "Close db [%s] Failed; Investogate;", v_db_file_name));
            }
        }
        remove(v_db_file_name_actual);
    }

    CDB_PG_NGB_OpenDB(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);

    for(day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
    {
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
        {
            (void)CDB_PG_NGB_PrepareTableStmts(day_index, tbl_indx);
        }
    }

    CDB_Unlock();

#ifdef ENABLE_CDB_DIAG
    CDB_CCI_UpdateSchemaDiags(VACUUM_PROCESS, &status);
#endif /* ENABLE_CDB_DIAG */

}

/*******************************************************************************
 *
 *    Function Name : CDB_PG_NGB_DropSynopsis
 *    Description   : drop synopsis from program grid table
 *
 *    Parameters    :
 *    Changes       : none
 *    Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_DropSynopsis(USHORT num_of_serv, USHORT day_index)
{
    char query_string[GRID_TABLE_QUERY_SIZE];
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char v_db_file_name_actual[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT  serv_list_index;
    int row_begin;
    int row_end;
    USHORT tbl_indx = 0;

    /* Close the day database before droping synopsis */
    CDB_Lock();

    CDB_PG_NGB_CloseDb(FALSE, day_index, day_index+1);

    sprintf ((char*)v_db_file_name, "%s%sv_%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
    sprintf ((char*)v_db_file_name_actual, "%sv_%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

    status = DBENGINE_API_Open(v_db_file_name, (DBENGINE_API_DbContext **)&db_handle);
    if (status == DBENGINE_API_STATUS_OK)
    {
        status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "journal off [%u] Failed with 0x%x", day_index, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "cache size [%u] Failed with 0x%x", day_index, status));
        }

        /* the number of tables to be craeted has to be the same as was created initially*/
        /*Otherwise the SQLITE calls fail*/
        for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
        {
            sprintf(query_string, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "create table [%u] Failed with 0x%x", day_index, status));
            }
        }

        if (status == DBENGINE_API_STATUS_OK)
        {
            sprintf ((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
            sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB", db_file_name);

            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
            if (DBENGINE_API_STATUS_OK != status)
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "attach db [%u] Failed with 0x%x", day_index, status));
            }

            if (status == DBENGINE_API_STATUS_OK)
            {
                status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "jour off [%u] Failed with 0x%x", day_index, status));
                }

                status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "cache size [%u] Failed with 0x%x", day_index, status));
                }

                for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
                {
                    /* All rows for this service in this database irrespective of storage bit*/
                    row_begin = (int)((serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);
                    row_end = (int)(((serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT) & CDB_PG_SERV_INDEX_MASK);

                    for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
                    {
                        if(f_cdb_ngb_tables[tbl_indx].table_stmts[ES_DROP_SYNOPSIS] != NULL)
                        {
                            /* Execute Drop synopsis call for main data table*/
                            sprintf((char*)query_string, f_cdb_ngb_tables[MAIN_DATA_TABLE].table_stmts[ES_DROP_SYNOPSIS], row_begin, row_end);

                            status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                            if (DBENGINE_API_STATUS_OK != status)
                            {
                                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Drop synop [%s] Failed with 0x%x", db_file_name, status));
                            }
                        }
                    }
                }

                sprintf((char *)query_string, "DETACH MAIN_DB;");

                status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "detach [%u] Failed with 0x%x", day_index, status));
                }

                if (status == DBENGINE_API_STATUS_OK)
                {
                    status = DBENGINE_API_Close(db_handle);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "DBENGINE_API_Close [%u] Failed with 0x%x", day_index, status));
                    }

                    db_handle = NULL;
                    remove(db_file_name);
                    rename(v_db_file_name_actual, db_file_name);
                }
                else
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Dettach on [%s] Failed with 0x%x", db_file_name, status));
                }
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Attach DB [%s] Failed with 0x%x", db_file_name, status));
            }
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Open DB [%s] Failed with 0x%x", v_db_file_name, status));
        }

        if (DBENGINE_API_STATUS_OK != status)
        {
            if(db_handle != NULL)
            {
                status = DBENGINE_API_Close(db_handle);
                if (DBENGINE_API_STATUS_OK != status)
                {
                    CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Close DB [%s] Failed with 0x%x", v_db_file_name, status));
                }
            }
            remove(v_db_file_name_actual);
        }
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DropSynopsis", "Open DB [%s] Failed with 0x%x", db_file_name, status));
    }

    CDB_PG_NGB_OpenDB(FALSE, day_index, day_index+1);

    f_num_of_tables[day_index] = 1;

    /* Synopsis table shall exist without any data; statements are not prepared for the synopsis table */
    /*Main data table shall surely exist*/
    CDB_PG_NGB_PrepareTableStmts(day_index, (USHORT)MAIN_DATA_TABLE);

    CDB_Unlock();

    return OK;
}



/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_DropDB
 *  Description   : To close the database file and delete it from file system.
 *
 *  Parameters    : day_index       day of which db to dropped.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_DropDB(USHORT day_index)
{
    USHORT db_indx = 0;

    CDB_Lock();

    for(db_indx = day_index; db_indx < f_cdb_pg_config.days_of_ei_to_store; db_indx++)
    {
        CDB_PG_NGB_CloseDb(TRUE, day_index, day_index+1);
        f_num_of_tables[db_indx] = 0;
    }

    f_cdb_pg_config.days_of_ei_to_store = (UBYTE)day_index;

    CDB_Unlock();

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_FinalizeTableStmts
 *  Description   : Opens the databases
 *
 *
 *  Parameters    : create_flag - to create fresh / opens the existing database.
 *  Changes       :
 *  Returns       : status.
 *
 ******************************************************************************/
static void CDB_PG_NGB_FinalizeTableStmts(USHORT db_index, USHORT tbl_indx)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;

    /* IMPORTANT!!! Make sure the database is locked before making call to this fucntion*/
    status  = DBENGINE_API_Finalize(f_pg_insert_stmt[db_index][tbl_indx]);
    f_pg_insert_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }
    status  = DBENGINE_API_Finalize(f_pg_delete_stmt[db_index][tbl_indx]);
    f_pg_delete_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }

    status  = DBENGINE_API_Finalize(f_pg_delete_stcrossover_stmt[db_index][tbl_indx]);
    f_pg_delete_stcrossover_stmt[db_index][tbl_indx] = NULL;
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_FinalizeTableStmts", "DBENGINE_API_Finalize [%u] Failed with 0x%x", db_index, status));
    }
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_DeleteData
 *  Description   : Remove the service from table, Discard is common for all schema's.
 *                  In future if schema changes, corresponding functions has to be written
 *  Parameters    : serv_index          Index of the serv ref internal to CDB.
 *                  start_day           Start day of the subtable, say day 0 for subtable
 *                                      0-3 or day 4 for subtable 4-7.
 *                  end_day             End day of the subtable, say day 3 for subtable
 *                                      0-3 or day 7 for subtable 4-7.
 *                  start_date          Start date of the first event for the subtable.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_DeleteData(USHORT serv_index, UBYTE storage_bit, UBYTE start_day, UBYTE end_day)
{
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    int  ret_status = OK;
    USHORT day_index = 0;
    USHORT tbl_indx  = 0;
    char query_string[1024];

    /*end_day is not used but need to keep this to follow similar prototype of delete function for different schemas.*/
    end_day = end_day;

    CDB_Lock(); /* make sure to lock */

    if (storage_bit != CDB_INVALID_BYTE)
    {
        /* Discard the events of the particualr service in the day range 0-7, having the start
           day in the range of 0-3 days. */
        /*TODO: Make this function generic; As of now, only 7 days handled */
        /*This wwill be taken later on*/
        if (start_day == CDB_DAY0)
        {
            (void)CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt,  CDB_DAY0,  CDB_DAY0+3, serv_index, storage_bit);

            /*Start deleting subtable crossover events from day 0 database; It may happen that some of these are present in day0-3 day
            database; like in the case of load from flash where some days are elapsed*/
            for(day_index = CDB_DAY0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
            {
                for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
                {
                    status = DBENGINE_API_Reset(f_pg_delete_stcrossover_stmt[day_index][tbl_indx]);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Reset [%u] Failed with 0x%x", day_index, status));
                    }

                    status = DBENGINE_API_BindInt(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], FIRST_ELEMENT, ((int)serv_index << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                    }

                    status = DBENGINE_API_BindInt(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], SECOND_ELEMENT, ((int)(serv_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                    }

                    status = DBENGINE_API_BindInt(f_pg_delete_stcrossover_stmt[day_index][tbl_indx], THIRD_ELEMENT, (((int)storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK) );
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_BindInt [%u] Failed with 0x%x", day_index, status));
                    }


                    status = DBENGINE_API_Step(f_pg_delete_stcrossover_stmt[day_index][tbl_indx]);
                    if (status != DBENGINE_API_STATUS_DONE)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Step [%u] Failed with 0x%x", day_index, status));
                        status = DBENGINE_API_Reset(f_pg_delete_stcrossover_stmt[day_index][tbl_indx]);
                        if (DBENGINE_API_STATUS_OK != status)
                        {
                            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Reset [%u] Failed with 0x%x", day_index, status));
                        }

                        ret_status  = (int)E_CDB_INTERNAL_ERROR;
                        break;
                    }
                    else
                    {
                        ret_status = OK;
                    }
                }

            }

        }

        /* Discard the events of the particualr service in the day range 4-7, having the start
           day in the range of 4-7 days. */
        else
        {
            (void)CDB_PG_DiscardSubtableEvents(f_pg_delete_stmt, CDB_DAY4,  f_cdb_pg_config.days_of_ei_to_store-1, serv_index, storage_bit);
        }
    }
    else /* need to disable/discard full service */
    {
        for (day_index  = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; day_index++)
        {
            for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
            {
                if (f_cdb_pg_handle[day_index] != NULL)
                {
                    sprintf((char *)query_string, "DELETE FROM %s WHERE ((ROWID & %u)>>%u)=%d;",
                                                f_cdb_ngb_tables[tbl_indx].table_name, CDB_PG_SERV_INDEX_MASK,
                                                CDB_PG_SERVICE_INDEX_SHIFT, serv_index);

                    status = DBENGINE_API_Exec(f_cdb_pg_handle[day_index], query_string, NULL, NULL, NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_DeleteData", "DBENGINE_API_Exec [%u] on TABLE1 Failed with 0x%x", day_index, status));
                        ret_status = (int)E_CDB_INTERNAL_ERROR;
                        break;
                    }
                }
            }
        }
    }

    CDB_Unlock(); /* unlock */

    return (STATUS)ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_SelectEvent_Stub
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_SelectEvent_Stub(CDB_PG_EVENT_SEARCH *event_search)
{
    CDB_ERR(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_SelectEvent_Stub", "Wrong Usage"));

    event_search->num_events = 0;

    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_SelectEventById_Stub
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_SelectEventById_Stub(CDB_PG_EVENT_ID_SEARCH* event_desc)
{
    CDB_ERR(( CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_NGB_SelectEvent_Stub", "Wrong Usage"));

    return NOT_OK;
}

/*******************************************************************************
 *
 *  Function Name : CDB_NGB_MemoryStatus
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
static void CDB_PG_NGB_GetMemoryStatus( ULONG* free_mem, ULONG *overhead_memory, UBYTE max_num_days )
{
    UBYTE count = 0;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    struct stat buf;
    ULONG used_mem = 0;

    for ( count = 0; count < max_num_days; count++)
    {
        sprintf ((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, count, CDB_FILE_NAME_EXTN);
        buf.st_size = 0;    /* reset everytime */
        stat(db_file_name, &buf);
        used_mem += buf.st_size;
    }

    *free_mem = CORE_CONFIG_MAX_SHARED_MEMORY_ALLOCATED - used_mem;

    /*
     * An empty file in unix has 2KB of size, marked as MIN_FILE_SIZE.
     * To do vacuum/ to drop synopsis one more file is created.
     * 2 extra are added for safety.
     */
    *overhead_memory = ( ( max_num_days + 1 + 2 ) * MIN_FILE_SIZE );
}


#ifdef  EITSC_FLASH_STORAGE
/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_CopyToTempDatabase
 *  Description   : To close the database file and delete it from file system.
 *
 *  Parameters    : day_index       day of which db to dropped.
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_CopyToTempDatabase(USHORT day_indx, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char* out_file_name)
{

    char query_string[1024];
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    char out_file_name_withprefix[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    DBENGINE_API_DbContext* db_handle = NULL;
    SYSTEM_STATUS status = DBENGINE_API_STATUS_OK;
    USHORT tbl_indx = 0;
    USHORT  serv_list_index;
    USHORT subtable_indx;
    UBYTE primary_storage_bit ;
    UBYTE stco_storage_bit;

    /* Prepare the database file name */
    /* ULive00998002 : EIT files are not stored in flash even after Update task.
     * While accessing the DB file via DBengine, Filesystem prefix is required.
     * This prefix is used by DBengine to identify the filesystem.
     * This prefix will be removed by the DBengine before passing it to BFS APIs.
     * If the DB file is accessed directly by BFS APIs, Filesystem prefix should not be used.
     */
    sprintf ((char*)out_file_name_withprefix, "%s%s%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, SHARED_MEMORY_FILE_PATH, out_file_name);

    status = DBENGINE_API_Open(out_file_name_withprefix, &db_handle);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Open DB [%s] Failed with 0x%x", out_file_name_withprefix, status));
    }

    status = DBENGINE_API_Exec(db_handle, "PRAGMA journal_mode=OFF;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "journal_mode off [%s] Failed with 0x%x", out_file_name_withprefix, status));
    }

    status = DBENGINE_API_Exec(db_handle, "PRAGMA cache_size=-1;", NULL, NULL, NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "cache_size [%s] Failed with 0x%x", out_file_name_withprefix, status));
    }

    /* Create table */
    for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
    {
        sprintf(query_string, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_CREATE_TABLE]);

        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "create table [%u] Failed with 0x%x", day_indx, status));
        }
    }


    sprintf((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_indx, CDB_FILE_NAME_EXTN);
    sprintf((char *)query_string, "ATTACH '%s' AS MAIN_DB;", db_file_name);

    status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
    if (DBENGINE_API_STATUS_OK != status)
    {
        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Attaching [%s] Failed with 0x%x", db_file_name, status));
    }
    else
    {

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.journal_mode=OFF;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Journal OFF [%s] Failed with 0x%x", db_file_name, status));
        }

        status = DBENGINE_API_Exec(db_handle, "PRAGMA MAIN_DB.cache_size=-1;", NULL, NULL, NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "CACHE Size [%s] Failed with 0x%x", db_file_name, status));
        }

        subtable_indx = day_indx / CDB_DAYS_IN_SUBTABLE;

        for (serv_list_index = 0; serv_list_index < num_of_serv; serv_list_index++)
        {
            primary_storage_bit =  storage_bits[serv_list_index][subtable_indx];

            if(subtable_indx != 0)
            {
                stco_storage_bit = storage_bits[serv_list_index][subtable_indx-1];
            }
            else
            {
                stco_storage_bit = primary_storage_bit;
            }


            /* Perform store in flash */
            for(tbl_indx = 0; tbl_indx < (USHORT)NUM_OF_TABLES; tbl_indx++)
            {
                /* There may be need not to store some table in flash */
                if(f_cdb_ngb_tables[tbl_indx].table_stmts[ES_STORE_IN_FLASH_STMT] != NULL)
                {
                    sprintf((char*)query_string, f_cdb_ngb_tables[tbl_indx].table_stmts[ES_STORE_IN_FLASH_STMT],
                            ~CDB_PG_STORAGE_BIT_MASK,
                            ((int)serv_list_index << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK,
                            ((int)(serv_list_index+1) << CDB_PG_SERVICE_INDEX_SHIFT)&CDB_PG_SERV_INDEX_MASK,
                            CDB_PG_DAYOFFSET_STOREBIT_MASK,
                            (((int)stco_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK),
                            CDB_PG_STORAGE_BIT_MASK,
                            ((primary_storage_bit << CDB_PG_STORAGE_BIT_SHIFT) & CDB_PG_STORAGE_BIT_MASK),
                            CDB_PG_DAY_OFFSET_MASK,
                            ((1 << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK),
                            ((LDCO_EVENT_DBID << CDB_PG_DAY_OFFSET_SHIFT) & CDB_PG_DAY_OFFSET_MASK));

                    status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
                    if (DBENGINE_API_STATUS_OK != status)
                    {
                        CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Flash storage statement [%s] for [%s] Failed with 0x%x", query_string, db_file_name, status));
                    }
                }
            }
        }

        sprintf((char *)query_string, "DETACH MAIN_DB;");
        status = DBENGINE_API_Exec(db_handle, query_string, NULL,NULL,NULL);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Detach [%s] Failed with 0x%x", out_file_name_withprefix, status));
            /* DETACH Database should not fail. Investigate if it fails */
        }
    }

    if (db_handle != NULL)
    {
        status = DBENGINE_API_Close(db_handle);
        if (DBENGINE_API_STATUS_OK != status)
        {
            CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_CopyToTempDatabase", "Close db [%s] Failed with 0x%x", out_file_name_withprefix, status));
            /* Close Database should not fail. Investigate if it fails */
        }
    }

    if (DBENGINE_API_STATUS_OK != status)
    {
       /*
        * While accessing the DB file via DBengine, Filesystem prefix is required.
        * This prefix is used by DBengine to identify the filesystem.
        * This prefix will be removed by the DBengine before passing it to BFS APIs.
        * If the DB file is accessed directly by BFS APIs, Filesystem prefix should not be used.
        */
        remove(out_file_name);

    }

    return DBEERR_TO_CDBERR(status);
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_UpdateDbFile
 *  Description   : To update the program grid database with the given compressed file
 *
 *  Parameters    : day_index           day for which the database to be updated
 *                  comp_file           bfs file name
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_UpdateDbFile(UBYTE day_index, char *comp_file)
{
    STATUS  status;
    ULONG   uncomp_db_size;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT tbl_indx = 0;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_UpdateDbFile", "update DB [%u] from %s", day_index, comp_file));

    CDB_Lock();

    CDB_PG_NGB_CloseDb(FALSE, day_index, day_index+1);

    sprintf((char*)db_file_name, "%s%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

    CDB_UncompressFile((UBYTE *) comp_file, (UBYTE *) db_file_name, &uncomp_db_size);

    status = CDB_PG_NGB_OpenDB(FALSE, day_index, day_index+1);

    /*Everything is fine if enough memory is available*/
    /* Consider the case when memory recovery begins even before the data is loaded from flash*/
    /*THIS CASE IS NOT YET HANDLED: NEED TO HANDLE*/
    for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
    {
        (void)CDB_PG_NGB_PrepareTableStmts(day_index, tbl_indx);
    }

    CDB_Unlock();

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_PrepareDbToStore
 *  Description   : To prepare any program grid database file to store into flash.
 *                  As BFS doesnt allow the same file to be opened twice. So
 *                  the db is closed. Then the bfs file is compressed and stored into
 *                  another db file.
 *
 *  Parameters    : day_index               day for which the database
 *                  comp_file               bfs file name in which the db to be stored
 *                  comp_db_size            compressed file length
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_PG_NGB_PrepareDbToStore (UBYTE day_index, USHORT num_of_serv, UBYTE storage_bits[][CDB_MAX_EIT_SUBTABLES], char *comp_file, ULONG *comp_db_size)
{
    STATUS  status = NOT_OK;
    char db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT tbl_indx = 0;

    CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_PG_PrepareDbToStore", "DB to store [%u] in %s", day_index, comp_file));

    CDB_Lock();

    if (f_cdb_pg_config.days_of_ei_to_store >  day_index)
    {
        CDB_PG_NGB_CloseDb(FALSE, day_index, day_index+1);

        /* ULive00998002 : EIT files are not stored in flash even after Update task.
         * While accessing the DB file via DBengine, Filesystem prefix is required.
         * This prefix is used by DBengine to identify the filesystem.
         * This prefix will be removed by the DBengine before passing it to BFS APIs.
         * If the DB file is accessed directly by BFS APIs, Filesystem prefix should not be used.
         */
        sprintf ((char*)db_file_name, "%sv_%s_%d.%s", SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);

        status = CDB_PG_NGB_CopyToTempDatabase(day_index, num_of_serv, storage_bits, db_file_name);

        if(status == OK)
        {
            CDB_CompressFile((UBYTE *) db_file_name, (UBYTE *) comp_file, comp_db_size);
            remove(db_file_name);

        }

        status = CDB_PG_NGB_OpenDB(FALSE, day_index, day_index+1);

        /*Need to prepare statements only for the number of tables to be considered*/
        for(tbl_indx = 0; tbl_indx < f_num_of_tables[day_index]; tbl_indx++)
        {
            (void)CDB_PG_NGB_PrepareTableStmts(day_index, tbl_indx);
        }
    }

    CDB_Unlock();

    return status;
}
#endif

#ifdef ENABLE_CDB_DIAG
/*******************************************************************************
 *
 *  Function Name : CDB_NGB_DumpFile
 *  Description   : dumps a BFS file in specified location
 *
 *  Parameters    : in_file, dump_path
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS CDB_NGB_DumpFile(UBYTE *in_file, UBYTE *dump_path)
{
    static UBYTE dump_file[128];

    FILE*    in_fp = NULL;
    STATUS   status = NOT_OK;
    ULONG    buf_size = CDB_FILE_CACHE_SIZE;
    UBYTE    *buffer;
    struct stat buf;
#ifdef CDI
    int         fd;
    ULONG       read_bytes = 0;
    ULONG       total_bytes_read = 0;
#endif /* CDI */

    buffer = PseudoMalloc(buf_size);

    if (buffer != NULL)
    {
        in_fp = open((char *)in_file, READONLY);

        CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_DumpFile", "Dumping %s @ %s", in_file, dump_path));

        strcpy(dump_file, dump_path);
        strcat(dump_file, in_file);

        if (in_fp != NULL)
        {
#ifdef CDI
            fd = open (dump_file, O_CREAT | O_WRONLY);

            if (fd != -1)
            {
                while (buf_size == (read_bytes = (ULONG)read(buffer, (int)buf_size, in_fp)))
                {
                    write(fd, buffer,buf_size);
                    total_bytes_read += buf_size;
                }

                write(fd, buffer, read_bytes);

                total_bytes_read+=read_bytes;
                stat(in_file, &buf);
                CDB_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_DumpFile", "size %u VS writen %u", buf.st_size, total_bytes_read));
                close(fd);
                status = OK;
            }
            else
            {
                CDB_ERR((CORE_SEVERITY_NONE, INS_FILE_LINE, "CDB_DumpFile", "Opening %s failed", dump_file));
            }
#endif /* CDI */

            (void)close(in_fp);
        }
        else
        {
            CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE, "CDB_DumpFile", "Opening BFS file %s failed", in_file));
        }

        PseudoFree(buffer);
    }
    else
    {
        CDB_ERR((CORE_SEVERITY_NONE,INS_FILE_LINE,"CDB_DumpFile", "CDB Malloc failed for size %u", buf_size));
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : CDB_PG_NGB_DumpDB
 *  Description   : To dump database stored in the ram fs (BFS) into os file system.
 *
 *  Parameters    : dump_path           path where to dump the db.

 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void CDB_PG_NGB_DumpDB(UBYTE *dump_path)
{
    UBYTE db_file_name[CDB_DB_FILE_NAME_MAX_LENGTH + 1];
    USHORT  day_index;
    USHORT tbl_indx;

    CDB_Lock();

    /*Close all the databases before dumping*/
    CDB_PG_NGB_CloseDb(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);

    for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; ++day_index)
    {
        sprintf (db_file_name, "%s%s%s_%d.%s", CDB_DB_FILE_SYSTEM_IDENTIFIER, SHARED_MEMORY_FILE_PATH, CDB_FILE_NAME_PREFIX, day_index, CDB_FILE_NAME_EXTN);
        CDB_NGB_DumpFile(db_file_name, dump_path);
    }

    /*Reopen all the databases*/
    CDB_PG_NGB_OpenDB(FALSE, 0, f_cdb_pg_config.days_of_ei_to_store);

    for (day_index = 0; day_index < f_cdb_pg_config.days_of_ei_to_store; ++day_index)
    {
        for(tbl_indx = 0; tbl_indx < (USHORT)f_num_of_tables[day_index]; tbl_indx++)
        {
            /*Prepare statements only for the number of tables to be considered in the database */
            CDB_PG_NGB_PrepareTableStmts(day_index, tbl_indx);
        }
    }

    CDB_Unlock();
}
#endif /* ENABLE_CDB_DIAG */

