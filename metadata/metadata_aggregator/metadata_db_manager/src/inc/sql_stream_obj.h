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

#ifndef SQL_STREAM_OBJ_H
#define SQL_STREAM_OBJ_H

#include <stdint.h>

#define _IN_
#define _OUT_
#define _IN_OUT_

#if WIN32_OLD
#define snprintf _snprintf
#endif

typedef enum table_column_type
{
    COL_TYPE_UNDEF = 0,
    COL_TYPE_INTEGER = 1,
    COL_TYPE_STRING = 2,
    COL_TYPE_BLOB = 3
}TABLE_COLUMN_TYPE;

typedef enum
{
    DB_CONSTRAINT_NONE = 0,
    DB_CONSTRAINT_NOT_NULL = 1,
    DB_CONSTRAINT_UNIQUE = 2,
    DB_CONSTRAINT_PRIMARY_KEY = 3,
    DB_CONSTRAINT_UNIQUE_NOT_NULL = 4,
}DB_CONSTRAINT;

typedef enum
{
    SQL_STREAM_OBJ_STATUS_OK,
    SQL_STREAM_OBJ_STATUS_FAILED,
    SQL_STREAM_OBJ_STATUS_NO_MEMORY,
    SQL_STREAM_OBJ_STATUS_INTERNAL_ERROR,
    SQL_STREAM_OBJ_STATUS_PARAM_ERROR
}SQL_STREAM_OBJ_STATUS;

typedef struct
{
    void *p;          /**< buffer pointer */
    uint32_t size;    /**< buffer size */
    uint32_t pos;     /**< buffer position at end of formatted string */
}SQL_STREAM_OBJ;

SQL_STREAM_OBJ_STATUS SQL_Stream_Obj_Create(_IN_ void *buff,
                                            _IN_ uint32_t buff_size,
                                            _IN_OUT_ SQL_STREAM_OBJ *obj);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendCreatTableClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSingleCharacter(_IN_ SQL_STREAM_OBJ *obj,
                                                       _IN_ uint8_t ch);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendStringKnownLen(_IN_ SQL_STREAM_OBJ *obj,
                                                      _IN_ const char *text,
                                                      _IN_ uint32_t text_len);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendCreatIndexClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendInsOrReplaceClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSelectClause(_IN_ SQL_STREAM_OBJ *obj);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSelectAllClause(_IN_ SQL_STREAM_OBJ *obj,
                                                       _IN_ char *table_name,
                                                       _IN_ bool include_row_id);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendColumnInfo(_IN_ SQL_STREAM_OBJ *obj,
                                                  _IN_ const char *column_name,
                                                  _IN_ TABLE_COLUMN_TYPE column_type,
                                                  _IN_ DB_CONSTRAINT column_constraint);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendPrimaryKeyConstraint(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ const char *primary_key_str);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendEnclosedString(_IN_ SQL_STREAM_OBJ *obj,
                                                     _IN_ const char *text,
                                                      _IN_ uint32_t text_len,
                                                      _IN_ uint8_t enclosing_char);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendUnionAllClause(_IN_ SQL_STREAM_OBJ *obj);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendWhereClause(_IN_ SQL_STREAM_OBJ *obj);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendCountClause(_IN_ SQL_STREAM_OBJ *obj);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendLongValue(_IN_ SQL_STREAM_OBJ *obj,
                                                 _IN_ uint32_t value);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendLimit(_IN_ SQL_STREAM_OBJ *obj,
                                             _IN_ uint32_t limit);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendOffset(_IN_ SQL_STREAM_OBJ *obj,
                                              _IN_ uint32_t offset);

void *SQL_Stream_Obj_Get_Buffer(_IN_ SQL_STREAM_OBJ *obj);

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendDeleteTableClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name);
SQL_STREAM_OBJ_STATUS SQL_Stream_AppendUpdateTableClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name);
SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSetClause(_IN_ SQL_STREAM_OBJ *obj);
#endif

