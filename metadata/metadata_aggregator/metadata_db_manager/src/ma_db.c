/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/

#include <stdio.h>
#include <stdio.h>
#include "time.h"
#include "string.h"
#include "stdlib.h"

  /* CMCF Includes */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "memman.h"
#include "dbengine_api.h"

/*DB Helper includes */
#include "ma_db_api.h"
#include "ma_db_internal.h"
#include "ma_db_diag.h"
#include "sql_stream_obj.h"
#include "ma_db_cmcf_util.h"
#include "ma_db.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

static DBENGINE_API_DbContext *f_ma_db_handle = NULL;

#if !defined (MRDVR_ZAPPER_CLIENT)

const MA_DB_SCHEMA_DEF f_audio_table_def [] =
{
    {MA_DB_PROPERTY_OBJ_ID, "O_ID", COL_TYPE_STRING, DATA_UTIL_PROPERTY_OBJECT_ID ,
     DB_CONSTRAINT_UNIQUE_NOT_NULL, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_TITLE, "Title", COL_TYPE_STRING, DATA_UTIL_PROPERTY_TITLE ,
     DB_CONSTRAINT_NOT_NULL, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_OBJ_UDN, "UDN",           COL_TYPE_STRING,  DATA_UTIL_PROPERTY_UDN,
     DB_CONSTRAINT_NOT_NULL, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_RATING, "Rating",        COL_TYPE_STRING,  DATA_UTIL_PROPERTY_RATING,
     DB_CONSTRAINT_NONE, "Unknown", Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_RES, "Res", COL_TYPE_STRING,  DATA_UTIL_PROPERTY_RES,
     DB_CONSTRAINT_NONE, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_RES_DURATION, "Res_dur", COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_DURATION,
     DB_CONSTRAINT_NONE, NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_RES_BITRATE, "Bitrate", COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_RES_BITRATE,
     DB_CONSTRAINT_NONE, NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_RES_PROTOCOL_INFO, "Protocol_Info", COL_TYPE_STRING, DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,
     DB_CONSTRAINT_NOT_NULL, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_DESCRIPTION, "Desc", COL_TYPE_STRING,  DATA_UTIL_PROPERTY_EXT_EVENT_DESCR ,
     DB_CONSTRAINT_NONE, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_LONG_DESCRIPTION,  "Long_desc", COL_TYPE_STRING, DATA_UTIL_PROPERTY_EXT_EVENT_INFO,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_UPNP_GENRE, "Genre", COL_TYPE_STRING, DATA_UTIL_PROPERTY_GENRE,
     DB_CONSTRAINT_NONE, "Unknown", Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_ALBUM_ART_URI, "AlbumArt_URI", COL_TYPE_STRING, DATA_UTIL_PROPERTY_ALBUM_ART_URI,
     DB_CONSTRAINT_NONE, NULL, Ma_Db_Write_Column_Value_String}
};

#endif /* MRDVR_ZAPPER_CLIENT */

