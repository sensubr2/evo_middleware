/*
   Copyright (c) NDS Limited - Now part of Cisco: 2012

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
#include "time.h"
#include "string.h"
#include "stdlib.h"

/* CMCF Includes */
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "memman.h"
#include "dbengine_api.h"

/*DB Helper includes */
#include "ma_db_api.h"
#include "ma_db_internal.h"
#include "ma_db_diag.h"
#include "ma_db_task.h"
#include "sql_stream_obj.h"
#include "ma_db_write.h"
#include "ma_db.h"
#include "ma_db_cmcf_util.h"

/* SafeC includes */
#include "safe_lib.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define APOSTROPHE 0x0027 //'\''
#define ISAPOSTROPHE(c) (c == APOSTROPHE)

static TABLE_TYPE_MAP f_type_map [] =
{
    {DATA_UTIL_OBJECT_TYPE_UNDEF , MA_DB_UNKNOWN_TABLE},
    {DATA_UTIL_OBJECT_TYPE_AUDIO , MA_DB_AUDIO_TABLE},
    {DATA_UTIL_OBJECT_TYPE_VIDEO , MA_DB_VIDEO_TABLE},
    {DATA_UTIL_OBJECT_TYPE_INVALID ,MA_DB_UNKNOWN_TABLE }
};

static MA_DB_STATUS DefaultInitialiseWrite(DATA_UTIL_RESPONSE *write_util_instance,
                                           MA_DB_WRITE_OBJECT *write_obj);

static MA_DB_STATUS DefaultAppendRowInfoToStream(DATA_UTIL_RESPONSE *write_util_instance,
                                                 MA_DB_WRITE_OBJECT *write_obj,
                                                 MA_DB_ULONG indx);


static MA_DB_STATUS DefaultInsertToDatabase(DATA_UTIL_RESPONSE *write_util_instance,
                                            struct ma_db_write_object *write_obj);

static void DefaultResetWriteObj(MA_DB_WRITE_OBJECT *write_obj);

static void FreeUpdateInfo(MA_DB_UPDATE_INFO  *update_info);

static MA_DB_USHORT GetSingleQuoteCount(const char *text);

static void InsertEscapeChar(char *original_string, char *updated_string);

static MA_DB_STATUS HandleSingleQuoteInString(char **original_string);

static MA_DB_STATUS CopyDbFilterParams(MA_DB_FILTER_PARAMS *filter_dest,
                                       MA_DB_FILTER_PARAMS *filter_src,
                                       MA_DB_ULONG         num_of_filter_params)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_STRING_DATA *string_src = NULL;
    MA_DB_STRING_DATA *string_dest = NULL;
    MAG_UBYTE filter_index;

    for (filter_index = 0; filter_index < num_of_filter_params; filter_index ++)
    {
        if (MAG_TRUE == Ma_Db_IsStringProperty(filter_src[filter_index].property))
        {
            filter_dest[filter_index].property = filter_src[filter_index].property;

            string_src = &filter_src[filter_index].request_value.string;
            if ((MA_DB_STRING_TYPE_PLAIN_STRING == string_src->string_type) &&
                (NULL != string_src->string_data.plain_string.pString))
            {
                string_dest = &filter_dest[filter_index].request_value.string;
                string_dest->string_type = string_src->string_type;
                string_dest->string_data.plain_string.pString = MA_DB_MALLOC(
                    sizeof(char) * string_src->string_data.plain_string.string_len + 1);
                if (NULL != string_dest->string_data.plain_string.pString)
                {
                    string_dest->string_data.plain_string.string_len =
                            string_src->string_data.plain_string.string_len;
                    memcpy(string_dest->string_data.plain_string.pString,
                        string_src->string_data.plain_string.pString,
                        string_src->string_data.plain_string.string_len);
                    string_dest->string_data.plain_string.pString[
                        string_src->string_data.plain_string.string_len] = '\0';
                }
                else
                {
                    status = MA_DB_STATUS_FAILED;
                    break;
                }
            }
        }
        else
        {
            filter_dest[filter_index] = filter_src[filter_index];
        }
    }
    return status;
}

static void FreeFilterInfo(MA_DB_FILTER_PARAMS  *filter,
                          MAG_ULONG             num_of_filter_params)
{
    MAG_UBYTE filter_index;
    MA_DB_STRING_DATA *string;

    for (filter_index = 0; filter_index < num_of_filter_params; filter_index ++)
    {
        if (Ma_Db_IsStringProperty(filter[filter_index].property))
        {
            string = &filter[filter_index].request_value.string;
            if ((MAG_STRING_TYPE_PLAIN_STRING == string->string_type) &&
                (NULL != string->string_data.plain_string.pString))
            {
                MA_DB_FREE(string->string_data.plain_string.pString);
                string->string_data.plain_string.pString = NULL;
            }
        }
    }
}

