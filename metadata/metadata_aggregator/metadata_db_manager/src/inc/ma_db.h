/*
   Copyright (c) NDS Limited Now part of Cisco: 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef MA_DB_H
#define MA_DB_H

#include "ma_db_internal.h"
#include "ma_db_write.h"

#define MA_DB_MAX_DIR_PATH_LENGTH     (20)
#define MA_DB_MAX_FILE_PATH_LENGTH    (32)

#if !defined (MA_DB_ENABLE_TMPFS_MOUNT)
#ifdef WIN32
#define MA_DB_FS_IDENTIFIER          ("c:\\")
#else
#define MA_DB_FS_IDENTIFIER          ("hdd://")
#endif

#define MA_DB_DIR_NAME               ("MADB")

#ifdef WIN32
#define MA_DB_FILE_PATH ("C:\\MADB\\MADB.db")
#else
#ifdef EXT2_SUPPORTED
#define MA_DB_FILE_PATH ("POSIX:///mnt/lnxpart/MADB.db")
#else
#define MA_DB_FILE_PATH ("ofs://hdd://MADB\\MADB.db")
#endif
#endif

#else /* MA_DB_ENABLE_TMPFS_MOUNT */

#define MA_DB_CONFIG_FILE_NAME          "madb.cfg"
#define MA_DB_STORAGE_INFO              "STORAGE_INFO"
#define MA_DB_MOUNT_PATH                "MOUNT_PATH"
#define MA_DB_MEM_SIZE                  "MEM_SIZE"

#define MA_DB_FILE_SYSTEM_IDENTIFIER    "unix://"
#define MA_DB_DIR_NAME               ("MADB")
#define MA_DB_FILE_NAME                 ("MADB.db")

#define MA_DB_DEFAULT_TMPFS_PATH        "/mnt/tmpfs/madb/"
#define MA_DB_DEFAULT_MEM_SIZE          "size=3m"
#define MA_DB_FILE_SYSTEM_PATH          g_ma_db_storage_info.path_name

#define MAX_FS_MEM_VALUE_LENGTH         (10)    /* Assuming g_ma_db_storage_info.mem_size value will not cross (999 * 1024 *1024)*/
#define MA_DB_FILE_SYSTEM_PATH_LENGTH   (255)
#define MA_DB_MAX_MOUNT_OPTION_LENGTH   (32)  /* Maximum length of each option to mount system call*/


typedef struct _MA_DB_STORAGE_INFO_CONFIG
{
    ULONG max_mem_size;                 /* To store the maximum memory size which can be used in bytes*/
    UBYTE mem_size[MA_DB_MAX_MOUNT_OPTION_LENGTH];                 /* To store the size */
    UBYTE path_name[MA_DB_FILE_SYSTEM_PATH_LENGTH];            /* To store the path */
} MA_DB_STORAGE_INFO_CONFIG;

MA_DB_STORAGE_INFO_CONFIG g_ma_db_storage_info;

#endif /* MA_DB_ENABLE_TMPFS_MOUNT */

struct ma_db_schema_def
{
    MA_DB_PROPERTY_ID prop_id;
    const char *column_name;
    TABLE_COLUMN_TYPE type;
    DATA_PROPERTY_ID data_util_prop_id;
    DB_CONSTRAINT constraints;
    const char *def_value;
    MA_DB_STATUS (*Write_Column_Value)(struct ma_db_schema_def *column_info,
                                          DATA_UTIL_RESPONSE *self,
                                          MA_DB_ULONG obj_indx,
                                          MA_DB_WRITE_OBJECT *write_obj);
};

typedef struct ma_db_schema_def MA_DB_SCHEMA_DEF;

typedef struct
{
    const char* table_name;
    MA_DB_TABLE_TYPE table_type;
    const MA_DB_SCHEMA_DEF *column_list;
    MA_DB_ULONG column_list_size;
    const char *primary_key;
    DBENGINE_API_Stmt *insert_stmt;
    DBENGINE_API_Stmt *delete_all_stmt;
}MA_DB_TABLE_INFO;

MA_DB_STATUS Ma_Db_Write_Column_Value_String(struct ma_db_schema_def *column_info,
                                       DATA_UTIL_RESPONSE *self,
                                       MA_DB_ULONG obj_indx,
                                       MA_DB_WRITE_OBJECT *write_obj);

MA_DB_STATUS Ma_Db_Write_Column_Value_Byte(struct ma_db_schema_def *column_info,
                                     DATA_UTIL_RESPONSE *self,
                                     MA_DB_ULONG obj_indx,
                                     MA_DB_WRITE_OBJECT *write_obj);


MA_DB_STATUS Ma_Db_Write_Column_Value_Long(struct ma_db_schema_def *column_info,
                                       DATA_UTIL_RESPONSE *self,
                                       MA_DB_ULONG obj_indx,
                                       MA_DB_WRITE_OBJECT *write_obj);

MA_DB_STATUS Ma_Db_Write_Column_Value_Short(struct ma_db_schema_def *column_info,
                                       DATA_UTIL_RESPONSE *self,
                                       MA_DB_ULONG obj_indx,
                                       MA_DB_WRITE_OBJECT *write_obj);

MA_DB_STATUS Ma_Db_Write_Column_Value_Bool(struct ma_db_schema_def *column_info,
                                     DATA_UTIL_RESPONSE *self,
                                     MA_DB_ULONG obj_indx,
                                     MA_DB_WRITE_OBJECT *write_obj);

char *Ma_Db_Get_Count_Query(MA_DB_VIEW_TYPE search_type,
                            char* additional_suffix);

MA_DB_STATUS Ma_Db_Get_Count(char *sql_statement, int* p_count);

MA_DB_STATUS Ma_Db_Database_Init(void);
MA_DB_STATUS Ma_Db_Database_Term(void);

MA_DB_STATUS Ma_Db_ExecuteQuery(char* sql_statement,
                                DBENGINE_API_Callback callback_fn,
                                void* callback_data);

MA_DB_STATUS Ma_Db_Get_Query(MA_DB_BROWSE_REQUEST_PARAMS* request_params,
                             MA_DB_VIEW_TYPE type,
                             char* column_value,
                             char **query,
                             MA_DB_ULONG *query_len);

MA_DB_TABLE_INFO *GetTableInfoByTableType(MA_DB_TABLE_TYPE table_type);

MA_DB_STATUS Ma_Db_StepStmt(MA_DB_ULONG* dbStmt);

MA_DB_STATUS Ma_Db_PrepareStmt(char *query_string, int32_t query_str_len,
                               MA_DB_ULONG **prepare_handle, char **end_of_str);
MA_DB_STATUS Ma_Db_AppendPropertyUpdateParamsToQuery(
                            MA_DB_TABLE_INFO    *table_info,
                            MA_DB_FILTER_PARAMS *filter_params,
                            MA_DB_ULONG         num_of_filter_params,
                            SQL_STREAM_OBJ      *stream_obj);
MA_DB_STATUS Ma_Db_AppendPropertyFilterParamsToQuery(
                            MA_DB_TABLE_INFO    *table_info,
                            MA_DB_FILTER_PARAMS *filter_params,
                            MA_DB_ULONG         num_of_filter_params,
                            SQL_STREAM_OBJ      *stream_obj);
MAG_BOOL Ma_Db_IsStringProperty(MA_DB_PROPERTY_ID ma_db_prop_id);
#endif