const MA_DB_SCHEMA_DEF f_video_table_def [] =
{
    {MA_DB_PROPERTY_OBJ_ID,            "O_ID",          COL_TYPE_STRING,  DATA_UTIL_PROPERTY_OBJECT_ID,
     DB_CONSTRAINT_UNIQUE_NOT_NULL, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_TITLE,             "Title",         COL_TYPE_STRING,  DATA_UTIL_PROPERTY_TITLE,
     DB_CONSTRAINT_NOT_NULL,        NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_OBJ_UDN,           "UDN",           COL_TYPE_STRING,  DATA_UTIL_PROPERTY_UDN,
     DB_CONSTRAINT_NOT_NULL,        NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_EVENT_REF,         "Event_Ref",     COL_TYPE_STRING,  DATA_UTIL_PROPERTY_LOCATOR_EVENT,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_RECORD_STATUS,     "Rec_status",    COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_RECORD_STATUS,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_BOOKING_TYPE,      "Book_type",     COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_BOOKING_TYPE,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_SERIES_ID,         "SeriesID",      COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_SERIES_ID,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_BOOKING_SOURCE,    "Book_source",   COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_BOOKING_SOURCE,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_BASE_TYPE,         "Base_type",     COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_BASE_BOOKING_TYPE,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_CONTENT_STATUS,    "Cont_status",   COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_CONTENT_STATUS,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

#if !defined (MRDVR_ZAPPER_CLIENT)

    {MA_DB_PROPERTY_RATING,            "Rating",        COL_TYPE_STRING,  DATA_UTIL_PROPERTY_RATING,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_RES,               "Res",           COL_TYPE_STRING,  DATA_UTIL_PROPERTY_RES,
     DB_CONSTRAINT_NONE, NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_RES_DURATION,      "Res_dur",       COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_DURATION,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_RES_BITRATE,       "Bitrate",       COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_RES_BITRATE,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Long},

    {MA_DB_PROPERTY_RES_PROTOCOL_INFO, "Protocol_Info", COL_TYPE_STRING,  DATA_UTIL_PROPERTY_RES_PROTOCOL_INFO,
     DB_CONSTRAINT_NOT_NULL,        NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_DESCRIPTION,       "Desc",          COL_TYPE_STRING,  DATA_UTIL_PROPERTY_EXT_EVENT_DESCR,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_LONG_DESCRIPTION,  "Long_desc",     COL_TYPE_STRING,  DATA_UTIL_PROPERTY_EXT_EVENT_INFO,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_UPNP_GENRE,        "Genre",         COL_TYPE_STRING,  DATA_UTIL_PROPERTY_GENRE,
     DB_CONSTRAINT_NONE,       "Unknown", Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_ALBUM_ART_URI,     "AlbumArt_URI",  COL_TYPE_STRING,  DATA_UTIL_PROPERTY_ALBUM_ART_URI,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_ACTOR,             "Actor",         COL_TYPE_STRING,  DATA_UTIL_PROPERTY_ACTOR,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_DIRECTOR,          "Diector",       COL_TYPE_STRING,  DATA_UTIL_PROPERTY_DIRECTOR,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

    {MA_DB_PROPERTY_VIEWED_FLAG,       "Viewed_flag",   COL_TYPE_INTEGER, DATA_UTIL_PROPERTY_VIEWED,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_Bool},

    {MA_DB_PROPERTY_FRIENDLY_NAME,     "Friendly_name", COL_TYPE_STRING,  DATA_UTIL_PROPERTY_FRIENDLY_NAME,
     DB_CONSTRAINT_NONE,            NULL, Ma_Db_Write_Column_Value_String},

#endif /* MRDVR_ZAPPER_CLIENT */
    /* Added to handle the DB update use case. Default value shall be 1. Always maintain this entry as last */
    {MA_DB_PROPERTY_VALID_ENTRY,    "Valid_entry",   COL_TYPE_STRING, DATA_UTIL_PROPERTY_VALID_ENTRY,
     DB_CONSTRAINT_NONE,            MA_DB_PROPERTY_VALID_ENTRY_VALUE_VALID, Ma_Db_Write_Column_Value_String}
};

#define AUDIO_TABLE_PRIMARY_KEY ("(O_ID,UDN)")
#define VIDEO_TABLE_PRIMARY_KEY ("(O_ID,UDN)")

static MA_DB_TABLE_INFO f_table_list [] =
{
#if !defined (MRDVR_ZAPPER_CLIENT)
    {"AUDIO_TBL", MA_DB_AUDIO_TABLE, f_audio_table_def , ARRAY_SIZE(f_audio_table_def) ,AUDIO_TABLE_PRIMARY_KEY, NULL , NULL},
#endif /* MRDVR_ZAPPER_CLIENT */
    {"VIDEO_TBL", MA_DB_VIDEO_TABLE, f_video_table_def , ARRAY_SIZE(f_video_table_def), VIDEO_TABLE_PRIMARY_KEY, NULL, NULL},
    {NULL, MA_DB_UNKNOWN_TABLE ,NULL, 0, NULL, NULL , NULL}
};

/* Mapping from MA_DB_VIEW_TYPE to table name and column name */
MA_DB_VIEW_INFO g_table_view_info[] =
{
    { NULL, NULL , MA_DB_UNKNOWN_TABLE},            /* MA_DB_PROP_INVALID */
    { NULL, NULL , MA_DB_UNKNOWN_TABLE},            /* MA_DB_AUDIO_START */
    { "AUDIO_TBL", "Title", MA_DB_AUDIO_TABLE},     /* MA_DB_AUDIO_TITLE */
    { "AUDIO_TBL", "Rating", MA_DB_AUDIO_TABLE},    /* MA_DB_AUDIO_RATING */
    { "AUDIO_TBL", "Genre",  MA_DB_AUDIO_TABLE},    /* MA_DB_AUDIO_GENRE */
    { "AUDIO_TBL", "Res_dur", MA_DB_AUDIO_TABLE},   /* MA_DB_AUDIO_DURATION */
    { "AUDIO_TBL", "rowid",MA_DB_AUDIO_TABLE},
    { NULL, NULL , MA_DB_UNKNOWN_TABLE},            /* MA_DB_AUDIO_END */
    { NULL, NULL , MA_DB_UNKNOWN_TABLE},            /* MA_DB_VIDEO_START */
    { "VIDEO_TBL", "Title", MA_DB_VIDEO_TABLE},     /* MA_DB_VIDEO_START */
    { "VIDEO_TBL", "Genre", MA_DB_VIDEO_TABLE },    /* MA_DB_VIDEO_GENRE */
    { "VIDEO_TBL", "rowid", MA_DB_VIDEO_TABLE},
    { NULL, NULL , MA_DB_UNKNOWN_TABLE}             /* MA_DB_VIDEO_END */
};

static MA_DB_STATUS AppendFilterToQuery(MA_DB_FILTER_PARAMS *filter,
                                        SQL_STREAM_OBJ *stream_obj);
static char *GetColumnNameFromPropId(MA_DB_TABLE_INFO *table_info, MA_DB_PROPERTY_ID property_id);

#ifdef ENABLE_DB_MEM_STATS
void PrintMemStats(uint32_t *db_handle);
#endif

static char* Ma_Db_DbEngineErrMsg(void)
{
    char*     err_msg;
    (void)DBENGINE_API_Errmsg( f_ma_db_handle, &err_msg);
    return err_msg;
}

static MA_DB_STATUS ConvertDBEngineToMADB(SYSTEM_STATUS dbengine_status)
{
    MA_DB_STATUS status;

    switch(dbengine_status)
    {
        case DBENGINE_API_STATUS_OK:
            status  = MA_DB_STATUS_OK;
            break;
        case DBENGINE_API_STATUS_ROW:
            status  = MA_DB_STATUS_ROW_FETCHED;
            break;
        case DBENGINE_API_STATUS_DONE:
            status  = MA_DB_STATUS_DONE;
            break;
        case DBENGINE_API_STATUS_ERROR:
            status  = MA_DB_STATUS_FAILED;
            break;
        default:
            status  = MA_DB_STATUS_FAILED;
            break;
    }
    return status;
}


static MA_DB_STATUS CreateTable(MA_DB_TABLE_INFO *table_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    static uint8_t temp_buffer[MA_DB_QUERY_STRING_SIZE];
    MA_DB_TABLE_INFO *temp_table_info  = table_info;
    SYSTEM_STATUS sys_status = DBENGINE_API_STATUS_OK;
    uint32_t indx = 0;
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;
    SQL_STREAM_OBJ sql_stream_obj;
    MA_DB_SCHEMA_DEF *column_info = NULL;
    char *sql_str = NULL;

    MA_DB_FN_ENTRY();

    memset(temp_buffer, 0 , sizeof(temp_buffer));

    /* Create a SQL stream Object which shall be used to form the SQL query */
    sql_stream_status = SQL_Stream_Obj_Create((void*)temp_buffer,
                                               sizeof(temp_buffer),
                                               &sql_stream_obj);

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Append the create table clause to the SQL stream */
        sql_stream_status = SQL_Stream_AppendCreatTableClause(&sql_stream_obj,
                                                  (char *)temp_table_info->table_name);

        MA_DB_LOG_INFO(("Append Create table clause status = %u",sql_stream_status));

    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        sql_stream_status = SQL_Stream_AppendSingleCharacter(&sql_stream_obj,
                                                             '(');

        MA_DB_LOG_INFO(("Append Single character status = %u",sql_stream_status));
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        while((indx < temp_table_info->column_list_size) &&
                (SQL_STREAM_OBJ_STATUS_OK == sql_stream_status))
        {
            column_info = (MA_DB_SCHEMA_DEF *)&temp_table_info->column_list[indx];

            /* Append the column info to the SQL stream in the order
               (column_name data_type column constraints) */
            sql_stream_status = SQL_Stream_AppendColumnInfo(&sql_stream_obj,
                                             column_info->column_name,
                                             column_info->type,
                                             column_info->constraints);

            MA_DB_LOG_INFO(("SQL_Stream_AppendColumnInfo indx = %u status = %u",
                            indx,sql_stream_status));

            /* Append a seperator before next column is added */
            sql_stream_status = SQL_Stream_AppendSingleCharacter(&sql_stream_obj,
                                                                 ',');

            MA_DB_LOG_INFO(("Append Single character status = %u",sql_stream_status));

            indx++;
        }
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Add the primary key constraint to the table */
        /* TODO - Can generate this dynamically later */
        sql_stream_status = SQL_Stream_AppendPrimaryKeyConstraint(&sql_stream_obj,
                                                temp_table_info->primary_key);

        MA_DB_LOG_INFO(("SQL_Stream_AppendPrimaryKeyConstraint status = %u",sql_stream_status));
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Close the SQL query */
        /* TODO - check whether semi-colon is necessary after this */
        sql_stream_status = SQL_Stream_AppendSingleCharacter(&sql_stream_obj,
                                                             ')');

        MA_DB_LOG_INFO(("Append Single character status = %u",sql_stream_status));
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Get the pointer to the SQL string */
        sql_str = (char *)SQL_Stream_Obj_Get_Buffer(&sql_stream_obj);

        MA_DB_LOG_INFO(("Create Table SQL String = %s", sql_str));

#ifdef ENABLE_DB_MEM_STATS
        printf("\n Stats Before Creating Table \n");
        PrintMemStats(f_ma_db_handle);
#endif

        sys_status = DBENGINE_API_Exec(f_ma_db_handle, sql_str, NULL, NULL ,NULL);

        if((sys_status != DBENGINE_API_STATUS_OK))
        {
            MA_DB_LOG_ERROR(("DBENGINE_API_Exec failed with status %x err = %s",
                             sys_status, Ma_Db_DbEngineErrMsg()));
        }
        else
        {
            status = MA_DB_STATUS_OK;
#ifdef ENABLE_DB_MEM_STATS
            printf("\n Stats After Creating Table \n");
            PrintMemStats(f_ma_db_handle);
#endif
        }
    }

    MA_DB_FN_EXIT(status);

    return status;
}

static MA_DB_STATUS Ma_Db_CreateEventRefIndex(MA_DB_TABLE_INFO *table_info)
{
    MA_DB_STATUS            status = MA_DB_STATUS_FAILED;
    static uint8_t          temp_buffer[MA_DB_QUERY_STRING_SIZE];
    MA_DB_TABLE_INFO *      temp_table_info  = table_info;
    SYSTEM_STATUS           sys_status = DBENGINE_API_STATUS_OK;
    uint32_t                indx = 0;
    SQL_STREAM_OBJ_STATUS   sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;
    SQL_STREAM_OBJ          sql_stream_obj;
    char *                  sql_str = NULL;

    MA_DB_FN_ENTRY();

    memset(temp_buffer, 0 , sizeof(temp_buffer));

    /* Create a SQL stream Object which shall be used to form the SQL query */
    sql_stream_status = SQL_Stream_Obj_Create((void*)temp_buffer,
                                               sizeof(temp_buffer),
                                               &sql_stream_obj);

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Append the create table clause to the SQL stream */
        sql_stream_status = SQL_Stream_AppendCreatIndexClause(&sql_stream_obj,
                                                  (char *)temp_table_info->table_name);

        MA_DB_LOG_INFO(("Append Create table clause status = %u",sql_stream_status));

    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        sql_stream_status = SQL_Stream_AppendSingleCharacter(&sql_stream_obj,
                                                             '(');

        MA_DB_LOG_INFO(("Append Single character status = %u",sql_stream_status));
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        for(indx = 0; (indx < temp_table_info->column_list_size); indx++)
        {
            if(MA_DB_PROPERTY_EVENT_REF == temp_table_info->column_list[indx].prop_id)
            {
                status = SQL_Stream_AppendStringKnownLen(&sql_stream_obj,
                                             temp_table_info->column_list[indx].column_name,
                                             strlen(temp_table_info->column_list[indx].column_name));

                MA_DB_LOG_INFO(("SQL_Stream_AppendColumnInfo indx = %u status = %u",
                                indx,sql_stream_status));
                break;
            }
        }
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Close the SQL query */
        /* TODO - check whether semi-colon is necessary after this */
        sql_stream_status = SQL_Stream_AppendSingleCharacter(&sql_stream_obj,
                                                             ')');

        MA_DB_LOG_INFO(("Append Single character status = %u",sql_stream_status));
    }

    if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
    {
        /* Get the pointer to the SQL string */
        sql_str = (char *)SQL_Stream_Obj_Get_Buffer(&sql_stream_obj);

        MA_DB_LOG_INFO(("Create INDEX SQL String = %s", sql_str));

#ifdef ENABLE_DB_MEM_STATS
        printf("\n Stats Before Creating Table \n");
        PrintMemStats(f_ma_db_handle);
#endif

        sys_status = DBENGINE_API_Exec(f_ma_db_handle, sql_str, NULL, NULL ,NULL);

        if((sys_status != DBENGINE_API_STATUS_OK))
        {
            MA_DB_LOG_ERROR(("DBENGINE_API_Exec failed with status %x err = %s",
                             sys_status, Ma_Db_DbEngineErrMsg()));
        }
        else
        {
            status = MA_DB_STATUS_OK;
#ifdef ENABLE_DB_MEM_STATS
            printf("\n Stats After Creating Table \n");
            PrintMemStats(f_ma_db_handle);
#endif
        }
    }

    MA_DB_FN_EXIT(status);

    return status;
}