static void FreeUpdateInfo(MA_DB_UPDATE_INFO *update_info)
{
    if (update_info != NULL)
    {
        if (update_info->filter_params != NULL)
        {
            FreeFilterInfo(update_info->filter_params,
                    update_info->num_of_filter_params);
            MA_DB_FREE(update_info->filter_params);
        }
        if (update_info->update_params != NULL)
        {
            FreeFilterInfo(update_info->update_params,
                    update_info->num_of_update_params);
            MA_DB_FREE(update_info->update_params);
        }
        update_info->num_of_filter_params = 0;
        update_info->num_of_update_params = 0;
        update_info->update_complete_cb = NULL;
    }
}

void Ma_Db_Write_Req_Handler(uint32_t event, void *payload);

void Ma_Db_Delete_Req_Handler(uint32_t event, void *payload);
void Ma_Db_Update_Req_Handler(uint32_t event, void *payload);

/* Currently only two objects for audio and video */
static MA_DB_WRITE_OBJECT f_write_audio_object =
{
    {0},
    MA_DB_WRITE_QUERY_STRING_SIZE,
    0,
    {0,},
    MA_DB_AUDIO_TABLE,
    DefaultInitialiseWrite,
    DefaultAppendRowInfoToStream,
    DefaultInsertToDatabase,
    DefaultResetWriteObj
};

static MA_DB_WRITE_OBJECT f_write_video_object =
{
    {0},
    MA_DB_WRITE_QUERY_STRING_SIZE,
    0,
    {0,},
    MA_DB_VIDEO_TABLE,
    DefaultInitialiseWrite,
    DefaultAppendRowInfoToStream,
    DefaultInsertToDatabase,
    DefaultResetWriteObj
};

static MA_DB_WRITE_OBJECT_MAP f_write_obj_list[]=
{
    {MA_DB_UNKNOWN_TABLE, NULL},
    {MA_DB_AUDIO_TABLE, &f_write_audio_object},
    {MA_DB_VIDEO_TABLE, &f_write_video_object}
};

static MA_DB_TABLE_TYPE GetTableType(DATA_UTIL_RESPONSE *write_util_instance,
                                 MA_DB_ULONG obj_indx)
{

    DATA_UTIL_OBJECT_TYPE obj_type;
    MA_DB_TABLE_TYPE table_type = MA_DB_UNKNOWN_TABLE;

    MA_DB_DECLARE_FN();

    /* Get the object type */
    if(write_util_instance->get_obj_type(write_util_instance, obj_indx, &obj_type) == DATA_UTIL_STATUS_OK)
    {
        if((obj_type >= DATA_UTIL_OBJECT_TYPE_AUDIO) &&
            (obj_type <= DATA_UTIL_OBJECT_TYPE_VIDEO))
        {
            table_type = f_type_map[obj_type].table_type;
            MA_DB_LOG_INFO(("Obj type is %u at obj_indx %lu table_type = %u",
                            obj_type, obj_indx,table_type));
        }
    }
    return table_type;
}

static void DefaultResetWriteObj(MA_DB_WRITE_OBJECT *write_obj)
{
    write_obj->no_of_rows_added = 0;
    memset(write_obj->insert_query_buffer, 0 ,
           sizeof(write_obj->insert_query_buffer));
}

static MA_DB_STATUS DefaultInitialiseWrite(DATA_UTIL_RESPONSE *write_util_instance,
                                           MA_DB_WRITE_OBJECT *write_obj)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_TABLE_INFO *table_info = NULL;
    MA_DB_ULONG indx = 0;
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;

    MA_DB_DECLARE_FN();

    if(write_obj->no_of_rows_added == 0)
    {
        sql_stream_status = SQL_Stream_Obj_Create(write_obj->insert_query_buffer,
                                                  write_obj->buffer_size,
                                                  &(write_obj->sql_stream_obj));


        if(sql_stream_status == SQL_STREAM_OBJ_STATUS_OK)
        {
            table_info = GetTableInfoByTableType(write_obj->table_type);
            if(NULL != table_info)
            {
               sql_stream_status = SQL_Stream_AppendInsOrReplaceClause(&(write_obj->sql_stream_obj),
                                                    (char *)table_info->table_name);
               sql_stream_status = SQL_Stream_AppendSingleCharacter(&(write_obj->sql_stream_obj),
                                                                    '(');

                while((indx < table_info->column_list_size) &&
                       (sql_stream_status == SQL_STREAM_OBJ_STATUS_OK))
                {
                    sql_stream_status = SQL_Stream_AppendStringKnownLen(&(write_obj->sql_stream_obj),
                                                table_info->column_list[indx].column_name,
                                                strlen((char *)table_info->column_list[indx].column_name));

                    if(indx <(table_info->column_list_size - 1))
                    {
                        sql_stream_status = SQL_Stream_AppendSingleCharacter(&(write_obj->sql_stream_obj),
                                                                ',');
                    }
                    indx++;
                }
                if(sql_stream_status == SQL_STREAM_OBJ_STATUS_OK)
                {
                    sql_stream_status = SQL_Stream_AppendSingleCharacter(&(write_obj->sql_stream_obj),
                                                                         ')');
                }
            }
        }
    }
    else
    {
        sql_stream_status = SQL_Stream_AppendUnionAllClause(&(write_obj->sql_stream_obj));
    }

    status = ((sql_stream_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED);

    return status;
}

