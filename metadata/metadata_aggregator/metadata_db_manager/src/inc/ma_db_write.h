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
#ifndef _MA_DB_WRITE_H
#define _MA_DB_WRITE_H

#include "data_util_api.h"

typedef struct
{
    DATA_UTIL_OBJECT_TYPE obj_type;
    MA_DB_TABLE_TYPE table_type;
}TABLE_TYPE_MAP;

struct ma_db_write_object
{
    MA_DB_UBYTE insert_query_buffer[MA_DB_WRITE_QUERY_STRING_SIZE];
    MA_DB_ULONG buffer_size;
    MA_DB_ULONG no_of_rows_added;
    SQL_STREAM_OBJ sql_stream_obj;
    MA_DB_TABLE_TYPE table_type;
    MA_DB_STATUS (*InitialiseWrite)(DATA_UTIL_RESPONSE *self,struct ma_db_write_object *write_obj);
    MA_DB_STATUS (*AppendRowInfoToSteam)(DATA_UTIL_RESPONSE *self,struct ma_db_write_object *write_obj,MA_DB_ULONG indx);
    MA_DB_STATUS (*InsertToDatabase)(DATA_UTIL_RESPONSE *self, struct ma_db_write_object *write_obj);
    void (*ResetWriteObject)(struct ma_db_write_object *write_obj);
};

typedef struct ma_db_write_object MA_DB_WRITE_OBJECT;

typedef struct
{
    MA_DB_TABLE_TYPE table_type;
    MA_DB_WRITE_OBJECT *write_obj;
}MA_DB_WRITE_OBJECT_MAP;

MA_DB_STATUS Ma_Db_Write(DATA_UTIL_RESPONSE* self, MA_DB_ULONG count);
MA_DB_STATUS Ma_Db_Delete(MA_DB_DELETE_INFO *delete_info);
MA_DB_STATUS Ma_Db_Update(MA_DB_UPDATE_INFO *update_info);

#endif