static MA_DB_STATUS Ma_Db_CreateDatabase()
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    SYSTEM_STATUS sys_status;
#if defined (MA_DB_ENABLE_TMPFS_MOUNT)
    uint8_t path[MA_DB_MAX_DIR_PATH_LENGTH] = {0};
#endif /* MA_DB_ENABLE_TMPFS_MOUNT */

    MA_DB_FN_ENTRY();

    do
    {
#ifdef ENABLE_DB_MEM_STATS
        printf("\n Stats Before Creating Database \n");
        PrintMemStats(NULL);
#endif

#if defined (MA_DB_ENABLE_TMPFS_MOUNT)

        /* Prepare the database file name */
        sprintf (path, "%s%s", MA_DB_FILE_SYSTEM_PATH, MA_DB_FILE_NAME);

#endif /* MA_DB_ENABLE_TMPFS_MOUNT */

        /* Initialize the DB with DBEngine API */
        if( (sys_status = DBENGINE_API_Open(
#if defined (MA_DB_ENABLE_TMPFS_MOUNT)
                                        path,
#else  /* MA_DB_ENABLE_TMPFS_MOUNT */
                                        MA_DB_FILE_PATH,
#endif /* MA_DB_ENABLE_TMPFS_MOUNT */
                                        (DBENGINE_API_DbContext **)&f_ma_db_handle))
                != DBENGINE_API_STATUS_OK)
        {
            MA_DB_LOG_ERROR(("DBENGINE_API_Open failed status = %u ",sys_status));
            status = MA_DB_STATUS_DB_OPEN_FAILED;
            break;
        }
        else
        {
#if defined (MA_DB_ENABLE_TMPFS_MOUNT)
            MA_DB_LOG_INFO(("DB path : %s ",path));
#else  /* MA_DB_ENABLE_TMPFS_MOUNT */
            MA_DB_LOG_INFO(("DB path : %s ",MA_DB_FILE_PATH));
#endif /* MA_DB_ENABLE_TMPFS_MOUNT */
        }

#ifdef ENABLE_DB_MEM_STATS
        printf("\n Stats After Creating Database \n");
        PrintMemStats(f_ma_db_handle);
#endif

        /* Set the options with DBEngine */
        /* Setting the below option will disable the journals for this database connection */
        if( (sys_status = DBENGINE_API_Exec(f_ma_db_handle,
                          "PRAGMA journal_mode=OFF;", NULL,0, NULL))!= DBENGINE_API_STATUS_OK)
        {
            (void)DBENGINE_API_Close(f_ma_db_handle);
            MA_DB_LOG_ERROR(("Error setting db options journal_mode Status = %u\n", sys_status));
            status = MA_DB_STATUS_CONFIG_FAILURE;
            break;
        }

        /* Setting the option will cache_size=-N the number of cache pages is adjusted
           to use approximately N*1024 bytes of memory*/
        if( (sys_status = DBENGINE_API_Exec(f_ma_db_handle,
                                    "PRAGMA cache_size=-1;", NULL,0, NULL))!= DBENGINE_API_STATUS_OK)
        {
            (void)DBENGINE_API_Close(f_ma_db_handle);
            MA_DB_LOG_ERROR(("Error setting db option cache_size Status = %u\n", sys_status));
            status =  MA_DB_STATUS_CONFIG_FAILURE;
            break;
        }

#ifdef ENABLE_DB_MEM_STATS
        printf("\n Stats After Setting PRAGMAS \n");
        PrintMemStats(f_ma_db_handle);
#endif

        status = MA_DB_STATUS_OK;
    }while(0);

    MA_DB_FN_EXIT(status);

    return status;
}