static MA_DB_STATUS DefaultAppendRowInfoToStream(DATA_UTIL_RESPONSE *write_util_instance,
                                                 MA_DB_WRITE_OBJECT *write_obj,
                                                 MA_DB_ULONG indx)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_FAILED;
    MA_DB_TABLE_INFO *table_info = NULL;
    MA_DB_ULONG column_indx = 0;
    MA_DB_SCHEMA_DEF *column_info = NULL;

    table_info = GetTableInfoByTableType(write_obj->table_type);

    if(NULL != table_info)
    {
        sql_stream_status = SQL_Stream_AppendSelectClause(&(write_obj->sql_stream_obj));

        while((column_indx < table_info->column_list_size) &&
               (status == MA_DB_STATUS_OK) &&
               (sql_stream_status == SQL_STREAM_OBJ_STATUS_OK))
        {
            column_info = (MA_DB_SCHEMA_DEF *)&(table_info->column_list[column_indx]);
            status = column_info->Write_Column_Value(column_info, write_util_instance, indx, write_obj);

            if(column_indx < (table_info->column_list_size-1))
            {
                sql_stream_status = SQL_Stream_AppendSingleCharacter(&(write_obj->sql_stream_obj),',');
            }
            column_indx++;
        }
    }

    return status;
}


static MA_DB_STATUS DefaultInsertToDatabase(DATA_UTIL_RESPONSE *write_util_instance,
                                            struct ma_db_write_object *write_obj)
{
    char *sql_query = NULL;
    MA_DB_STATUS status  = MA_DB_STATUS_OK;

    MA_DB_DECLARE_FN();

    if(write_obj->no_of_rows_added > 0)
    {
        MA_DB_LOG_INFO(("Inserting %lu rows into DB table of type %lu",
                        write_obj->no_of_rows_added, write_obj->table_type));

        sql_query = (char *)SQL_Stream_Obj_Get_Buffer(&(write_obj->sql_stream_obj));

        if(NULL != sql_query)
        {
            status = Ma_Db_ExecuteQuery(sql_query, NULL, NULL);
        }
    }

    MA_DB_FN_EXIT(status);

    return status;
}

static MA_DB_USHORT GetSingleQuoteCount(const char *text)
{
    MA_DB_USHORT count = 0;
    MA_DB_ULONG index = 0;
    MA_DB_ULONG str_len = 0;

    str_len = strlen(text);
    for (index = 0; index < str_len; index++)
    {
        if (ISAPOSTROPHE(text[index]))
        {
            count++;
        }
    }

    return count;
}

static void InsertEscapeChar(char *original_string, char *updated_string)
{
    MA_DB_ULONG index = 0;
    MA_DB_ULONG updated_string_index = 0;
    MA_DB_ULONG str_len = 0;
 
    str_len = strlen(original_string);
    for (index = 0; index < str_len; index++)
    {
        updated_string[updated_string_index++] = original_string[index];
        if (ISAPOSTROPHE(original_string[index]))
        {
            updated_string[updated_string_index++] = APOSTROPHE;
        }
    }
}

/* Note: input param original_string is _IN_OUT_, if apostrophe found in input string
 * this function will allocates new memory and free up the memory alocated by caller.
 * It will be responsiblity of caller to free the memory allocated by this function*/
static MA_DB_STATUS HandleSingleQuoteInString(char **original_string)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_ULONG string_len = 0;
    MA_DB_ULONG new_str_len = 0;
    char *adjusted_string = NULL;
    MA_DB_USHORT single_quote_count = 0;

    MA_DB_DECLARE_FN();

    if (0 != (single_quote_count = GetSingleQuoteCount(*original_string)))
    {
        string_len = strlen(*original_string);
        new_str_len = (sizeof(char) * string_len) + single_quote_count + 1; //null byte

        adjusted_string = (char *)MA_DB_MALLOC(new_str_len);
        if(adjusted_string != NULL)
        {
            memzero_s(adjusted_string, new_str_len);
            InsertEscapeChar(*original_string, adjusted_string);
            MA_DB_FREE(*original_string);// freeing caller mem
            *original_string = adjusted_string;
        }
        else
        {
            status = MA_DB_STATUS_FAILED;
            MA_DB_LOG_ERROR(("MA_DB_MALLOC failed !!!"));
        }
    }

    return status;
}

