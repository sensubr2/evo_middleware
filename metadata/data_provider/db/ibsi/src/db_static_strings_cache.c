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
*  Task/Module Name     : IBSI
*  File Name            : db_static_strings_cache.c
*  Author               : REFerees
*  Originated           : 24-Mar-2017
*
*  Description          : Parses & Caches Static Strings DB data
*
******************************************************************************/

/* ANSI Includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* CMCF Includes */
#include "system_common.h"

/* General Includes */
#include "type.h"

/* EMD includes */
#include "db_static_strings_cache.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "db_log.h"
#include "db_client_api.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"


/*SQL Query to get all the contents of Static Strings Db with the specified column name*/
#define DB_QUERY_STATIC_STR_DB_INFO "SELECT st_handle As handle_type, \
                                         st_string As string_name \
                                         from Static_String"

#define DB_STATIC_STR_TEMP_STR_LEN_32B 32
/*!
 *  \brief Static Strings DB info structure
*/
typedef struct _DB_STATIC_STR_DB_INFO_
{
    uint32_t handle_type;
    char string_name[DB_STATIC_STR_TEMP_STR_LEN_32B];
    DB_STATIC_STR_NAME_TYPE string_name_type;
}DB_STATIC_STR_DB_INFO;

/*!
 *  \brief Static Strings DB Record List of all the fields
 */
 typedef struct _DB_STATIC_STR_DB_REC_LIST_
{
    struct _DB_STATIC_STR_DB_REC_LIST_ *next;
    DB_STATIC_STR_DB_INFO db_static_record;
}DB_STATIC_STR_DB_REC_LIST;

/* Dummy Structure for doing generic linked list operations such as add, delete */
typedef struct _DB_GENERIC_STATIC_STR_LIST_
{
    struct _DB_GENERIC_STATIC_STR_LIST_ *next;
    void *temp; /* dummy data for generic linked list operations */
}DB_GENERIC_STATIC_STR_LIST;

/*!
 *  \brief Enum to get the content of a field based on the column index in Static Strings DB
 */
typedef enum _DB_STATIC_STR_DB_COLUMN_INDEX_
{
    STATIC_STR_DB_FLD_HDL_TYPE = 0,
    STATIC_STR_DB_FLD_STR_NAME
}DB_STATIC_STR_DB_COLUMN_INDEX;

/*!
 *  \brief Mapping string type of string based on string name
 */
typedef struct _DB_STATIC_STR_NAME_MAP_
{
    char *static_string_name;                         /* Static string name    */
    DB_STATIC_STR_NAME_TYPE static_string_type;    /* static string type    */
}DB_STATIC_STR_NAME_MAP;

static const DB_STATIC_STR_NAME_MAP f_static_str_names_map[] = {
             {EVENT_LONG_SYNOPSIS,      STATIC_STR_EVE_LONG_SYN_TYPE},
             {ACTOR,                    STATIC_STR_ACT_TYPE},
             {DIRECTOR,                 STATIC_STR_DIR_TYPE},
             {WRITER,                   STATIC_STR_WRT_TYPE}
                                                                       };

/* Static strings DB Records Cache List */
static DB_STATIC_STR_DB_REC_LIST *f_static_str_db_info_list = NULL;

/* Static funcitons */
static SYSTEM_STATUS GetStaticStrDBRecords(sqlite3 **db_handle);
static DB_STATIC_STR_DB_REC_LIST *CreateAndInitStaticStrDBNode(void);
static SYSTEM_STATUS OpenStaticStrDB(sqlite3** db_handle,
                                           const char* db_filename);
static SYSTEM_STATUS CloseStaticStrDB(sqlite3 *db_handle);
static int GetStaticStrDBFieldsClbk (void *pArg,int argc,
                                          char **argv,char **azColName);
static void AddStaticStrDBData(void *add_node, void **list_head);
static void DelStaticStrDBDataList(void **list_head);

/* TODO: Update scenario is not yet handled,
   need to have implementation similar to directory db cache */