static MA_DB_STATUS Ma_Db_CreateTables()
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_TABLE_INFO *table_list = f_table_list;

    MA_DB_FN_ENTRY();

    while((NULL != table_list->table_name) && (status == MA_DB_STATUS_OK))
    {
        status = CreateTable(table_list);

        if((MA_DB_VIDEO_TABLE == table_list->table_type) &&
           (MA_DB_STATUS_OK == status))
        {
            /* Create Indexing on Event_ref column */
            status = Ma_Db_CreateEventRefIndex(table_list);
        }

        table_list++;
    }

    MA_DB_FN_EXIT(status);
    return status;
}

MA_DB_STATUS Ma_Db_Database_Init()
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_FN_ENTRY();

/*TBD: need to handle abrupt DB close */
#ifdef WIN32
 /* TBD: del files in Win32 */
    remove(MA_DB_FILE_PATH);
#endif

    status = Ma_Db_CreateDatabase();

    if(status == MA_DB_STATUS_OK)
    {
        status = Ma_Db_CreateTables();
    }

    MA_DB_FN_EXIT(status);
    return status;
}

MA_DB_STATUS Ma_Db_Database_Term()
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;

    status = DBENGINE_API_Close(f_ma_db_handle);
    if (status != DBENGINE_API_STATUS_OK)
    {
        status = MA_DB_STATUS_DB_CLOSE_FAILED;
    }
    else
    {
        status = MA_DB_STATUS_OK;
        f_ma_db_handle = NULL;
    }

    return status;
}