void Ma_Db_Write_Req_Handler(uint32_t event, void *payload)
{
    MA_DB_WRITE_REQ_PAYLOAD *write_payload = (MA_DB_WRITE_REQ_PAYLOAD *)payload;
    MA_DB_ULONG count = write_payload->count;
    DATA_UTIL_RESPONSE *write_util_instance = write_payload->self;
    MA_DB_ULONG indx = 0;
    MA_DB_TABLE_TYPE table_type;
    MA_DB_WRITE_OBJECT *write_obj = NULL;
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_UBYTE obl_list_size = ARRAY_SIZE(f_write_obj_list);
    MA_DB_WRITE_OBJECT_MAP *write_obj_map = NULL;
    DATA_UTIL_STATUS data_util_status = DATA_UTIL_STATUS_ERROR;

    MA_DB_DECLARE_FN();

    for(;((indx < count) && (status == MA_DB_STATUS_OK)); indx++)
    {
        /* Call start retreival for the object at the index */
        data_util_status = write_util_instance->start_retrieval_at_index(write_util_instance, indx);

        if(data_util_status == DATA_UTIL_STATUS_OK)
        {
            table_type = GetTableType(write_util_instance,indx);

            if(table_type != MA_DB_UNKNOWN_TABLE)
            {
                write_obj = f_write_obj_list[table_type].write_obj;

                status = write_obj->InitialiseWrite(write_util_instance, write_obj);

                if(status == MA_DB_STATUS_OK)
                {
                    status = write_obj->AppendRowInfoToSteam(write_util_instance,write_obj,indx);

                    if(status == MA_DB_STATUS_OK)
                    {
                        write_obj->no_of_rows_added++;
                    }
                    else
                    {
                        MA_DB_LOG_ERROR(("Failed to AppendRowInfo to Stream !!! status = %u", status));
                    }
                }
                else
                {
                    MA_DB_LOG_ERROR(("Failed to Initialise Write !!! status = %u", status));
                }
            }

            /* Call finish retreival for the object at the current index */
            write_util_instance->finish_data_retrieval(write_util_instance,indx);
        }
        else
        {
            MA_DB_LOG_ERROR(("start_retrieval_at_index failed for index %lu ", indx));
            status = MA_DB_STATUS_FAILED;
        }
    }

    /* Now start writing to database */
    for(indx=0; (indx < obl_list_size); indx++)
    {
        write_obj_map = &(f_write_obj_list[indx]);
        if(write_obj_map->write_obj != NULL)
        {
            write_obj = write_obj_map->write_obj;
            status = write_obj->InsertToDatabase(write_util_instance,write_obj);
            if(status != MA_DB_STATUS_OK)
            {
               MA_DB_LOG_ERROR(("Failed to InsertToDatabase indx = %u status = %u", indx, status));
            }
            /* Reset the write obj once write is done even if its failure */
            write_obj->ResetWriteObject(write_obj);
        }
    }

    /* call retreival complete callback to notify the current write request is complete
       irrespective or success or failure */
    write_util_instance->data_retrieval_complete(write_util_instance);

    MA_DB_FREE(write_payload);

    MA_DB_FN_EXIT(status);

    return;
}

MA_DB_STATUS Ma_Db_Write_Column_Value_String(struct ma_db_schema_def *column_info,
                                       DATA_UTIL_RESPONSE *write_util_instance,
                                       MA_DB_ULONG obj_indx,
                                       MA_DB_WRITE_OBJECT *write_obj)
{
    DATA_STRING_HANDLE string_handle = SYSTEMSTRING_NULL_HANDLE;
    char *column_value = NULL;
    MA_DB_ULONG column_value_len = 0;
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    MA_DB_BOOL write_def_value = MA_DB_TRUE;

    MA_DB_DECLARE_FN();

    /* TODO remove indx from the params list */
    if(write_util_instance->get_property_string(write_util_instance,obj_indx,0,
                                 column_info->data_util_prop_id,
                                 &string_handle) == DATA_UTIL_STATUS_OK)
    {
        column_value = (char *)Ma_Db_Get_String_From_SysString(string_handle);

        if(column_value != NULL)
        {
            if(column_value[0] != '\0')
            {
                if (MA_DB_STATUS_OK == HandleSingleQuoteInString(&column_value))
                {
                    sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                            column_value,
                                                            strlen(column_value),
                                                            '\'');
                    status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK)  ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;
                    write_def_value = MA_DB_FALSE;
                }
            }
            MA_DB_FREE(column_value);
            column_value = NULL;
        }
        else
        {
            MA_DB_LOG_ERROR(("Ma_Db_Get_String_From_SysString failed !!!"));
        }

        DESTROY_SYSTEM_STRING_HANDLE(string_handle);
    }
    else
    {
        MA_DB_LOG_WARN(("get_property_string failed obj_indx = %lu column_info->data_util_prop_id = %lu",
                        obj_indx,column_info->data_util_prop_id));
    }

    if(write_def_value == MA_DB_TRUE)
    {
        if(column_info->def_value != NULL)
        {
            column_value = (char *)column_info->def_value;
            column_value_len = strlen(column_value);
        }

        /*Append default value or NULL string to the column */
        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                column_value,
                                                column_value_len,
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;
    }

    return status;
}

