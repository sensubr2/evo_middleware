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

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "sql_stream_obj.h"

#define CREATE_TABLE_CLAUSE_STR    (" CREATE TABLE IF NOT EXISTS ")
#define PRIMARY_KEY_CONSTRAINT_STR (" PRIMARY KEY ")
#define INSERT_OR_REPLACE_CLAUSE   (" INSERT OR REPLACE INTO ")
#define SELECT_CLAUSE              (" SELECT ")
#define UNION_ALL_CLAUSE           (" UNION ALL ")
#define FROM_CLAUSE                (" FROM ")
#define WHERE_CLAUSE               (" WHERE ")
#define COUNT_CLAUSE               (" COUNT ")
#define LIMIT_CLAUSE               (" LIMIT ")
#define OFFSET_CLAUSE              (" OFFSET ")
#define INDEX_CLAUSE_STR           (" CREATE INDEX event_ref ON ")
#define DELETE_TABLE_CLAUSE_STR    (" DELETE FROM ")
#define UPDATE_TABLE_CLAUSE_STR    (" UPDATE ")
#define SET_CLAUSE                 (" SET ")

#define STR_FORMATTED_LONG_SIZE  (10+1)

static SQL_STREAM_OBJ_STATUS AppendTwoStringsWithSpaceToObj(_IN_ SQL_STREAM_OBJ *obj,
                                      const char *str1,
                                      const char *str2)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_NO_MEMORY;
    uint32_t space = 0;
    int bytes_added = 0;
    uint8_t *pos = NULL;

    space = obj->size - obj->pos;

    if(space > 0)
    {
        pos  = (uint8_t*)obj->p + obj->pos;
        bytes_added = snprintf((char *)pos, space, "%s %s",
                                str1,
                                str2);

        if (bytes_added < 0)
        {
            status = SQL_STREAM_OBJ_STATUS_INTERNAL_ERROR;
            *pos = (uint8_t)'\0';
        }
        else if (((uint32_t)bytes_added + 1u) <= space)
        {
            obj->pos += (uint32_t)bytes_added;
            status = SQL_STREAM_OBJ_STATUS_OK;
        }
        else
        {
           *pos = (uint8_t)'\0';
        }
    }
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_Obj_Create(_IN_ void *buff,
                                            _IN_ uint32_t buff_size,
                                            _IN_OUT_ SQL_STREAM_OBJ *obj)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_OK;

    if((NULL == buff) || ( NULL == obj )|| (buff_size == 0))
    {
        status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;
    }
    else
    {
        obj->p = buff;
        obj->pos = 0u;
        obj->size = buff_size;
    }

    return status;
}

void *SQL_Stream_Obj_Get_Buffer(_IN_ SQL_STREAM_OBJ *obj)
{
    if(NULL != obj)
    {
        return obj->p;
    }
    return NULL;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendCreatTableClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    if((obj!= NULL) && (table_name != NULL))
    {
        status = AppendTwoStringsWithSpaceToObj(obj, CREATE_TABLE_CLAUSE_STR,
                                                table_name);
    }
    return status;
}


SQL_STREAM_OBJ_STATUS SQL_Stream_AppendCreatIndexClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    if((obj!= NULL) && (table_name != NULL))
    {
        status = AppendTwoStringsWithSpaceToObj(obj, INDEX_CLAUSE_STR,
                                                table_name);
    }
    return status;
}