MA_DB_STATUS Ma_Db_Get_Query(MA_DB_BROWSE_REQUEST_PARAMS* request_params,
                             MA_DB_VIEW_TYPE type,
                             char* column_value,
                             char **query,
                             MA_DB_ULONG *query_len)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG query_str_size = 0;

    MA_DB_DECLARE_FN();

    *query = NULL;

    *query = MA_DB_MALLOC(MA_DB_QUERY_STRING_SIZE);
    if(NULL != *query)
    {
        query_str_size = MA_DB_QUERY_STRING_SIZE;
        switch(type)
        {
          /* For string properties */
          case MA_DB_AUDIO_TITLE:
          case MA_DB_VIDEO_TITLE:
          case MA_DB_AUDIO_GENRE:
          case MA_DB_VIDEO_GENRE:
          case MA_DB_AUDIO_ROW_ID:
          case MA_DB_VIDEO_ROW_ID:
          {
              if(!column_value)
              {
                  *query_len = snprintf(*query, query_str_size, "%s %s %s %s %s %s %s %lu %s %lu" ,
                                   "SELECT DISTINCT",  g_table_view_info[type].column_name,
                                   "FROM", g_table_view_info[type].table_name,
                                   " ORDER BY", "Title", " LIMIT ",
                                   request_params->num_requested_items, " OFFSET ",
                                   request_params->starting_index);
              }
              else
              {
                  *query_len = snprintf(*query, query_str_size, "%s %s %s %s %s '%s' %s %s %s %lu %s %lu",
                                       "SELECT rowid,* FROM ", g_table_view_info[type].table_name,
                                       " WHERE ", g_table_view_info[type].column_name," = ", column_value,
                                       " ORDER BY", "Title",
                                       " LIMIT ", request_params->num_requested_items,
                                       " OFFSET ",request_params->starting_index);
              }
          }
          break;
          default:
              status = MA_DB_STATUS_FAILED;
              break;

        }
    }
    else
    {
        MA_DB_LOG_ERROR(("Memory Allocation failed !!!"));
        status = MA_DB_STATUS_FAILED;
    }

    return status;
}

char *Ma_Db_Get_Count_Query(MA_DB_VIEW_TYPE search_type,
                            char* additional_suffix)
{
    char *sql_statement = NULL;
    MA_DB_ULONG query_str_size = 0;

    MA_DB_DECLARE_FN();

    sql_statement = (char *)MA_DB_MALLOC(MA_DB_QUERY_STRING_SIZE);

    if(NULL != sql_statement)
    {
        query_str_size = MA_DB_QUERY_STRING_SIZE;

        switch(search_type)
        {
          /* For string properties */
          case MA_DB_AUDIO_TITLE:
          case MA_DB_VIDEO_TITLE:
          case MA_DB_AUDIO_GENRE:
          case MA_DB_VIDEO_GENRE:
              if (additional_suffix)
              {
                 snprintf(sql_statement, query_str_size,
                          " %s %s %s %s %s %s %s%s%s","SELECT COUNT(",
                          g_table_view_info[search_type].column_name,
                          ") AS Count FROM ", g_table_view_info[search_type].table_name,
                          " WHERE ",g_table_view_info[search_type].column_name,
                          " = '", additional_suffix, "'");
              }
              else
              {
                 snprintf(sql_statement, query_str_size,
                           " %s %s %s %s ","SELECT COUNT(DISTINCT ",
                           g_table_view_info[search_type].column_name,
                           " ) as 'Count' FROM ",
                           g_table_view_info[search_type].table_name);
              }
              break;

          default:
               break;
        }
    }
    return sql_statement;
}