MA_DB_STATUS Ma_Db_Write_Column_Value_Byte(struct ma_db_schema_def *column_info,
                                     DATA_UTIL_RESPONSE *write_util_instance,
                                     MA_DB_ULONG obj_indx,
                                     MA_DB_WRITE_OBJECT *write_obj)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    DATA_UTIL_UBYTE byte_data = 0;
    char str_buf[MA_DB_STR_FORMATTED_BYTE_SIZE] = {0};

    MA_DB_DECLARE_FN();

    /* TODO remove indx from the params list */
    if(write_util_instance->get_property_byte(write_util_instance,obj_indx,0,
                               column_info->data_util_prop_id
                               ,&byte_data) == DATA_UTIL_STATUS_OK)
    {
        snprintf((char *)str_buf, (size_t)MA_DB_STR_FORMATTED_BYTE_SIZE,
                   "%u", byte_data);

        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                str_buf,
                                                strlen(str_buf),
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK)  ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }
    else
    {
        MA_DB_LOG_WARN(("get_property_string failed obj_indx = %lu column_info->data_util_prop_id = %lu",
                        obj_indx,column_info->data_util_prop_id));

        /*Append empty string to the column */
        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                "",
                                                0,
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }

    return status;
}

MA_DB_STATUS Ma_Db_Write_Column_Value_Short(struct ma_db_schema_def *column_info,
                                       DATA_UTIL_RESPONSE *write_util_instance,
                                       MA_DB_ULONG obj_indx,
                                       MA_DB_WRITE_OBJECT *write_obj)
{

    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    DATA_UTIL_USHORT short_data = 0;
    char str_buf[MA_DB_STR_FORMATTED_SHORT_SIZE] = {0};

    MA_DB_DECLARE_FN();

    /* TODO remove indx from the params list */
    if(write_util_instance->get_property_short(write_util_instance,obj_indx,0,
                               column_info->data_util_prop_id,
                               &short_data) == DATA_UTIL_STATUS_OK)
    {
        snprintf((char *)str_buf, (size_t)MA_DB_STR_FORMATTED_SHORT_SIZE,
                   "%u", short_data);

        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                str_buf,
                                                strlen(str_buf),
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK)  ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }
    else
    {
        MA_DB_LOG_WARN(("get_property_short failed obj_indx = %lu column_info->data_util_prop_id = %lu",
                        obj_indx,column_info->data_util_prop_id));

        /*Append empty string to the column */
        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                "",
                                                0,
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }

    return status;
}

MA_DB_STATUS Ma_Db_Write_Column_Value_Long(struct ma_db_schema_def *column_info,
                                     DATA_UTIL_RESPONSE *write_util_instance,
                                     MA_DB_ULONG obj_indx,
                                     MA_DB_WRITE_OBJECT *write_obj)
{

    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    DATA_UTIL_ULONG long_data = 0;
    char str_buf[MA_DB_STR_FORMATTED_LONG_SIZE] = {0};

    MA_DB_DECLARE_FN();

    /* TODO remove indx from the params list */
    if(write_util_instance->get_property_long(write_util_instance,obj_indx,0,
                               column_info->data_util_prop_id,
                               &long_data) == DATA_UTIL_STATUS_OK)
    {
        snprintf((char *)str_buf, (size_t)MA_DB_STR_FORMATTED_SHORT_SIZE,
                   "%lu", long_data);

        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                str_buf,
                                                strlen(str_buf),
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK)  ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }
    else
    {
        MA_DB_LOG_WARN(("get_property_long failed obj_indx = %lu column_info->data_util_prop_id = %lu",
                        obj_indx,column_info->data_util_prop_id));

        /*Append empty string to the column */
        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                "",
                                                0,
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }

    return status;
}