SYSTEM_STATUS DB_STATIC_STR_ParseDBAndCacheInfo(
                                                const char *static_str_db_path,
                                                USHORT max_len)
{
    SYSTEM_STATUS        status = DP_API_STATUS_NOT_OK;
    sqlite3             *db_handle = NULL;
    char                 static_strings_db[IBSI_MAX_FILE_NAME_LENGTH+1] = {0};

    DB_DECLARE_FUNCTION("DB_STATIC_STR_ParseDBAndCacheInfo");
    DB_LOG_FN_ENTRY();

    if(!static_str_db_path)
    {
        DB_LOG_ERROR(("Static String DB path is NULL"));
        status = DP_API_STATUS_INVALID_PARAMETER;
        return status;
    }
    /*From Static Strings DB file name */
    if(EOK != strncpy_s(static_strings_db,IBSI_MAX_FILE_NAME_LENGTH,(const char*) static_str_db_path, max_len))
    {
        DB_LOG_ERROR(("strncpy_s failed for static_str_db_path[%s], max_len[%d]",
                                                   static_str_db_path,max_len));
    }
    else if(EOK != strncat_s(static_strings_db,IBSI_MAX_FILE_NAME_LENGTH, STATIC_STR_DB_FILE_NAME,
                 strnlen_s(STATIC_STR_DB_FILE_NAME, IBSI_MAX_FILE_NAME_LENGTH)))
    {
        DB_LOG_ERROR(("strncat_s failed for static_str_db_path[%s]",
                                                      STATIC_STR_DB_FILE_NAME));
    }
    else if (DP_API_STATUS_OK != (status = OpenStaticStrDB(&db_handle, static_strings_db)))
    {
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
        DB_LOG_ERROR(("failed to acquired DB access."));
    }
    else if (DP_API_STATUS_OK != (status = GetStaticStrDBRecords(&db_handle)))
    {
        DB_LOG_FATAL(("DB Query Execution Failed"));
        DelStaticStrDBDataList((void **)&f_static_str_db_info_list);
    }

    if (db_handle)
    {
        status = CloseStaticStrDB(db_handle);
    }

    DB_LOG_FN_EXIT(status);
    return(status);
}

SYSTEM_STATUS DB_STATIC_STR_GetCachedDBStringInfo(
                                   uint32_t in_string_type, USHORT max_str_len,
                                   DB_STATIC_STR_NAME_TYPE *out_string_name_type,
                                   UBYTE *out_static_string_name)
{
    SYSTEM_STATUS status = DP_API_STATUS_NO_DATA;
    DB_STATIC_STR_DB_REC_LIST **head = NULL;
    
    DB_DECLARE_FUNCTION("DB_STATIC_STR_GetCachedDBStringInfo");

    DB_LOG_FN_ENTRY();

    if (!in_string_type || !out_string_name_type || !out_static_string_name)
    {
        status = DP_API_STATUS_INVALID_PARAMETER;
        DB_LOG_FATAL(("static_string is NULL"));
        DB_LOG_FN_EXIT(status);
        return status;
    }

    for (head = &f_static_str_db_info_list; *head; head = &((*head)->next))
    {
        if ((*head)->db_static_record.handle_type == in_string_type)
        {
            if(EOK == strcpy_s((char *)out_static_string_name, max_str_len,(const char*) (*head)->db_static_record.string_name))
            {
                *out_string_name_type = (*head)->db_static_record.string_name_type;
                status = DP_API_STATUS_OK;
            }
            break;
        }
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS OpenStaticStrDB(sqlite3** db_handle,
                                                 const char* db_filename)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("OpenStaticStrDB");
    DB_LOG_FN_ENTRY();

    if (SQLITE_OK != DP_SQLITE3_SQLITE3_OPEN_V2((const char *)db_filename,
                                                 db_handle,
                                                 SQLITE_OPEN_READONLY,
                                                 DP_DB_VFX_IDENTIFIER))
    {
        DB_LOG_FATAL(("Failed to open the database : %s reason [%s] ",
        db_filename, sqlite3_errmsg(*db_handle)));
    }
    else
    {
        DB_LOG_INFO1(("DB File Opened Successfully %s", db_filename));
        status = DP_API_STATUS_OK;
    }

    DB_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS CloseStaticStrDB(sqlite3 *db_handle)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;

    DB_DECLARE_FUNCTION("CloseStaticStrDB");
    DB_LOG_FN_ENTRY();

    if (SQLITE_OK != (sqlite_status = DPUTIL_SQLITE3_CLOSE_V2(db_handle)))
    {
        DB_LOG_WARN(("sqlite3_close(handle: 0x%08x) return 0x%08X" \
                    "!!! Ignoring error [0x%08X] !!! possible SQLite handle leak",
                    db_handle, sqlite_status, sqlite_status));
    }
    else
    {
        db_handle = NULL;
        DB_LOG_INFO1(("DB File Closed Successfully"));
        status = DP_API_STATUS_OK;
    }

    DB_LOG_FN_EXIT(status);
    return(status);
}

static SYSTEM_STATUS GetStaticStrDBRecords(sqlite3 **db_handle)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    int32_t         sqlite_status = SQLITE_ERROR;
    char *          sqlite_message = NULL;

    DB_DECLARE_FUNCTION("GetStaticStrDBRecords");
    DB_LOG_FN_ENTRY();

    /* Entire cache will be deleted*/
    DelStaticStrDBDataList((void **)&f_static_str_db_info_list);

    if (SQLITE_OK != (sqlite_status = sqlite3_exec(*db_handle,
                                    DB_QUERY_STATIC_STR_DB_INFO,
                                    GetStaticStrDBFieldsClbk,
                                    NULL,
                                    &sqlite_message)))
    {
        DB_LOG_FATAL(("Execute SQL Query Failed"));
    }
    else
    {
        DB_LOG_INFO1(("Executed SQL Query Successfully"));
        status = DP_API_STATUS_OK;
    }

    sqlite3_free(sqlite_message);
    DB_LOG_FN_EXIT(status);
    return(status);
}