MA_DB_STATUS Ma_Db_Get_Count(char *sql_statement, int* p_count)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG query_str_size = strlen(sql_statement);
    SYSTEM_STATUS sys_status = DBENGINE_API_STATUS_ERROR;
    DBENGINE_API_Stmt *prepared_stmt;

    MA_DB_DECLARE_FN();

    *p_count = 0;

    MA_DB_LOG_SQL_STRING(("SQL Str is : %s\n", sql_statement));

    sys_status = DBENGINE_API_Prepare(f_ma_db_handle,
                                      (char *)sql_statement,
                                      (int32_t)query_str_size,
                                       &prepared_stmt,
                                       NULL);

    if(sys_status == DBENGINE_API_STATUS_OK)
    {
        if(DBENGINE_API_Step(prepared_stmt) == DBENGINE_API_STATUS_ROW)
        {
            /* Count is considered as column 0 the no. has to be changed if
              query changes */
            if(DBENGINE_API_ColumnInt(prepared_stmt,
                                   0,
                                   p_count) != DBENGINE_API_STATUS_OK)
            {
                MA_DB_LOG_ERROR(("DBENGINE_API_ColumnInt failed error = %s!!!",
                                 Ma_Db_DbEngineErrMsg()));
            }
        }
        else
        {
            MA_DB_LOG_ERROR(("DBENGINE_API_Step failed error = %s",
                              Ma_Db_DbEngineErrMsg()));
            status = MA_DB_STATUS_FAILED;
        }
        DBENGINE_API_Finalize(prepared_stmt);
    }
    else
    {
        MA_DB_LOG_ERROR(("DBENGINE_API_Prepare failed error = %s",
                          Ma_Db_DbEngineErrMsg()));
        status = MA_DB_STATUS_FAILED;
    }

    return status;
}

MA_DB_STATUS Ma_Db_ExecuteQuery(char* sql_statement,
                                DBENGINE_API_Callback callback_fn,
                                void* callback_data)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    SYSTEM_STATUS sys_status = DBENGINE_API_STATUS_ERROR;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_PARAMS(("Executing %s\n", sql_statement));
    MA_DB_LOG_SQL_STRING(("Executing %s\n", sql_statement));

#ifdef ENABLE_DB_MEM_STATS
    printf("\n Stats Before Executing Query %s \n",sql_statement);
    PrintMemStats(f_ma_db_handle);
#endif

    sys_status = DBENGINE_API_Exec((DBENGINE_API_DbContext*)f_ma_db_handle,
                               sql_statement, callback_fn, callback_data, NULL);

    if(sys_status != DBENGINE_API_STATUS_OK)
    {
        MA_DB_LOG_ERROR(("DBENGINE_API_Exec failed !!! error = %s",
                        Ma_Db_DbEngineErrMsg()));
        status = MA_DB_STATUS_DB_EXEC_QUERY_FAILED;
    }

#ifdef ENABLE_DB_MEM_STATS
        printf("\n Stats After Executing Query \n");
        PrintMemStats(f_ma_db_handle);
#endif

    return status;
}

MA_DB_STATUS Ma_Db_PrepareStmt(char *query_string, int32_t query_str_len,
                               MA_DB_ULONG **prepare_handle, char **end_of_str)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    SYSTEM_STATUS sys_status;

    MA_DB_DECLARE_FN();

#ifdef ENABLE_DB_MEM_STATS
    printf("\n Stats Before Preparing Query %s \n",query_string);
    PrintMemStats(f_ma_db_handle);
#endif

    sys_status = DBENGINE_API_Prepare(f_ma_db_handle,
                                      query_string,
                                      query_str_len,
                                      (DBENGINE_API_Stmt **)prepare_handle,
                                       (const char **)end_of_str);

    if(sys_status != DBENGINE_API_STATUS_OK)
    {
        status = MA_DB_STATUS_FAILED;
        MA_DB_LOG_ERROR(("DBENGINE_API_Prepare failed !!! error = %s ",
                         Ma_Db_DbEngineErrMsg()));
    }

#ifdef ENABLE_DB_MEM_STATS
    printf("\n Stats After Preparing Query \n");
    PrintMemStats(f_ma_db_handle);
#endif

    return status;
}

MA_DB_STATUS Ma_Db_StepStmt(MA_DB_ULONG* dbStmt)
{
    SYSTEM_STATUS  sys_status = DBENGINE_API_STATUS_OK;
    MA_DB_STATUS status = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    sys_status = DBENGINE_API_Step((DBENGINE_API_Stmt *)dbStmt);

    if((sys_status != DBENGINE_API_STATUS_ROW) &&
        (sys_status != DBENGINE_API_STATUS_DONE) )
    {
        MA_DB_LOG_ERROR(("DBENGINE_API_Step failed error  %s ",
                        Ma_Db_DbEngineErrMsg()));
    }

    status = ConvertDBEngineToMADB(sys_status);


    return status;
}


MA_DB_TABLE_INFO *GetTableInfoByTableType(MA_DB_TABLE_TYPE table_type)
{
    MA_DB_TABLE_INFO *table_list = f_table_list;
    MA_DB_TABLE_INFO *table_info = NULL;

    while(NULL != table_list->table_name)
    {
        if(table_list->table_type == table_type)
        {
            table_info = table_list;
            break;
        }
        table_list++;
    }
    return table_info;
}

static char *GetColumnNameFromPropId(MA_DB_TABLE_INFO *table_info, MA_DB_PROPERTY_ID property_id)
{
    char *column_name = NULL;
    MA_DB_ULONG indx = 0;

    while(indx < table_info->column_list_size)
    {
        if(table_info->column_list[indx].prop_id == property_id)
        {
            column_name = (char *)table_info->column_list[indx].column_name;
            break;
        }
        indx++;
    }

    return column_name;
}