MA_DB_STATUS Ma_Db_Write_Column_Value_Bool(struct ma_db_schema_def *column_info,
                                           DATA_UTIL_RESPONSE *write_util_instance,
                                           MA_DB_ULONG obj_indx,
                                           MA_DB_WRITE_OBJECT *write_obj)
{

    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    SQL_STREAM_OBJ_STATUS sql_str_status;
    DATA_UTIL_BOOL bool_data = DATA_UTIL_FALSE;
    char str_buf[MA_DB_STR_FORMATTED_BYTE_SIZE] = {0};

    MA_DB_DECLARE_FN();

    /* TODO handling multiple property instances to be done  */
    if(write_util_instance->get_property_bool(write_util_instance,obj_indx,0,
                               column_info->data_util_prop_id,
                               &bool_data) == DATA_UTIL_STATUS_OK)
    {
        snprintf((char *)str_buf, (size_t)MA_DB_STR_FORMATTED_BYTE_SIZE,
                   "%u", bool_data);

        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                str_buf,
                                                strlen(str_buf),
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK)  ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }
    else
    {
        MA_DB_LOG_WARN(("get_property_bool failed obj_indx = %lu column_info->data_util_prop_id = %lu",
                        obj_indx,column_info->data_util_prop_id));

        /*Append empty string to the column */
        sql_str_status = SQL_Stream_AppendEnclosedString(&(write_obj->sql_stream_obj),
                                                "",
                                                0,
                                                '\'');

        status = (sql_str_status == SQL_STREAM_OBJ_STATUS_OK) ? MA_DB_STATUS_OK : MA_DB_STATUS_FAILED;

    }

    return status;
}


MA_DB_STATUS Ma_Db_Write(DATA_UTIL_RESPONSE* self, MA_DB_ULONG count)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_MESSAGE msg;
    MA_DB_WRITE_REQ_PAYLOAD *payload = NULL;

    MA_DB_DECLARE_FN();

    payload = MA_DB_MALLOC(sizeof(*payload));
    if(NULL != payload)
    {
        payload->self = self;
        payload->count = count;

        memset(&msg, 0 ,sizeof(msg));
        msg.event = MA_DB_EV_HANDLE_WRITE;
        msg.handler = Ma_Db_Write_Req_Handler;
        msg.payload = payload;
        msg.msg_size = sizeof(msg);

        status = Ma_Db_Execute_Async(&msg);

        if(status != MA_DB_STATUS_OK)
        {
            MA_DB_FREE(payload);
        }
    }
    else
    {
        MA_DB_LOG_ERROR(("Failed to allocate memory !!!"));
    }
    return status;
}

void Ma_Db_Delete_Req_Handler(uint32_t event, void *payload)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_DELETE_REQ_PAYLOAD *delete_payload = (MA_DB_DELETE_REQ_PAYLOAD *)payload;
    MA_DB_TABLE_INFO *table_info = NULL;
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;
    SQL_STREAM_OBJ sql_stream_obj;
    static uint8_t temp_buffer[MA_DB_QUERY_STRING_SIZE];
    char *sql_statement = NULL;
    MA_DB_TABLE_TYPE table_type = MA_DB_AUDIO_TABLE;

    MA_DB_FN_ENTRY();

    while (table_type <= MA_DB_VIDEO_TABLE)
    {
        table_info = GetTableInfoByTableType(table_type);
        if(NULL != table_info)
        {
            memset(temp_buffer, 0, sizeof(temp_buffer));

            /* Create a SQL stream Object which shall be used to form the SQL query */
            sql_stream_status = SQL_Stream_Obj_Create((void*)temp_buffer,
                                                       sizeof(temp_buffer),
                                                       &sql_stream_obj);

            if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
            {
                /* Append the delete table clause to the SQL stream */
                sql_stream_status = SQL_Stream_AppendDeleteTableClause(&sql_stream_obj,
                                                          (char *)table_info->table_name);

                MA_DB_LOG_INFO(("Append Delete clause status = %u",sql_stream_status));
            }

            if (delete_payload->delete_info.num_of_filter_params > 0)
            {
                if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
                {
                    /* Append the WHERE clause before adding all the filters */
                    sql_stream_status = SQL_Stream_AppendWhereClause(&sql_stream_obj);

                    MA_DB_LOG_INFO(("Append Where clause status = %u",sql_stream_status));
                }

                if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
                {
                    status = Ma_Db_AppendPropertyFilterParamsToQuery(table_info,
                                            delete_payload->delete_info.filter_params,
                                            delete_payload->delete_info.num_of_filter_params,
                                            &sql_stream_obj);
                    MA_DB_LOG_INFO(("Append filter params status = %u",status));
                 }
            }

            if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
            {
                sql_statement = SQL_Stream_Obj_Get_Buffer(&sql_stream_obj);

                status = Ma_Db_ExecuteQuery(sql_statement, NULL, NULL);
                MA_DB_LOG_INFO(("Execute status = %u query = %s",status, sql_statement));
            }
        }
        table_type ++;
    }

    /* Notify the deleting complete status if callback available */
    if (NULL != delete_payload->delete_info.delete_complete_cb)
    {
        MA_DB_LOG_INFO(("Notifying Delete complete CB with status %u", status));
        delete_payload->delete_info.delete_complete_cb(
                (struct ma_db_delete_info *)&delete_payload->delete_info,
                status);
    }

    FreeFilterInfo(delete_payload->delete_info.filter_params,
            delete_payload->delete_info.num_of_filter_params);
    MA_DB_FREE(delete_payload->delete_info.filter_params);
    MA_DB_FREE(delete_payload);
    MA_DB_FN_EXIT(status);

    return;
}