SQL_STREAM_OBJ_STATUS SQL_Stream_AppendInsOrReplaceClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    if((obj!= NULL) && (table_name != NULL))
    {
        status = AppendTwoStringsWithSpaceToObj(obj, INSERT_OR_REPLACE_CLAUSE,
                                                table_name);
    }
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSelectClause(_IN_ SQL_STREAM_OBJ *obj)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             SELECT_CLAUSE,
                                             strlen(SELECT_CLAUSE));
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSelectAllClause(_IN_ SQL_STREAM_OBJ *obj,
                                                       _IN_ char *table_name,
                                                       _IN_ bool include_row_id)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj, SELECT_CLAUSE,
                                             strlen(SELECT_CLAUSE));
    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = SQL_Stream_AppendSingleCharacter(obj, '*');
    }
    if((status == SQL_STREAM_OBJ_STATUS_OK) && (include_row_id))
    {
        status = SQL_Stream_AppendSingleCharacter(obj,',');
        status = SQL_Stream_AppendStringKnownLen(obj,"rowid", strlen("rowid"));
    }

    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = SQL_Stream_AppendStringKnownLen(obj,FROM_CLAUSE, strlen(FROM_CLAUSE));
        status = SQL_Stream_AppendStringKnownLen(obj,table_name, strlen(table_name));
    }

    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSingleCharacter(_IN_ SQL_STREAM_OBJ *obj,
                                                       _IN_ uint8_t ch)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_NO_MEMORY;
    uint8_t *pos = NULL;
    uint32_t space = obj->size - obj->pos;

    /* We need to fit the single character with a null terminator. */
    if (space >= 2u)
    {
        pos = (uint8_t *)obj->p + obj->pos;

        *pos = ch;

        obj->pos++;

        status = SQL_STREAM_OBJ_STATUS_OK;
    }

    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendStringKnownLen(_IN_ SQL_STREAM_OBJ *obj,
                                                      _IN_ const char *text,
                                                      _IN_ uint32_t text_len)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_NO_MEMORY;

    uint32_t space = obj->size - obj->pos;
    uint8_t *pos= NULL;

    /* Assuming pos is still inside the limit, we need text_len to fit with a
     * null terminator. */
    if ((text_len + 1u) <= space)
    {
        pos = (uint8_t *)obj->p + obj->pos;

        memcpy((char *)pos, text, text_len);

        obj->pos += text_len;

        status = SQL_STREAM_OBJ_STATUS_OK;
    }

    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendColumnInfo(_IN_ SQL_STREAM_OBJ *obj,
                                                  _IN_ const char *column_name,
                                                  _IN_ TABLE_COLUMN_TYPE column_type,
                                                  _IN_ DB_CONSTRAINT column_constraint)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_NO_MEMORY;
    static char *type_map[] = {" ", "INTEGER" , "TEXT", "BLOB"};
    static  char *constraint_map[] = {" ", "NOT NULL" , "UNIQUE", " " , "UNIQUE NOT NULL"};

    status = SQL_Stream_AppendStringKnownLen(obj, column_name, strlen(column_name));

    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        /*Append a space */
        status = SQL_Stream_AppendSingleCharacter(obj,' ');
    }

    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = SQL_Stream_AppendStringKnownLen(obj, type_map[column_type],
                                                 strlen(type_map[column_type]));
    }

    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        /*Append a space */
        status = SQL_Stream_AppendSingleCharacter(obj,' ');
    }

    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = SQL_Stream_AppendStringKnownLen(obj, constraint_map[column_constraint],
                                                 strlen(constraint_map[column_constraint]));
    }

    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendPrimaryKeyConstraint(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ const char *primary_key_str)
{
    SQL_STREAM_OBJ_STATUS status;

    status = AppendTwoStringsWithSpaceToObj(obj, PRIMARY_KEY_CONSTRAINT_STR,
                                            primary_key_str);

    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendEnclosedString(_IN_ SQL_STREAM_OBJ *obj,
                                                     _IN_ const char *text,
                                                      _IN_ uint32_t text_len,
                                                      _IN_ uint8_t enclosing_char)
{
    SQL_STREAM_OBJ_STATUS sql_str_status;

    sql_str_status  = SQL_Stream_AppendSingleCharacter(obj,enclosing_char);

    if(sql_str_status == SQL_STREAM_OBJ_STATUS_OK)
    {
        sql_str_status = SQL_Stream_AppendStringKnownLen(obj,
                                                         text,
                                                         text_len);

        if(sql_str_status == SQL_STREAM_OBJ_STATUS_OK)
        {
            sql_str_status  = SQL_Stream_AppendSingleCharacter(obj,
                                                               enclosing_char);
        }
    }

    return sql_str_status;
}


SQL_STREAM_OBJ_STATUS SQL_Stream_AppendUnionAllClause(_IN_ SQL_STREAM_OBJ *obj)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             UNION_ALL_CLAUSE,
                                             strlen(UNION_ALL_CLAUSE));
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendWhereClause(_IN_ SQL_STREAM_OBJ *obj)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             WHERE_CLAUSE,
                                             strlen(WHERE_CLAUSE));
    return status;

}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendCountClause(_IN_ SQL_STREAM_OBJ *obj)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             COUNT_CLAUSE,
                                             strlen(COUNT_CLAUSE));
    return status;

}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendLongValue(_IN_ SQL_STREAM_OBJ *obj,
                                                 _IN_ uint32_t value)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;
    char temp[STR_FORMATTED_LONG_SIZE] = {0};

    sprintf(temp, "%u", value);

    status = SQL_Stream_AppendEnclosedString(obj,
                                             temp,
                                             strlen(temp),
                                             '\'');
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendLimit(_IN_ SQL_STREAM_OBJ *obj,
                                             _IN_ uint32_t limit)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             LIMIT_CLAUSE,
                                             strlen(LIMIT_CLAUSE));
    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = SQL_Stream_AppendLongValue(obj, limit);
    }
    return status;

}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendOffset(_IN_ SQL_STREAM_OBJ *obj,
                                              _IN_ uint32_t offset)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             OFFSET_CLAUSE,
                                             strlen(OFFSET_CLAUSE));

    if(status == SQL_STREAM_OBJ_STATUS_OK)
    {
        status = SQL_Stream_AppendLongValue(obj, offset);
    }
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendDeleteTableClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    if((obj!= NULL) && (table_name != NULL))
    {
        status = AppendTwoStringsWithSpaceToObj(obj, DELETE_TABLE_CLAUSE_STR,
                                                table_name);
    }
    return status;
}
SQL_STREAM_OBJ_STATUS SQL_Stream_AppendUpdateTableClause(_IN_ SQL_STREAM_OBJ *obj,
                                                           _IN_ char *table_name)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    if((obj!= NULL) && (table_name != NULL))
    {
        status = AppendTwoStringsWithSpaceToObj(obj, UPDATE_TABLE_CLAUSE_STR,
                                                table_name);
    }
    return status;
}

SQL_STREAM_OBJ_STATUS SQL_Stream_AppendSetClause(_IN_ SQL_STREAM_OBJ *obj)
{
    SQL_STREAM_OBJ_STATUS status = SQL_STREAM_OBJ_STATUS_PARAM_ERROR;

    status = SQL_Stream_AppendStringKnownLen(obj,
                                             SET_CLAUSE,
                                             strlen(SET_CLAUSE));
    return status;

}