static MA_DB_STATUS AppendFilterToQuery(MA_DB_FILTER_PARAMS *filter,
                                        SQL_STREAM_OBJ *stream_obj)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    char *property_value = NULL;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    char temp_buff[MA_DB_STR_FORMATTED_LONG_SIZE] = {0};

    MA_DB_DECLARE_FN();

    switch(filter->property)
    {
        case MA_DB_PROPERTY_TITLE:
        case MA_DB_PROPERTY_OBJ_UDN:
        case MA_DB_PROPERTY_RES:
        case MA_DB_PROPERTY_DESCRIPTION:
        case MA_DB_PROPERTY_LONG_DESCRIPTION:
        case MA_DB_PROPERTY_UPNP_GENRE:
        case MA_DB_PROPERTY_FRIENDLY_NAME:
        case MA_DB_PROPERTY_EVENT_REF:
        case MA_DB_PROPERTY_OBJ_ID:
        case MA_DB_PROPERTY_VALID_ENTRY:
        {
            if(filter->request_value.string.string_type == MA_DB_STRING_TYPE_SYSTEM_STRING)
            {
                property_value = (char *)Ma_Db_Get_String_From_SysString(
                            filter->request_value.string.string_data.system_string);
            }
            else
            {
                property_value = filter->request_value.string.string_data.plain_string.pString;
            }

            if(NULL != property_value)
            {
                sql_str_status = SQL_Stream_AppendEnclosedString(stream_obj,
                                                property_value,
                                                strlen(property_value),
                                                '"');

                status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;
                if(filter->request_value.string.string_type == MA_DB_STRING_TYPE_SYSTEM_STRING)
                {
                    MA_DB_FREE(property_value);
                }
            }
            else
            {
                MA_DB_LOG_ERROR(("Invalid property value passed "));
                status = MA_DB_STATUS_FAILED;
            }
        }
        break;

        case MA_DB_PROPERTY_RECORD_STATUS:
        case MA_DB_PROPERTY_CONTENT_STATUS:
        case MA_DB_PROPERTY_BOOKING_TYPE:
        case MA_DB_PROPERTY_BOOKING_SOURCE:
        case MA_DB_PROPERTY_BASE_TYPE:
        case MA_DB_PROPERTY_SERIES_ID:
        {
            sprintf(temp_buff, "%lu", filter->request_value.ulong_value);

            sql_str_status = SQL_Stream_AppendEnclosedString(stream_obj,
                                            temp_buff,
                                            strlen(temp_buff),
                                            '"');

            status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;
        }
        break;

        case MA_DB_PROPERTY_VIEWED_FLAG:
        {
            sprintf(temp_buff, "%u", filter->request_value.bool_value);
            sql_str_status = SQL_Stream_AppendStringKnownLen(stream_obj,
                                                temp_buff, strlen(temp_buff));

            status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;
        }
        break;

        default:
            status = MA_DB_STATUS_FAILED;
            MA_DB_LOG_ERROR(("Invalid property id passed %lu", filter->property));
    }

    return status;
}

MA_DB_STATUS Ma_Db_AppendPropertyUpdateParamsToQuery(
                            MA_DB_TABLE_INFO    *table_info,
                            MA_DB_FILTER_PARAMS *filter_params,
                            MA_DB_ULONG         num_of_filter_params,
                            SQL_STREAM_OBJ      *stream_obj)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG indx = 0;
    SQL_STREAM_OBJ_STATUS sql_stream_status;
    MA_DB_FILTER_PARAMS *filter = NULL;
    char *column_name = NULL;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_INFO(("num_of_filter_params[%d]", num_of_filter_params));


    /* add all the filter params, currently only AND operator is considered betweeen
       filter params */
    for(; ((indx<num_of_filter_params) && (status == MA_DB_STATUS_OK)) ;indx++)
    {
        filter = &(filter_params[indx]);
        column_name = GetColumnNameFromPropId(table_info, filter->property);
        if (NULL != column_name)
        {
            sql_stream_status = SQL_Stream_AppendStringKnownLen(stream_obj,
                                            column_name, strlen(column_name));
            sql_stream_status = SQL_Stream_AppendSingleCharacter(stream_obj,
                                            '=');

            status = AppendFilterToQuery(filter, stream_obj);
            MA_DB_LOG_INFO(("AppendFilterToQuery: status[%d]", status));

            if(status == MA_DB_STATUS_OK)
            {
                if(indx < (num_of_filter_params-1))
                {
                    sql_stream_status = SQL_Stream_AppendSingleCharacter(stream_obj,',');

                     if(sql_stream_status != SQL_STREAM_OBJ_STATUS_OK)
                     {
                         MA_DB_LOG_ERROR(("Failed to append AND clause to query "));
                         status = MA_DB_STATUS_FAILED;
                     }
                }
            }
            else
            {
                MA_DB_LOG_ERROR(("Failed to append Column Value To Query "));
            }
        }
        else
        {
            status = MA_DB_STATUS_FAILED;
        }
    }
    MA_DB_LOG_INFO(( "Ma_Db_AppendPropertyUpdateParamsToQuery: status = %d ", status));
    return status;
}
MA_DB_STATUS Ma_Db_AppendPropertyFilterParamsToQuery(
                            MA_DB_TABLE_INFO    *table_info,
                            MA_DB_FILTER_PARAMS *filter_params,
                            MA_DB_ULONG         num_of_filter_params,
                            SQL_STREAM_OBJ      *stream_obj)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG indx = 0;
    SQL_STREAM_OBJ_STATUS sql_stream_status;
    MA_DB_FILTER_PARAMS *filter = NULL;
    char *column_name = NULL;

    MA_DB_DECLARE_FN();

    MA_DB_LOG_INFO(("num_of_filter_params[%d]", num_of_filter_params));
    
    /* add all the filter params, currently only AND operator is considered betweeen
       filter params */
    for(; ((indx<num_of_filter_params) && (status == MA_DB_STATUS_OK)) ;indx++)
    {
        filter = &(filter_params[indx]);
        column_name = GetColumnNameFromPropId(table_info, filter->property);

        if (NULL != column_name)
        {
            sql_stream_status = SQL_Stream_AppendStringKnownLen(stream_obj,
                                            column_name, strlen(column_name));
            sql_stream_status = SQL_Stream_AppendSingleCharacter(stream_obj,
                                            '=');

            status = AppendFilterToQuery(filter, stream_obj);
            MA_DB_LOG_INFO(("AppendFilterToQuery: status[%d]", status));

            if(status == MA_DB_STATUS_OK)
            {
                if(indx < (num_of_filter_params-1))
                {
                    sql_stream_status = SQL_Stream_AppendStringKnownLen(stream_obj,
                                               " AND ",strlen(" AND "));

                     if(sql_stream_status != SQL_STREAM_OBJ_STATUS_OK)
                     {
                         MA_DB_LOG_ERROR(("Failed to append AND clause to query "));
                         status = MA_DB_STATUS_FAILED;
                     }
                }
            }
            else
            {
                MA_DB_LOG_ERROR(("Failed to append Column Value To Query "));
            }
        }
        else
        {
            status = MA_DB_STATUS_FAILED;
        }
    }
    return status;
}