MA_DB_STATUS Ma_Db_Delete(MA_DB_DELETE_INFO *delete_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_OK;
    MA_DB_MESSAGE msg;
    MA_DB_DELETE_REQ_PAYLOAD *payload = NULL;

    MA_DB_FN_ENTRY();

    payload = MA_DB_MALLOC(sizeof(MA_DB_DELETE_REQ_PAYLOAD));
    if(NULL != payload)
    {
        payload->delete_info = *delete_info;

        /* Copy the filter params */
        if (payload->delete_info.num_of_filter_params > 0)
        {
            payload->delete_info.filter_params = MA_DB_MALLOC(
                payload->delete_info.num_of_filter_params * sizeof(MA_DB_FILTER_PARAMS));
            if (NULL != payload->delete_info.filter_params)
            {
                status = CopyDbFilterParams(payload->delete_info.filter_params,
                    delete_info->filter_params,
                    delete_info->num_of_filter_params);
            }
            else
            {
                /* Failed to allocate memory */
                status = MA_DB_STATUS_FAILED;
            }
        }

        if (MA_DB_STATUS_OK == status)
        {
            memset(&msg, 0 ,sizeof(msg));
            msg.event = MA_DB_EV_HANDLE_DELETE;
            msg.handler = Ma_Db_Delete_Req_Handler;
            msg.payload = payload;
            msg.msg_size = sizeof(msg);

            status = Ma_Db_Execute_Async(&msg);
        }
    }

    if (MA_DB_STATUS_OK != status)
    {
        /* Notify the deleting failure status if callback available */
        if (NULL != delete_info->delete_complete_cb)
        {
            MA_DB_LOG_INFO(("Notifying Delete complete CB with status %u", status));
            delete_info->delete_complete_cb(delete_info, status);
        }
        if (payload != NULL)
        {
            if (payload->delete_info.filter_params != NULL)
            {
                FreeFilterInfo(payload->delete_info.filter_params,
                        payload->delete_info.num_of_filter_params);
                MA_DB_FREE(payload->delete_info.filter_params);
            }
            MA_DB_FREE(payload);
        }
    }

    MA_DB_FN_EXIT(status);
    return status;
}