static int GetStaticStrDBFieldsClbk (void *pArg,int argc,
                                         char **argv,char **azColName)
{
    DB_STATIC_STR_DB_REC_LIST     *new_record = NULL;
    USHORT                        sqlite_cb_status = SQLITE_OK;
    USHORT                        column_index = 0, map_index = 0;
    int                           no_of_columns = argc;
    LONG                          saf_ret_val = 0;

    DB_DECLARE_FUNCTION("GetStaticStrDBFieldsClbk");
    DB_LOG_FN_ENTRY();

    if (NULL == (new_record = CreateAndInitStaticStrDBNode()))
    {
        DB_LOG_FATAL(("GetStaticStrDBFieldsClbk Create Node Failed\n"));
        sqlite_cb_status = SQLITE_ERROR;
        DB_LOG_FN_EXIT(sqlite_cb_status);
        return(sqlite_cb_status);
    }

    new_record->next = NULL;
    for(column_index = 0; column_index < no_of_columns; column_index++)
    {
        if (argv[column_index] == NULL)
        {
            continue;
        }
        switch(column_index)
        {
        case STATIC_STR_DB_FLD_HDL_TYPE:
            new_record->db_static_record.handle_type = atol(argv[column_index]);
            break;
        case STATIC_STR_DB_FLD_STR_NAME:
            strcpy_s(new_record->db_static_record.string_name, DB_STATIC_STR_TEMP_STR_LEN_32B, (const char *)argv[column_index]);
            new_record->db_static_record.string_name_type = STATIC_STR_UNKNOWN_TYPE;
            for(map_index =0; map_index < NELEMENTS(f_static_str_names_map); map_index++)
            {
                if (ERR_IS_OK(strcmp_s(new_record->db_static_record.string_name, DB_STATIC_STR_TEMP_STR_LEN_32B,
                        (const char *)f_static_str_names_map[map_index].static_string_name, (int *)&saf_ret_val)) && (!saf_ret_val))
                {
                    new_record->db_static_record.string_name_type = f_static_str_names_map[map_index].static_string_type;
                    break;
                }
            }
            break;
        default:
            break;
        }
    }
    AddStaticStrDBData((void *)new_record, (void **)&f_static_str_db_info_list);

    DB_LOG_FN_EXIT(sqlite_cb_status);
    return(sqlite_cb_status);
}

static DB_STATIC_STR_DB_REC_LIST *CreateAndInitStaticStrDBNode(void)
{
    DB_STATIC_STR_DB_REC_LIST *new_static_db_record = NULL;

    DB_DECLARE_FUNCTION("CreateAndInitStaticStrDBNode");
    DB_LOG_FN_ENTRY();

    new_static_db_record = (DB_STATIC_STR_DB_REC_LIST *) DP_Malloc(sizeof (DB_STATIC_STR_DB_REC_LIST));
    if (new_static_db_record)
    {
        memset_s((void *)new_static_db_record, sizeof (DB_STATIC_STR_DB_REC_LIST), 0, sizeof (DB_STATIC_STR_DB_REC_LIST));
    }
    else
    {
        DB_LOG_FATAL(("Memory Allocation Failed\n"));
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return (new_static_db_record);
}

static void AddStaticStrDBData(void *add_node, void **list_head)
{
    DB_GENERIC_STATIC_STR_LIST **head = NULL;

    DB_DECLARE_FUNCTION("AddStaticStrDBData");
    DB_LOG_FN_ENTRY();

    for (head = (DB_GENERIC_STATIC_STR_LIST **)list_head; *head; head = &((*head)->next));
    *(head) = add_node;

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
}

static void DelStaticStrDBDataList(void **list_head)
{
    DB_GENERIC_STATIC_STR_LIST **head, *node_del = NULL;

    DB_DECLARE_FUNCTION("DelStaticStrDBDataList");
    DB_LOG_FN_ENTRY();

    for (head = (DB_GENERIC_STATIC_STR_LIST **)list_head; *head; )
    {
        node_del = *head;
        *head = node_del->next;
        DP_FREE(node_del);
        node_del = NULL;
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
}