MAG_BOOL Ma_Db_IsStringProperty(MA_DB_PROPERTY_ID ma_db_prop_id)
{
    MAG_BOOL is_bool = MAG_FALSE;

    switch (ma_db_prop_id)
    {
        case MA_DB_PROPERTY_OBJ_ID:                          /*@id*/
        case MA_DB_PROPERTY_PARENT_ID:                       /*@parentId*/
        case MA_DB_PROPERTY_TITLE:                           /* dc:title */
        case MA_DB_PROPERTY_CLASS:                           /* upnp:class */
        case MA_DB_PROPERTY_DESCRIPTION:                     /* dc:description */
        case MA_DB_PROPERTY_LONG_DESCRIPTION:                /* upnp:longDescription */
        case MA_DB_PROPERTY_RES:                             /* res */
        case MA_DB_PROPERTY_UPNP_GENRE:                      /* upnp:genre */
        case MA_DB_PROPERTY_PUBLISHER:                       /* dc:publisher */
        case MA_DB_PROPERTY_LANGUAGE:                        /* dc:language */
        case MA_DB_PROPERTY_RELATION:                        /* dc:relation */
        case MA_DB_PROPERTY_RIGHTS:                          /* upnp:rights */
        case MA_DB_PROPERTY_PRODUCER:                        /* upnp:producer */
        case MA_DB_PROPERTY_ACTOR:                           /* upnp:actor */
        case MA_DB_PROPERTY_RES_PROTOCOL_INFO:               /* res@protocolInfo */
        case MA_DB_PROPERTY_RATING:                          /* upnp:rating */
        case MA_DB_PROPERTY_ALBUM_ART_URI:
        case MA_DB_PROPERTY_FRIENDLY_NAME:
        case MA_DB_PROPERTY_EVENT_REF:
        case MA_DB_PROPERTY_OBJ_UDN:
            is_bool = MAG_TRUE;
            break;

        default:
            break;
    }
    return is_bool;
}

#ifdef ENABLE_DB_MEM_STATS
void PrintMemStats(uint32_t *db_handle)
{
    int iCur = 0;
    int iHiwtr = 0;
    int reset_flag = 0;

    iHiwtr = iCur = -1;
    /* SQLITE_STATUS_MEMORY_USED = 0 */
    sqlite3_status(0, &iCur, &iHiwtr, reset_flag);
    printf("\nMemory Used: %d (max %d) bytes\n", iCur, iHiwtr);

    iHiwtr = iCur = -1;
    /* SQLITE_STATUS_MEMORY_USED = 9 */
    sqlite3_status(9, &iCur, &iHiwtr, reset_flag);
    printf("\nNumber of Allocations: %d (max %d)\n", iCur, iHiwtr);

    if(db_handle)
    {
        iHiwtr = iCur = -1;
        /* SQLITE_DBSTATUS_LOOKASIDE_USED = 0 */
        sqlite3_db_status(db_handle, 0, &iCur, &iHiwtr, reset_flag);
        printf("\nLookaside Slots Used: %d (max %d)\n", iCur, iHiwtr);
        iHiwtr = iCur = -1;
        /* SQLITE_DBSTATUS_CACHE_USED = 1 */
        sqlite3_db_status(db_handle, 1, &iCur, &iHiwtr, reset_flag);
        printf("\nPager Heap Usage: %d bytes\n", iCur);
        iHiwtr = iCur = -1;
        /* SQLITE_DBSTATUS_SCHEMA_USED = 2 */
        sqlite3_db_status(db_handle, 2, &iCur, &iHiwtr, reset_flag);
        printf("\nSchema Heap Usage: %d bytes\n", iCur);
        iHiwtr = iCur = -1;
        /* SQLITE_DBSTATUS_STMT_USED = 3 */
        sqlite3_db_status(db_handle, 3, &iCur, &iHiwtr, reset_flag);
        printf("\nStatement Heap/Lookaside Usage: %d bytes\n", iCur);
    }

    return;
}
#endif