void Ma_Db_Update_Req_Handler(uint32_t event, void *payload)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_UPDATE_REQ_PAYLOAD *update_payload = (MA_DB_UPDATE_REQ_PAYLOAD *)payload;
    MA_DB_TABLE_INFO *table_info = NULL;
    SQL_STREAM_OBJ_STATUS sql_stream_status = SQL_STREAM_OBJ_STATUS_OK;
    SQL_STREAM_OBJ sql_stream_obj;
    static uint8_t temp_buffer[MA_DB_QUERY_STRING_SIZE]={0};
    char *sql_statement = NULL;
    MA_DB_TABLE_TYPE table_type = MA_DB_AUDIO_TABLE;

    MA_DB_FN_ENTRY();

    while (table_type <= MA_DB_VIDEO_TABLE)
    {
        table_info = GetTableInfoByTableType(table_type);
        if(NULL != table_info)
        {
            memset(temp_buffer, 0, sizeof(temp_buffer));

            /* Create a SQL stream Object which shall be used to form the SQL query */
            sql_stream_status = SQL_Stream_Obj_Create((void*)temp_buffer,
                                                       sizeof(temp_buffer),
                                                       &sql_stream_obj);

            if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
            {
                /* Append the delete table clause to the SQL stream */
                sql_stream_status = SQL_Stream_AppendUpdateTableClause(&sql_stream_obj,
                                                          (char *)table_info->table_name);

                MA_DB_LOG_INFO(("Append Update clause status = %u",sql_stream_status));
            }

            if (update_payload->update_info.num_of_update_params> 0)
            {
                if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
                {
                    /* Append the WHERE clause before adding all the filters */
                    sql_stream_status = SQL_Stream_AppendSetClause(&sql_stream_obj);

                    MA_DB_LOG_INFO(("Append Where clause status = %u",sql_stream_status));
                }

                if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
                {
                    status = Ma_Db_AppendPropertyUpdateParamsToQuery(table_info,
                    update_payload->update_info.update_params,
                    update_payload->update_info.num_of_update_params,
                    &sql_stream_obj);
                    MA_DB_LOG_INFO(("Append filter params status = %u",status));
                }
            }

            if (update_payload->update_info.num_of_filter_params> 0)
            {
                if((SQL_STREAM_OBJ_STATUS_OK == sql_stream_status) && ( status == MA_DB_STATUS_OK))
                {
                    /* Append the WHERE clause before adding all the filters */
                    sql_stream_status = SQL_Stream_AppendWhereClause(&sql_stream_obj);

                    MA_DB_LOG_INFO(("Append Where clause status = %u",sql_stream_status));
                }

                if(SQL_STREAM_OBJ_STATUS_OK == sql_stream_status)
                {

                    status = Ma_Db_AppendPropertyFilterParamsToQuery(table_info,
                                            update_payload->update_info.filter_params,
                                            update_payload->update_info.num_of_filter_params,
                                            &sql_stream_obj);
                    MA_DB_LOG_INFO(("Append filter params status = %u",status));
                 }
            }

            if(MA_DB_STATUS_OK == status)
            {
                sql_statement = SQL_Stream_Obj_Get_Buffer(&sql_stream_obj);
                status = Ma_Db_ExecuteQuery(sql_statement, NULL, NULL);
                MA_DB_LOG_INFO(("Execute status = %u query = %s",status, sql_statement));
            }
        }
        else
        {
           MA_DB_LOG_INFO(( " Ma_Db_Update_Req_Handler Table info Null"));
        }
        table_type++;
    }

    /* Notify the update complete status if callback available */
    if (NULL != update_payload->update_info.update_complete_cb)
    {
        MA_DB_LOG_INFO(("Notifying Delete complete CB with status %u", status));
        update_payload->update_info.update_complete_cb(
                (struct ma_db_update_info *)&update_payload->update_info,
                status);
    }

    FreeUpdateInfo(&(update_payload->update_info));
    MA_DB_FREE(update_payload);

    MA_DB_FN_EXIT(status);

    return;
}

MA_DB_STATUS Ma_Db_Update(MA_DB_UPDATE_INFO *update_info)
{
    MA_DB_STATUS status = MA_DB_STATUS_FAILED;
    MA_DB_MESSAGE msg;
    MA_DB_UPDATE_REQ_PAYLOAD *payload = NULL;

    MA_DB_FN_ENTRY();

    payload = MA_DB_MALLOC(sizeof(MA_DB_UPDATE_REQ_PAYLOAD));
    if (NULL != payload)
    {
        payload->update_info = *update_info;
        if (payload->update_info.num_of_filter_params > 0)
        {
            payload->update_info.filter_params = MA_DB_MALLOC(
            payload->update_info.num_of_filter_params * sizeof(MA_DB_FILTER_PARAMS));

            if (NULL != payload->update_info.filter_params)
            {
                status = CopyDbFilterParams(payload->update_info.filter_params,
                                            update_info->filter_params,
                                            update_info->num_of_filter_params);
            }
            else
            {
                /* Failed to allocate memory */
                status = MA_DB_STATUS_FAILED;
            }
        }

        if (payload->update_info.num_of_update_params > 0)
        {
             payload->update_info.update_params = MA_DB_MALLOC(
             payload->update_info.num_of_update_params * sizeof(MA_DB_FILTER_PARAMS));

             if (NULL != payload->update_info.update_params)
             {
                 status = CopyDbFilterParams(payload->update_info.update_params,
                                            update_info->update_params,
                                            update_info->num_of_update_params);
             }
             else
             {
                 /* Failed to allocate memory */
                 status = MA_DB_STATUS_FAILED;
             }
        }

        if (MA_DB_STATUS_OK == status)
        {
            memset(&msg, 0 ,sizeof(msg));
            msg.event = MA_DB_EV_HANDLE_UPDATE;
            msg.handler = Ma_Db_Update_Req_Handler;
            msg.payload = payload;
            msg.msg_size = sizeof(msg);

            status = Ma_Db_Execute_Async(&msg);
        }
    }

    if (MA_DB_STATUS_OK != status)
    {
        /* Notify the update failure status if callback available */
        if (NULL != update_info->update_complete_cb)
        {
            MA_DB_LOG_INFO(("Notifying update complete CB with status %u", status));
            update_info->update_complete_cb(update_info, status);
        }
        if (payload != NULL)
        {
            FreeUpdateInfo(&(payload->update_info));
            MA_DB_FREE(payload);
        }
    }

    MA_DB_FN_EXIT(status);
    return status;
}

